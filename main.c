#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <stdio.h>
#include <unistd.h>

#include "types.h"
#include "map-tree.h"

/*
	 This is an example of a "First-Child/Next-Sibling tree."
	 It allows variance in the amount of children a node has.
*/

/*
	 value is where the result is written out to
	 returns if it was successful
	 
	 Note: This doens't actually account for negative numbers
*/
static bool parse_i64(char const *string, i64 *out_value) {
	i64 value = 0;
	i64 i;

	for (i = 0; string[i] != '\0'; i++) {
		if (string[i] < '0' || string[i] > '9') {
			return false;
		}
		value *= 10;
		value += string[i] - '0';
	}

	*out_value = value;
	return true;
}

char *events[] = {
	"A dark, forboding forest lies ahead.",
	"A city-state manned by guards in gold lies ahead.",
	"A desert of rolling, sandy hills lies ahead.",
	"A strange plains of hexagonal slices of stone and dirt lies ahead.",
	"An ocean lies ahead.",
	"A jagged spire lies ahead.",
	"A rushing rapids lies ahead."
};

static struct Map_Node *make_random_map_node(struct Map_Node_Pool *map_node_pool) {
	struct Map_Node *map_node = map_node_pool_allocate_node(map_node_pool);
	if (map_node == nil) {
		fprintf(stderr, "Failed to allocate node!\n");
		exit(EXIT_FAILURE);
	}

	map_node->event = events[rand() % sizeof(events) / sizeof(char*)];

	return map_node;
}

#define STDIN_BUFFER_SIZE 4096

int main(void) {
	struct Map_Node_Pool map_node_pool = { 0 };
	struct Map_Node *current_map_node = nil;
	byte *stdin_buffer = mmap(nil, STDIN_BUFFER_SIZE, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);

	srand(time(nil));
	map_node_pool_init(&map_node_pool, 8 /*How many allocatable nodes */);
	current_map_node = make_random_map_node(&map_node_pool);

	while (true) {
		i64 i = 0;

		{ /* Create the current node's children */
			struct Map_Node *sibling_node = nil;

			/* Randomly decide amount of extra children */
			i64 amount_of_children_beyond_one = rand() % 5; /* 0 to 4 extra children */

			/* One child is always guaranteed */
			/* The first child belongs to the parent node's child pointer, the rest of its children are chained to that child's sibling pointers */
			current_map_node->child = make_random_map_node(&map_node_pool);

			/* Create extra children */
			/* The extra children are chained from the child node */
			for (sibling_node = current_map_node->child; amount_of_children_beyond_one > 0; amount_of_children_beyond_one--) {
				sibling_node->sibling = make_random_map_node(&map_node_pool);
				sibling_node = sibling_node->sibling; /* Descending sibling nodes */
			}
		}

		{ /* List nodes player can travel to */
			struct Map_Node *sibling_node = current_map_node->child;

			printf("You see a few destinations before you, you may only travel to one. There is no turning back!\n");
			for (i = 1; sibling_node != nil; sibling_node = sibling_node->sibling, i++) {
				printf("\t%lld) \"%s\"\n", i, sibling_node->event);
			}
			i--;
		}

		while (true) { /* Decide which node to travel down */
			i64 bytes_written;
			i64 value = 0;
			bool value_parse_success = false;

			printf("Select (1-%lld) to choose a path, or type 'exit/e/quit/q' to quit: ", i);
			fflush(stdout);
			bytes_written = read(STDIN_FILENO, stdin_buffer, STDIN_BUFFER_SIZE) - 1;
			bytes_written = bytes_written == STDIN_BUFFER_SIZE ? STDIN_BUFFER_SIZE - 1 : bytes_written;
			stdin_buffer[bytes_written] = '\0';

			value_parse_success = parse_i64((char const *)stdin_buffer, &value);
			if (value_parse_success) {
				if (value >= 1 && value <= i) { /* Picked valid path */
					/*
						 This section here could be simplified by
						 copying the desired node onto a temp variable,
						 clearing the pool,
						 allocating a node,
						 then copying the node onto the new allocation
						 However, I do this to show off free lists,
						 to show that despite linearly allocating from an array,
						 we can still make arbitrary frees despite that
					*/
					struct Map_Node *sibling_node = current_map_node->child;
					i64 index;

					map_node_pool_free_node(&map_node_pool, current_map_node);

					for (index = 1; sibling_node != nil; index++) {
						struct Map_Node *sibling = sibling_node->sibling;
						if (index == value) {
							current_map_node = sibling_node;
							sibling_node = sibling;
							continue;
						}
						map_node_pool_free_node(&map_node_pool, sibling_node);
						sibling_node = sibling;
					}
				}
				else { /* Was a number, but too large */
					fprintf(stderr, "Invalid map selection: %llu\n", value);
					continue;
				}
			}
			else {
				/* Check if exit command or print unrecognized command error */
				if (strcmp((char*)stdin_buffer, "exit") == 0 ||
						strcmp((char*)stdin_buffer, "e") == 0 ||
						strcmp((char*)stdin_buffer, "quit") == 0 ||
						strcmp((char*)stdin_buffer, "q") == 0)
				{
					printf("Quitting game...\n");
					fflush(stderr);
					fflush(stdout);
					exit(EXIT_SUCCESS);
				}

				printf("STDIN: %s", stdin_buffer);
				fprintf(stderr, "Unrecognized command: \"%s\"\n", stdin_buffer);
				continue;
			}

			break;
		}
	}

	return 0;
}
