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

//the priority queue: a binary heap. fifo orders by arrival seq, edf by
//frozen deadline with seq as the deterministic tie-breaker

#include "../programmer/programmer.h"
#include "scheduler.h"

int	request_earlier(t_scheduler *scheduler, t_request a, t_request b)
{
	if (scheduler->edf_mode)
	{
		if (a.deadline_ms != b.deadline_ms)
			return (a.deadline_ms < b.deadline_ms);
		return (a.seq < b.seq);
	}
	return (a.seq < b.seq);
}

static void	heap_sift_up(t_scheduler *scheduler, int i, t_request request)
{
	int	parent;

	while (i > 0)
	{
		parent = (i - 1) / 2;
		if (!request_earlier(scheduler, request, scheduler->heap[parent]))
			break ;
		scheduler->heap[i] = scheduler->heap[parent];
		i = parent;
	}
	scheduler->heap[i] = request;
}

static void	heap_sift_down(t_scheduler *scheduler, int i, t_request request)
{
	int	child;

	while (2 * i + 1 < scheduler->size)
	{
		child = 2 * i + 1;
		if (child + 1 < scheduler->size && request_earlier(scheduler,
				scheduler->heap[child + 1], scheduler->heap[child]))
			child++;
		if (!request_earlier(scheduler, scheduler->heap[child], request))
			break ;
		scheduler->heap[i] = scheduler->heap[child];
		i = child;
	}
	scheduler->heap[i] = request;
}

void	heap_push(t_scheduler *scheduler, t_request request)
{
	heap_sift_up(scheduler, scheduler->size++, request);
}

void	heap_remove(t_scheduler *scheduler, int index)
{
	t_request	moved;

	moved = scheduler->heap[--scheduler->size];
	if (index >= scheduler->size)
		return ;
	if (index > 0 && request_earlier(scheduler, moved,
			scheduler->heap[(index - 1) / 2]))
		heap_sift_up(scheduler, index, moved);
	else
		heap_sift_down(scheduler, index, moved);
}
