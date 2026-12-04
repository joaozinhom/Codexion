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

#include "codexion.h"
#include "programmer/programmer.h"

static int	wait_phase(t_simulation *simulation, long duration_ms)
{
	long			deadline_ms;
	struct timespec	wait_until;
	int				elapsed;

	deadline_ms = current_time_ms() + duration_ms;
	wait_until = milliseconds_to_timespec(deadline_ms);
	pthread_mutex_lock(&simulation->state_mutex);
	while (!simulation->stopped && current_time_ms() < deadline_ms)
		pthread_cond_timedwait(&simulation->state_changed,
			&simulation->state_mutex, &wait_until);
	elapsed = !simulation->stopped && current_time_ms() >= deadline_ms;
	pthread_mutex_unlock(&simulation->state_mutex);
	return (elapsed);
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
	log_event(simulation, programmer->id, "has taken a dongle");
	log_event(simulation, programmer->id, "has taken a dongle");
	set_compile_started(simulation, programmer);
	log_event(simulation, programmer->id, "is compiling");
	if (!wait_phase(simulation, simulation->arguments->time_to_compile))
	{
		release_dongles(simulation, programmer);
		return (0);
	}
	if (!complete_compile(simulation, programmer))
	{
		release_dongles(simulation, programmer);
		return (0);
	}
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
	if (!work_phase(programmer, PROGRAMMER_DEBUGGING, "is debugging",
			simulation->arguments->time_to_debug))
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
