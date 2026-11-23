/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   simulation_run.c                                   :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: joamoren <joamoren@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/09 12:00:00 by joamoren          #+#    #+#             */
/*   Updated: 2026/11/22 15:00:00 by joamoren         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"
#include "programmer/programmer.h"

static void	spawn_threads(t_simulation *simulation)
{
	int	i;
	int	count;

	count = simulation->arguments->number_of_coders;
	i = 0;
	while (i < count)
	{
		pthread_create(&simulation->programmers[i].thread, NULL,
			coder_routine, &simulation->programmers[i]);
		i++;
	}
	pthread_create(&simulation->scheduler_thread, NULL,
		scheduler_routine, simulation);
	pthread_create(&simulation->monitor_thread, NULL,
		monitor_burnout, simulation);
}

static void	start_clock(t_simulation *simulation)
{
	int	i;
	int	count;

	pthread_mutex_lock(&simulation->state_mutex);
	simulation->start_time_ms = current_time_ms();
	count = simulation->arguments->number_of_coders;
	i = 0;
	while (i < count)
	{
		simulation->programmers[i].last_compile_start_ms
			= simulation->start_time_ms;
		i++;
	}
	simulation->started = 1;
	pthread_cond_broadcast(&simulation->state_changed);
	pthread_mutex_unlock(&simulation->state_mutex);
}

static void	join_threads(t_simulation *simulation)
{
	int	i;

	i = 0;
	while (i < simulation->arguments->number_of_coders)
		pthread_join(simulation->programmers[i++].thread, NULL);
	pthread_join(simulation->scheduler_thread, NULL);
	pthread_join(simulation->monitor_thread, NULL);
}

void	simulation_run(t_simulation *simulation)
{
	spawn_threads(simulation);
	start_clock(simulation);
	join_threads(simulation);
}

int	simulation_is_stopped(t_simulation *simulation)
{
	int	stopped;

	pthread_mutex_lock(&simulation->state_mutex);
	stopped = simulation->stopped;
	pthread_mutex_unlock(&simulation->state_mutex);
	return (stopped);
}
