/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   heap.c                                             :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: joamoren <joamoren@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/09 12:00:00 by joamoren          #+#    #+#             */
/*   Updated: 2026/11/22 15:00:00 by joamoren         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

//fifo orders by arrival seq, edf by frozen deadline with seq tie-break

#include "../programmer/programmer.h"

static int	request_earlier(t_scheduler *scheduler,
		t_request a, t_request b)
{
	if (scheduler->edf_mode)
	{
		if (a.deadline_ms != b.deadline_ms)
			return (a.deadline_ms < b.deadline_ms);
		return (a.seq < b.seq);
	}
	return (a.seq < b.seq);
}

void	heap_push(t_scheduler *scheduler, t_request request)
{
	int	i;
	int	parent;

	i = scheduler->size++;
	scheduler->heap[i] = request;
	while (i > 0)
	{
		parent = (i - 1) / 2;
		if (!request_earlier(scheduler, scheduler->heap[i],
				scheduler->heap[parent]))
			break ;
		scheduler->heap[i] = scheduler->heap[parent];
		scheduler->heap[parent] = request;
		i = parent;
	}
}

t_request	heap_pop(t_scheduler *scheduler)
{
	t_request	top;
	t_request	moved;
	int			i;
	int			child;

	top = scheduler->heap[0];
	moved = scheduler->heap[--scheduler->size];
	i = 0;
	while (2 * i + 1 < scheduler->size)
	{
		child = 2 * i + 1;
		if (child + 1 < scheduler->size && request_earlier(scheduler,
				scheduler->heap[child + 1], scheduler->heap[child]))
			child++;
		if (!request_earlier(scheduler, scheduler->heap[child], moved))
			break ;
		scheduler->heap[i] = scheduler->heap[child];
		i = child;
	}
	if (scheduler->size > 0)
		scheduler->heap[i] = moved;
	return (top);
}
