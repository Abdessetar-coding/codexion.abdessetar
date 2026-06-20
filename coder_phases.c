/* ************************************************************************** */
/*                                                                            */
/*                                                          :::      :::::::: */
/*   coder_phases.c                                       :+:      :+:    :+: */
/*                                                        +:+ +:+         +:+ */
/*   By: abdox <abdox@student.42.fr>                       +#+  +:+       +#+ */
/*                                                          +#+#+#+#+#+   +#+ */
/*   Created: 2026/06/20 17:07:00 by abdox                         #+#    #+# */
/*   Updated: 2026/06/20 17:07:00 by abdox                  ###   ########.fr */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

static void	start_compile_window(t_sim *sim, t_coder *coder)
{
	pthread_mutex_lock(&sim->state_mutex);
	coder->deadline = now_ms() + sim->params.t_burnout;
	pthread_mutex_unlock(&sim->state_mutex);
}

/* Returns 1 if the simulation stopped during this attempt. */
int	do_compile(t_sim *sim, t_coder *coder)
{
	t_request	req;
	int			interrupted;

	req = make_request(sim, coder);
	if (dongle_acquire(sim, coder->low, req) == -1)
		return (1);
	log_event(sim, coder->id, "has taken a dongle");
	if (dongle_acquire(sim, coder->high, req) == -1)
	{
		dongle_release(sim, coder->low);
		return (1);
	}
	log_event(sim, coder->id, "has taken a dongle");
	start_compile_window(sim, coder);
	log_event(sim, coder->id, "is compiling");
	interrupted = sleep_or_stop(sim, sim->params.t_compile);
	dongle_release(sim, coder->high);
	dongle_release(sim, coder->low);
	if (interrupted)
		return (1);
	pthread_mutex_lock(&sim->state_mutex);
	coder->compiles_done++;
	pthread_mutex_unlock(&sim->state_mutex);
	return (0);
}

int	do_debug_refactor(t_sim *sim, t_coder *coder)
{
	log_event(sim, coder->id, "is debugging");
	if (sleep_or_stop(sim, sim->params.t_debug))
		return (1);
	log_event(sim, coder->id, "is refactoring");
	if (sleep_or_stop(sim, sim->params.t_refactor))
		return (1);
	return (0);
}

/* Checks whether every coder has reached the required compile count
** and, if so, stops the simulation cleanly (not a burnout). */
int	try_finish(t_sim *sim, t_coder *coder)
{
	int	i;
	int	all_done;

	(void)coder;
	pthread_mutex_lock(&sim->state_mutex);
	all_done = 1;
	i = 0;
	while (i < sim->params.n_coders)
	{
		if (sim->coders[i].compiles_done < sim->params.n_required)
			all_done = 0;
		i++;
	}
	if (all_done)
		sim->stop = 1;
	pthread_mutex_unlock(&sim->state_mutex);
	if (all_done)
		wake_everyone(sim);
	return (all_done);
}
