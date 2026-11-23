/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   simulation_stop.c                                  :+:      :+:    :+:   */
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

void	simulation_signal_stop(t_simulation *simulation)
{
	int	i;

	pthread_mutex_lock(&simulation->scheduler.mutex);
	simulation->scheduler.stop = 1;
	pthread_cond_broadcast(&simulation->scheduler.cond);
	pthread_mutex_unlock(&simulation->scheduler.mutex);
	i = 0;
	while (i < simulation->arguments->number_of_coders)
	{
		pthread_mutex_lock(&simulation->programmers[i].wait_mutex);
		simulation->programmers[i].stop = 1;
		pthread_cond_broadcast(&simulation->programmers[i].wait_cond);
		pthread_mutex_unlock(&simulation->programmers[i].wait_mutex);
		i++;
	}
	pthread_cond_broadcast(&simulation->state_changed);
}

void	simulation_destroy(t_simulation *simulation)
{
	int	i;

	i = 0;
	while (i < simulation->arguments->number_of_coders)
	{
		pthread_mutex_destroy(&simulation->programmers[i].wait_mutex);
		pthread_cond_destroy(&simulation->programmers[i].wait_cond);
		pthread_mutex_destroy(&simulation->dongles[i].mutex);
		i++;
	}
	pthread_mutex_destroy(&simulation->scheduler.mutex);
	pthread_cond_destroy(&simulation->scheduler.cond);
	pthread_mutex_destroy(&simulation->state_mutex);
	pthread_cond_destroy(&simulation->state_changed);
	pthread_mutex_destroy(&simulation->log_mutex);
	free(simulation->scheduler.heap);
	free(simulation->programmers);
	free(simulation->dongles);
}
