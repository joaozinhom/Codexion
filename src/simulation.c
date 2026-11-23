/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   simulation.c                                       :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: joamoren <joamoren@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/09 12:00:00 by joamoren          #+#    #+#             */
/*   Updated: 2026/11/22 15:00:00 by joamoren         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include <stdlib.h>
#include "codexion.h"
#include "programmer/programmer.h"

static void	init_dongles(t_simulation *simulation, int count)
{
	int	i;

	i = 0;
	while (i < count)
	{
		simulation->dongles[i].id = i;
		simulation->dongles[i].in_use = 0;
		simulation->dongles[i].cooldown_deadline_ms = 0;
		pthread_mutex_init(&simulation->dongles[i].mutex, NULL);
		i++;
	}
}

static void	init_programmers(t_simulation *simulation,
		const t_arguments *arguments)
{
	int	i;

	i = 0;
	while (i < arguments->number_of_coders)
	{
		simulation->programmers[i].id = i + 1;
		simulation->programmers[i].simulation = simulation;
		simulation->programmers[i].left_dongle = &simulation->dongles[i];
		simulation->programmers[i].right_dongle
			= &simulation->dongles[(i + 1) % arguments->number_of_coders];
		simulation->programmers[i].last_compile_start_ms = 0;
		simulation->programmers[i].compiles_completed = 0;
		simulation->programmers[i].state = PROGRAMMER_WAITING;
		simulation->programmers[i].granted = 0;
		simulation->programmers[i].stop = 0;
		pthread_mutex_init(&simulation->programmers[i].wait_mutex, NULL);
		pthread_cond_init(&simulation->programmers[i].wait_cond, NULL);
		i++;
	}
}

static int	allocate_simulation(t_simulation *simulation, int count)
{
	simulation->programmers = malloc(sizeof(t_programmer) * count);
	simulation->dongles = malloc(sizeof(t_dongle) * count);
	simulation->scheduler.heap = malloc(sizeof(t_request) * count);
	if (!simulation->programmers || !simulation->dongles
		|| !simulation->scheduler.heap)
	{
		free(simulation->programmers);
		free(simulation->dongles);
		free(simulation->scheduler.heap);
		return (0);
	}
	return (1);
}

static void	init_sync_objects(t_simulation *simulation)
{
	pthread_mutex_init(&simulation->scheduler.mutex, NULL);
	pthread_cond_init(&simulation->scheduler.cond, NULL);
	pthread_mutex_init(&simulation->state_mutex, NULL);
	pthread_cond_init(&simulation->state_changed, NULL);
	pthread_mutex_init(&simulation->log_mutex, NULL);
}

int	simulation_init(t_simulation *simulation, const t_arguments *arguments)
{
	simulation->arguments = arguments;
	simulation->started = 0;
	simulation->stopped = 0;
	simulation->burnout_programmer_id = 0;
	simulation->start_time_ms = 0;
	simulation->scheduler.size = 0;
	simulation->scheduler.capacity = arguments->number_of_coders;
	simulation->scheduler.edf_mode
		= (strcmp(arguments->scheduler, "edf") == 0);
	simulation->scheduler.stop = 0;
	simulation->scheduler.next_seq = 0;
	if (!allocate_simulation(simulation, arguments->number_of_coders))
		return (0);
	init_sync_objects(simulation);
	init_dongles(simulation, arguments->number_of_coders);
	init_programmers(simulation, arguments);
	return (1);
}
