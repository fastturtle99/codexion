/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   scheduler.c                                        :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: anasufi <anasufi@student.42.fr>            +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/10/19 01:15:51 by anasufi           #+#    #+#             */
/*   Updated: 2026/12/10 15:10:56 by anasufi          ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

/*
** Compares two requests using FIFO scheduling.
** The request with the earlier arrival order has priority.
** Returns 1 if request a has priority over b, otherwise 0.
*/
int	fifo_before(t_request a, t_request b)
{
	return (a.arrival_order < b.arrival_order);
}

/*
** Compares requests using Earliest Deadline First scheduling.
** The earlier deadline wins, with FIFO breaking equal deadlines.
** Returns 1 if request a has priority over b, otherwise 0.
*/
int	edf_before(t_request a, t_request b)
{
	if (a.deadline == b.deadline)
		return (a.arrival_order < b.arrival_order);
	return (a.deadline < b.deadline);
}

/*
** Selects the comparison function for the configured scheduler.
** Uses arrival order for FIFO and deadlines for EDF.
** Returns 1 if request a has priority over b, otherwise 0.
*/
int	request_before(t_request a, t_request b, t_scheduler scheduler)
{
	if (scheduler == SCHEDULER_FIFO)
		return (fifo_before(a, b));
	return (edf_before(a, b));
}
