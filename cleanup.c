/* ************************************************************************** */
/*                                                                            */
/*                                                          :::      :::::::: */
/*   cleanup.c                                            :+:      :+:    :+: */
/*                                                        +:+ +:+         +:+ */
/*   By: abdox <abdox@student.42.fr>                       +#+  +:+       +#+ */
/*                                                          +#+#+#+#+#+   +#+ */
/*   Created: 2026/06/20 17:07:00 by abdox                         #+#    #+# */
/*   Updated: 2026/06/20 17:07:00 by abdox                  ###   ########.fr */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

void	destroy_sim(t_sim *sim)
{
	int	i;

	i = 0;
	while (i < sim->params.n_coders)
	{
		dongle_destroy(&sim->dongles[i]);
		i++;
	}
	pthread_mutex_destroy(&sim->state_mutex);
	pthread_mutex_destroy(&sim->log_mutex);
	pthread_mutex_destroy(&sim->seq_mutex);
	free(sim->coders);
	free(sim->dongles);
}
