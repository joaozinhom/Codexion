NAME		= codexion

CC			= cc
CFLAGS		= -Wall -Wextra -Werror -pthread -MMD -MP
INCLUDES	= -Isrc -Isrc/programmer -Isrc/utils

SRCS		= src/codexion.c \
			  src/simulation.c \
			  src/simulation_run.c \
			  src/simulation_stop.c \
			  src/guards/burnout.c \
			  src/guards/scheduler.c \
			  src/guards/policy.c \
			  src/guards/heap.c \
			  src/guards/grant.c \
			  src/programmer/routine.c \
			  src/programmer/programmer_state.c \
			  src/programmer/dongles.c \
			  src/programmer/mutex.c \
			  src/utils/utils.c

OBJS		= $(SRCS:.c=.o)
DEPS		= $(OBJS:.o=.d)

all: $(NAME)

$(NAME): $(OBJS)
	$(CC) $(CFLAGS) $(OBJS) -o $(NAME)

%.o: %.c
	$(CC) $(CFLAGS) $(INCLUDES) -c $< -o $@

-include $(DEPS)

clean:
	rm -f $(OBJS) $(DEPS)

fclean: clean
	rm -f $(NAME)

re: fclean all

.PHONY: all clean fclean re
