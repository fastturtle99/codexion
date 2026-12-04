# **************************************************************************** #
#                                                                              #
#                                                         :::      ::::::::    #
#    Makefile                                           :+:      :+:    :+:    #
#                                                     +:+ +:+         +:+      #
#    By: anasufi <anasufi@student.42.fr>            +#+  +:+       +#+         #
#                                                 +#+#+#+#+#+   +#+            #
#    Created: 2026/10/18 07:01:36 by anasufi           #+#    #+#              #
#    Updated: 2026/12/03 07:49:02 by anasufi          ###   ########.fr        #
#                                                                              #
# **************************************************************************** #


NAME = codexion

CC = cc
CFLAGS = -Wall -Wextra -Werror -pthread

SRC = main.c \
      heap.c \
      scheduler.c \
      request_heap.c \
      request_heap_pop.c \
      parsing.c \
      config.c \
	  coder.c \
	  coder_compile.c \
	  dongles.c \
	  coordinator.c \
	  coordinator_pairs.c \
	  time_utils.c \
	  simulation.c \
	  requests.c \
	  scheduler_grant.c \
	  scheduler_wait.c \
	  coder_cycle.c \
	  coordinator_stop.c \
	  monitor.c \
	  monitor_thread.c \
	  coder_sleep.c \
	  scheduler_priority.c \
	  scheduler_select.c \
	  scheduler_conflict.c \
	  request_heap_remove.c \
	  logging.c \
	  coder_single.c \
	  coder_dongle_lock.c

SRC := $(addprefix coders/,$(SRC))

OBJ = $(SRC:.c=.o)

all: $(NAME)

$(NAME): $(OBJ)
	$(CC) $(CFLAGS) $(OBJ) -o $(NAME)

%.o: %.c coders/codexion.h
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f $(OBJ)

fclean: clean
	rm -f $(NAME)

re: fclean all

.PHONY: all clean fclean re
