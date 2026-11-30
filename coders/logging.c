/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   logging.c                                          :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: anasufi <anasufi@student.42.fr>            +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/30 02:14:42 by anasufi           #+#    #+#             */
/*   Updated: 2026/11/30 02:34:22 by anasufi          ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"
#include <stdio.h>

int	log_status(t_coder *coder, const char *message)
{
	t_coordinator	*coord;
	long long		now;
	int				result;

	coord = coder->coordinator;
	if (pthread_mutex_lock(&coord->mutex) != 0)
		return (1);
	now = get_time_ms();
	result = (coord->stopped || now < 0);
	if (!result)
	{
		result = (printf("%lld %d %s\n", now - coord->start_ms, coder->id,
					message) < 0);
	}
	if (pthread_mutex_unlock(&coord->mutex) != 0)
		return (1);
	return (result);
}

int	log_compile_start_locked(t_coder *coder, long long now)
{
	long long	elapsed;
	int			id;

	elapsed = now - coder->coordinator->start_ms;
	id = coder->id;
	if (printf("%lld %d has taken a dongle\n", elapsed, id) < 0)
		return (1);
	if (printf("%lld %d has taken a dongle\n", elapsed, id) < 0)
		return (1);
	if (printf("%lld %d is compiling\n", elapsed, id) < 0)
		return (1);
	return (0);
}
