/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   scheduler_grant.c                                  :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: anasufi <anasufi@student.42.fr>            +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/10 07:46:38 by anasufi           #+#    #+#             */
/*   Updated: 2026/12/10 15:15:49 by anasufi          ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

/*
** Checks whether both requested dongles are available.
** Rejects identical indices, reserved dongles, and active cooldowns.
** Returns 1 if both dongles are ready, otherwise 0.
*/
int	pair_ready(t_coordinator *coord, int left, int right, long long now)
{
	t_dongle	*d;

	d = coord->dongles;
	if (left == right)
		return (0);
	return (!d[left].in_use && !d[right].in_use && now >= d[left].cooldown_until
		&& now >= d[right].cooldown_until);
}

/*
** Reserves both dongles and marks the coder's request as granted.
** Broadcasts the state change to wake waiting threads.
** Must be called while holding the coordinator mutex.
*/
static void	mark_granted(t_coordinator *coord, int left, int right,
		int coder_id)
{
	coord->dongles[left].in_use = 1;
	coord->dongles[right].in_use = 1;
	coord->granted[coder_id - 1] = 1;
	pthread_cond_broadcast(&coord->changed);
}

/*
** Stops the simulation when the selected request has expired.
** Passes the burned-out coder ID to stop_simulation_locked().
** Returns 0 on success, otherwise -1.
*/
static int	stop_expired_head(t_coordinator *coord, int coder_id)
{
	if (stop_simulation_locked(coord, coder_id) != 0)
		return (-1);
	return (0);
}

/*
** Attempts to grant the highest-priority eligible waiting request.
** Stops the simulation if the heap's top request has expired.
** Removes the selected request and reserves its dongle pair.
** Returns 1 if granted, 0 if not, or -1 on error.
*/
static int	grant_head(t_coordinator *coord, t_request *out, long long now)
{
	t_request	request;
	int			index;
	int			left;
	int			right;

	if (coord->waiting.size == 0)
		return (0);
	request = coord->waiting.items[0];
	if (now >= request.deadline)
		return (stop_expired_head(coord, request.coder_id));
	index = find_eligible_index(coord, now);
	if (index < 0)
		return (0);
	request = coord->waiting.items[index];
	right = request.coder_id - 1;
	left = (right + coord->coder_count - 1) % coord->coder_count;
	if (heap_remove_at(&coord->waiting, index, out) != 0)
		return (-1);
	mark_granted(coord, left, right, out->coder_id);
	return (1);
}

/*
** Attempts a scheduling grant under coordinator mutex protection.
** Checks the current time and whether the simulation has stopped.
** Returns 1 if granted, 0 if not, or -1 on error.
*/
int	try_grant_next(t_coordinator *coord, t_request *granted)
{
	long long	now;
	int			result;

	if (pthread_mutex_lock(&coord->mutex) != 0)
		return (-1);
	now = get_time_ms();
	if (now < 0)
		result = -1;
	else if (coord->stopped)
		result = 0;
	else
		result = grant_head(coord, granted, now);
	if (pthread_mutex_unlock(&coord->mutex) != 0)
		return (-1);
	return (result);
}
