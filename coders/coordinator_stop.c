/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   coordinator_stop.c                                 :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: anasufi <anasufi@student.42.fr>            +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/24 16:20:23 by anasufi           #+#    #+#             */
/*   Updated: 2026/12/10 15:07:10 by anasufi          ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"
#include <stdio.h>

/*
** Stops the simulation while the coordinator mutex is held.
** Records the burnout ID and logs burnout if coder_id is positive.
** Wakes waiting threads using a condition-variable broadcast.
** Returns 0 on success, otherwise 1.
*/
int	stop_simulation_locked(t_coordinator *coord, int coder_id)
{
	long long	now;
	int			result;

	if (coord->stopped)
		return (0);
	coord->stopped = 1;
	coord->burned_out_id = coder_id;
	result = 0;
	if (coder_id > 0)
	{
		now = get_time_ms();
		if (now < 0 || printf("%lld %d burned out\n", now - coord->start_ms,
				coder_id) < 0)
			result = 1;
	}
	if (pthread_cond_broadcast(&coord->changed) != 0)
		result = 1;
	return (result);
}

/*
** Stops the simulation with coordinator mutex protection.
** Calls stop_simulation_locked() and releases the mutex.
** Returns 0 on success, otherwise 1.
*/
int	stop_simulation(t_coordinator *coord, int coder_id)
{
	int	result;

	if (pthread_mutex_lock(&coord->mutex) != 0)
		return (1);
	result = stop_simulation_locked(coord, coder_id);
	if (pthread_mutex_unlock(&coord->mutex) != 0)
		return (1);
	return (result);
}
