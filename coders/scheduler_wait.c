/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   scheduler_wait.c                                   :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: anasufi <anasufi@student.42.fr>            +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/14 06:38:05 by anasufi           #+#    #+#             */
/*   Updated: 2026/12/10 15:16:53 by anasufi          ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"
#include <errno.h>

/*
** Finds when a request's dongles will finish cooling down.
** Ignores expired requests, reserved dongles, and invalid pairs.
** Returns a future readiness time, or 0 if none is useful.
*/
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

/*
** Finds the earliest useful wake-up time for waiting threads.
** Considers pending dongle cooldowns and the supplied deadline.
** Returns the earliest applicable absolute time in milliseconds.
*/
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

/*
** Waits for a coordinator state change or a scheduled timeout.
** Temporarily releases the mutex and reacquires it on waking.
** Requires the coordinator mutex to be held by the caller.
** Returns 0 after waiting, or -1 on error or expired deadline.
*/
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

/*
** Checks whether this coder received its requested dongles.
** Otherwise waits for a state change unless the simulation stopped.
** Returns 1 if granted, 0 after waiting, or -1 on failure.
*/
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

/*
** Repeatedly attempts scheduling until this coder receives a grant.
** Waits between attempts and handles simulation stop or deadline.
** Returns 0 when granted, otherwise 1.
*/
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
