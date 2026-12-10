/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   coder_dongle_lock.c                                :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: anasufi <anasufi@student.42.fr>            +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/30 05:24:26 by anasufi           #+#    #+#             */
/*   Updated: 2026/12/10 15:24:14 by anasufi          ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

/*
** Locks both required dongle mutexes in ascending index order.
** Rejects identical indices and releases the first lock on failure.
** Consistent lock ordering prevents circular-wait deadlocks.
** Returns 0 on success, otherwise 1.
*/
int	lock_coder_dongles(t_coder *coder)
{
	int	first;
	int	second;
	int	tmp;

	first = coder->left_index;
	second = coder->right_index;
	if (first == second)
		return (1);
	if (first > second)
	{
		tmp = first;
		first = second;
		second = tmp;
	}
	if (pthread_mutex_lock(&coder->dongles[first].mutex) != 0)
		return (1);
	if (pthread_mutex_lock(&coder->dongles[second].mutex) != 0)
	{
		pthread_mutex_unlock(&coder->dongles[first].mutex);
		return (1);
	}
	return (0);
}

/*
** Unlocks both dongle mutexes held by a coder.
** Attempts both unlocks even if the first fails.
** Returns 0 on success, otherwise 1.
*/
int	unlock_coder_dongles(t_coder *coder)
{
	int	error;

	error = 0;
	if (pthread_mutex_unlock(&coder->dongles[coder->right_index].mutex) != 0)
		error = 1;
	if (pthread_mutex_unlock(&coder->dongles[coder->left_index].mutex) != 0)
		error = 1;
	return (error);
}
