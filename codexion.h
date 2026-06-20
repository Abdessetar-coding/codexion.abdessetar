/* ************************************************************************** */
/*                                                                            */
/*                                                          :::      :::::::: */
/*   codexion.h                                           :+:      :+:    :+: */
/*                                                        +:+ +:+         +:+ */
/*   By: abdox <abdox@student.42.fr>                       +#+  +:+       +#+ */
/*                                                          +#+#+#+#+#+   +#+ */
/*   Created: 2026/06/20 17:07:00 by abdox                         #+#    #+# */
/*   Updated: 2026/06/20 17:07:00 by abdox                  ###   ########.fr */
/*                                                                            */
/* ************************************************************************** */

#ifndef CODEXION_H
# define CODEXION_H

# include <pthread.h>
# include <stdio.h>
# include <stdlib.h>
# include <string.h>
# include <sys/time.h>
# include <time.h>
# include <unistd.h>

# define POLICY_FIFO_STR "fifo"
# define POLICY_EDF_STR "edf"

typedef enum e_sched
{
	POLICY_FIFO,
	POLICY_EDF
}	t_sched;

/*
** A pending request to take one dongle. seq is the arrival order
** (used by fifo, and as a deterministic tie-breaker by edf).
** deadline is the requesting coder's current burnout deadline
** (used by edf).
*/
typedef struct s_request
{
	int			coder_id;
	long long	seq;
	long long	deadline;
}	t_request;

/*
** Each dongle is only ever touched by its two neighbouring coders,
** so at most two requests can ever be pending on it at once: the
** waiting queue is a fixed two-slot binary heap, no allocation needed.
*/
typedef struct s_heap
{
	t_request	items[2];
	int			size;
	t_sched		policy;
}	t_heap;

typedef struct s_dongle
{
	int				id;
	pthread_mutex_t	mutex;
	pthread_cond_t	cond;
	int				in_use;
	long long		ready_at;
	t_heap			waiters;
}	t_dongle;

typedef struct s_params
{
	int			n_coders;
	long long	t_burnout;
	long long	t_compile;
	long long	t_debug;
	long long	t_refactor;
	int			n_required;
	long long	cooldown;
	t_sched		scheduler;
}	t_params;

typedef struct s_sim	t_sim;

typedef struct s_coder
{
	int			id;
	t_dongle	*low;
	t_dongle	*high;
	int			compiles_done;
	long long	deadline;
	t_sim		*sim;
	pthread_t	thread;
}	t_coder;

struct s_sim
{
	t_params		params;
	long long		start_time;
	t_coder			*coders;
	t_dongle		*dongles;
	pthread_mutex_t	state_mutex;
	pthread_mutex_t	log_mutex;
	pthread_mutex_t	seq_mutex;
	long long		seq_counter;
	int				stop;
	pthread_t		monitor;
};

/* time_utils.c */
long long	now_ms(void);
long long	elapsed_ms(t_sim *sim);
void		ms_to_timespec(long long abs_ms, struct timespec *ts);
int			sleep_or_stop(t_sim *sim, long long ms);

/* log.c */
void		log_event(t_sim *sim, int coder_id, const char *msg);
void		log_burnout(t_sim *sim, int coder_id);
void		print_error(const char *msg);

/* heap.c */
void		heap_init(t_heap *h, t_sched policy);
void		heap_push(t_heap *h, t_request req);
t_request	heap_pop(t_heap *h);
int			heap_front_is(t_heap *h, int coder_id);

/* dongle.c */
void		dongle_init(t_dongle *d, int id);
void		dongle_destroy(t_dongle *d);
void		dongle_release(t_sim *sim, t_dongle *d);
void		wake_everyone(t_sim *sim);

/* dongle_wait.c */
int			dongle_acquire(t_sim *sim, t_dongle *d, t_request req);

/* coder.c */
void		*coder_routine(void *arg);
t_request	make_request(t_sim *sim, t_coder *coder);

/* coder_phases.c */
int			do_compile(t_sim *sim, t_coder *coder);
int			do_debug_refactor(t_sim *sim, t_coder *coder);
int			try_finish(t_sim *sim, t_coder *coder);

/* monitor.c */
void		*monitor_routine(void *arg);

/* args_parse.c */
int			parse_uint(const char *s, long long *out);
int			parse_scheduler(const char *s, t_sched *out);

/* args_check.c */
int			check_args(int argc, char **argv, t_params *p);

/* init.c */
int			init_sim(t_sim *sim, t_params params);
void		assign_dongles(t_sim *sim);

/* cleanup.c */
void		destroy_sim(t_sim *sim);

#endif
