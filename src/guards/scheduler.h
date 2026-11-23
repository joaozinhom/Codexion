/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   scheduler.h                                        :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: joamoren <joamoren@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/09 12:00:00 by joamoren          #+#    #+#             */
/*   Updated: 2026/11/22 15:00:00 by joamoren         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#ifndef SCHEDULER_H
# define SCHEDULER_H

# include "../programmer/programmer.h"

void	heap_push(t_scheduler *scheduler, t_request request);
void	heap_remove(t_scheduler *scheduler, int index);
int		request_earlier(t_scheduler *scheduler, t_request a, t_request b);
void	scheduler_step(t_simulation *simulation);
void	wait_for_slot(t_scheduler *scheduler, long wait_until_ms);

#endif
