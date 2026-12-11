/*
 * WolfStormTree2D.h — árvore de elementos (VulkanFoxC)
 * Traduzido quase 1 para 1 de WolfStorm/WolfStormTree2D.rs do
 * VulkanFoxRUST: WolfNode { element, children, parent_id, depth }
 * e WolfTree { root, node_count }, com as mesmas operações.
 */
#ifndef WOLFSTORM_TREE_2D_H
#define WOLFSTORM_TREE_2D_H

#include "WolfStormElements2D.h"

typedef struct WolfNode WolfNode;
struct WolfNode {
    Element element;
    WolfNode *children;
    size_t children_count;
    size_t children_capacity;
    const char *parent_id; /* NULL = raiz */
    size_t depth;
};

typedef struct {
    WolfNode *root; /* NULL = vazia */
    size_t node_count;
} WolfTree;

void wolf_tree_init(WolfTree *tree);
void wolf_tree_set_root(WolfTree *tree, Element element);
bool wolf_tree_add_child(WolfTree *tree, const char *parent_id, Element element);
WolfNode *wolf_tree_find_by_id(WolfTree *tree, const char *id);
bool wolf_tree_remove_by_id(WolfTree *tree, const char *id);
size_t wolf_tree_max_depth(const WolfTree *tree);
bool wolf_tree_is_empty(const WolfTree *tree);
void wolf_tree_clear(WolfTree *tree);

static inline const char *element_id(const Element *e) { return e->core.id; }

#endif /* WOLFSTORM_TREE_2D_H */
