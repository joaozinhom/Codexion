/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   scheduler.c                                        :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: joamoren <joamoren@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/09 12:00:00 by joamoren          #+#    #+#             */
/*   Updated: 2026/11/22 15:00:00 by joamoren         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

//the scheduler thread owns the request heap and grants both dongles
//atomically per request, in priority order

#include <limits.h>
#include "../codexion.h"
#include "scheduler.h"

void	request_dongles(t_simulation *simulation, int programmer_index)
{
	t_request	request;

	pthread_mutex_lock(&simulation->state_mutex);
	request.deadline_ms
		= simulation->programmers[programmer_index].last_compile_start_ms
		+ simulation->arguments->time_to_burnout;
	pthread_mutex_unlock(&simulation->state_mutex);
	request.programmer_index = programmer_index;
	pthread_mutex_lock(&simulation->scheduler.mutex);
	request.seq = simulation->scheduler.next_seq++;
	heap_push(&simulation->scheduler, request);
	pthread_cond_signal(&simulation->scheduler.cond);
	pthread_mutex_unlock(&simulation->scheduler.mutex);
}

void	wait_for_slot(t_scheduler *scheduler, long wait_until_ms)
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

static void	await_start(t_simulation *simulation)
{
	pthread_mutex_lock(&simulation->state_mutex);
	while (!simulation->started && !simulation->stopped)
		pthread_cond_wait(&simulation->state_changed,
			&simulation->state_mutex);
	pthread_mutex_unlock(&simulation->state_mutex);
}

void	*scheduler_routine(void *context)
{
	t_simulation	*simulation;

	simulation = context;
	await_start(simulation);
	pthread_mutex_lock(&simulation->scheduler.mutex);
	while (!simulation->scheduler.stop)
		scheduler_step(simulation);
	pthread_mutex_unlock(&simulation->scheduler.mutex);
	return (NULL);
}
