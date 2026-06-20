/* ************************************************************************** */
/*                                                                            */
/*                                                          :::      :::::::: */
/*   init.c                                               :+:      :+:    :+: */
/*                                                        +:+ +:+         +:+ */
/*   By: abdox <abdox@student.42.fr>                       +#+  +:+       +#+ */
/*                                                          +#+#+#+#+#+   +#+ */
/*   Created: 2026/06/20 17:07:00 by abdox                         #+#    #+# */
/*   Updated: 2026/06/20 17:07:00 by abdox                  ###   ########.fr */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

static t_dongle	*dongle_for(t_sim *sim, int id)
{
	return (&sim->dongles[id - 1]);
}

/*
** Coder `id`'s two dongles are always acquired low-id-first regardless
** of which one is geometrically left or right: this strict global
** ordering is what breaks the circular wait and prevents deadlock.
*/
static void	init_one_coder(t_sim *sim, int idx)
{
	int	id;
	int	left_id;
	int	low_id;
	int	high_id;

	id = idx + 1;
	if (id == 1)
		left_id = sim->params.n_coders;
	else
		left_id = id - 1;
	low_id = id;
	high_id = left_id;
	if (high_id < low_id)
	{
		low_id = high_id;
		high_id = id;
	}
	sim->coders[idx].id = id;
	sim->coders[idx].low = dongle_for(sim, low_id);
	sim->coders[idx].high = dongle_for(sim, high_id);
	sim->coders[idx].compiles_done = 0;
	sim->coders[idx].deadline = sim->start_time + sim->params.t_burnout;
	sim->coders[idx].sim = sim;
}

void	assign_dongles(t_sim *sim)
{
	int	i;
	int	n;

	n = sim->params.n_coders;
	i = 0;
	while (i < n)
	{
		dongle_init(&sim->dongles[i], i + 1);
		i++;
	}
	i = 0;
	while (i < n)
	{
		init_one_coder(sim, i);
		i++;
	}
}

int	init_sim(t_sim *sim, t_params params)
{
	sim->params = params;
	sim->coders = malloc(sizeof(t_coder) * params.n_coders);
	sim->dongles = malloc(sizeof(t_dongle) * params.n_coders);
	if (!sim->coders || !sim->dongles)
	{
		free(sim->coders);
		free(sim->dongles);
		print_error("memory allocation failed");
		return (0);
	}
	sim->start_time = now_ms();
	sim->seq_counter = 0;
	sim->stop = 0;
	pthread_mutex_init(&sim->state_mutex, NULL);
	pthread_mutex_init(&sim->log_mutex, NULL);
	pthread_mutex_init(&sim->seq_mutex, NULL);
	assign_dongles(sim);
	return (1);
}
