CC      = gcc
CFLAGS  = -Wall -Wextra -Werror -std=c11 -D_POSIX_C_SOURCE=200809L -g
SRC     = src/main.c src/parser.c src/exec.c
OBJ     = $(SRC:.c=.o)
NAME    = minishell

all: $(NAME)

$(NAME): $(OBJ)
	$(CC) $(CFLAGS) -o $@ $(OBJ)

src/%.o: src/%.c src/parser.h src/exec.h
	$(CC) $(CFLAGS) -c $< -o $@

test: $(NAME)
	sh tests/run_tests.sh

clean:
	rm -f $(OBJ)

fclean: clean
	rm -f $(NAME)

re: fclean all

.PHONY: all test clean fclean re
