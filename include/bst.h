#ifndef BST_H
#define BST_H

typedef struct BST_node {
	char* key;
	void* data;
	struct BST_node* left;
	struct BST_node* right;
} BST_node;

typedef struct BST_tree {
	BST_node* root;
	int size;
} BST_tree;

BST_node** BST_getNode(BST_tree* tree, char* key);
int BST_insert(BST_tree* tree, char* key, void* value);
int BST_delete(BST_tree* tree, char* key);
int BST_balance(BST_tree* tree);
void* BST_get(BST_tree* tree, char* key);
void BST_inorder(BST_node* node, BST_node** *sp);
void BST_arr2tree(BST_node** root, BST_node** arr, int start, int end);
void BST_free_subtree(BST_node *node);
void BST_free(BST_tree *tree);
void BST_post_print(BST_node* node);

#endif
