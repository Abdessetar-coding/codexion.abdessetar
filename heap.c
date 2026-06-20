/* ************************************************************************** */
/*                                                                            */
/*                                                          :::      :::::::: */
/*   heap.c                                               :+:      :+:    :+: */
/*                                                        +:+ +:+         +:+ */
/*   By: abdox <abdox@student.42.fr>                       +#+  +:+       +#+ */
/*                                                          +#+#+#+#+#+   +#+ */
/*   Created: 2026/06/20 17:07:00 by abdox                         #+#    #+# */
/*   Updated: 2026/06/20 17:07:00 by abdox                  ###   ########.fr */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

/*
** Returns 1 if request `a` must be served strictly before request `b`
** under the active scheduling policy.
** fifo : earliest arrival sequence number wins.
** edf  : earliest burnout deadline wins, ties broken by arrival
**        sequence number so the policy stays fully deterministic.
*/
static int	higher_priority(t_heap *h, t_request a, t_request b)
{
	if (h->policy == POLICY_FIFO)
		return (a.seq < b.seq);
	if (a.deadline != b.deadline)
		return (a.deadline < b.deadline);
	return (a.seq < b.seq);
}

void	heap_init(t_heap *h, t_sched policy)
{
	h->size = 0;
	h->policy = policy;
}

/* At most two coders ever touch a given dongle, so the heap never
** holds more than two items: a single comparison is the whole
** sift-up step. */
void	heap_push(t_heap *h, t_request req)
{
	t_request	tmp;

	h->items[h->size] = req;
	h->size++;
	if (h->size == 2 && higher_priority(h, h->items[1], h->items[0]))
	{
		tmp = h->items[0];
		h->items[0] = h->items[1];
		h->items[1] = tmp;
	}
}

t_request	heap_pop(t_heap *h)
{
	t_request	front;

	front = h->items[0];
	if (h->size == 2)
		h->items[0] = h->items[1];
	h->size--;
	return (front);
}

int	heap_front_is(t_heap *h, int coder_id)
{
	if (h->size == 0)
		return (0);
	return (h->items[0].coder_id == coder_id);
}
