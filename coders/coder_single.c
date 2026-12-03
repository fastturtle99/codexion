/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   coder_single.c                                     :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: anasufi <anasufi@student.42.fr>            +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/30 03:21:05 by anasufi           #+#    #+#             */
/*   Updated: 2026/11/30 03:21:17 by anasufi          ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"
#include <stddef.h>

static int	wait_single_burnout(t_coder *coder)
{
	long long	deadline;
	long long	now;
	int			stopped;

	deadline = coder->last_compile_start + coder->config->time_to_burnout;
	while (1)
	{
		stopped = coder_stopped(coder);
		if (stopped != 0)
			return (stopped < 0);
		now = get_time_ms();
		if (now < 0)
			return (1);
		if (now >= deadline)
			return (stop_simulation(coder->coordinator, coder->id));
		sleep_ms(1);
	}
}

void	*run_single_coder(t_coder *coder)
{
	int	result;

	if (pthread_mutex_lock(&coder->dongles[0].mutex) != 0)
	{
		stop_simulation(coder->coordinator, 0);
		return (NULL);
	}
	result = log_status(coder, "has taken a dongle");
	if (!result)
		result = wait_single_burnout(coder);
	if (pthread_mutex_unlock(&coder->dongles[0].mutex) != 0)
		result = 1;
	if (result)
		stop_simulation(coder->coordinator, 0);
	return (NULL);
}
