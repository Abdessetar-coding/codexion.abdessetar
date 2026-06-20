/* ************************************************************************** */
/*                                                                            */
/*                                                          :::      :::::::: */
/*   time_utils.c                                         :+:      :+:    :+: */
/*                                                        +:+ +:+         +:+ */
/*   By: abdox <abdox@student.42.fr>                       +#+  +:+       +#+ */
/*                                                          +#+#+#+#+#+   +#+ */
/*   Created: 2026/06/20 17:07:00 by abdox                         #+#    #+# */
/*   Updated: 2026/06/20 17:07:00 by abdox                  ###   ########.fr */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

long long	now_ms(void)
{
	struct timeval	tv;

	gettimeofday(&tv, NULL);
	return ((long long)tv.tv_sec * 1000 + (long long)tv.tv_usec / 1000);
}

long long	elapsed_ms(t_sim *sim)
{
	return (now_ms() - sim->start_time);
}

void	ms_to_timespec(long long abs_ms, struct timespec *ts)
{
	ts->tv_sec = abs_ms / 1000;
	ts->tv_nsec = (abs_ms % 1000) * 1000000;
}

/*
** Sleeps for `ms` milliseconds in short slices so the simulation can
** shut down within a couple of milliseconds of a burnout or a
** completion, instead of waiting out a whole phase duration.
** Returns 1 if the sleep was cut short by sim->stop, 0 otherwise.
*/
int	sleep_or_stop(t_sim *sim, long long ms)
{
	long long	target;
	long long	slice;

	target = now_ms() + ms;
	while (now_ms() < target)
	{
		pthread_mutex_lock(&sim->state_mutex);
		if (sim->stop)
		{
			pthread_mutex_unlock(&sim->state_mutex);
			return (1);
		}
		pthread_mutex_unlock(&sim->state_mutex);
		slice = target - now_ms();
		if (slice > 1000)
			slice = 1000;
		if (slice > 0)
			usleep((useconds_t)slice * 1000);
	}
	return (0);
}
