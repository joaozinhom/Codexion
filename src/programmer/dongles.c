/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   dongles.c                                          :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: joamoren <joamoren@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/09 12:00:00 by joamoren          #+#    #+#             */
/*   Updated: 2026/11/22 15:00:00 by joamoren         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "../codexion.h"
#include "programmer.h"

void	lock_dongle_pair(t_dongle *left, t_dongle *right)
{
	if (left->id < right->id)
	{
		pthread_mutex_lock(&left->mutex);
		pthread_mutex_lock(&right->mutex);
		return ;
	}
	pthread_mutex_lock(&right->mutex);
	pthread_mutex_lock(&left->mutex);
}

void	unlock_dongle_pair(t_dongle *left, t_dongle *right)
{
	if (left->id < right->id)
	{
		pthread_mutex_unlock(&right->mutex);
		pthread_mutex_unlock(&left->mutex);
		return ;
	}
	pthread_mutex_unlock(&left->mutex);
	pthread_mutex_unlock(&right->mutex);
}

static void	release_one(t_dongle *dongle, long cooldown_deadline_ms)
{
	pthread_mutex_lock(&dongle->mutex);
	dongle->in_use = 0;
	dongle->cooldown_deadline_ms = cooldown_deadline_ms;
	pthread_mutex_unlock(&dongle->mutex);
}

void	release_dongles(t_simulation *simulation, t_programmer *programmer)
{
	long	cooldown_deadline_ms;

	if (programmer->left_dongle == programmer->right_dongle)
		return ;
	cooldown_deadline_ms = current_time_ms()
		+ simulation->arguments->dongle_cooldown;
	release_one(programmer->left_dongle, cooldown_deadline_ms);
	release_one(programmer->right_dongle, cooldown_deadline_ms);
	pthread_mutex_lock(&simulation->scheduler.mutex);
	pthread_cond_broadcast(&simulation->scheduler.cond);
	pthread_mutex_unlock(&simulation->scheduler.mutex);
}
