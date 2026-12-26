/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   programmer_state.c                                 :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: joamoren <joamoren@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/09 12:00:00 by joamoren          #+#    #+#             */
/*   Updated: 2026/11/22 15:00:00 by joamoren         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "../codexion.h"
#include "programmer.h"
#include "../utils/utils.h"

/* state_mutex must be acquired before log_mutex when both are needed. */

void	set_programmer_state(t_simulation *simulation,
		t_programmer *programmer, t_programmer_state state)
{
	pthread_mutex_lock(&simulation->state_mutex);
	programmer->state = state;
	pthread_cond_broadcast(&simulation->state_changed);
	pthread_mutex_unlock(&simulation->state_mutex);
}

int	log_compile_start(t_simulation *simulation, t_programmer *programmer)
{
	long	now;
	long	elapsed;

	pthread_mutex_lock(&simulation->state_mutex);
	if (simulation->stopped)
	{
		pthread_mutex_unlock(&simulation->state_mutex);
		return (0);
	}
	now = current_time_ms();
	elapsed = now - simulation->start_time_ms;
	programmer->last_compile_start_ms = now;
	programmer->state = PROGRAMMER_COMPILING;
	pthread_cond_broadcast(&simulation->state_changed);
	pthread_mutex_lock(&simulation->log_mutex);
	printf("%ld %d has taken a dongle\n", elapsed, programmer->id);
	printf("%ld %d has taken a dongle\n", elapsed, programmer->id);
	printf("%ld %d is compiling\n", elapsed, programmer->id);
	pthread_mutex_unlock(&simulation->log_mutex);
	pthread_mutex_unlock(&simulation->state_mutex);
	return (1);
}

int	complete_compile(t_simulation *simulation, t_programmer *programmer)
{
	int	completed;

	pthread_mutex_lock(&simulation->state_mutex);
	completed = !simulation->stopped;
	if (completed)
	{
		programmer->compiles_completed++;
		pthread_cond_broadcast(&simulation->state_changed);
	}
	pthread_mutex_unlock(&simulation->state_mutex);
	return (completed);
}

int	compiles_done(t_simulation *simulation, t_programmer *programmer)
{
	int	completed;

	pthread_mutex_lock(&simulation->state_mutex);
	completed = programmer->compiles_completed;
	pthread_mutex_unlock(&simulation->state_mutex);
	return (completed);
}

void	log_event(t_simulation *simulation, int programmer_id,
		const char *event)
{
	pthread_mutex_lock(&simulation->state_mutex);
	if (simulation->stopped)
	{
		pthread_mutex_unlock(&simulation->state_mutex);
		return ;
	}
	pthread_mutex_lock(&simulation->log_mutex);
	printf("%ld %d %s\n", current_time_ms() - simulation->start_time_ms,
		programmer_id, event);
	pthread_mutex_unlock(&simulation->log_mutex);
	pthread_mutex_unlock(&simulation->state_mutex);
}
