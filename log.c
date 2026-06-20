/* ************************************************************************** */
/*                                                                            */
/*                                                          :::      :::::::: */
/*   log.c                                                :+:      :+:    :+: */
/*                                                        +:+ +:+         +:+ */
/*   By: abdox <abdox@student.42.fr>                       +#+  +:+       +#+ */
/*                                                          +#+#+#+#+#+   +#+ */
/*   Created: 2026/06/20 17:07:00 by abdox                         #+#    #+# */
/*   Updated: 2026/06/20 17:07:00 by abdox                  ###   ########.fr */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

void	log_event(t_sim *sim, int coder_id, const char *msg)
{
	long long	ts;

	pthread_mutex_lock(&sim->log_mutex);
	ts = elapsed_ms(sim);
	pthread_mutex_lock(&sim->state_mutex);
	if (sim->stop)
	{
		pthread_mutex_unlock(&sim->state_mutex);
		pthread_mutex_unlock(&sim->log_mutex);
		return ;
	}
	pthread_mutex_unlock(&sim->state_mutex);
	printf("%lld %d %s\n", ts, coder_id, msg);
	pthread_mutex_unlock(&sim->log_mutex);
}

/*
** Bypasses the stop check above on purpose: the burnout line itself is
** what sets sim->stop, and must always reach the output within the
** 10ms precision window regardless of timing.
*/
void	log_burnout(t_sim *sim, int coder_id)
{
	pthread_mutex_lock(&sim->log_mutex);
	printf("%lld %d burned out\n", elapsed_ms(sim), coder_id);
	pthread_mutex_unlock(&sim->log_mutex);
}

void	print_error(const char *msg)
{
	fprintf(stderr, "codexion: %s\n", msg);
}
