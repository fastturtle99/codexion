/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   coder.c                                            :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: anasufi <anasufi@student.42.fr>            +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/10/31 06:06:03 by anasufi           #+#    #+#             */
/*   Updated: 2026/12/09 12:35:17 by anasufi          ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"
#include <stdlib.h>
#include <unistd.h>

/*
** Entry point for each coder thread.
** Runs compile cycles until the required count is reached or work fails.
** Uses a separate routine when only one coder exists.
** Stops the simulation on an unexpected cycle failure.
*/
static void	*coder_routine(void *arg)
{
	t_coder	*coder;
	int		stopped;

	coder = (t_coder *)arg;
	if (coder->config->number_of_coders == 1)
		return (run_single_coder(coder));
	while (coder->compiles_done < coder->config->number_of_compiles_required)
	{
		if (run_coder_cycle(coder))
		{
			stopped = coder_stopped(coder);
			if (stopped != 1)
				stop_simulation(coder->coordinator, 0);
			return (NULL);
		}
	}
	return (NULL);
}

/*
** Initializes coder data and creates their worker threads.
** Assigns each coder its two dongle indices in the circular layout.
** Returns the number of threads successfully created.
*/
static int	create_coders(t_coder *coders, t_config *config, t_dongle *dongles,
		t_coordinator *coord)
{
	int	i;

	i = 0;
	while (i < config->number_of_coders)
	{
		coders[i].id = i + 1;
		coders[i].config = config;
		coders[i].dongles = dongles;
		coders[i].coordinator = coord;
		coders[i].right_index = i;
		coders[i].last_compile_start = coord->start_ms;
		coders[i].compiles_done = 0;
		if (i == 0)
			coders[i].left_index = config->number_of_coders - 1;
		else
			coders[i].left_index = i - 1;
		if (pthread_create(&coders[i].thread, NULL, coder_routine,
				&coders[i]) != 0)
		{
			break ;
		}
		i++;
	}
	return (i);
}

/*
** Waits for the specified number of coder threads to terminate.
** Attempts to join every thread even if an earlier join fails.
** Returns 0 on success, otherwise 1.
*/
static int	join_coders(t_coder *coders, int count)
{
	int	i;
	int	failed;

	i = 0;
	failed = 0;
	while (i < count)
	{
		if (pthread_join(coders[i].thread, NULL) != 0)
		{
			failed = 1;
		}
		i++;
	}
	return (failed);
}

/*
** Handles simulation shutdown and thread synchronization.
** Stops the simulation if the monitor could not be started.
** Joins worker and monitor threads and cleans up if joins succeed.
** Returns 0 on successful completion, otherwise 1.
*/
static int	finish_simulation(t_simulation *sim, int created, int monitor_ok)
{
	int	join_failed;
	int	result;

	if (!monitor_ok)
		stop_simulation(&sim->coord, 0);
	join_failed = join_coders(sim->coders, created);
	if (monitor_ok && pthread_join(sim->monitor_thread, NULL) != 0)
		join_failed = 1;
	result = 1;
	if (!join_failed)
	{
		result = (sim->coord.stopped || !monitor_ok);
		destroy_simulation(sim);
	}
	return (result);
}

/*
** Initializes the simulation and records its starting time.
** Creates coder threads and starts the burnout monitor.
** Delegates thread joining and cleanup to finish_simulation().
** Returns 0 on successful completion, otherwise 1.
*/
int	start_coders(t_config *config)
{
	t_simulation	sim;
	int				created;
	int				monitor_ok;

	if (init_simulation(&sim, config) != 0)
		return (1);
	sim.coord.start_ms = get_time_ms();
	if (sim.coord.start_ms < 0)
	{
		destroy_simulation(&sim);
		return (1);
	}
	created = create_coders(sim.coders, sim.config, sim.dongles, &sim.coord);
	monitor_ok = 0;
	if (created == config->number_of_coders)
		monitor_ok = (pthread_create(&sim.monitor_thread, NULL, monitor_routine,
					&sim) == 0);
	return (finish_simulation(&sim, created, monitor_ok));
}
