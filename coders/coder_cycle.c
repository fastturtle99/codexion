/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   coder_cycle.c                                      :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: anasufi <anasufi@student.42.fr>            +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/23 19:27:22 by anasufi           #+#    #+#             */
/*   Updated: 2026/12/09 13:11:19 by anasufi          ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

/*
** Performs the debugging and refactoring stages of a coder cycle.
** Checks the simulation state and logs each stage before sleeping.
** Returns 0 if both stages finish, otherwise 1.
*/
static int	debug_and_refactor(t_coder *coder)
{
	if (coder_stopped(coder) != 0)
		return (1);
	if (log_status(coder, "is debugging"))
		return (1);
	if (coder_sleep(coder, coder->config->time_to_debug))
		return (1);
	if (coder_stopped(coder) != 0)
		return (1);
	if (log_status(coder, "is refactoring"))
		return (1);
	return (coder_sleep(coder, coder->config->time_to_refactor));
}

/*
** Increments the coder's completed compilation count.
** Protects the update with the coordinator mutex.
** Returns 0 on success, otherwise 1.
*/
static int	record_compile(t_coder *coder)
{
	t_coordinator	*coord;

	coord = coder->coordinator;
	if (pthread_mutex_lock(&coord->mutex) != 0)
		return (1);
	coder->compiles_done++;
	if (pthread_mutex_unlock(&coord->mutex) != 0)
		return (1);
	return (0);
}

/*
** Locks the coder's two dongles and performs compilation.
** Unlocks both dongles and releases their coordinator reservation.
** Returns 0 if all operations succeed, otherwise 1.
*/
static int	compile_with_dongles(t_coder *coder)
{
	int	compile_error;
	int	unlock_error;
	int	release_error;

	if (lock_coder_dongles(coder) != 0)
	{
		release_pair(coder);
		return (1);
	}
	compile_error = perform_compile(coder);
	unlock_error = unlock_coder_dongles(coder);
	release_error = release_pair(coder);
	return (compile_error || unlock_error || release_error);
}

/*
** Executes one complete coder cycle.
** Requests dongles, waits for permission, and performs compilation.
** Records the compile and runs debugging and refactoring if needed.
** Returns 0 on success, otherwise 1.
*/
int	run_coder_cycle(t_coder *coder)
{
	long long	deadline;

	deadline = coder->last_compile_start + coder->config->time_to_burnout;
	if (submit_request(coder->coordinator, coder->id, deadline))
		return (1);
	if (wait_for_grant(coder, deadline))
		return (1);
	if (compile_with_dongles(coder))
		return (1);
	if (record_compile(coder))
		return (1);
	if (coder->compiles_done < coder->config->number_of_compiles_required)
	{
		if (debug_and_refactor(coder))
			return (1);
	}
	return (0);
}
