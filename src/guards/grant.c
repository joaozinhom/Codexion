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

#include <limits.h>
#include "../codexion.h"
#include "scheduler.h"
#include "../utils/utils.h"

static int	is_grantable(t_programmer *programmer, long now,
		long *wait_until_ms)
{
	t_dongle	*left;
	t_dongle	*right;
	int			grantable;

	left = programmer->left_dongle;
	right = programmer->right_dongle;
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
	while (i < scheduler->size && (scheduler->edf_mode || i == 0))
	{
		index = scheduler->heap[i].programmer_index;
		if (is_grantable(&programmers[index], current_time_ms(),
				wait_until_ms)
			&& (best < 0 || request_earlier(scheduler, scheduler->heap[i],
					scheduler->heap[best])))
			best = i;
		i++;
	}
	return (best);
}

static void	wait_for_request(t_scheduler *scheduler, long wait_until_ms)
{
	struct timespec	wait_until;

	if (wait_until_ms == LONG_MAX)
		pthread_cond_wait(&scheduler->cond, &scheduler->mutex);
	else
	{
		wait_until = milliseconds_to_timespec(wait_until_ms);
		pthread_cond_timedwait(&scheduler->cond, &scheduler->mutex,
			&wait_until);
	}
}

static void	grant_request(t_simulation *simulation, int index)
{
	t_programmer	*programmer;

	programmer = &simulation->programmers[
		simulation->scheduler.heap[index].programmer_index];
	pthread_mutex_lock(&programmer->left_dongle->mutex);
	pthread_mutex_lock(&programmer->right_dongle->mutex);
	programmer->left_dongle->in_use = 1;
	programmer->right_dongle->in_use = 1;
	pthread_mutex_unlock(&programmer->right_dongle->mutex);
	pthread_mutex_unlock(&programmer->left_dongle->mutex);
	pthread_mutex_lock(&programmer->wait_mutex);
	programmer->granted = 1;
	pthread_cond_signal(&programmer->wait_cond);
	pthread_mutex_unlock(&programmer->wait_mutex);
	heap_remove(&simulation->scheduler, index);
}

void	scheduler_step(t_simulation *simulation)
{
	t_scheduler	*scheduler;
	long		wait_until_ms;
	int			best;

	scheduler = &simulation->scheduler;
	if (scheduler->size == 0)
		pthread_cond_wait(&scheduler->cond, &scheduler->mutex);
	else
	{
		wait_until_ms = LONG_MAX;
		best = find_grantable(scheduler, simulation->programmers,
				&wait_until_ms);
		if (best < 0)
			wait_for_request(scheduler, wait_until_ms);
		else
			grant_request(simulation, best);
	}
}
