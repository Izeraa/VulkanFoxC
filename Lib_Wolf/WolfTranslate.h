//	###################################################################
/*
🔄 WolfTranslate.h — Tradução da árvore WolfStorm para arquivos .txt
═══════════════════════════════════════════════════════════════════════
SINGLE-HEADER (estilo STB).

Traduz a árvore (wfWindow) em arquivos leves lidos pelo Hamster:
• FrontEnd_Vulkan.txt  — Schema [ELEMENT_N] (lido por Hamster_Parse.c)
• FrontEnd_Wayland.txt — Handlers de eventos

USO:
    #define WOLFTRANSLATE_IMPLEMENTATION
    #include "WolfTranslate.h"
    wft_translate(&win, "Lib_Wolf/Output");     // o diretório precisa existir

CORREÇÕES NESTA VERSÃO (o formato antigo NÃO era lido pela engine):
✅ Chaves agora são as do Hamster_Parse.c:
      antes            →  agora
      type=button      →  tag=button          (hamburger → hamburger_button,
                                               body → div)
      text=...         →  label=...
      background=#hex  →  bg_rgba=r,g,b,a     (floats 0..1)
      color=#hex       →  fg_rgba=r,g,b,a
      width=120px      →  width=120           (número, sem "px"; aceita %)
      (sem x/y)        →  x=, y=              (ver LAYOUT abaixo)
      parent=...       →  child_button_N= / item_N=   (ids dos filhos)
✅ Filhos são coletados dos arrays tipados (head->buttons[], body->texts[],
   dropdown->items[], ...) E de base.children[]. Antes só base.children[]
   era percorrido — e os macros nunca o preenchem → botões não saíam.
✅ ids vazios recebem id automático único ("button_7"); o engine resolve
   filhos por id, então precisa de ids.
✅ Camada do filho é elevada acima da do pai (body=159 ficava ACIMA dos
   botões=157 e engolia o clique no hit-test). Exceção: elementos de uma
   Layer_N() ficam EXATAMENTE na camada N, 2D ou 3D (ver WolfStormStructure.h).
✅ Dropdown ganha um dropdown_button sintetizado como trigger (sem ele o
   dropdown nunca abriria). Sidebar sem hamburger sai com open=true.
✅ Limite de 256 elementos (HW_MAX_ELEMENTS) avisado, sem estourar.
✅ Valores sanitizados (sem quebra de linha que corromperia o arquivo).

LAYOUT (a DSL não tinha posição; o engine pintava tudo em 20,20):
• Explícito vence: waylandATT(.x,.y,.width,.height) ou style left/top/
  width/height (px ou %). Coordenadas relativas ao container pai.
• Automático: head/foot/sidebars/body ocupam as bordas da janela; filhos
  de head/foot fluem na horizontal, os demais na vertical.

REGRA #1 — UI NUNCA PARA: nada aqui dá exit()/abort().
═══════════════════════════════════════════════════════════════════════
*/
//	###################################################################

#ifndef WOLFTRANSLATE_H
#define WOLFTRANSLATE_H

#include "WolfStormTypes.h"
#include <stdio.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

bool wft_translate(const wfWindow *win, const char *output_dir);
bool wft_write_vulkan(const wfWindow *win, const char *output_dir);
bool wft_write_wayland(const wfWindow *win, const char *output_dir);

#ifdef __cplusplus
}
#endif

#endif /* WOLFTRANSLATE_H */

/* ===================================================================
IMPLEMENTAÇÃO
=================================================================== */
#ifdef WOLFTRANSLATE_IMPLEMENTATION
#ifndef WOLFTRANSLATE_IMPLEMENTATION_DONE
#define WOLFTRANSLATE_IMPLEMENTATION_DONE

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <time.h>

#ifdef __cplusplus
extern "C" {
#endif

#define WFT_MAX_NODES   256      /* = HW_MAX_ELEMENTS da engine */
#define WFT_MAX_DEPTH   16
#define WFT_PAD         8.0f
#define WFT_GAP         8.0f

/* ===================================================================
Log
=================================================================== */
static void wft_log_error(const char *func, const char *msg) {
    fprintf(stderr, "[WolfTranslate] ❌ %s: %s\n", func, msg);
}

static void wft_log_warn(const char *func, const char *msg) {
    fprintf(stderr, "[WolfTranslate] ⚠️  %s: %s\n", func, msg);
}

static void wft_log_info(const char *func, const char *msg) {
    fprintf(stderr, "[WolfTranslate] ℹ️  %s: %s\n", func, msg);
}

static const char *wft_get_date(void) {
    static char date[64];
    time_t t = time(NULL);
    struct tm *tm = localtime(&t);
    if (!tm || !strftime(date, sizeof(date), "%Y-%m-%d", tm)) strcpy(date, "unknown");
    return date;
}

/* ===================================================================
Estruturas internas
=================================================================== */
typedef struct { float x, y, w, h; } WftRect;

typedef struct {
    const WfElementBase *e;
    int        parent;        /* índice do pai; -1 = janela */
    int        trigger;       /* dropdown: índice do trigger sintetizado */
    bool       is_trigger;    /* nó sintetizado (dropdown_button) */
    bool       laid;          /* layout já calculado */
    int        side;          /* sidebar: 1 = esquerda, 2 = direita */
    int        layer;         /* camada efetiva */
    char       id[64];
    const char *tag;
    char       label[WF_MAX_TEXT];
    WftRect    r;             /* retângulo do elemento */
    WftRect    cr;            /* área onde os filhos são colocados */
    float      cx, cy;        /* cursor de fluxo */
} WftNode;

typedef struct {
    const wfWindow *win;
    WftNode *n;
    int      count;
    bool     overflow;
    int      sidebar_idx;     /* 1ª sidebar esquerda (alvo do hamburger) */
    float    W, H, hh, fh, slw, srw;
} WftTree;

/* ===================================================================
Helpers — texto / cor / medidas
=================================================================== */
static void wft_copy(char *dst, size_t cap, const char *src) {
    if (!dst || cap == 0) return;
    if (!src) { dst[0] = '\0'; return; }
    size_t i = 0;
    for (; src[i] && i + 1 < cap; i++) {
        char c = src[i];
        dst[i] = (c == '\n' || c == '\r' || c == '\t') ? ' ' : c;   /* nunca quebra o formato */
    }
    dst[i] = '\0';
}

static bool wft_hex(const char *s, int n, int *out) {
    int v = 0;
    for (int i = 0; i < n; i++) {
        if (!isxdigit((unsigned char)s[i])) return false;
        char c = (char)tolower((unsigned char)s[i]);
        v = v * 16 + (c >= 'a' ? c - 'a' + 10 : c - '0');
    }
    *out = v;
    return true;
}

/* #rgb #rrggbb #rrggbbaa rgb() rgba() e alguns nomes. false = não reconhecido */
static bool wft_color(const char *s, float rgba[4]) {
    if (!s) return false;
    while (*s == ' ') s++;
    if (!*s) return false;

    if (*s == '#') {
        size_t len = strlen(s + 1);
        while (len > 0 && s[len] == ' ') len--;
        int r, g, b, a = 255;
        if (len == 3) {
            if (!wft_hex(s + 1, 1, &r) || !wft_hex(s + 2, 1, &g) || !wft_hex(s + 3, 1, &b)) return false;
            r *= 17; g *= 17; b *= 17;
        } else if (len == 6 || len == 8) {
            if (!wft_hex(s + 1, 2, &r) || !wft_hex(s + 3, 2, &g) || !wft_hex(s + 5, 2, &b)) return false;
            if (len == 8 && !wft_hex(s + 7, 2, &a)) return false;
        } else return false;
        rgba[0] = r / 255.0f; rgba[1] = g / 255.0f; rgba[2] = b / 255.0f; rgba[3] = a / 255.0f;
        return true;
    }

    if (strncmp(s, "rgb", 3) == 0) {
        const char *p = strchr(s, '(');
        float r, g, b, a = 1.0f;
        if (p && (sscanf(p, "(%f,%f,%f,%f", &r, &g, &b, &a) >= 3 ||
                  sscanf(p, "( %f , %f , %f , %f", &r, &g, &b, &a) >= 3)) {
            rgba[0] = r / 255.0f; rgba[1] = g / 255.0f; rgba[2] = b / 255.0f; rgba[3] = a;
            return true;
        }
        return false;
    }

    static const struct { const char *n; float c[4]; } names[] = {
        { "transparent", {0, 0, 0, 0} }, { "white", {1, 1, 1, 1} }, { "black", {0, 0, 0, 1} },
        { "red", {1, 0, 0, 1} }, { "green", {0, 0.5f, 0, 1} }, { "blue", {0, 0, 1, 1} },
        { "gray", {0.5f, 0.5f, 0.5f, 1} }, { "grey", {0.5f, 0.5f, 0.5f, 1} },
        { "yellow", {1, 1, 0, 1} }, { "orange", {1, 0.65f, 0, 1} },
    };
    for (size_t i = 0; i < sizeof(names) / sizeof(names[0]); i++)
        if (strcmp(s, names[i].n) == 0) { memcpy(rgba, names[i].c, sizeof(float) * 4); return true; }
    return false;
}

/* Resolve px, % do pai, vw e vh na viewport atual. */
static bool wft_len_viewport_(const char *s, float ref, float viewport_w,
                              float viewport_h, float *out) {
    if (!s) return false;
    while (*s == ' ') s++;
    if (!*s) return false;
    char *end = NULL;
    float v = strtof(s, &end);
    if (end == s) return false;                 /* "auto", "inherit"... */
    while (*end == ' ') end++;
    if (*end == '%') *out = ref * v / 100.0f;
    else if (strncmp(end, "vw", 2) == 0) *out = viewport_w * v / 100.0f;
    else if (strncmp(end, "vh", 2) == 0) *out = viewport_h * v / 100.0f;
    else if (!*end || strncmp(end, "px", 2) == 0) *out = v;
    else return false;
    return true;
}

/* Medidas legadas sem viewport (fonte e raio); vw/vh são usados no retângulo. */
static bool wft_len(const char *s, float ref, float *out) {
    if (!s) return false;
    while (*s == ' ') s++;
    if (!*s) return false;
    char *end = NULL;
    float v = strtof(s, &end);
    if (end == s) return false;
    while (*end == ' ') end++;
    *out = (*end == '%') ? ref * v / 100.0f : v;
    return true;
}

/* Preserva a medida declarada para o layout de runtime. O retângulo acima
   continua sendo gravado como fallback para leitores antigos do formato. */
static void wft_write_runtime_measure_(FILE *fp, const char *key,
                                       const char *raw, float numeric,
                                       bool has_numeric) {
    if (!fp || !key) return;
    char value[WF_CSS_SMALL];
    if (raw && raw[0]) {
        wft_copy(value, sizeof(value), raw);
        float parsed;
        if (!wft_len_viewport_(value, 1.0f, 1.0f, 1.0f, &parsed)) return;
    } else if (has_numeric) {
        snprintf(value, sizeof(value), "%.3fpx", numeric);
    } else return;
    fprintf(fp, "layout_%s=%s\n", key, value);
}

static WftRect wft_runtime_basis_(const WftTree *t, const WftNode *nd,
                                  const char **parent_id) {
    if (nd->parent >= 0) {
        *parent_id = t->n[nd->parent].id;
        return t->n[nd->parent].cr;
    }
    const WfElementBase *e = nd->e;
    if (e->type == WF_ELEM_HEAD || e->type == WF_ELEM_FOOT ||
        e->type == WF_ELEM_SIDEBAR || e->type == WF_ELEM_HAMBURGER ||
        e->type == WF_ELEM_DROPDOWN ||
        ((e->type == WF_ELEM_DOCK_AREA || e->type == WF_ELEM_SPECIAL_DOCK) &&
         e->dock.region != WF_DOCK_CENTER && e->dock.region != WF_DOCK_SPECIAL &&
         e->dock.region != WF_DOCK_NONE)) {
        *parent_id = "__window__";
        return (WftRect){0.0f, 0.0f, t->W, t->H};
    }
    *parent_id = "__body__";
    return (WftRect){t->slw, t->hh, t->W-t->slw-t->srw,
                     t->H-t->hh-t->fh};
}

/* ===================================================================
Helpers — tipos
=================================================================== */
static const char *wft_tag(const WfElementBase *e) {
    switch (e->type) {
        case WF_ELEM_BUTTON:    return "button";
        case WF_ELEM_TEXT:      return "text";
        case WF_ELEM_MESSAGE:   return "message";
        case WF_ELEM_DROPDOWN:  return "dropdown";
        case WF_ELEM_SIDEBAR:   return "sidebar";
        case WF_ELEM_HAMBURGER: return "hamburger_button";
        case WF_ELEM_DOCK_AREA: return "dockarea";
        case WF_ELEM_DOCK_PANEL: return "dockpanel";
        case WF_ELEM_SPECIAL_DOCK: return "specialdock";
        case WF_ELEM_TIMELINE: return "timeline";
        case WF_ELEM_LAYER:     return "layer";
        case WF_ELEM_HEAD:      return "head";
        case WF_ELEM_FOOT:      return "foot";
        case WF_ELEM_BODY3D:    return "body3d";
        case WF_ELEM_BODY:      return "body";
        /* Os demais controles sem tag própria ainda saem como div. */
        default:                return "div";
    }
}

static void wft_label(const WfElementBase *e, char *out, size_t cap) {
    const char *src = NULL;
    if (e->html.text[0]) src = e->html.text;
    else switch (e->type) {
        case WF_ELEM_TEXT:    src = ((const wfText *)e)->content;    break;
        case WF_ELEM_MESSAGE: src = ((const wfMessage *)e)->content; break;
        case WF_ELEM_HEAD:    src = ((const WFHead *)e)->title;      break;
        case WF_ELEM_FOOT:    src = ((const WFFoot *)e)->title;      break;
        default: break;
    }
    if (!src || !src[0]) src = e->html.value;
    wft_copy(out, cap, src);
}

/* Coleta filhos dos arrays tipados + base.children[], sem duplicar.
   CORREÇÃO: a capacidade precisa cobrir o pior caso (body tem 4 listas). */
#define WFT_KIDS_CAP (WF_MAX_CHILDREN + 4 * WF_MAX_ITEMS)

static int wft_gather(const WfElementBase *e, const WfElementBase **out, int cap) {
    int n = 0;

#define WFT_ADD(ptr) do { \
        const WfElementBase *q_ = (ptr); \
        if (q_ && n < cap) { \
            bool dup_ = false; \
            for (int k_ = 0; k_ < n; k_++) if (out[k_] == q_) dup_ = true; \
            if (!dup_) out[n++] = q_; \
        } \
    } while (0)

#define WFT_LIST(arr, count) \
    for (int i_ = 0; i_ < (count) && i_ < WF_MAX_ITEMS; i_++) \
        WFT_ADD((arr)[i_] ? &(arr)[i_]->base : NULL)

    switch (e->type) {
        case WF_ELEM_HEAD: { const WFHead *h = (const WFHead *)e;
            WFT_LIST(h->buttons, h->button_count); WFT_LIST(h->texts, h->text_count); break; }
        case WF_ELEM_FOOT: { const WFFoot *f = (const WFFoot *)e;
            WFT_LIST(f->buttons, f->button_count); WFT_LIST(f->texts, f->text_count); break; }
        case WF_ELEM_BODY: { const WFBody *b = (const WFBody *)e;
            WFT_LIST(b->buttons, b->button_count); WFT_LIST(b->texts, b->text_count);
            WFT_LIST(b->messages, b->message_count); WFT_LIST(b->divs, b->div_count); break; }
        case WF_ELEM_SIDEBAR: { const WFSidebarLeft *s = (const WFSidebarLeft *)e; /* Left/Right: mesmo layout */
            WFT_LIST(s->buttons, s->button_count); break; }
        case WF_ELEM_HAMBURGER: { const WFSidebarHamburgerLeft *h = (const WFSidebarHamburgerLeft *)e;
            WFT_LIST(h->buttons, h->button_count); break; }
        case WF_ELEM_DROPDOWN: { const WFDropdownDown *d = (const WFDropdownDown *)e;
            WFT_LIST(d->items, d->item_count); break; }
        case WF_ELEM_LAYER: { const WFLayer *l = (const WFLayer *)e;
            WFT_LIST(l->buttons, l->button_count); WFT_LIST(l->texts, l->text_count); break; }
        default: break;
    }

    for (int i = 0; i < e->child_count && i < WF_MAX_CHILDREN; i++) WFT_ADD(e->children[i]);

#undef WFT_LIST
#undef WFT_ADD
    return n;
}

/* ===================================================================
Coleta da árvore em um array plano (pai sempre antes dos filhos)
=================================================================== */
static int wft_add(WftTree *t, const WfElementBase *e, int parent, bool is_trigger) {
    if (t->count >= WFT_MAX_NODES) { t->overflow = true; return -1; }
    int idx = t->count++;
    WftNode *nd = &t->n[idx];
    memset(nd, 0, sizeof(*nd));
    nd->e          = e;
    nd->parent     = parent;
    nd->trigger    = -1;
    nd->is_trigger = is_trigger;
    nd->tag        = is_trigger ? "dropdown_button" : wft_tag(e);
    nd->layer      = e->layer;
    if (!is_trigger) wft_label(e, nd->label, sizeof(nd->label));
    if (!is_trigger && e->type == WF_ELEM_DROPDOWN) nd->label[0] = '\0';   /* o texto é do trigger */
    if (!is_trigger && e->type == WF_ELEM_HAMBURGER && !nd->label[0])
        wft_copy(nd->label, sizeof(nd->label), "Menu");
    return idx;
}

static void wft_set_id(WftTree *t, int idx, const char *base_id) {
    WftNode *nd = &t->n[idx];
    if (base_id && base_id[0]) {
        wft_copy(nd->id, sizeof(nd->id), base_id);
    } else {
        snprintf(nd->id, sizeof(nd->id), "%s_%d", nd->tag, idx + 1);
    }
}

static void wft_collect(WftTree *t, const WfElementBase *e, int parent, int side, int depth) {
    if (!e || depth > WFT_MAX_DEPTH) return;
    int me = wft_add(t, e, parent, false);
    if (me < 0) return;
    wft_set_id(t, me, e->html.id);

    if (e->type == WF_ELEM_SIDEBAR) {
        if (side == 0)
            side = strcmp(((const WFSidebarLeft *)e)->side, "right") == 0 ? 2 : 1;
        t->n[me].side = side;
        if (side == 1 && t->sidebar_idx < 0) t->sidebar_idx = me;
    }

    if (e->type == WF_ELEM_DROPDOWN) {
        int tr = wft_add(t, e, parent, true);          /* irmão do dropdown */
        if (tr >= 0) {
            t->n[me].trigger = tr;
            char tid[96];
            snprintf(tid, sizeof(tid), "%s_trigger", t->n[me].id);
            wft_set_id(t, tr, tid);
            wft_copy(t->n[tr].label, sizeof(t->n[tr].label),
                     e->html.text[0] ? e->html.text : "Menu");
        }
    }

    const WfElementBase *kids[WFT_KIDS_CAP];
    int nk = wft_gather(e, kids, (int)(sizeof(kids) / sizeof(kids[0])));
    for (int i = 0; i < nk; i++) wft_collect(t, kids[i], me, 0, depth + 1);
}

/* ===================================================================
Layout
=================================================================== */
static bool wft_explicit_rect(const WfElementBase *e, WftRect area,
                              float viewport_w, float viewport_h,
                              bool *has_pos, WftRect *r) {
    *has_pos = false;
    bool has_size = false;
    float v;
    if (e->wayland.x != 0.0f || e->wayland.y != 0.0f) {
        r->x = area.x + e->wayland.x; r->y = area.y + e->wayland.y; *has_pos = true;
    }
    if (wft_len_viewport_(e->style.left, area.w, viewport_w, viewport_h, &v)) { r->x = area.x + v; *has_pos = true; }
    if (wft_len_viewport_(e->style.top,  area.h, viewport_w, viewport_h, &v)) { r->y = area.y + v; *has_pos = true; }
    if (e->wayland.width  > 0.0f) { r->w = e->wayland.width;  has_size = true; }
    if (e->wayland.height > 0.0f) { r->h = e->wayland.height; has_size = true; }
    if (e->dock.width > 0.0f) { r->w = e->dock.width; has_size = true; }
    if (e->dock.height > 0.0f) { r->h = e->dock.height; has_size = true; }
    if (wft_len_viewport_(e->style.width,  area.w, viewport_w, viewport_h, &v) && v > 0.0f) { r->w = v; has_size = true; }
    if (wft_len_viewport_(e->style.height, area.h, viewport_w, viewport_h, &v) && v > 0.0f) { r->h = v; has_size = true; }
    return has_size;
}

static void wft_default_size(const char *tag, bool horizontal, WftRect c, float *w, float *h) {
    float fillw = c.w - 2 * WFT_PAD; if (fillw < 1.0f) fillw = 120.0f;
    float fillh = c.h - 2 * WFT_PAD; if (fillh < 1.0f) fillh = 40.0f;
    bool is_btn = !strcmp(tag, "button") || !strcmp(tag, "dropdown_button") ||
                  !strcmp(tag, "hamburger_button");
    if (is_btn) {
        *w = horizontal ? 120.0f : fillw;
        *h = (horizontal && fillh < 40.0f) ? fillh : 40.0f;
    } else if (!strcmp(tag, "text")) {
        *w = horizontal ? 160.0f : fillw;  *h = horizontal ? fillh : 28.0f;
    } else if (!strcmp(tag, "message")) {
        *w = horizontal ? 240.0f : fillw;  *h = horizontal ? fillh : 36.0f;
    } else {
        *w = horizontal ? 200.0f : fillw;  *h = horizontal ? fillh : 100.0f;
    }
}

static void wft_init_children_area(WftTree *t, int i) {
    WftNode *nd = &t->n[i];
    nd->cr = nd->r;
    /* os botões do hamburger vivem dentro da sidebar alvo */
    if (!nd->is_trigger && nd->e->type == WF_ELEM_HAMBURGER && t->sidebar_idx >= 0)
        nd->cr = t->n[t->sidebar_idx].r;
    nd->cx = nd->cr.x + WFT_PAD;
    nd->cy = nd->cr.y + WFT_PAD;
    if (!nd->is_trigger && nd->e->type == WF_ELEM_HEAD && t->win->hamburgerLeft)
        nd->cx += 56.0f;                    /* deixa espaço para o hamburger */
}

static void wft_layout_node(WftTree *t, int i);

static void wft_layout_trigger_for(WftTree *t, int dd) {
    int tr = t->n[dd].trigger;
    if (tr < 0 || t->n[tr].laid) return;
    wft_layout_node(t, tr);
}

static void wft_layout_node(WftTree *t, int i) {
    WftNode *nd = &t->n[i];
    if (nd->laid) return;
    const WfElementBase *e = nd->e;

    WftRect body = { t->slw, t->hh, t->W - t->slw - t->srw, t->H - t->hh - t->fh };
    WftRect win  = { 0, 0, t->W, t->H };
    WftRect r = {0, 0, 0, 0};
    bool has_pos = false, has_size = false;

    if (nd->parent < 0) {
        /* ── nível da janela: ancoragem padrão por tipo ── */
        WftRect area = win;
        switch (e->type) {
            case WF_ELEM_HEAD:  r = (WftRect){ 0, 0, t->W, t->hh }; break;
            case WF_ELEM_FOOT:  r = (WftRect){ 0, t->H - t->fh, t->W, t->fh }; break;
            case WF_ELEM_SIDEBAR:
                r = nd->side == 2 ? (WftRect){ t->W - t->srw, t->hh, t->srw, t->H - t->hh - t->fh }
                                  : (WftRect){ 0, t->hh, t->slw, t->H - t->hh - t->fh };
                break;
            case WF_ELEM_HAMBURGER:
                r = (WftRect){ WFT_PAD, t->hh > 36 ? (t->hh - 36) / 2 : WFT_PAD, 48, 36 }; break;
            case WF_ELEM_DOCK_AREA:
            case WF_ELEM_SPECIAL_DOCK: {
                const WfDockATT *d = &e->dock;
                float dw = d->width > 0.0f ? d->width : 280.0f;
                float dh = d->height > 0.0f ? d->height : 240.0f;
                switch (d->region) {
                    case WF_DOCK_TOP:  r = (WftRect){ 0, t->hh, t->W, dh }; break;
                    case WF_DOCK_BOTTOM: r = (WftRect){ 0, t->H - t->fh - dh, t->W, dh }; break;
                    case WF_DOCK_LEFT: r = (WftRect){ 0, t->hh, dw, t->H - t->hh - t->fh }; break;
                    case WF_DOCK_RIGHT: r = (WftRect){ t->W - dw, t->hh, dw, t->H - t->hh - t->fh }; break;
                    case WF_DOCK_HEAD: r = (WftRect){ 0, 0, t->W, t->hh }; break;
                    case WF_DOCK_FOOT: r = (WftRect){ 0, t->H - t->fh, t->W, t->fh }; break;
                    case WF_DOCK_CENTER:
                    case WF_DOCK_SPECIAL:
                    case WF_DOCK_NONE:
                    default: r = body; area = body; break;
                }
                break;
            }
            case WF_ELEM_DOCK_PANEL:
                r = body; area = body; break;
            case WF_ELEM_DROPDOWN:   /* aqui i = trigger ou painel; ver abaixo */
                r = (WftRect){ t->W - 128, t->hh > 36 ? (t->hh - 36) / 2 : WFT_PAD, 120, 36 }; break;
            default: r = body; area = body; break;
        }
        has_size = wft_explicit_rect(e, area, t->W, t->H, &has_pos, &r);
        (void)has_size;
    } else {
        /* ── filho: explícito ou fluxo dentro do container pai ── */
        WftNode *p = &t->n[nd->parent];
        if (!p->laid) wft_layout_node(t, nd->parent);

        bool horizontal = !p->is_trigger &&
                          (p->e->type == WF_ELEM_HEAD || p->e->type == WF_ELEM_FOOT);
        float dw, dh;
        wft_default_size(nd->tag, horizontal, p->cr, &dw, &dh);
        r.w = dw; r.h = dh;
        r.x = p->cx; r.y = p->cy;
        has_size = wft_explicit_rect(e, p->cr, t->W, t->H, &has_pos, &r);
        (void)has_size;

        bool is_panel = !nd->is_trigger && e->type == WF_ELEM_DROPDOWN;  /* painel não ocupa espaço no fluxo */
        if (!has_pos && !is_panel) {         /* só o fluxo avança o cursor */
            if (horizontal) { r.y = p->cr.y + (p->cr.h - r.h) / 2; p->cx += r.w + WFT_GAP; }
            else            { p->cy += r.h + WFT_GAP; }
        }
    }

    if (r.w < 1.0f) r.w = 1.0f;
    if (r.h < 1.0f) r.h = 1.0f;

    if (!nd->is_trigger && e->type == WF_ELEM_DROPDOWN) {
        /* painel do dropdown: logo abaixo do trigger, largura mínima 160 */
        wft_layout_trigger_for(t, i);
        WftNode *tr = &t->n[nd->trigger >= 0 ? nd->trigger : i];
        int items = 0;
        for (int k = 0; k < t->count; k++) if (t->n[k].parent == i) items++;
        float w = tr->r.w > 160.0f ? tr->r.w : 160.0f;
        float px = tr->r.x;
        if (px + w > t->W - WFT_PAD) px = t->W - WFT_PAD - w;     /* mantém dentro da janela */
        if (px < 0.0f) px = 0.0f;
        nd->r = (WftRect){ px, tr->r.y + tr->r.h, w, items * 44.0f + 2 * WFT_PAD };
        if (nd->trigger < 0) nd->r = r;
    } else if (nd->is_trigger) {
        nd->r = r;
    } else {
        nd->r = r;
    }

    nd->laid = true;
    wft_init_children_area(t, i);

    /* camada efetiva:
       • filho de Layer_N: pertence à camada N → fica EXATAMENTE em N (também
         vale para camadas 3D, 1..150). O container layer não captura clique
         (hit-test o ignora) e o filho vem depois dele, então empate é seguro.
         Por isso um .base.layer escrito à mão num elemento de Layer_N é
         sobrescrito: a camada que o contém é quem manda.
       • demais pais: filho fica pelo menos 1 acima do pai (senão o pai
         engole o clique no hit-test) */
    if (nd->parent >= 0) {
        const WftNode *pn = &t->n[nd->parent];
        bool parent_is_layer = !pn->is_trigger && pn->e->type == WF_ELEM_LAYER;
        if (parent_is_layer) nd->layer = pn->layer;
        else if (nd->layer <= pn->layer) nd->layer = pn->layer + 1;
    }
    if (nd->layer < 1)   nd->layer = WF_L2D_STRUCT;
    if (nd->layer > 200) nd->layer = 200;
}

static void wft_layout(WftTree *t) {
    const wfWindow *w = t->win;
    t->W   = w->width   > 0 ? (float)w->width  : 1280.0f;
    t->H   = w->height  > 0 ? (float)w->height : 720.0f;
    t->hh  = w->head ? (w->head->height > 0 ? (float)w->head->height : 48.0f) : 0.0f;
    t->fh  = w->foot ? (w->foot->height > 0 ? (float)w->foot->height : 32.0f) : 0.0f;
    t->slw = w->sidebarLeft  ? (w->sidebarLeft->width  > 0 ? (float)w->sidebarLeft->width  : 200.0f) : 0.0f;
    t->srw = w->sidebarRight ? (w->sidebarRight->width > 0 ? (float)w->sidebarRight->width : 200.0f) : 0.0f;

    for (int i = 0; i < t->count; i++) {
        if (t->n[i].is_trigger) continue;        /* calculado junto do dropdown */
        wft_layout_node(t, i);
    }
    for (int i = 0; i < t->count; i++)           /* triggers órfãos (segurança) */
        if (!t->n[i].laid) wft_layout_node(t, i);
}

/* ===================================================================
Construção da árvore completa
=================================================================== */
static WftTree *wft_build(const wfWindow *win) {
    WftTree *t = (WftTree *)calloc(1, sizeof(WftTree));
    if (!t) return NULL;
    t->n = (WftNode *)calloc(WFT_MAX_NODES, sizeof(WftNode));
    if (!t->n) { free(t); return NULL; }
    t->win = win;
    t->sidebar_idx = -1;

    /* ordem de coleta: containers estruturais antes de quem depende deles */
    if (win->head)          wft_collect(t, &win->head->base,          -1, 0, 0);
    if (win->sidebarLeft)   wft_collect(t, &win->sidebarLeft->base,   -1, 1, 0);
    if (win->body)          wft_collect(t, &win->body->base,          -1, 0, 0);
    if (win->body3d)        wft_collect(t, &win->body3d->base,        -1, 0, 0);
    if (win->sidebarRight)  wft_collect(t, &win->sidebarRight->base,  -1, 2, 0);
    if (win->dropdownDown)  wft_collect(t, &win->dropdownDown->base,  -1, 0, 0);
    if (win->hamburgerLeft) wft_collect(t, &win->hamburgerLeft->base, -1, 0, 0);
    if (win->foot)          wft_collect(t, &win->foot->base,          -1, 0, 0);
    int ndock = win->dock_element_count;
    if (ndock < 0) ndock = 0;
    if (ndock > WF_MAX_ITEMS) ndock = WF_MAX_ITEMS;
    for (int i = 0; i < ndock; i++)
        if (win->dock_elements[i]) wft_collect(t, win->dock_elements[i], -1, 0, 0);

    int nl = win->layer_count;
    if (nl < 0) nl = 0;
    if (nl > WF_MAX_LAYERS) nl = WF_MAX_LAYERS;
    for (int i = 0; i < nl; i++)
        if (win->layers[i]) wft_collect(t, &win->layers[i]->base, -1, 0, 0);

    if (t->overflow)
        wft_log_warn("wft_build", "mais de 256 elementos: o excedente foi ignorado (limite da engine)");

    wft_layout(t);
    return t;
}

static void wft_free(WftTree *t) {
    if (!t) return;
    free(t->n);
    free(t);
}

/* ===================================================================
Escrita — FrontEnd_Vulkan.txt
=================================================================== */
static void wft_default_colors(const WftNode *nd, float bg[4], float fg[4]) {
    const char *tag = nd->tag;
    const char *bgs = "#00000000", *fgs = "#ffffff";
    if      (!strcmp(tag, "head"))     { bgs = "#2d3748"; }
    else if (!strcmp(tag, "foot"))     { bgs = "#1a202c"; fgs = "#a0aec0"; }
    else if (!strcmp(tag, "sidebar"))  { bgs = "#4a5568"; }
    else if (!strcmp(tag, "timeline")) { bgs = "#202938"; }
    else if (!strcmp(tag, "dropdown")) { bgs = "#2d3748"; }
    else if (!strcmp(tag, "message"))  { bgs = "#dbeafe"; fgs = "#1e40af"; }
    else if (!strcmp(tag, "button") || !strcmp(tag, "dropdown_button") ||
             !strcmp(tag, "hamburger_button")) { bgs = "#3b82f6"; }
    wft_color(bgs, bg);
    wft_color(fgs, fg);
}

static const char *wft_dock_region_name_(WfDockRegion r) {
    switch (r) {
        case WF_DOCK_TOP: return "top";
        case WF_DOCK_BOTTOM: return "bottom";
        case WF_DOCK_LEFT: return "left";
        case WF_DOCK_RIGHT: return "right";
        case WF_DOCK_CENTER: return "center";
        case WF_DOCK_HEAD: return "head";
        case WF_DOCK_FOOT: return "foot";
        case WF_DOCK_SPECIAL: return "special";
        case WF_DOCK_NONE:
        default: return "none";
    }
}

static const char *wft_dock_orientation_name_(WfDockOrientation o) {
    return o == WF_DOCK_VERTICAL ? "vertical" : "horizontal";
}

static void wft_write_node(const WftTree *t, int i, FILE *fp) {
    const WftNode *nd = &t->n[i];
    const WfElementBase *e = nd->e;
    float bg[4], fg[4];

    wft_default_colors(nd, bg, fg);
    if (!nd->is_trigger) {
        if (!wft_color(e->style.backgroundColor, bg)) wft_color(e->style.background, bg);
        wft_color(e->style.color, fg);
    }

    float fsize = 14.0f;
    wft_len(e->style.fontSize, 0.0f, &fsize);
    if (fsize < 6.0f) fsize = 14.0f;

    fprintf(fp, "\n[ELEMENT_%d]\n", i);
    fprintf(fp, "tag=%s\n", nd->tag);
    fprintf(fp, "id=%s\n", nd->id);
    fprintf(fp, "label=%s\n", nd->label);
    fprintf(fp, "layer=%d\n", nd->layer);
    fprintf(fp, "x=%.1f\ny=%.1f\nwidth=%.1f\nheight=%.1f\n", nd->r.x, nd->r.y, nd->r.w, nd->r.h);

    if (!nd->is_trigger) {
        const char *parent_id = "__body__";
        WftRect basis = wft_runtime_basis_(t, nd, &parent_id);
        fprintf(fp, "layout_parent_id=%s\n", parent_id);

        const char *x_raw = e->wayland.x != 0.0f ? NULL : e->style.left;
        const char *y_raw = e->wayland.y != 0.0f ? NULL : e->style.top;
        const char *w_raw = e->wayland.width > 0.0f || e->dock.width > 0.0f ? NULL : e->style.width;
        const char *h_raw = e->wayland.height > 0.0f || e->dock.height > 0.0f ? NULL : e->style.height;
        float x_px = e->wayland.x != 0.0f ? e->wayland.x : nd->r.x - basis.x;
        float y_px = e->wayland.y != 0.0f ? e->wayland.y : nd->r.y - basis.y;
        float w_px = e->wayland.width > 0.0f ? e->wayland.width :
                     e->dock.width > 0.0f ? e->dock.width : nd->r.w;
        float h_px = e->wayland.height > 0.0f ? e->wayland.height :
                     e->dock.height > 0.0f ? e->dock.height : nd->r.h;
        bool structural = e->type == WF_ELEM_HEAD || e->type == WF_ELEM_FOOT ||
                          e->type == WF_ELEM_BODY || e->type == WF_ELEM_SIDEBAR ||
                          e->type == WF_ELEM_BODY3D || e->type == WF_ELEM_DOCK_AREA ||
                          e->type == WF_ELEM_DOCK_PANEL || e->type == WF_ELEM_SPECIAL_DOCK ||
                          e->type == WF_ELEM_TIMELINE;
        wft_write_runtime_measure_(fp, "x", x_raw, x_px,
                                   !structural || e->wayland.x != 0.0f);
        wft_write_runtime_measure_(fp, "y", y_raw, y_px,
                                   !structural || e->wayland.y != 0.0f);
        wft_write_runtime_measure_(fp, "width", w_raw, w_px,
                                   !structural || e->wayland.width > 0.0f || e->dock.width > 0.0f);
        wft_write_runtime_measure_(fp, "height", h_raw, h_px,
                                   !structural || e->wayland.height > 0.0f || e->dock.height > 0.0f);
    }
    float radius = 0.0f;
    float radius_ref = nd->r.w < nd->r.h ? nd->r.w : nd->r.h;
    if (!nd->is_trigger) wft_len(e->style.borderRadius, radius_ref, &radius);
    if (radius < 0.0f) radius = 0.0f;
    if (radius > radius_ref * 0.5f) radius = radius_ref * 0.5f;
    fprintf(fp, "border_radius=%.2f\n", radius);
    fprintf(fp, "font_size=%.1f\n", fsize);
    fprintf(fp, "fg_rgba=%.4f,%.4f,%.4f,%.4f\n", fg[0], fg[1], fg[2], fg[3]);
    fprintf(fp, "bg_rgba=%.4f,%.4f,%.4f,%.4f\n", bg[0], bg[1], bg[2], bg[3]);
    fprintf(fp, "text_align=%s\n", (!nd->is_trigger && e->style.textAlign[0]) ? e->style.textAlign : "center");

    if (e->mobile.enabled) {
        fprintf(fp, "mobile_x=%.1f\nmobile_y=%.1f\nmobile_width=%.1f\nmobile_height=%.1f\n",
                e->mobile.x, e->mobile.y, e->mobile.width, e->mobile.height);
    }

    if (nd->is_trigger) return;     /* trigger sintetizado: nada além do básico */

    switch (e->type) {
        case WF_ELEM_BODY3D: {
            const WFBody3D *body = (const WFBody3D *)e;
            if (body->scene_file[0]) {
                char asset[WF_MAX_TEXT];
                wft_copy(asset, sizeof(asset), body->scene_file);
                fprintf(fp, "asset_format=gltf2\nasset_file=%s\n", asset);
            }
            break;
        }
        case WF_ELEM_SIDEBAR:
            fprintf(fp, "side=%s\n", nd->side == 2 ? "right" : "left");
            /* sem hamburger não há como abrir a sidebar → já nasce aberta */
            fprintf(fp, "open=%s\n", (e->open || !t->win->hamburgerLeft) ? "true" : "false");
            break;
        case WF_ELEM_DROPDOWN:
            fprintf(fp, "direction=%s\n", ((const WFDropdownDown *)e)->direction[0]
                                          ? ((const WFDropdownDown *)e)->direction : "down");
            fprintf(fp, "open=%s\n", e->open ? "true" : "false");
            if (nd->trigger >= 0) fprintf(fp, "trigger_id=%s\n", t->n[nd->trigger].id);
            break;
        case WF_ELEM_HAMBURGER:
            if (t->sidebar_idx >= 0) fprintf(fp, "target_sidebar=%s\n", t->n[t->sidebar_idx].id);
            break;
        case WF_ELEM_DOCK_AREA:
        case WF_ELEM_DOCK_PANEL:
        case WF_ELEM_SPECIAL_DOCK:
        case WF_ELEM_TIMELINE:
            fprintf(fp, "dock_enabled=%s\n", e->dock.enabled ? "true" : "false");
            fprintf(fp, "dock_region=%s\n", wft_dock_region_name_(e->dock.region));
            fprintf(fp, "dock_orientation=%s\n", wft_dock_orientation_name_(e->dock.orientation));
            fprintf(fp, "dock_width=%.1f\ndock_height=%.1f\n", e->dock.width, e->dock.height);
            fprintf(fp, "dock_min_width=%.1f\ndock_max_width=%.1f\n", e->dock.min_width, e->dock.max_width);
            fprintf(fp, "dock_min_height=%.1f\ndock_max_height=%.1f\n", e->dock.min_height, e->dock.max_height);
            fprintf(fp, "dock_rotation=%.1f\n", e->dock.rotation_degrees);
            fprintf(fp, "dock_movable=%s\ndock_resizable=%s\ndock_accepts_panels=%s\n",
                    e->dock.movable ? "true" : "false",
                    e->dock.resizable ? "true" : "false",
                    e->dock.accepts_panels ? "true" : "false");
            if (e->dock.target_area[0])
                fprintf(fp, "dock_target_area=%s\n", e->dock.target_area);
            break;
        case WF_ELEM_BUTTON: {
            char act[WF_MAX_ACTION];
            wft_copy(act, sizeof(act), ((const WfButton *)e)->engine_action);
            if (act[0]) fprintf(fp, "engine_action=%s\n", act);
            break;
        }
        default: break;
    }

    /* callbacks (informativos; o despacho é feito pelo Hamster_Input) */
    char cb[WF_MAX_TEXT];
#define WFT_CB(key, field) do { \
        if (e->script.field[0]) { \
            wft_copy(cb, sizeof(cb), e->script.field); \
            fprintf(fp, key "=%s\n", cb); \
        } \
    } while (0)
    WFT_CB("on_pointer_button", onclick);
    WFT_CB("on_pointer_motion", onmousemove);
    WFT_CB("on_pointer_enter",  onmouseenter);
    WFT_CB("on_pointer_leave",  onmouseleave);
    WFT_CB("on_keyboard_key",   onkeydown);
    WFT_CB("on_change",         onchange);
    WFT_CB("on_focus",          onfocus);
    WFT_CB("on_blur",           onblur);
#undef WFT_CB

    /* filhos (dropdown usa item_N; demais usam child_button_N) */
    const char *key = (e->type == WF_ELEM_DROPDOWN) ? "item_" : "child_button_";
    int k = 0;
    for (int c = 0; c < t->count && k < WF_MAX_CHILDREN; c++) {
        if (t->n[c].parent != i || t->n[c].is_trigger) continue;
        fprintf(fp, "%s%d=%s\n", key, k++, t->n[c].id);
    }
}

bool wft_write_vulkan(const wfWindow *win, const char *output_dir) {
    if (!win || !output_dir) {
        wft_log_error("wft_write_vulkan", "ponteiro NULL");
        return false;
    }

    char filepath[512];
    snprintf(filepath, sizeof(filepath), "%s/FrontEnd_Vulkan.txt", output_dir);
    FILE *fp = fopen(filepath, "w");
    if (!fp) {
        wft_log_error("wft_write_vulkan", "não pode abrir arquivo (o diretório existe?)");
        return false;
    }
    wft_log_info("wft_write_vulkan", filepath);

    WftTree *t = wft_build(win);
    if (!t) {
        fclose(fp);
        wft_log_error("wft_write_vulkan", "sem memória");
        return false;
    }

    char title[WF_MAX_TEXT];
    wft_copy(title, sizeof(title), win->title);
    fprintf(fp, "# FrontEnd_Vulkan.txt — Gerado pelo WolfTranslate\n");
    fprintf(fp, "# Data: %s\n", wft_get_date());
    fprintf(fp, "# Janela: %s (%dx%d) — %d elementos\n", title, win->width, win->height, t->count);
    fprintf(fp, "\n[WINDOW]\n");
    fprintf(fp, "title=%s\nwidth=%d\nheight=%d\n", title, win->width, win->height);
    fprintf(fp, "active_3d=%s\npolicy_3d=%d\n", win->active_3d ? "true" : "false", (int)win->policy_3d);
    fprintf(fp, "responsive=true\nresponsive_breakpoint=720\nmobile_sidebars=hamburger\nmobile_side_docks=hamburger\nhead_panel=top\n");

    for (int i = 0; i < t->count; i++) wft_write_node(t, i, fp);

    wft_free(t);
    fclose(fp);
    wft_log_info("wft_write_vulkan", "arquivo gerado com sucesso");
    return true;
}

/* ===================================================================
Escrita — FrontEnd_Wayland.txt
=================================================================== */
bool wft_write_wayland(const wfWindow *win, const char *output_dir) {
    if (!win || !output_dir) {
        wft_log_error("wft_write_wayland", "ponteiro NULL");
        return false;
    }

    char filepath[512];
    snprintf(filepath, sizeof(filepath), "%s/FrontEnd_Wayland.txt", output_dir);
    FILE *fp = fopen(filepath, "w");
    if (!fp) {
        wft_log_error("wft_write_wayland", "não pode abrir arquivo (o diretório existe?)");
        return false;
    }
    wft_log_info("wft_write_wayland", filepath);

    WftTree *t = wft_build(win);
    if (!t) {
        fclose(fp);
        wft_log_error("wft_write_wayland", "sem memória");
        return false;
    }

    fprintf(fp, "# FrontEnd_Wayland.txt — Gerado pelo WolfTranslate\n");
    fprintf(fp, "# Data: %s\n\n[EVENTS]\n", wft_get_date());

    char cb[WF_MAX_TEXT];
#define WFT_EV(name, field) do { \
        if (e->script.field[0]) { \
            wft_copy(cb, sizeof(cb), e->script.field); \
            fprintf(fp, "%s." name "=%s\n", nd->id, cb); \
        } \
    } while (0)

    for (int i = 0; i < t->count; i++) {
        const WftNode *nd = &t->n[i];
        if (nd->is_trigger) continue;
        const WfElementBase *e = nd->e;
        WFT_EV("onclick",      onclick);      WFT_EV("ondblclick",   ondblclick);
        WFT_EV("onmouseenter", onmouseenter); WFT_EV("onmouseleave", onmouseleave);
        WFT_EV("onkeydown",    onkeydown);    WFT_EV("onkeyup",      onkeyup);
        WFT_EV("onfocus",      onfocus);      WFT_EV("onblur",       onblur);
        WFT_EV("onchange",     onchange);     WFT_EV("oninput",      oninput);
    }
#undef WFT_EV

    fprintf(fp, "\n[HANDLERS]\n");
    fprintf(fp, "window.onresize=resize_window()\n");
    fprintf(fp, "window.onclose=exit_app()\n");

    wft_free(t);
    fclose(fp);
    wft_log_info("wft_write_wayland", "arquivo gerado com sucesso");
    return true;
}

/* ===================================================================
API — Tradução completa
=================================================================== */
bool wft_translate(const wfWindow *win, const char *output_dir) {
    if (!win || !output_dir) {
        wft_log_error("wft_translate", "ponteiro NULL");
        return false;
    }
    wft_log_info("wft_translate", "iniciando tradução");

    bool ok = true;
    if (!wft_write_vulkan(win, output_dir)) {
        wft_log_warn("wft_translate", "FrontEnd_Vulkan.txt falhou");
        ok = false;
    }
    if (!wft_write_wayland(win, output_dir)) {
        wft_log_warn("wft_translate", "FrontEnd_Wayland.txt falhou");
        ok = false;
    }

    wft_log_info("wft_translate", ok ? "tradução concluída com sucesso"
                                     : "tradução concluída com alguns erros");
    return ok;
}

#ifdef __cplusplus
}
#endif

#endif /* WOLFTRANSLATE_IMPLEMENTATION_DONE */
#endif /* WOLFTRANSLATE_IMPLEMENTATION */
