/* ************************************************************************** */
/*                                                                            */
/*                                                          :::      :::::::: */
/*   dongle_wait.c                                        :+:      :+:    :+: */
/*                                                        +:+ +:+         +:+ */
/*   By: abdox <abdox@student.42.fr>                       +#+  +:+       +#+ */
/*                                                          +#+#+#+#+#+   +#+ */
/*   Created: 2026/06/20 17:07:00 by abdox                         #+#    #+# */
/*   Updated: 2026/06/20 17:07:00 by abdox                  ###   ########.fr */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

static int	dongle_can_serve(t_dongle *d, t_request req, long long now)
{
	if (d->in_use)
		return (0);
	if (now < d->ready_at)
		return (0);
	return (heap_front_is(&d->waiters, req.coder_id));
}

/*
** Tries once to grant the dongle to `req`.
** Returns 1 if acquired, 0 if it must keep waiting, -1 if the
** simulation has stopped and the attempt must be abandoned.
*/
static int	try_acquire_once(t_sim *sim, t_dongle *d, t_request req)
{
	if (sim->stop)
		return (-1);
	if (dongle_can_serve(d, req, now_ms()))
	{
		heap_pop(&d->waiters);
		d->in_use = 1;
		return (1);
	}
	return (0);
}

static void	wait_for_change(t_dongle *d)
{
	struct timespec	ts;

	if (!d->in_use && d->ready_at > now_ms())
	{
		ms_to_timespec(d->ready_at, &ts);
		pthread_cond_timedwait(&d->cond, &d->mutex, &ts);
	}
	else
		pthread_cond_wait(&d->cond, &d->mutex);
}

/*
** Blocks until this dongle can be granted to `req`, then marks it
** taken and returns 0. Returns -1 if the simulation stopped while
** waiting (burnout or completion reached elsewhere), in which case
** the caller must abandon its current attempt.
*/
int	dongle_acquire(t_sim *sim, t_dongle *d, t_request req)
{
	int	status;

	pthread_mutex_lock(&d->mutex);
	heap_push(&d->waiters, req);
	status = 0;
	while (status == 0)
	{
		status = try_acquire_once(sim, d, req);
		if (status == 0)
			wait_for_change(d);
	}
	pthread_mutex_unlock(&d->mutex);
	if (status == 1)
		return (0);
	return (-1);
}
