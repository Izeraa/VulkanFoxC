/*
 * WolfStormTranslate2D.c — implementação da tradução (VulkanFoxC)
 * Mesmo formato do Rust: blocos [ELEMENT_i] em pré-ordem.
 * Corpo do elemento com as chaves do Hamster, como a tradução
 * antiga (antigos/WolfTranslate.h) já fazia.
 */
#include "WolfStormTranslate2D.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    char *buf;
    size_t len;
    size_t cap;
    int ok;
} WolfStormBuffer;

static void wolfstorm_buf_add(WolfStormBuffer *b, const char *text)
{
    size_t n;
    if (!b->ok || text == NULL) return;
    n = strlen(text);
    if (b->len + n + 1 > b->cap) {
        size_t cap = b->cap ? b->cap * 2 : 1024;
        char *grown;
        while (cap < b->len + n + 1) cap *= 2;
        grown = (char *)realloc(b->buf, cap);
        if (grown == NULL) { b->ok = 0; return; }
        b->buf = grown;
        b->cap = cap;
    }
    memcpy(b->buf + b->len, text, n + 1);
    b->len += n;
}

static void wolfstorm_wolfstorm_buf_addf(WolfStormBuffer *b, const char *fmt, const char *value)
{
    char tmp[512];
    if (value == NULL) value = "";
    snprintf(tmp, sizeof(tmp), fmt, value);
    wolfstorm_buf_add(b, tmp);
}

static void traduzir_no(const WolfNode *node, WolfStormBuffer *out, size_t *counter)
{
    size_t index = (*counter)++;
    size_t i;
    char tmp[256];
    const Element *e = &node->element;

    snprintf(tmp, sizeof(tmp), "[ELEMENT_%zu]\n", index);
    wolfstorm_buf_add(out, tmp);
    snprintf(tmp, sizeof(tmp), "parent_index=%d\n",
             node->parent_id == NULL ? -1 : 0);
    wolfstorm_buf_add(out, tmp);
    wolfstorm_wolfstorm_buf_addf(out, "parent_id=%s\n", node->parent_id);
    snprintf(tmp, sizeof(tmp), "depth=%zu\n", node->depth);
    wolfstorm_buf_add(out, tmp);
    snprintf(tmp, sizeof(tmp), "child_count=%zu\n", node->children_count);
    wolfstorm_buf_add(out, tmp);

    /* Corpo do elemento (papel dos presets DogRock no Rust). */
    wolfstorm_wolfstorm_buf_addf(out, "id=%s\n", e->core.id);
    wolfstorm_wolfstorm_buf_addf(out, "tag=%s\n", element_tag_name(e->tag));
    wolfstorm_wolfstorm_buf_addf(out, "label=%s\n", e->core.html.text);
    if (e->core.html.href != NULL) wolfstorm_wolfstorm_buf_addf(out, "href=%s\n", e->core.html.href);
    if (e->core.script.onclick != NULL)
        wolfstorm_wolfstorm_buf_addf(out, "onclick=%s\n", e->core.script.onclick);
    snprintf(tmp, sizeof(tmp), "width=%g%s\n", (double)e->base.width.value,
             length_unit_str(e->base.width));
    wolfstorm_buf_add(out, tmp);
    snprintf(tmp, sizeof(tmp), "height=%g%s\n", (double)e->base.height.value,
             length_unit_str(e->base.height));
    wolfstorm_buf_add(out, tmp);
    if (e->core.style.background_color != NULL)
        wolfstorm_wolfstorm_buf_addf(out, "background_color=%s\n", e->core.style.background_color);
    if (e->core.style.color != NULL)
        wolfstorm_wolfstorm_buf_addf(out, "color=%s\n", e->core.style.color);
    wolfstorm_buf_add(out, "\n");

    for (i = 0; i < node->children_count; i++)
        traduzir_no(&node->children[i], out, counter);
}

char *wolfstorm_traduzir(const WolfTree *tree)
{
    WolfStormBuffer out = {NULL, 0, 0, 1};
    size_t counter = 0;
    if (tree == NULL || tree->root == NULL) return NULL;
    traduzir_no(tree->root, &out, &counter);
    if (!out.ok) { free(out.buf); return NULL; }
    return out.buf;
}

static size_t contar_violacoes_no(const WolfNode *node)
{
    size_t i, total = 0;
    const Element *e = &node->element;
    if (e->base.width.unit != LENGTH_VW) total++;
    if (e->base.height.unit != LENGTH_VH) total++;
    if (e->base.x.unit != LENGTH_VW) total++;
    if (e->base.y.unit != LENGTH_VH) total++;
    for (i = 0; i < node->children_count; i++)
        total += contar_violacoes_no(&node->children[i]);
    return total;
}

size_t wolfstorm_contar_violacoes_vw_vh(const WolfTree *tree)
{
    if (tree == NULL || tree->root == NULL) return 0;
    return contar_violacoes_no(tree->root);
}
