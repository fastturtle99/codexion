/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   coordinator_pairs.c                                :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: anasufi <anasufi@student.42.fr>            +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/11 08:15:02 by anasufi           #+#    #+#             */
/*   Updated: 2026/12/10 15:17:21 by anasufi          ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

/*
** Releases a coder's dongle reservations and grant status.
** Sets both dongles' cooldown deadlines.
** Broadcasts the change to waiting threads.
** Must be called while holding the coordinator mutex.
*/
static void	clear_pair(t_coder *coder, long long now)
{
	t_coordinator	*coord;

	coord = coder->coordinator;
	coord->dongles[coder->left_index].cooldown_until = now
		+ coder->config->dongle_cooldown;
	coord->dongles[coder->right_index].cooldown_until = now
		+ coder->config->dongle_cooldown;
	coord->dongles[coder->left_index].in_use = 0;
	coord->dongles[coder->right_index].in_use = 0;
	coord->granted[coder->id - 1] = 0;
	pthread_cond_broadcast(&coord->changed);
}

/*
** Releases a coder's reserved dongles under mutex protection.
** Updates their cooldown deadlines and wakes waiting threads.
** Returns 0 on success, otherwise 1.
*/
int	release_pair(t_coder *coder)
{
	t_coordinator	*coord;
	long long		now;
	int				failed;

	coord = coder->coordinator;
	if (coder->left_index == coder->right_index)
		return (1);
	if (pthread_mutex_lock(&coord->mutex) != 0)
		return (1);
	now = get_time_ms();
	failed = (now < 0);
	if (failed)
		now = coord->start_ms;
	clear_pair(coder, now);
	if (pthread_mutex_unlock(&coord->mutex) != 0)
		return (1);
	return (failed);
}
