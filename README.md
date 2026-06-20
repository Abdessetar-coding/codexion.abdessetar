*This project has been created as part of the 42 curriculum by abdox.*

# Codexion

## Description

Codexion simulates a circular hub of coders who each cycle endlessly through
three phases: compiling, debugging and refactoring. Compiling is the catch:
it needs two USB dongles held at once, one per hand, and there are exactly as
many dongles as coders, each one shared between two neighbours. A coder who
fails to start a new compile before their personal burnout deadline expires
ends the simulation. The goal of the project is not the simulation itself but
the synchronization underneath it: N threads contending for shared, cooling-
down, fairly-arbitrated resources without ever deadlocking, starving, or
losing a single log line.

Every coder runs as its own POSIX thread. A dedicated monitor thread watches
every coder's burnout deadline independently and is the only thread allowed
to declare a burnout, which keeps the required 10ms precision decoupled from
whatever the coder threads happen to be doing at that moment. Dongles are
arbitrated through a small, hand-written priority queue (binary heap) that
implements either FIFO or EDF ordering, selected on the command line.

## Instructions

Build:

```sh
make
```

Run:

```sh
./codexion number_of_coders time_to_burnout time_to_compile time_to_debug \
           time_to_refactor number_of_compiles_required dongle_cooldown \
           scheduler
```

All durations are in milliseconds. `scheduler` must be exactly `fifo` or
`edf`. Example:

```sh
./codexion 5 800 200 100 100 4 50 edf
```

`make clean` removes the object files, `make fclean` also removes the
binary, `make re` does a full rebuild.

## Resources

- *The Little Book of Semaphores*, Allen B. Downey — the dining
  philosophers chapter is the direct ancestor of this subject and is the
  clearest treatment of resource-ordering deadlock prevention available.
- `man pthread_mutex_init`, `man pthread_cond_timedwait`, `man gettimeofday`
  — manual pages for every synchronization primitive used here.
- Liu & Layland's original Earliest-Deadline-First scheduling analysis, for
  the theoretical background behind why EDF guarantees liveness under
  feasible parameters.
- Wikipedia's articles on the *Dining philosophers problem* and the
  *Coffman conditions*, used as a refresher while designing the deadlock
  argument below.

**AI usage:** I used Claude (Anthropic) as a pair-programming and design
partner for this project, in roughly the spirit the AI Instructions chapter
describes. I asked it to help work out the resource-acquisition design (the
low-id-before-high-id rule and why it eliminates circular wait), to draft
the per-file implementation once that design was settled, and to validate
the result against the actual 42 norminette, `-Wall -Wextra -Werror`,
valgrind and helgrind rather than by inspection alone. I reviewed every
file afterwards, traced the scheduling and shutdown logic by hand against
the example log in the subject, and re-ran the test matrix below myself
before considering it done. Anything I can't explain at defense, I intend
to rewrite before submitting it.

## Blocking cases handled

**Deadlock (Coffman's conditions).** Compiling needs two dongles at once,
which is the classic dining-philosophers setup and its classic deadlock: if
every coder grabs their first dongle and then blocks waiting for their
second, the circle locks up forever. Of the four necessary conditions for
deadlock (mutual exclusion, hold-and-wait, no preemption, circular wait),
this project removes **circular wait**: every coder is assigned a `low` and
a `high` dongle at startup (`init_one_coder` in `init.c`) by comparing the
two dongle IDs it touches, and *always* acquires the low one first. Because
that ordering is global and consistent across every coder, no cycle of
"holds A, wants B / holds B, wants A" can ever form, regardless of timing or
scheduler. This is sufficient on its own — breaking any single Coffman
condition prevents deadlock — so hold-and-wait is deliberately still
allowed (a coder may hold its low dongle while waiting for its high one).

**The single-coder case** falls out of the same mechanism without any
special-casing: with one coder, its low and high dongle are the same
physical dongle, so its second acquisition attempt blocks on a dongle it
is already holding. Nothing will ever release it, so the coder is correctly
unable to ever compile and burns out on schedule — exactly as the subject
describes for `number_of_coders = 1`.

**Starvation.** Each dongle is only ever touched by its two neighbouring
coders, so at most two requests are ever pending on it at once. Both fifo
and edf are implemented as a tiny two-slot binary heap (`heap.c`): fifo
orders by arrival sequence number, edf orders by burnout deadline with the
sequence number as a deterministic tie-breaker. Because the heap is
re-evaluated every time the dongle's state changes, the coder that lost out
last time is always the front of the queue next time, so a coder can be
delayed by at most one full compile-and-cooldown cycle of its neighbour —
never indefinitely.

**Cooldown handling.** A released dongle records the wall-clock time it
becomes usable again (`ready_at` in `dongle.c`). A waiting coder either
sleeps on `pthread_cond_timedwait` until exactly that timestamp, or sleeps
indefinitely on `pthread_cond_wait` if the dongle is currently held (woken
by the holder's release), so no thread busy-polls the cooldown.

**Precise burnout detection.** A single monitor thread (`monitor.c`) polls
every coder's deadline at 1ms resolution — comfortably inside the required
10ms window — and is the only thread that ever prints a burnout line, so the
log timing never depends on how busy a coder thread happens to be.

**Log serialization.** Every log line is produced under one global
`log_mutex` held for the full duration of the `printf` call, so two
messages can never interleave within a line (`log.c`).

## Thread synchronization mechanisms

- **`state_mutex`** protects every piece of shared simulation state that
  isn't dongle-local: each coder's burnout deadline and compile count, and
  the global `stop` flag. It is taken for short, bounded critical sections
  only (read a deadline, increment a counter, flip a flag) — never around a
  blocking call — so it can't itself become a source of priority inversion.
- **`seq_mutex`** protects a single counter used to hand out FIFO/EDF
  sequence numbers; it is the only place that counter is touched.
- **`log_mutex`** serializes all `printf` output, described above.
- **Per-dongle `pthread_mutex_t` + `pthread_cond_t`** is where most of the
  interesting synchronization happens. The mutex protects that dongle's
  `in_use` flag, `ready_at` cooldown timestamp and its 2-slot wait heap. A
  coder calls `dongle_acquire` (`dongle_wait.c`), which pushes its request
  onto the heap and then loops on `pthread_cond_wait` /
  `pthread_cond_timedwait` until it is simultaneously true that the dongle
  is free, its cooldown has elapsed, *and* it is at the front of that
  dongle's heap. `dongle_release` flips `in_use` back to 0, stamps the new
  `ready_at`, and broadcasts — this is the only place a sleeping acquirer is
  woken under normal operation, which is how race conditions on `in_use`
  are avoided: the flag is only ever read or written while its own mutex is
  held, so "is this dongle free" is always answered atomically with respect
  to "take it".
- **Coordinating shutdown with the monitor.** When the monitor detects a
  burnout, or any coder notices every coder has reached
  `number_of_compiles_required`, it sets `sim->stop` under `state_mutex`
  and then calls `wake_everyone` (`dongle.c`), which broadcasts every single
  dongle's condition variable in turn. Any coder thread blocked inside
  `dongle_acquire` — on any dongle, for any reason — wakes up, re-checks
  `sim->stop` first thing, and unwinds instead of waiting forever. This is
  what makes the N=1 self-deadlock case (above) resolve into a clean exit
  rather than a hang: the monitor is a separate thread, so it is never
  itself blocked behind the stuck coder, and is what gets to declare the
  burnout and break the deadlock from the outside.
- **Interruptible sleeps.** `sleep_or_stop` (`time_utils.c`) is used for
  every compile/debug/refactor duration; rather than a single `usleep` for
  the whole phase, it sleeps in short slices and re-checks `sim->stop`
  between them, so a burnout elsewhere causes every other thread to unwind
  within a slice or two instead of waiting out its current phase.

## Testing

In addition to manual runs against the example log format, this was
checked with: `norminette` (every file passes with zero errors),
`-Wall -Wextra -Werror -pthread` (zero warnings), `valgrind --leak-check=full`
on both the burnout shutdown path and the normal-completion path (zero
leaks, zero errors), `valgrind --tool=helgrind` (zero data races reported),
and a 30-iteration stress run with 12 coders under `edf` and tight timing
parameters to rule out hangs.
