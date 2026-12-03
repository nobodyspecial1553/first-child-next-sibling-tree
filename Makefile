CC = gcc
CFLAGS = -g -Wall -Wextra -pedantic -std=c89 -Wno-long-long -Wno-unused-function

SRC_FILES = $(wildcard *.c)
OBJ_FILES = $(SRC_FILES:.c=.o)

all: first-child-next-sibling-tree

first-child-next-sibling-tree: $(OBJ_FILES)
	$(CC) $(CFLAGS) -o $@ $^
	rm $(OBJ_FILES)

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f first-child-next-sibling-tree *.o
