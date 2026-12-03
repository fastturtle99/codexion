/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   scheduler_wait.c                                   :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: anasufi <anasufi@student.42.fr>            +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/14 06:38:05 by anasufi           #+#    #+#             */
/*   Updated: 2026/11/30 05:43:37 by anasufi          ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"
#include <errno.h>

// This helper checks: Has the deadline already expired?
// Are its dongles currently occupied?
// If theyre free, when will they both finish CD?
static long long	request_ready_at(t_coordinator *c, t_request req,
		long long now)
{
	long long	ready;
	int			left;
	int			right;

	if (now >= req.deadline)
		return (0);
	right = req.coder_id - 1;
	left = (right + c->coder_count - 1) % c->coder_count;
	if (left == right || c->dongles[left].in_use || c->dongles[right].in_use)
		return (0);
	ready = c->dongles[left].cooldown_until;
	if (c->dongles[right].cooldown_until > ready)
		ready = c->dongles[right].cooldown_until;
	if (ready <= now || ready >= req.deadline)
		return (0);
	return (ready);
}

// Find the earliest useful wake-up time
static long long	next_wake_ms(t_coordinator *c, long long deadline,
		long long now)
{
	long long	ready;
	long long	wake_at;
	int			i;

	wake_at = deadline;
	i = 0;
	while (i < c->waiting.size)
	{
		ready = request_ready_at(c, c->waiting.items[i], now);
		if (ready > now && ready < wake_at)
			wake_at = ready;
		i++;
	}
	return (wake_at);
}

static int	wait_until_change(t_coordinator *c, long long deadline)
{
	struct timespec	wake;
	long long		now;
	int				status;

	now = get_time_ms();
	if (now < 0 || now >= deadline)
		return (-1);
	ms_to_timespec(next_wake_ms(c, deadline, now), &wake);
	status = pthread_cond_timedwait(&c->changed, &c->mutex, &wake);
	if (status != 0 && status != ETIMEDOUT)
		return (-1);
	return (0);
}

static int	wait_once(t_coder *coder, long long deadline)
{
	t_coordinator	*c;
	int				result;

	c = coder->coordinator;
	if (pthread_mutex_lock(&c->mutex) != 0)
		return (-1);
	if (c->granted[coder->id - 1])
		result = 1;
	else if (c->stopped)
		result = -1;
	else
		result = wait_until_change(c, deadline);
	if (pthread_mutex_unlock(&c->mutex) != 0)
		return (-1);
	return (result);
}

int	wait_for_grant(t_coder *coder, long long deadline)
{
	t_request	granted;
	int			result;

	while (1)
	{
		if (try_grant_next(coder->coordinator, &granted) < 0)
			return (1);
		result = wait_once(coder, deadline);
		if (result == 1)
			return (0);
		if (result < 0)
		{
			if (get_time_ms() >= deadline)
				stop_simulation(coder->coordinator, coder->id);
			return (1);
		}
	}
}
