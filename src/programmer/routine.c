/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   routine.c                                          :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: joamoren <joamoren@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/09 12:00:00 by joamoren          #+#    #+#             */
/*   Updated: 2026/11/22 15:00:00 by joamoren         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include <unistd.h>
#include "codexion.h"
#include "programmer/programmer.h"

static int	wait_phase(t_simulation *simulation, long duration_ms)
{
	long			deadline_ms;
	long			coarse_ms;
	struct timespec	wait_until;

	deadline_ms = current_time_ms() + duration_ms;
	coarse_ms = deadline_ms - 5;
	if (current_time_ms() < coarse_ms)
	{
		wait_until = milliseconds_to_timespec(coarse_ms);
		pthread_mutex_lock(&simulation->state_mutex);
		while (!simulation->stopped && current_time_ms() < coarse_ms)
			pthread_cond_timedwait(&simulation->state_changed,
				&simulation->state_mutex, &wait_until);
		pthread_mutex_unlock(&simulation->state_mutex);
	}
	while (!simulation_is_stopped(simulation)
		&& current_time_ms() < deadline_ms)
		usleep(200);
	return (!simulation_is_stopped(simulation));
}

static int	work_phase(t_programmer *programmer, t_programmer_state state,
		const char *event, long duration_ms)
{
	t_simulation	*simulation;

	simulation = programmer->simulation;
	set_programmer_state(simulation, programmer, state);
	log_event(simulation, programmer->id, event);
	return (wait_phase(simulation, duration_ms));
}

static int	compile_phase(t_programmer *programmer)
{
	t_simulation	*simulation;

	simulation = programmer->simulation;
	request_dongles(simulation, programmer->id - 1);
	if (!wait_for_grant(programmer))
		return (0);
	if (!log_compile_start(simulation, programmer)
		|| !wait_phase(simulation, simulation->arguments->time_to_compile)
		|| !complete_compile(simulation, programmer))
	{
		release_dongles(simulation, programmer);
		return (0);
	}
	set_programmer_state(simulation, programmer, PROGRAMMER_DEBUGGING);
	log_event(simulation, programmer->id, "is debugging");
	release_dongles(simulation, programmer);
	return (1);
}

static int	coder_step(t_programmer *programmer)
{
	t_simulation	*simulation;

	simulation = programmer->simulation;
	set_programmer_state(simulation, programmer, PROGRAMMER_WAITING);
	if (!compile_phase(programmer) || simulation_is_stopped(simulation))
		return (0);
	if (!wait_phase(simulation, simulation->arguments->time_to_debug))
		return (0);
	if (!work_phase(programmer, PROGRAMMER_REFACTORING, "is refactoring",
			simulation->arguments->time_to_refactor))
		return (0);
	return (1);
}

void	*coder_routine(void *context)
{
	t_programmer	*programmer;
	t_simulation	*simulation;

	programmer = context;
	simulation = programmer->simulation;
	coder_wait_start(simulation);
	while (!simulation_is_stopped(simulation)
		&& compiles_done(simulation, programmer)
		< simulation->arguments->number_of_compiles_required)
	{
		if (!coder_step(programmer))
			break ;
	}
	set_programmer_state(simulation, programmer, PROGRAMMER_FINISHED);
	return (NULL);
}
