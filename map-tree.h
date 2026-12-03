#ifndef MAP_NODE_H_
#define MAP_NODE_H_

#include <sys/mman.h>

#include "types.h"

struct Map_Node {
	struct Map_Node *child;
	struct Map_Node *sibling;
	char *event;
};

struct Map_Node_Pool {
	struct Map_Node *node_array;
	struct Map_Node *free_list; /* Follow siblings for free nodes */
	i64 capacity;
	i64 used;
};

static void map_node_pool_init(struct Map_Node_Pool *map_node_pool, i64 node_capacity) {
	map_node_pool->used = 0;
	map_node_pool->capacity = (node_capacity <= 0 ? 64 : node_capacity);
	map_node_pool->free_list = nil;
	map_node_pool->node_array = mmap(nil, map_node_pool->capacity * sizeof(struct Map_Node), PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
}

static void map_node_pool_clear(struct Map_Node_Pool *map_node_pool) {
	if (map_node_pool == nil) {
		return;
	}

	if (map_node_pool->node_array == nil) {
		return;
	}

	map_node_pool->used = 0;
	map_node_pool->capacity = 0;
	map_node_pool->free_list = nil;
}

static struct Map_Node *map_node_pool_allocate_node(struct Map_Node_Pool *map_node_pool) {
	struct Map_Node *chosen_node = nil;

	/* Escape early if nil was passed */
	if (map_node_pool == nil) {
		return nil;
	}

	/* If the pool was not allocated, allocate now */
	if (map_node_pool->node_array == nil) {
		map_node_pool_init(map_node_pool, 2048);
	}
	/* We check if we have any free nodes */
	else if (map_node_pool->free_list != nil) {
		/* Take the first node from the free_list */
		chosen_node = map_node_pool->free_list;
		/* Move the free list one node forward */
		map_node_pool->free_list = map_node_pool->free_list->sibling;

		chosen_node->child = nil;
		chosen_node->sibling = nil;
		chosen_node->event = nil;

		return chosen_node;
	}
	/*
		 Pull a node from the array
	*/
	if (map_node_pool->used >= map_node_pool->capacity) {
		/* Returns nil if use exceeds capacity */
		return nil;
	}
	chosen_node = &map_node_pool->node_array[map_node_pool->used++];
	return chosen_node;
}

static void map_node_pool_free_node(struct Map_Node_Pool *map_node_pool, struct Map_Node *node_to_free) {
	struct Map_Node *node;

	if (map_node_pool == nil || node_to_free == nil) {
		return;
	}

	node = map_node_pool->free_list;

	/* Clear data from node_to_free */
	node_to_free->child = nil;
	node_to_free->sibling = node;
	node_to_free->event = nil;

	map_node_pool->free_list = node_to_free;
}

#endif /* MAP_NODE_H_ */
