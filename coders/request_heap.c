/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   request_heap.c                                     :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: anasufi <anasufi@student.42.fr>            +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/10/19 02:26:30 by anasufi           #+#    #+#             */
/*   Updated: 2026/12/10 15:19:27 by anasufi          ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

/*
** Inserts a request into the scheduler's priority heap.
** Moves the request upward according to FIFO or EDF priority.
** Returns 0 on success, or 1 if the heap is full.
*/
int	heap_push(t_heap *heap, t_request request)
{
	int	i;
	int	parent;

	if (heap->size >= heap->capacity)
		return (1);
	i = heap->size;
	heap->items[i] = request;
	heap->size++;
	while (i > 0)
	{
		parent = (i - 1) / 2;
		if (!request_before(heap->items[i], heap->items[parent],
				heap->scheduler))
			break ;
		request_swap(&heap->items[i], &heap->items[parent]);
		i = parent;
	}
	return (0);
}
