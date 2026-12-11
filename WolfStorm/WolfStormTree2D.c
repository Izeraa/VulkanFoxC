/*
 * WolfStormTree2D.c — implementação da árvore (VulkanFoxC)
 * Mesmas operações do WolfStormTree2D.rs: set_root, add_child por
 * id do pai, find_by_id, remove_by_id, max_depth, clear.
 * Regra do projeto: UI nunca para — erro vira retorno false/NULL,
 * sem exit/abort.
 */
#include "WolfStormTree2D.h"

#include <stdlib.h>
#include <string.h>

static WolfNode *node_new(Element element, const char *parent_id, size_t depth)
{
    WolfNode *n = (WolfNode *)calloc(1, sizeof(WolfNode));
    if (n == NULL) return NULL;
    n->element = element;
    n->parent_id = parent_id;
    n->depth = depth;
    return n;
}

static void node_free_children(WolfNode *n)
{
    size_t i;
    for (i = 0; i < n->children_count; i++)
        node_free_children(&n->children[i]);
    free(n->children);
    n->children = NULL;
    n->children_count = 0;
    n->children_capacity = 0;
}

static void node_free(WolfNode *n)
{
    if (n == NULL) return;
    node_free_children(n);
    free(n);
}

static size_t node_subtree_count(const WolfNode *n)
{
    size_t i, total = 1;
    for (i = 0; i < n->children_count; i++)
        total += node_subtree_count(&n->children[i]);
    return total;
}

static WolfNode *find_recursive(WolfNode *n, const char *id)
{
    size_t i;
    if (n == NULL || id == NULL) return NULL;
    if (n->element.core.id != NULL && strcmp(n->element.core.id, id) == 0)
        return n;
    for (i = 0; i < n->children_count; i++) {
        WolfNode *found = find_recursive(&n->children[i], id);
        if (found != NULL) return found;
    }
    return NULL;
}

void wolf_tree_init(WolfTree *tree)
{
    tree->root = NULL;
    tree->node_count = 0;
}

void wolf_tree_set_root(WolfTree *tree, Element element)
{
    wolf_tree_clear(tree);
    tree->root = node_new(element, NULL, 0);
    tree->node_count = (tree->root != NULL) ? 1 : 0;
}

bool wolf_tree_add_child(WolfTree *tree, const char *parent_id, Element element)
{
    WolfNode *parent = wolf_tree_find_by_id(tree, parent_id);
    WolfNode *child;
    if (parent == NULL) return false;
    if (parent->children_count == parent->children_capacity) {
        size_t cap = parent->children_capacity ? parent->children_capacity * 2 : 4;
        WolfNode *grown = (WolfNode *)realloc(parent->children,
                                              cap * sizeof(WolfNode));
        if (grown == NULL) return false;
        parent->children = grown;
        parent->children_capacity = cap;
    }
    child = &parent->children[parent->children_count];
    memset(child, 0, sizeof(*child));
    child->element = element;
    child->parent_id = parent_id;
    child->depth = parent->depth + 1;
    parent->children_count++;
    tree->node_count++;
    return true;
}

WolfNode *wolf_tree_find_by_id(WolfTree *tree, const char *id)
{
    if (tree == NULL) return NULL;
    return find_recursive(tree->root, id);
}

static bool remove_recursive(WolfNode *parent, const char *id, size_t *removed)
{
    size_t i;
    for (i = 0; i < parent->children_count; i++) {
        WolfNode *child = &parent->children[i];
        if (child->element.core.id != NULL &&
            strcmp(child->element.core.id, id) == 0) {
            size_t j;
            *removed = node_subtree_count(child);
            (void)j;
            node_free_children(child);
            memmove(&parent->children[i], &parent->children[i + 1],
                    (parent->children_count - i - 1) * sizeof(WolfNode));
            parent->children_count--;
            return true;
        }
        if (remove_recursive(child, id, removed)) return true;
    }
    return false;
}

bool wolf_tree_remove_by_id(WolfTree *tree, const char *id)
{
    size_t removed = 0;
    if (tree == NULL || tree->root == NULL || id == NULL) return false;
    if (tree->root->element.core.id != NULL &&
        strcmp(tree->root->element.core.id, id) == 0) {
        wolf_tree_clear(tree);
        return true;
    }
    if (!remove_recursive(tree->root, id, &removed)) return false;
    tree->node_count -= removed;
    return true;
}

static size_t max_depth_recursive(const WolfNode *n)
{
    size_t i, best = n->depth;
    for (i = 0; i < n->children_count; i++) {
        size_t d = max_depth_recursive(&n->children[i]);
        if (d > best) best = d;
    }
    return best;
}

size_t wolf_tree_max_depth(const WolfTree *tree)
{
    if (tree == NULL || tree->root == NULL) return 0;
    return max_depth_recursive(tree->root);
}

bool wolf_tree_is_empty(const WolfTree *tree)
{
    return tree == NULL || tree->root == NULL;
}

void wolf_tree_clear(WolfTree *tree)
{
    if (tree == NULL) return;
    node_free(tree->root);
    tree->root = NULL;
    tree->node_count = 0;
}
