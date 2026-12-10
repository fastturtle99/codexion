/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   dongles.c                                          :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: anasufi <anasufi@student.42.fr>            +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/02 20:01:15 by anasufi           #+#    #+#             */
/*   Updated: 2026/12/10 15:07:49 by anasufi          ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"
#include <stdlib.h>

/*
** Destroys the mutex associated with each dongle.
** Does not free the dongle array itself.
*/
void	destroy_dongles(t_dongle *dongles, int count)
{
	int	i;

	i = 0;
	while (i < count)
	{
		pthread_mutex_destroy(&dongles[i].mutex);
		i++;
	}
}

/*
** Initializes each dongle's cooldown, usage state, and mutex.
** Destroys previously initialized mutexes if an error occurs.
** Returns 0 on success, otherwise 1.
*/
int	init_dongles(t_dongle *dongles, int count)
{
	int	i;

	i = 0;
	while (i < count)
	{
		dongles[i].cooldown_until = 0;
		dongles[i].in_use = 0;
		if (pthread_mutex_init(&dongles[i].mutex, NULL) != 0)
		{
			destroy_dongles(dongles, i);
			return (1);
		}
		i++;
	}
	return (0);
}

/*
** Allocates and initializes the requested number of dongles.
** Frees the array if initialization fails.
** Returns the allocated array, or NULL on failure.
*/
t_dongle	*alloc_dongles(int count)
{
	t_dongle	*dongles;

	dongles = malloc(sizeof(t_dongle) * count);
	if (!dongles)
	{
		return (NULL);
	}
	if (init_dongles(dongles, count) != 0)
	{
		free(dongles);
		return (NULL);
	}
	return (dongles);
}
