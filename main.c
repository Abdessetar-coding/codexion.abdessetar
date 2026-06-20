/* ************************************************************************** */
/*                                                                            */
/*                                                          :::      :::::::: */
/*   main.c                                               :+:      :+:    :+: */
/*                                                        +:+ +:+         +:+ */
/*   By: abdox <abdox@student.42.fr>                       +#+  +:+       +#+ */
/*                                                          +#+#+#+#+#+   +#+ */
/*   Created: 2026/06/20 17:07:00 by abdox                         #+#    #+# */
/*   Updated: 2026/06/20 17:07:00 by abdox                  ###   ########.fr */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

static int	spawn_coders(t_sim *sim)
{
	int	i;
	int	ok;

	i = 0;
	ok = 1;
	while (i < sim->params.n_coders && ok)
	{
		ok = (pthread_create(&sim->coders[i].thread, NULL,
					coder_routine, &sim->coders[i]) == 0);
		if (ok)
			i++;
	}
	return (i);
}

static void	join_all(t_sim *sim, int count)
{
	int	i;

	i = 0;
	while (i < count)
	{
		pthread_join(sim->coders[i].thread, NULL);
		i++;
	}
}

static void	handle_spawn_failure(t_sim *sim)
{
	pthread_mutex_lock(&sim->state_mutex);
	sim->stop = 1;
	pthread_mutex_unlock(&sim->state_mutex);
	wake_everyone(sim);
	print_error("failed to start a coder thread");
}

int	main(int argc, char **argv)
{
	t_sim		sim;
	t_params	params;
	int			created;

	if (!check_args(argc, argv, &params))
		return (1);
	if (!init_sim(&sim, params))
		return (1);
	if (pthread_create(&sim.monitor, NULL, monitor_routine, &sim) != 0)
	{
		print_error("failed to start monitor thread");
		destroy_sim(&sim);
		return (1);
	}
	created = spawn_coders(&sim);
	if (created < params.n_coders)
		handle_spawn_failure(&sim);
	join_all(&sim, created);
	pthread_join(sim.monitor, NULL);
	destroy_sim(&sim);
	if (created < params.n_coders)
		return (1);
	return (0);
}
