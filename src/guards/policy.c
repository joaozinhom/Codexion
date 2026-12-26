/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   policy.c                                           :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: joamoren <joamoren@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/15 19:00:00 by joamoren          #+#    #+#             */
/*   Updated: 2026/12/15 19:00:00 by joamoren         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "scheduler.h"

static int	compare_fifo(t_request a, t_request b)
{
	return (a.seq < b.seq);
}

static int	compare_edf(t_request a, t_request b)
{
	if (a.deadline_ms != b.deadline_ms)
		return (a.deadline_ms < b.deadline_ms);
	return (a.seq < b.seq);
}

int	request_has_priority(t_scheduler *scheduler, t_request a, t_request b)
{
	if (scheduler->edf_mode)
		return (compare_edf(a, b));
	return (compare_fifo(a, b));
}
