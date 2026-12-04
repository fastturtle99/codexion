/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   scheduler_select.c                                 :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: anasufi <anasufi@student.42.fr>            +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/27 08:04:52 by anasufi           #+#    #+#             */
/*   Updated: 2026/12/03 06:57:05 by anasufi          ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

// This helper answers one question:
// Can this request be granted without violating our priority rules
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
