#include <assert.h>
#include <linkedlist.h>
#include <stdio.h>
#include <stdlib.h>

int LL_prepend(LL_list* list, void* value){
	LL_node* new = malloc(sizeof(LL_node));
	new->data=value;
	new->next=(*list);
	new->prev=NULL;
	if (*list != NULL){
		(*list)->prev = new;
	}
	*list=new;
	return 0;
}

int LL_delete(LL_list* list, LL_node* node){
	if (node->prev==NULL){
		*list=node->next;
	} else {
		node->prev->next = node->next;
	}
	if (node->next!=NULL){
		node->next->prev = node->prev;
	}
	free(node->data);
	free(node);
	return 0;
}

int LL_free(LL_list* list){
	LL_node* next = (*list);
	LL_node* cur;
	while (next != NULL){
		cur = next;
		next = next->next;
		free(cur->data);
		free(cur);
	}
	*list = NULL;
	return 0;
}

int LL_swap(LL_list* src, LL_list* dest, LL_node* node){
	if (node->prev==NULL){
		*src=node->next;
	} else {
		node->prev->next = node->next;
	}
	if (node->next!=NULL){
		node->next->prev = node->prev;
	}


	node->next=(*dest);
	node->prev=NULL;
	if (*dest != NULL){
		(*dest)->prev = node;
	}
	*dest=node;

	// node->next=(*dest);
	// node->prev=NULL;
	// if (node->next!=NULL){
	// 	node->next->prev=node;
	// }
	// *dest=node;
	return 0;
}
