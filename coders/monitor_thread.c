/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   monitor_thread.c                                   :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: anasufi <anasufi@student.42.fr>            +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/25 07:26:22 by anasufi           #+#    #+#             */
/*   Updated: 2026/12/10 15:22:14 by anasufi          ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

/*
** Checks whether the simulation has stopped or all coders are done.
** Protects shared state using the coordinator mutex.
** Returns 1 if finished, 0 if still running, or -1 on error.
*/
static int	monitor_done(t_simulation *sim)
{
	int	i;
	int	done;
	int	required;

	if (pthread_mutex_lock(&sim->coord.mutex) != 0)
		return (-1);
	required = sim->config->number_of_compiles_required;
	done = sim->coord.stopped;
	i = 0;
	while (!done && i < sim->config->number_of_coders)
	{
		if (sim->coders[i].compiles_done < required)
			break ;
		i++;
	}
	if (i == sim->config->number_of_coders)
		done = 1;
	if (pthread_mutex_unlock(&sim->coord.mutex) != 0)
		return (-1);
	return (done);
}

/*
** Entry point for the burnout monitor thread.
** Repeatedly checks for burnout or simulation completion.
** Sleeps for 1 ms between checks and stops on an error.
** Returns NULL when monitoring finishes.
*/
void	*monitor_routine(void *arg)
{
	t_simulation	*sim;
	int				result;

	sim = (t_simulation *)arg;
	while (1)
	{
		result = check_burnout(sim);
		if (result == 0)
			result = monitor_done(sim);
		if (result != 0)
		{
			if (result < 0)
				stop_simulation(&sim->coord, 0);
			break ;
		}
		sleep_ms(1);
	}
	return (NULL);
}
