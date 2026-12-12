/*
 * DogHat.c — tradutor do WolfStorm (VulkanFoxC)
 *
 * Percorre a arvore em pre-ordem (igual ao WolfStormTranslate2D do
 * Rust) e gera, para cada elemento, o bloco [ELEMENT_i] com as
 * chaves que o Hamster le — as mesmas da traducao antiga
 * (antigos/WolfTranslate.h): tag=, label=, x=, y=, width=, height=.
 * A diferenca: pela lei do WolfStorm, width/x saem em vw e
 * height/y em vh, sempre.
 */
#include "DogHat.h"
#include "WolfStormTranslate2D.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    char *buf;
    size_t len;
    size_t cap;
    int ok;
} DogHatBuffer;

static void doghat_buf_add(DogHatBuffer *b, const char *text)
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

static void doghat_buf_addf(DogHatBuffer *b, const char *fmt, const char *value)
{
    char tmp[512];
    if (value == NULL) value = "";
    snprintf(tmp, sizeof(tmp), fmt, value);
    doghat_buf_add(b, tmp);
}


/* Converte "#rrggbb" para "r,g,b,1" — formato que o Hamster le. */
static int hex_para_rgba(const char *hex, char *out, size_t out_size)
{
    unsigned int r, g, b;
    if (hex == NULL || hex[0] != '#' || strlen(hex) != 7) return 0;
    if (sscanf(hex + 1, "%2x%2x%2x", &r, &g, &b) != 3) return 0;
    snprintf(out, out_size, "%.3f,%.3f,%.3f,1",
             r / 255.0, g / 255.0, b / 255.0);
    return 1;
}

/* Preset de um elemento: o corpo do bloco [ELEMENT_i]. */
static void gerar_elemento(const WolfNode *node, DogHatBuffer *out, size_t index)
{
    char tmp[256];
    const Element *e = &node->element;

    snprintf(tmp, sizeof(tmp), "[ELEMENT_%zu]\n", index);
    doghat_buf_add(out, tmp);
    snprintf(tmp, sizeof(tmp), "parent_index=%d\n",
             node->parent_id == NULL ? -1 : 0);
    doghat_buf_add(out, tmp);
    doghat_buf_addf(out, "parent_id=%s\n", node->parent_id);
    snprintf(tmp, sizeof(tmp), "depth=%zu\n", node->depth);
    doghat_buf_add(out, tmp);
    snprintf(tmp, sizeof(tmp), "child_count=%zu\n", node->children_count);
    doghat_buf_add(out, tmp);

    doghat_buf_addf(out, "id=%s\n", e->core.id);
    doghat_buf_addf(out, "tag=%s\n", element_tag_name(e->tag));
    doghat_buf_addf(out, "label=%s\n", e->core.html.text);
    if (e->core.html.href != NULL) doghat_buf_addf(out, "href=%s\n", e->core.html.href);
    if (e->core.script.onclick != NULL) {
        /* onclick e a declaracao; on_pointer_button e engine_action
           sao as chaves que o Hamster le hoje. As tres, mesmo valor. */
        doghat_buf_addf(out, "onclick=%s\n", e->core.script.onclick);
        doghat_buf_addf(out, "on_pointer_button=%s\n", e->core.script.onclick);
        doghat_buf_addf(out, "engine_action=%s\n", e->core.script.onclick);
    }
    /* Dock (paineis tipo Photoshop): chaves que o Hamster le. */
    if (e->dock.region != DOCK_NONE || e->tag == ELEMENT_DOCKAREA ||
        e->tag == ELEMENT_DOCKPANEL) {
        static const char *regioes[] = { "", "top", "bottom", "left",
            "right", "center", "top", "bottom", "special" };
        char tmp[128];
        doghat_buf_add(out, "dock_enabled=true\n");
        if (e->dock.region != DOCK_NONE)
            doghat_buf_addf(out, "dock_region=%s\n", regioes[e->dock.region]);
        doghat_buf_addf(out, "dock_orientation=%s\n",
                        e->dock.orientation == DOCK_VERTICAL ? "vertical"
                                                             : "horizontal");
        if (e->dock.dock_parent != NULL)
            doghat_buf_addf(out, "dock_target_area=%s\n", e->dock.dock_parent);
        snprintf(tmp, sizeof(tmp), "dock_movable=%s\n",
                 e->dock.dock_draggable ? "true" : "false");
        doghat_buf_add(out, tmp);
        snprintf(tmp, sizeof(tmp), "dock_resizable=%s\n",
                 e->dock.dock_resizable ? "true" : "false");
        doghat_buf_add(out, tmp);
        snprintf(tmp, sizeof(tmp), "dock_accepts_panels=%s\n",
                 e->tag == ELEMENT_DOCKAREA ? "true" : "false");
        doghat_buf_add(out, tmp);
        if (e->dock.dock_size > 0) {
            snprintf(tmp, sizeof(tmp), "dock_width=%g\ndock_height=%g\n",
                     (double)e->dock.dock_size, (double)e->dock.dock_size);
            doghat_buf_add(out, tmp);
        }
        if (e->dock.dock_min_size > 0) {
            snprintf(tmp, sizeof(tmp),
                     "dock_min_width=%g\ndock_min_height=%g\n",
                     (double)e->dock.dock_min_size,
                     (double)e->dock.dock_min_size);
            doghat_buf_add(out, tmp);
        }
        if (e->dock.dock_max_size > 0) {
            snprintf(tmp, sizeof(tmp),
                     "dock_max_width=%g\ndock_max_height=%g\n",
                     (double)e->dock.dock_max_size,
                     (double)e->dock.dock_max_size);
            doghat_buf_add(out, tmp);
        }
    }
    if (e->bloco != BLOCO_NENHUM)
        doghat_buf_addf(out, "bloco=%s\n", bloco_responsivo_nome(e->bloco));

    /* Lei vw/vh: x/largura em vw, y/altura em vh. */
    snprintf(tmp, sizeof(tmp), "x=%gvw\n", (double)e->base.x.value);
    doghat_buf_add(out, tmp);
    snprintf(tmp, sizeof(tmp), "y=%gvh\n", (double)e->base.y.value);
    doghat_buf_add(out, tmp);
    snprintf(tmp, sizeof(tmp), "width=%gvw\n", (double)e->base.width.value);
    doghat_buf_add(out, tmp);
    snprintf(tmp, sizeof(tmp), "height=%gvh\n", (double)e->base.height.value);
    doghat_buf_add(out, tmp);
    /* Chaves de layout que o Hamster le para resolver vw/vh. */
    snprintf(tmp, sizeof(tmp),
             "layout_x=%gvw\nlayout_y=%gvh\n"
             "layout_width=%gvw\nlayout_height=%gvh\n",
             (double)e->base.x.value, (double)e->base.y.value,
             (double)e->base.width.value, (double)e->base.height.value);
    doghat_buf_add(out, tmp);
    if (node->parent_id != NULL)
        doghat_buf_addf(out, "layout_parent_id=%s\n", node->parent_id);

    if (e->core.style.background_color != NULL)
        doghat_buf_addf(out, "background_color=%s\n", e->core.style.background_color);
    if (e->core.style.color != NULL)
        doghat_buf_addf(out, "color=%s\n", e->core.style.color);
    {
        char rgba[64];
        if (hex_para_rgba(e->core.style.background_color, rgba, sizeof(rgba)))
            doghat_buf_addf(out, "bg_rgba=%s\n", rgba);
        if (hex_para_rgba(e->core.style.color, rgba, sizeof(rgba)))
            doghat_buf_addf(out, "fg_rgba=%s\n", rgba);
    }
    if (e->core.style.font_size != NULL)
        doghat_buf_addf(out, "font_size=%s\n", e->core.style.font_size);
    if (e->core.style.text_align != NULL)
        doghat_buf_addf(out, "text_align=%s\n", e->core.style.text_align);
    if (e->base.layer != 0) {
        snprintf(tmp, sizeof(tmp), "layer=%d\n", e->base.layer);
        doghat_buf_add(out, tmp);
    }
    snprintf(tmp, sizeof(tmp), "visible=%d\nopacity=%g\nz_index=%d\n",
             e->base.visible ? 1 : 0,
             (double)e->base.opacity, e->base.z_index);
    doghat_buf_add(out, tmp);
    doghat_buf_add(out, "\n");
}

static void gerar_no(const WolfNode *node, DogHatBuffer *out, size_t *counter)
{
    size_t i;
    gerar_elemento(node, out, (*counter)++);
    for (i = 0; i < node->children_count; i++)
        gerar_no(&node->children[i], out, counter);
}

char *doghat_gerar_frontend(const WolfTree *tree, DogHatResultado *resultado)
{
    DogHatBuffer out = {NULL, 0, 0, 1};
    size_t counter = 0;
    if (tree == NULL || tree->root == NULL) return NULL;
    gerar_no(tree->root, &out, &counter);
    if (!out.ok) { free(out.buf); return NULL; }
    if (resultado != NULL) {
        resultado->elementos_traduzidos = (int)counter;
        resultado->violacoes_vw_vh =
            (int)wolfstorm_contar_violacoes_vw_vh(tree);
    }
    return out.buf;
}

static void gerar_eventos_no(const WolfNode *node, DogHatBuffer *out, int *count)
{
    size_t i;
    const Element *e = &node->element;
    if (e->core.id != NULL && e->core.script.onclick != NULL) {
        char tmp[512];
        snprintf(tmp, sizeof(tmp), "    { \"%s\", \"%s\" },\n",
                 e->core.id, e->core.script.onclick);
        doghat_buf_add(out, tmp);
        (*count)++;
    }
    for (i = 0; i < node->children_count; i++)
        gerar_eventos_no(&node->children[i], out, count);
}

char *doghat_gerar_backend(const WolfTree *tree, DogHatResultado *resultado)
{
    DogHatBuffer out = {NULL, 0, 0, 1};
    int count = 0;
    if (tree == NULL || tree->root == NULL) return NULL;
    doghat_buf_add(&out,
        "/*\n"
        " * ARQUIVO GERADO PELO DOGHAT — NAO EDITAR NA MAO.\n"
        " * Tabela de eventos do BatGalaxy: id do elemento -> acao.\n"
        " * Registre com batgalaxy_start(batgalaxy_eventos,\n"
        " * BATGALAXY_EVENTOS_COUNT).\n"
        " */\n"
        "#ifndef BATGALAXY_GERADO_H\n"
        "#define BATGALAXY_GERADO_H\n\n"
        "#include \"BatGalaxy.h\"\n\n"
        "static const BatGalaxyEvent batgalaxy_eventos[] = {\n");
    gerar_eventos_no(tree->root, &out, &count);
    doghat_buf_add(&out,
        "};\n\n"
        "#define BATGALAXY_EVENTOS_COUNT \\\n"
        "    (sizeof(batgalaxy_eventos) / sizeof(batgalaxy_eventos[0]))\n\n"
        "#endif /* BATGALAXY_GERADO_H */\n");
    if (!out.ok) { free(out.buf); return NULL; }
    if (resultado != NULL) resultado->eventos_gerados = count;
    return out.buf;
}

static int doghat_gravar(const char *caminho, const char *texto)
{
    FILE *fp;
    if (caminho == NULL || texto == NULL) return 1;
    fp = fopen(caminho, "w");
    if (fp == NULL) return 1;
    fputs(texto, fp);
    fclose(fp);
    return 0;
}

int doghat_traduzir_tela(const WolfTree *tree,
                         const char *destino_frontend,
                         const char *destino_backend,
                         DogHatResultado *resultado)
{
    DogHatResultado local = {0, 0, 0};
    char *frontend = doghat_gerar_frontend(tree, &local);
    char *backend = doghat_gerar_backend(tree, &local);
    int erro = 0;

    if (frontend == NULL || backend == NULL) erro = 1;
    if (!erro) erro = doghat_gravar(destino_frontend, frontend);
    if (!erro) erro = doghat_gravar(destino_backend, backend);

    free(frontend);
    free(backend);
    if (resultado != NULL) *resultado = local;
    return erro;
}
