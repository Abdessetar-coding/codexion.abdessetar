/* ************************************************************************** */
/*                                                                            */
/*                                                          :::      :::::::: */
/*   monitor.c                                            :+:      :+:    :+: */
/*                                                        +:+ +:+         +:+ */
/*   By: abdox <abdox@student.42.fr>                       +#+  +:+       +#+ */
/*                                                          +#+#+#+#+#+   +#+ */
/*   Created: 2026/06/20 17:07:00 by abdox                         #+#    #+# */
/*   Updated: 2026/06/20 17:07:00 by abdox                  ###   ########.fr */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

static int	scan_burnout(t_sim *sim)
{
	int			i;
	long long	now;
	int			found;

	found = 0;
	now = now_ms();
	pthread_mutex_lock(&sim->state_mutex);
	i = 0;
	while (i < sim->params.n_coders && !found)
	{
		if (now >= sim->coders[i].deadline)
			found = sim->coders[i].id;
		i++;
	}
	pthread_mutex_unlock(&sim->state_mutex);
	return (found);
}

/* Polls every coder's burnout deadline at a 1ms granularity, well
** inside the 10ms precision the subject requires. */
void	*monitor_routine(void *arg)
{
	t_sim	*sim;
	int		burned;
	int		stop_now;

	sim = (t_sim *)arg;
	burned = 0;
	while (!burned)
	{
		pthread_mutex_lock(&sim->state_mutex);
		stop_now = sim->stop;
		pthread_mutex_unlock(&sim->state_mutex);
		if (stop_now)
			return (NULL);
		burned = scan_burnout(sim);
		if (!burned)
			usleep(1000);
	}
	log_burnout(sim, burned);
	pthread_mutex_lock(&sim->state_mutex);
	sim->stop = 1;
	pthread_mutex_unlock(&sim->state_mutex);
	wake_everyone(sim);
	return (NULL);
}
