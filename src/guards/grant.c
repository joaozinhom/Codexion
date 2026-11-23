/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   grant.c                                            :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: joamoren <joamoren@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/09 12:00:00 by joamoren          #+#    #+#             */
/*   Updated: 2026/11/22 15:00:00 by joamoren         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

//work-conserving arbitration: when the top-priority request cannot be
//served, the scheduler scans the queue for the most priority request whose
//dongles are free and past cooldown, instead of stalling everyone

#include <limits.h>
#include "../codexion.h"
#include "scheduler.h"

static int	is_grantable(t_dongle *left, t_dongle *right, long now,
		long *wait_until_ms)
{
	int	grantable;

	if (left == right)
		return (0);
	pthread_mutex_lock(&left->mutex);
	pthread_mutex_lock(&right->mutex);
	grantable = !left->in_use && !right->in_use
		&& now >= left->cooldown_deadline_ms
		&& now >= right->cooldown_deadline_ms;
	if (!grantable)
	{
		if (!left->in_use && now < left->cooldown_deadline_ms
			&& left->cooldown_deadline_ms < *wait_until_ms)
			*wait_until_ms = left->cooldown_deadline_ms;
		if (!right->in_use && now < right->cooldown_deadline_ms
			&& right->cooldown_deadline_ms < *wait_until_ms)
			*wait_until_ms = right->cooldown_deadline_ms;
	}
	pthread_mutex_unlock(&right->mutex);
	pthread_mutex_unlock(&left->mutex);
	return (grantable);
}

static int	find_grantable(t_scheduler *scheduler,
		t_programmer *programmers, long *wait_until_ms)
{
	int	i;
	int	best;
	int	index;

	i = 0;
	best = -1;
	while (i < scheduler->size)
	{
		index = scheduler->heap[i].programmer_index;
		if (is_grantable(programmers[index].left_dongle,
				programmers[index].right_dongle, current_time_ms(),
				wait_until_ms)
			&& (best < 0 || request_earlier(scheduler, scheduler->heap[i],
					scheduler->heap[best])))
			best = i;
		i++;
	}
	return (best);
}

static void	notify_grant(t_programmer *programmer)
{
	pthread_mutex_lock(&programmer->wait_mutex);
	programmer->granted = 1;
	pthread_cond_signal(&programmer->wait_cond);
	pthread_mutex_unlock(&programmer->wait_mutex);
}

static void	mark_in_use(t_programmer *programmer)
{
	pthread_mutex_lock(&programmer->left_dongle->mutex);
	pthread_mutex_lock(&programmer->right_dongle->mutex);
	programmer->left_dongle->in_use = 1;
	programmer->right_dongle->in_use = 1;
	pthread_mutex_unlock(&programmer->right_dongle->mutex);
	pthread_mutex_unlock(&programmer->left_dongle->mutex);
}

void	scheduler_step(t_simulation *simulation)
{
	t_scheduler	*scheduler;
	long		wait_until_ms;
	int			best;

	scheduler = &simulation->scheduler;
	if (scheduler->size == 0)
	{
		pthread_cond_wait(&scheduler->cond, &scheduler->mutex);
		return ;
	}
	wait_until_ms = LONG_MAX;
	best = find_grantable(scheduler, simulation->programmers,
			&wait_until_ms);
	if (best < 0)
	{
		wait_for_slot(scheduler, wait_until_ms);
		return ;
	}
	mark_in_use(&simulation->programmers[
		scheduler->heap[best].programmer_index]);
	notify_grant(&simulation->programmers[
		scheduler->heap[best].programmer_index]);
	heap_remove(scheduler, best);
}
