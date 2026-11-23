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

//granting is atomic: the scheduler locks both dongle mutexes, and only
//marks in_use when both are free and past their cooldown

#include <limits.h>
#include "../codexion.h"
#include "scheduler.h"

static int	apply_grant(t_dongle *left, t_dongle *right, long now,
		long *wait_until_ms)
{
	int	granted;

	granted = 0;
	if (!left->in_use && !right->in_use && now >= left->cooldown_deadline_ms
		&& now >= right->cooldown_deadline_ms)
	{
		left->in_use = 1;
		right->in_use = 1;
		granted = 1;
	}
	else
	{
		if (!left->in_use && now < left->cooldown_deadline_ms
			&& left->cooldown_deadline_ms < *wait_until_ms)
			*wait_until_ms = left->cooldown_deadline_ms;
		if (!right->in_use && now < right->cooldown_deadline_ms
			&& right->cooldown_deadline_ms < *wait_until_ms)
			*wait_until_ms = right->cooldown_deadline_ms;
	}
	return (granted);
}

static int	try_grant(t_programmer *programmer, long *wait_until_ms)
{
	t_dongle	*left;
	t_dongle	*right;
	int			granted;

	left = programmer->left_dongle;
	right = programmer->right_dongle;
	*wait_until_ms = LONG_MAX;
	if (left == right)
		return (0);
	pthread_mutex_lock(&left->mutex);
	pthread_mutex_lock(&right->mutex);
	granted = apply_grant(left, right, current_time_ms(), wait_until_ms);
	pthread_mutex_unlock(&right->mutex);
	pthread_mutex_unlock(&left->mutex);
	return (granted);
}

static void	notify_grant(t_programmer *programmer)
{
	pthread_mutex_lock(&programmer->wait_mutex);
	programmer->granted = 1;
	pthread_cond_signal(&programmer->wait_cond);
	pthread_mutex_unlock(&programmer->wait_mutex);
}

static void	wait_for_slot(t_scheduler *scheduler, long wait_until_ms)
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

void	scheduler_step(t_simulation *simulation)
{
	t_programmer	*programmer;
	t_scheduler		*scheduler;
	long			wait_until_ms;

	scheduler = &simulation->scheduler;
	if (scheduler->size == 0)
	{
		pthread_cond_wait(&scheduler->cond, &scheduler->mutex);
		return ;
	}
	programmer = &simulation->programmers[
		scheduler->heap[0].programmer_index];
	if (try_grant(programmer, &wait_until_ms))
	{
		heap_pop(scheduler);
		notify_grant(programmer);
	}
	else
		wait_for_slot(scheduler, wait_until_ms);
}
