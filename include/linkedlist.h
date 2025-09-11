#ifndef LINKEDLIST_H
#define LINKEDLIST_H

typedef struct LL_node {
	void* data;
	struct LL_node* next;
	struct LL_node* prev;
} LL_node;

typedef LL_node* LL_list;

int LL_prepend(LL_list* list, void* value);
int LL_delete(LL_list* list, LL_node* node);
int LL_free(LL_list* list);
int LL_swap(LL_list* src, LL_list* dest, LL_node* node);

#endif
