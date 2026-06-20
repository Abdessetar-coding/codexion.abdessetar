/* ************************************************************************** */
/*                                                                            */
/*                                                          :::      :::::::: */
/*   coder.c                                              :+:      :+:    :+: */
/*                                                        +:+ +:+         +:+ */
/*   By: abdox <abdox@student.42.fr>                       +#+  +:+       +#+ */
/*                                                          +#+#+#+#+#+   +#+ */
/*   Created: 2026/06/20 17:07:00 by abdox                         #+#    #+# */
/*   Updated: 2026/06/20 17:07:00 by abdox                  ###   ########.fr */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

/*
** Both dongle requests of a single compile attempt share one
** sequence number and one deadline snapshot, so fifo/edf treat the
** attempt as a single, consistent priority.
*/
t_request	make_request(t_sim *sim, t_coder *coder)
{
	t_request	req;

	pthread_mutex_lock(&sim->seq_mutex);
	req.seq = sim->seq_counter;
	sim->seq_counter++;
	pthread_mutex_unlock(&sim->seq_mutex);
	pthread_mutex_lock(&sim->state_mutex);
	req.deadline = coder->deadline;
	pthread_mutex_unlock(&sim->state_mutex);
	req.coder_id = coder->id;
	return (req);
}

void	*coder_routine(void *arg)
{
	t_coder	*coder;
	t_sim	*sim;
	int		stopped;

	coder = (t_coder *)arg;
	sim = coder->sim;
	stopped = 0;
	while (!stopped)
	{
		stopped = do_compile(sim, coder);
		if (!stopped)
			stopped = do_debug_refactor(sim, coder);
		if (!stopped)
			stopped = try_finish(sim, coder);
	}
	return (NULL);
}
