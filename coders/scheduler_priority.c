/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   scheduler_priority.c                               :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: anasufi <anasufi@student.42.fr>            +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/27 07:49:06 by anasufi           #+#    #+#             */
/*   Updated: 2026/12/03 07:30:21 by anasufi          ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

/*
	Does this higher priority coder have a strong claim to its dongles
	that we should prevent a lower priority coder from taking them.
*/
static int	prior_ready(t_coordinator *coord, t_request req, long long now)
{
	int	left;
	int	right;

	if (now >= req.deadline)
		return (0);
	right = req.coder_id - 1;
	left = (right + coord->coder_count - 1) % coord->coder_count;
	if (coord->dongles[left].in_use || coord->dongles[right].in_use)
		return (0);
	return (1);
}

int	blocked_by_prior_request(t_coordinator *coord, t_request candidate,
		long long now)
{
	t_request	other;
	int			i;

	i = 0;
	while (i < coord->waiting.size)
	{
		other = coord->waiting.items[i];
		if (other.coder_id != candidate.coder_id && request_before(other,
				candidate, coord->waiting.scheduler)
			&& requests_conflict(other.coder_id, candidate.coder_id,
				coord->coder_count))
		{
			if (coord->waiting.scheduler == SCHEDULER_FIFO || prior_ready(coord,
					other, now))
				return (1);
		}
		i++;
	}
	return (0);
}
