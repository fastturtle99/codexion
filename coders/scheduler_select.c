/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   scheduler_select.c                                 :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: anasufi <anasufi@student.42.fr>            +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/27 08:04:52 by anasufi           #+#    #+#             */
/*   Updated: 2026/12/10 15:12:10 by anasufi          ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

/*
** Checks whether a waiting request can receive its dongles.
** Requires a valid deadline, an available pair, and no priority block.
** Returns 1 if the request is eligible, otherwise 0.
*/
static int	request_eligible(t_coordinator *coord, t_request req, long long now)
{
	int	left;
	int	right;

	right = req.coder_id - 1;
	left = (right + coord->coder_count - 1) % coord->coder_count;
	if (now >= req.deadline)
		return (0);
	if (!pair_ready(coord, left, right, now))
		return (0);
	if (blocked_by_prior_request(coord, req, now))
		return (0);
	return (1);
}

/*
** Searches the waiting queue for the highest-priority eligible request.
** Compares eligible requests using the configured scheduler.
** Returns the selected heap index, or -1 if none is eligible.
*/
int	find_eligible_index(t_coordinator *coord, long long now)
{
	int	i;
	int	best;

	i = 0;
	best = -1;
	while (i < coord->waiting.size)
	{
		if (request_eligible(coord, coord->waiting.items[i], now))
		{
			if (best < 0 || request_before(coord->waiting.items[i],
					coord->waiting.items[best], coord->waiting.scheduler))
				best = i;
		}
		i++;
	}
	return (best);
}
