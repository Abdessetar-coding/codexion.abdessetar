/* ************************************************************************** */
/*                                                                            */
/*                                                          :::      :::::::: */
/*   dongle.c                                             :+:      :+:    :+: */
/*                                                        +:+ +:+         +:+ */
/*   By: abdox <abdox@student.42.fr>                       +#+  +:+       +#+ */
/*                                                          +#+#+#+#+#+   +#+ */
/*   Created: 2026/06/20 17:07:00 by abdox                         #+#    #+# */
/*   Updated: 2026/06/20 17:07:00 by abdox                  ###   ########.fr */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

void	dongle_init(t_dongle *d, int id)
{
	d->id = id;
	pthread_mutex_init(&d->mutex, NULL);
	pthread_cond_init(&d->cond, NULL);
	d->in_use = 0;
	d->ready_at = 0;
	heap_init(&d->waiters, POLICY_FIFO);
}

void	dongle_destroy(t_dongle *d)
{
	pthread_mutex_destroy(&d->mutex);
	pthread_cond_destroy(&d->cond);
}

/*
** Puts a dongle back on the table: it stays unusable until its
** cooldown elapses. Broadcasting here is what lets a coder that was
** asleep waiting for this exact dongle re-check the table state.
*/
void	dongle_release(t_sim *sim, t_dongle *d)
{
	pthread_mutex_lock(&d->mutex);
	d->in_use = 0;
	d->ready_at = now_ms() + sim->params.cooldown;
	pthread_cond_broadcast(&d->cond);
	pthread_mutex_unlock(&d->mutex);
}

/*
** Called once when the simulation stops (burnout or completion) so
** that every coder currently blocked inside dongle_acquire wakes up,
** notices sim->stop, and unwinds instead of waiting forever.
*/
void	wake_everyone(t_sim *sim)
{
	int	i;

	i = 0;
	while (i < sim->params.n_coders)
	{
		pthread_mutex_lock(&sim->dongles[i].mutex);
		pthread_cond_broadcast(&sim->dongles[i].cond);
		pthread_mutex_unlock(&sim->dongles[i].mutex);
		i++;
	}
}
