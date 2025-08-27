#include <assert.h>
#include <bst.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

BST_node** BST_getNode(BST_tree* tree, char* key){
	BST_node** current = &(tree->root);
	while(*current != NULL){
		int cmp = strcmp(key, (*current)->key);
		if (cmp<0){
			current = &((*current)->left);
		} else if (cmp>0){
			current = &((*current)->right);
		} else {
			break;
		}
	}
	return current;
}

int BST_insert(BST_tree *tree, char *key, void *value){
	BST_node** point = BST_getNode(tree, key);
	if ((*point)!=NULL) return -1;
	BST_node* node = malloc(sizeof(BST_node));
	node->key = key;
	node->data = value;
	node->left = NULL;
	node->right = NULL;
	*point = node;
	tree->size++;
	return 0;
}

int BST_delete(BST_tree *tree, char *key){
	BST_node** point = BST_getNode(tree, key);
	if ((*point)==NULL) return -1;
	BST_node* node = *point;
	free(node->key);
	free(node->data);
	free(node);
	*point = NULL;
	tree->size--;
	return 0;
}

void* BST_get(BST_tree* tree, char* key){
	BST_node** point = BST_getNode(tree, key);
	if ((*point)==NULL) return NULL;
	return (*point)->data;
}

void BST_inorder(BST_node* node, BST_node** *sp){
	if (node==NULL) return;
	BST_inorder(node->left, sp);
	*(*sp)=node;
	(*sp)=(*sp) + 1;
	BST_inorder(node->right, sp);
}

void BST_arr2tree(BST_node** root, BST_node** arr, int start, int end){
	if (start == end) {
		*root = NULL;
		return;
	};
	int mid = (start + end)/2;
	*root = arr[mid];
	BST_arr2tree(&((*root)->left), arr, start, mid);
	BST_arr2tree(&((*root)->right), arr, mid+1, end);
}

int BST_balance(BST_tree *tree){
	BST_node** arr = malloc((tree->size)*sizeof(BST_node*));
	BST_node** temp = arr;
	BST_inorder(tree->root, &temp);
	BST_arr2tree(&(tree->root), arr, 0, tree->size);
	free(arr);
	return 0;
}


void BST_free_subtree(BST_node *node){
	if (node==NULL) return;
	BST_free_subtree(node->left);
	BST_free_subtree(node->right);
	free(node->key);
	free(node->data);
	free(node);
}

void BST_free(BST_tree *tree){
	BST_free_subtree(tree->root);
	tree->root=NULL;
	tree->size=0;
}

void BST_post_print(BST_node* node){
	if (node==NULL) return;
	printf("%s,",node->key);
	// printf("[");
	BST_post_print(node->left);
	// printf("]");
	// printf("(");
	BST_post_print(node->right);
	// printf(")");
}
