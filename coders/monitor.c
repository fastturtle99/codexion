/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   monitor.c                                          :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: anasufi <anasufi@student.42.fr>            +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/24 16:54:32 by anasufi           #+#    #+#             */
/*   Updated: 2026/11/30 03:13:03 by anasufi          ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

static int	find_expired_coder(t_simulation *sim, long long now)
{
	t_coder	*coder;
	int		i;

	i = 0;
	while (i < sim->config->number_of_coders)
	{
		coder = &sim->coders[i];
		if (coder->compiles_done < sim->config->number_of_compiles_required
			&& now >= coder->last_compile_start + sim->config->time_to_burnout)
			return (coder->id);
		i++;
	}
	return (0);
}

/*
** Checks whether any coder has exceeded their burnout deadline.
** If burnout is detected, stops the simulation and notifies waiting threads.
**
** Returns:
**  0  - No burnout detected
** >0  - ID of the burned-out coder
** -1  - Internal error
*/
int	check_burnout(t_simulation *sim)
{
	t_coordinator	*coord;
	long long		now;
	int				id;

	coord = &sim->coord;
	if (pthread_mutex_lock(&coord->mutex) != 0)
		return (-1);
	id = 0;
	if (!coord->stopped)
	{
		now = get_time_ms();
		if (now < 0)
			id = -1;
		else
			id = find_expired_coder(sim, now);
		if (id > 0 && stop_simulation_locked(coord, id) != 0)
			id = -1;
	}
	if (pthread_mutex_unlock(&coord->mutex) != 0)
		return (-1);
	return (id);
}
