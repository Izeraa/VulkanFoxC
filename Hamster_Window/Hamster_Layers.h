//	###################################################################
/*
🐹 Hamster_Layers.h — Sistema de camadas em tempo de execução (single-header)
═══════════════════════════════════════════════════════════════════════
Espelha a tabela WF_LAYERS do WolfStorm (WolfStormStructure.h) dentro da engine
e deixa o programa em execução MUDAR as camadas, sem recompilar nem reiniciar.

FAIXAS (Regra #5 — 210 camadas, iguais ao WolfStorm):
    1..150    3D
    151..200  2D (bandas semânticas HW_L2D_*)
    201       1D  MiniApp
    202..210  9L  LightApps

MODOS:
    2D     151..200
    3D       1..150
    3DMAX    1..200   (3D + 2D juntos; = WF_MODE_EDIT3D)   [assumido]
    1D     201
    9L     202..210
    CUSTOM faixa livre (hw_layers_set_range)

O QUE SE PODE MUDAR EM EXECUÇÃO:
    • modo / faixa ativa           • mostrar, esconder, alternar uma camada
    • travar (não recebe input)    • solo (só uma camada aparece)
    • renomear (ex.: organização 3D: 1 "cenário", 2 "personagens")
    • mover um elemento de camada  • salvar/ler em mode.conf

COMANDOS DE TEXTO (cabem em engine_action, máx. 31 caracteres):
    layer:mode:2d|3d|3dmax|1d|9l      layer:range:MIN:MAX
    layer:show:N  layer:hide:N  layer:toggle:N
    layer:lock:N  layer:unlock:N
    layer:solo:N  layer:solo:off      layer:reset
  Ligação com a UI: um botão com engine_action="layer:toggle:157" já funciona assim que
  o Hamster_Input.c chamar hw_layers_action() (ver Roadmap_3D.txt, seção LAYERS).

ORDEM DE DESENHO: o Hamster_Render.c ordena por e->layer (estável) a cada quadro;
número MAIOR desenha POR CIMA. Mudar e->layer em execução já muda a ordem.

Dependências: Hamster_Types.h. NÃO usa Vulkan nem Wayland.
═══════════════════════════════════════════════════════════════════════
*/
//	###################################################################

#ifndef HAMSTER_LAYERS_H
#define HAMSTER_LAYERS_H

#include "Hamster_Types.h"
#include <ctype.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef __cplusplus
extern "C" {
#endif

#define HW_LAYERS_2D_MAX        200
#define HW_LAYERS_1D            201
#define HW_LAYERS_LIGHT_MIN     202
#define HW_LAYERS_NAME_MAX      24      /* inclui o '\0' */
#define HW_LAYERS_ACTION_MAX    31      /* HW_MAX_ACTION - 1 */

typedef enum HwLayerKind {
    HW_LKIND_INVALID = 0,
    HW_LKIND_3D,
    HW_LKIND_2D,
    HW_LKIND_1D,
    HW_LKIND_LIGHT
} HwLayerKind;

typedef enum HwLayerMode {
    HW_LMODE_2D = 0,
    HW_LMODE_3D,
    HW_LMODE_3DMAX,
    HW_LMODE_1D,
    HW_LMODE_9L,
    HW_LMODE_CUSTOM
} HwLayerMode;

typedef enum HwLayerActionResult {
    HW_LACT_NOT_MINE = 0,   /* não começa com "layer:" — outro módulo trata */
    HW_LACT_OK,
    HW_LACT_INVALID         /* começa com "layer:" mas é inválido */
} HwLayerActionResult;

typedef struct HwLayerState {
    HwLayerMode mode;
    uint32_t    min, max;                                   /* faixa ativa */
    bool        visible[HW_LAYER_MAX + 1];                  /* índice = número da camada */
    bool        locked[HW_LAYER_MAX + 1];
    uint32_t    solo;                                       /* 0 = sem solo */
    char        name[HW_LAYER_MAX + 1][HW_LAYERS_NAME_MAX]; /* "" = nome padrão */
    uint32_t    revision;                                   /* +1 a cada mudança */
} HwLayerState;

/* ===================================================================
Consultas estáticas (não dependem do estado)
=================================================================== */
static inline bool hw_layers_is_valid(int n) { return n >= HW_LAYER_MIN && n <= HW_LAYER_MAX; }

static inline HwLayerKind hw_layers_kind(int n) {
    if (!hw_layers_is_valid(n)) return HW_LKIND_INVALID;
    if (n <= HW_LAYER_3D_MAX) return HW_LKIND_3D;
    if (n <= HW_LAYERS_2D_MAX) return HW_LKIND_2D;
    if (n == HW_LAYERS_1D) return HW_LKIND_1D;
    return HW_LKIND_LIGHT;
}

static inline const char *hw_layers_kind_name(HwLayerKind k) {
    switch (k) {
        case HW_LKIND_3D:    return "3D";
        case HW_LKIND_2D:    return "2D";
        case HW_LKIND_1D:    return "1D";
        case HW_LKIND_LIGHT: return "9L";
        default:             return "inválida";
    }
}

/* Banda semântica (ex.: 157 → "ELEMENT"); NULL se não houver. Igual ao WF_LAYERS. */
static inline const char *hw_layers_band(int n) {
    switch (n) {
        case HW_L2D_SHADOW:       return "SHADOW";
        case HW_L2D_CHROME:       return "CHROME";
        case HW_L2D_STRUCT:       return "STRUCT";
        case HW_L2D_STRUCT_TOP:   return "STRUCT_TOP";
        case HW_L2D_SIDEBAR:      return "SIDEBAR";
        case HW_L2D_ELEMENT:      return "ELEMENT";
        case HW_L2D_BOX:          return "BOX";
        case HW_L2D_CONTENT:      return "CONTENT";
        case HW_L2D_TRIGGER:      return "TRIGGER";
        case HW_L2D_POPOVER:      return "POPOVER";
        case HW_L2D_OVERLAY:      return "OVERLAY";
        case HW_L2D_BACKDROP:     return "BACKDROP";
        case HW_L2D_MODAL:        return "MODAL";
        case HW_L2D_TEXT:         return "TEXT";
        case HW_L2D_TEXT_POPOVER: return "TEXT_POPOVER";
        case HW_L2D_TEXT_OVERLAY: return "TEXT_OVERLAY";
        case HW_L2D_TEXT_MODAL:   return "TEXT_MODAL";
        case HW_L2D_TOOLTIP:      return "TOOLTIP";
        case HW_L2D_TOAST:        return "TOAST";
        case HW_L2D_DEBUG:        return "DEBUG";
        case HW_LAYERS_1D:        return "MINIAPP";
        case HW_LAYERS_LIGHT_MIN: return "LIGHTAPP_BASE";
        default:                  return NULL;
    }
}

/* Mesma fórmula do Hamster_Parse.c (hw_sort_key_). */
static inline uint64_t hw_layers_sort_key(int layer, int element_index) {
    return ((uint64_t)(layer & 0xFF) << 40) | ((uint64_t)element_index << 8);
}

static inline const char *hw_layers_mode_name(HwLayerMode m) {
    switch (m) {
        case HW_LMODE_2D:     return "2d";
        case HW_LMODE_3D:     return "3d";
        case HW_LMODE_3DMAX:  return "3dmax";
        case HW_LMODE_1D:     return "1d";
        case HW_LMODE_9L:     return "9l";
        case HW_LMODE_CUSTOM: return "custom";
    }
    return "?";
}

static inline bool hw_layers_mode_from_name(const char *s, HwLayerMode *out) {
    static const HwLayerMode all[] = { HW_LMODE_2D, HW_LMODE_3D, HW_LMODE_3DMAX, HW_LMODE_1D, HW_LMODE_9L, HW_LMODE_CUSTOM };
    if (!s) return false;
    for (size_t i = 0; i < sizeof(all) / sizeof(all[0]); ++i)
        if (strcmp(s, hw_layers_mode_name(all[i])) == 0) { if (out) *out = all[i]; return true; }
    return false;
}

/* Linha de ativação gravada pelo build no mode.conf (activation_call=) → modo.
   Aceita "2D_Activate()", "3D_Activate", "200L_Activate()", "3Dmax()", "1D_Activate()",
   "9L_Activate()"; ignora maiúsculas, espaços e o "()" final. */
static inline bool hw_layers_mode_from_activation(const char *call, HwLayerMode *out) {
    if (!call) return false;
    char buf[40];
    size_t n = 0;
    while (*call == ' ' || *call == '\t') ++call;
    for (; *call && *call != '(' && *call != ' ' && *call != '\t' && *call != '\r' && *call != '\n'; ++call) {
        if (n + 1 >= sizeof(buf)) return false;          /* longa demais: não é nossa */
        buf[n++] = (char)tolower((unsigned char)*call);
    }
    buf[n] = '\0';
    HwLayerMode m;
    if      (!strcmp(buf, "2d_activate"))   m = HW_LMODE_2D;
    else if (!strcmp(buf, "3d_activate"))   m = HW_LMODE_3D;
    else if (!strcmp(buf, "200l_activate") || !strcmp(buf, "3dmax")) m = HW_LMODE_3DMAX;
    else if (!strcmp(buf, "1d_activate"))   m = HW_LMODE_1D;
    else if (!strcmp(buf, "9l_activate"))   m = HW_LMODE_9L;
    else return false;
    if (out) *out = m;
    return true;
}

/* Faixa de cada modo. CUSTOM devolve false (a faixa é livre). */
static inline bool hw_layers_mode_range(HwLayerMode m, uint32_t *mn, uint32_t *mx) {
    uint32_t a = 0, b = 0;
    switch (m) {
        case HW_LMODE_2D:    a = HW_LAYER_2D_MIN;     b = HW_LAYERS_2D_MAX; break;
        case HW_LMODE_3D:    a = HW_LAYER_3D_MIN;     b = HW_LAYER_3D_MAX;  break;
        case HW_LMODE_3DMAX: a = HW_LAYER_MIN;        b = HW_LAYERS_2D_MAX; break;
        case HW_LMODE_1D:    a = HW_LAYERS_1D;        b = HW_LAYERS_1D;     break;
        case HW_LMODE_9L:    a = HW_LAYERS_LIGHT_MIN; b = HW_LAYER_MAX;     break;
        default: return false;
    }
    if (mn) *mn = a;
    if (mx) *mx = b;
    return true;
}

/* ===================================================================
Ciclo de vida
=================================================================== */
/* Limpa tudo (todas visíveis, nenhuma travada, sem solo, nomes padrão) e aplica o modo. */
static inline void hw_layers_init(HwLayerState *L, HwLayerMode mode) {
    if (!L) return;
    memset(L, 0, sizeof(*L));
    for (int n = 0; n <= HW_LAYER_MAX; ++n) L->visible[n] = true;
    uint32_t a = 0, b = 0;
    if (!hw_layers_mode_range(mode, &a, &b)) { mode = HW_LMODE_3DMAX; hw_layers_mode_range(mode, &a, &b); }
    L->mode = mode; L->min = a; L->max = b;
    L->revision = 1;
}

/* Volta visibilidade, travas, solo e nomes ao padrão; mantém o modo/faixa atuais. */
static inline void hw_layers_reset(HwLayerState *L) {
    if (!L) return;
    HwLayerMode m = L->mode; uint32_t a = L->min, b = L->max, rev = L->revision;
    hw_layers_init(L, m == HW_LMODE_CUSTOM ? HW_LMODE_3DMAX : m);
    if (m == HW_LMODE_CUSTOM) { L->mode = HW_LMODE_CUSTOM; L->min = a; L->max = b; }
    L->revision = rev + 1;
}

/* ===================================================================
Mudanças em execução (todas devolvem false se o argumento for inválido)
=================================================================== */
static inline bool hw_layers_set_mode(HwLayerState *L, HwLayerMode mode) {
    uint32_t a, b;
    if (!L || !hw_layers_mode_range(mode, &a, &b)) return false;
    L->mode = mode; L->min = a; L->max = b; L->solo = 0; L->revision++;
    return true;
}

static inline bool hw_layers_set_range(HwLayerState *L, uint32_t mn, uint32_t mx) {
    if (!L || mn < HW_LAYER_MIN || mx > HW_LAYER_MAX || mn > mx) return false;
    L->mode = HW_LMODE_CUSTOM; L->min = mn; L->max = mx; L->revision++;
    return true;
}

/* Importa uma faixa vinda de fora (ex.: layer_min/layer_max de um mode.conf antigo) e
   descobre o modo: se a faixa for igual à de 2D, 3D, 3DMAX, 1D ou 9L usa esse modo; senão CUSTOM. */
static inline bool hw_layers_import_range(HwLayerState *L, uint32_t mn, uint32_t mx) {
    if (!L || mn < HW_LAYER_MIN || mx > HW_LAYER_MAX || mn > mx) return false;
    static const HwLayerMode modes[] = { HW_LMODE_2D, HW_LMODE_3D, HW_LMODE_3DMAX, HW_LMODE_1D, HW_LMODE_9L };
    L->mode = HW_LMODE_CUSTOM;
    for (size_t i = 0; i < sizeof(modes) / sizeof(modes[0]); ++i) {
        uint32_t a = 0, b = 0;
        hw_layers_mode_range(modes[i], &a, &b);
        if (a == mn && b == mx) { L->mode = modes[i]; break; }
    }
    L->min = mn; L->max = mx; L->revision++;
    return true;
}

static inline bool hw_layers_set_visible(HwLayerState *L, int n, bool v) {
    if (!L || !hw_layers_is_valid(n)) return false;
    L->visible[n] = v; L->revision++;
    return true;
}

static inline bool hw_layers_toggle(HwLayerState *L, int n) {
    if (!L || !hw_layers_is_valid(n)) return false;
    return hw_layers_set_visible(L, n, !L->visible[n]);
}

static inline bool hw_layers_set_locked(HwLayerState *L, int n, bool v) {
    if (!L || !hw_layers_is_valid(n)) return false;
    L->locked[n] = v; L->revision++;
    return true;
}

/* n = 0 desliga o solo. */
static inline bool hw_layers_set_solo(HwLayerState *L, int n) {
    if (!L || (n != 0 && !hw_layers_is_valid(n))) return false;
    L->solo = (uint32_t)n; L->revision++;
    return true;
}

/* Renomeia. name NULL ou "" volta ao padrão. Rejeita caracteres de controle.
   Nomes longos são cortados sem quebrar um caractere UTF-8 no meio. */
static inline bool hw_layers_set_name(HwLayerState *L, int n, const char *name) {
    if (!L || !hw_layers_is_valid(n)) return false;
    if (!name || !name[0]) { L->name[n][0] = '\0'; L->revision++; return true; }
    for (const unsigned char *p = (const unsigned char *)name; *p; ++p)
        if (*p < 0x20 || *p == 0x7F) return false;
    size_t len = strlen(name);
    if (len > HW_LAYERS_NAME_MAX - 1) {
        len = HW_LAYERS_NAME_MAX - 1;
        while (len > 0 && (((unsigned char)name[len]) & 0xC0) == 0x80) --len;
    }
    memcpy(L->name[n], name, len);
    L->name[n][len] = '\0';
    L->revision++;
    return true;
}

/* ===================================================================
Perguntas que o renderizador e o input fazem
=================================================================== */
static inline bool hw_layers_in_range(const HwLayerState *L, int n) {
    return L && hw_layers_is_valid(n) && (uint32_t)n >= L->min && (uint32_t)n <= L->max;
}

/* A camada n é DESENHADA agora? (faixa + visível + solo) */
static inline bool hw_layers_is_drawn(const HwLayerState *L, int n) {
    if (!hw_layers_in_range(L, n) || !L->visible[n]) return false;
    return L->solo == 0 || L->solo == (uint32_t)n;
}

/* A camada n recebe input? (desenhada e não travada) */
static inline bool hw_layers_accepts_input(const HwLayerState *L, int n) {
    return hw_layers_is_drawn(L, n) && !L->locked[n];
}

/* Precisa do modo 3D da engine ligado? (a faixa inclui camadas 1..150) */
static inline bool hw_layers_needs_3d(const HwLayerState *L) {
    return L && L->min <= HW_LAYER_3D_MAX;
}

/* Nome atual ("layer_157" se não houver nome próprio). */
static inline const char *hw_layers_name(const HwLayerState *L, int n, char *buf, size_t buf_size) {
    if (!buf || buf_size == 0) return "";
    if (!hw_layers_is_valid(n)) { snprintf(buf, buf_size, "layer_invalida"); return buf; }
    if (L && L->name[n][0]) snprintf(buf, buf_size, "%s", L->name[n]);
    else snprintf(buf, buf_size, "layer_%d", n);
    return buf;
}

/* Copia a faixa ativa para o HwUiState e diz se o 3D deve ficar ligado. */
static inline void hw_layers_apply_ui(const HwLayerState *L, HwUiState *ui, bool *active_3d) {
    if (!L) return;
    if (ui) { ui->active_layer_min = L->min; ui->active_layer_max = L->max; }
    if (active_3d && hw_layers_needs_3d(L)) *active_3d = true;
}

/* ===================================================================
Elementos
=================================================================== */
/* Move um elemento para outra camada (já refaz o sort_key). Por padrão só dentro do mesmo
   tipo (3D→3D, 2D→2D); allow_cross_kind = true permite 2D↔3D. */
static inline bool hw_layers_assign(HwElement *e, int new_layer, bool allow_cross_kind) {
    if (!e || !hw_layers_is_valid(new_layer)) return false;
    if (!allow_cross_kind && hw_layers_kind(e->layer) != hw_layers_kind(new_layer)) return false;
    e->layer = new_layer;
    e->sort_key = hw_layers_sort_key(new_layer, e->element_index);
    return true;
}

/* Quantos elementos há em cada camada. counts[HW_LAYER_MAX + 1]. Retorna o total contado. */
static inline int hw_layers_count(const HwElement *els, int n, uint16_t *counts) {
    if (!els || !counts) return 0;
    memset(counts, 0, sizeof(uint16_t) * (HW_LAYER_MAX + 1));
    int total = 0;
    for (int i = 0; i < n; ++i)
        if (hw_layers_is_valid(els[i].layer)) { if (counts[els[i].layer] < 65535) counts[els[i].layer]++; total++; }
    return total;
}

/* ===================================================================
Comandos de texto (para engine_action, console, FoxHat)
=================================================================== */
static inline bool hw_layers_parse_uint_(const char *s, uint32_t *out) {
    if (!s || !s[0] || strlen(s) > 4) return false;
    uint32_t v = 0;
    for (const char *p = s; *p; ++p) { if (*p < '0' || *p > '9') return false; v = v * 10u + (uint32_t)(*p - '0'); }
    *out = v;
    return true;
}

static inline HwLayerActionResult hw_layers_action(HwLayerState *L, const char *action) {
    if (!action || strncmp(action, "layer:", 6) != 0) return HW_LACT_NOT_MINE;
    if (!L || strlen(action) > HW_LAYERS_ACTION_MAX) return HW_LACT_INVALID;
    const char *p = action + 6;
    uint32_t a = 0, b = 0;
    bool ok = false;

    if (strcmp(p, "reset") == 0) { hw_layers_reset(L); ok = true; }
    else if (strncmp(p, "mode:", 5) == 0) {
        HwLayerMode m;
        ok = hw_layers_mode_from_name(p + 5, &m) && m != HW_LMODE_CUSTOM && hw_layers_set_mode(L, m);
    }
    else if (strncmp(p, "range:", 6) == 0) {
        char tmp[16];
        const char *sep = strchr(p + 6, ':');
        if (sep && (size_t)(sep - (p + 6)) < sizeof(tmp)) {
            memcpy(tmp, p + 6, (size_t)(sep - (p + 6))); tmp[sep - (p + 6)] = '\0';
            ok = hw_layers_parse_uint_(tmp, &a) && hw_layers_parse_uint_(sep + 1, &b) && hw_layers_set_range(L, a, b);
        }
    }
    else if (strncmp(p, "show:", 5) == 0)   ok = hw_layers_parse_uint_(p + 5, &a) && hw_layers_set_visible(L, (int)a, true);
    else if (strncmp(p, "hide:", 5) == 0)   ok = hw_layers_parse_uint_(p + 5, &a) && hw_layers_set_visible(L, (int)a, false);
    else if (strncmp(p, "toggle:", 7) == 0) ok = hw_layers_parse_uint_(p + 7, &a) && hw_layers_toggle(L, (int)a);
    else if (strncmp(p, "lock:", 5) == 0)   ok = hw_layers_parse_uint_(p + 5, &a) && hw_layers_set_locked(L, (int)a, true);
    else if (strncmp(p, "unlock:", 7) == 0) ok = hw_layers_parse_uint_(p + 7, &a) && hw_layers_set_locked(L, (int)a, false);
    else if (strcmp(p, "solo:off") == 0)    ok = hw_layers_set_solo(L, 0);
    else if (strncmp(p, "solo:", 5) == 0)   ok = hw_layers_parse_uint_(p + 5, &a) && a != 0 && hw_layers_set_solo(L, (int)a);

    return ok ? HW_LACT_OK : HW_LACT_INVALID;
}

/* ===================================================================
Salvar / ler (compatível com o mode.conf atual: layer_min= e layer_max=)
O leitor antigo (Hamster_Window.c) só lê layer_min/layer_max e ignora o resto.
=================================================================== */
static inline bool hw_layers_save(const HwLayerState *L, const char *path) {
    if (!L || !path) return false;
    FILE *f = fopen(path, "w");
    if (!f) return false;
    fprintf(f, "mode=%s\nlayer_min=%u\nlayer_max=%u\n", hw_layers_mode_name(L->mode), L->min, L->max);
    fprintf(f, "solo=%u\n", L->solo);
    for (int pass = 0; pass < 2; ++pass) {
        bool first = true;
        for (int n = HW_LAYER_MIN; n <= HW_LAYER_MAX; ++n) {
            bool flag = pass == 0 ? !L->visible[n] : L->locked[n];
            if (!flag) continue;
            fprintf(f, first ? (pass == 0 ? "hidden=%d" : "locked=%d") : ",%d", n);
            first = false;
        }
        if (!first) fputc('\n', f);
    }
    for (int n = HW_LAYER_MIN; n <= HW_LAYER_MAX; ++n)
        if (L->name[n][0]) fprintf(f, "name.%d=%s\n", n, L->name[n]);
    return fclose(f) == 0;
}

/* "157,160,3" → marca arr[n] = value. Itens inválidos (vazios, "12x", "999") são pulados. */
static inline void hw_layers_load_list_(const char *s, bool *arr, bool value) {
    while (s && *s) {
        const char *comma = strchr(s, ',');
        size_t len = comma ? (size_t)(comma - s) : strlen(s);
        char tok[8];
        if (len > 0 && len < sizeof(tok)) {
            memcpy(tok, s, len); tok[len] = '\0';
            uint32_t v = 0;
            if (hw_layers_parse_uint_(tok, &v) && hw_layers_is_valid((int)v)) arr[v] = value;
        }
        if (!comma) break;
        s = comma + 1;
    }
}

/* Lê o arquivo por cima do estado atual. Linhas desconhecidas ou inválidas são ignoradas.
   Retorna false só se o arquivo não abrir. A faixa só é aplicada se for válida. */
static inline bool hw_layers_load(HwLayerState *L, const char *path) {
    if (!L || !path) return false;
    FILE *f = fopen(path, "r");
    if (!f) return false;
    char line[256];
    uint32_t mn = L->min, mx = L->max;
    HwLayerMode mode = L->mode;
    bool have_hidden = false, have_locked = false;
    bool hidden[HW_LAYER_MAX + 1] = {false}, locked[HW_LAYER_MAX + 1] = {false};
    while (fgets(line, sizeof(line), f)) {
        line[strcspn(line, "\r\n")] = '\0';
        if (!strncmp(line, "mode=", 5)) { HwLayerMode m; if (hw_layers_mode_from_name(line + 5, &m)) mode = m; }
        else if (!strncmp(line, "layer_min=", 10)) mn = (uint32_t)strtoul(line + 10, NULL, 10);
        else if (!strncmp(line, "layer_max=", 10)) mx = (uint32_t)strtoul(line + 10, NULL, 10);
        else if (!strncmp(line, "solo=", 5)) { unsigned long v = strtoul(line + 5, NULL, 10); if (v == 0 || hw_layers_is_valid((int)v)) L->solo = (uint32_t)v; }
        else if (!strncmp(line, "hidden=", 7)) { have_hidden = true; hw_layers_load_list_(line + 7, hidden, true); }
        else if (!strncmp(line, "locked=", 7)) { have_locked = true; hw_layers_load_list_(line + 7, locked, true); }
        else if (!strncmp(line, "name.", 5)) {
            char *eq = strchr(line + 5, '=');
            if (eq) { *eq = '\0'; int n = atoi(line + 5); hw_layers_set_name(L, n, eq + 1); }
        }
    }
    fclose(f);
    if (mn >= HW_LAYER_MIN && mx <= HW_LAYER_MAX && mn <= mx) { L->min = mn; L->max = mx; L->mode = mode; }
    if (have_hidden) for (int n = HW_LAYER_MIN; n <= HW_LAYER_MAX; ++n) L->visible[n] = !hidden[n];
    if (have_locked) for (int n = HW_LAYER_MIN; n <= HW_LAYER_MAX; ++n) L->locked[n] = locked[n];
    L->revision++;
    return true;
}

/* ===================================================================
Texto para a caixa de instruções da UI e para o log
=================================================================== */
static inline void hw_layers_append_(char *buf, size_t size, size_t *len, const char *fmt, ...) {
    if (!buf || *len >= size) return;
    va_list ap; va_start(ap, fmt);
    int n = vsnprintf(buf + *len, size - *len, fmt, ap);
    va_end(ap);
    if (n < 0) return;
    *len += (size_t)n;
    if (*len >= size) *len = size - 1;
}

/* Escreve a descrição do estado atual. Nunca passa de buf_size (sempre termina em '\0'). */
static inline void hw_layers_help(const HwLayerState *L, char *buf, size_t buf_size) {
    if (!buf || buf_size == 0) return;
    buf[0] = '\0';
    if (!L) return;
    size_t len = 0;
    hw_layers_append_(buf, buf_size, &len, "Modo: %s (camadas %u..%u)\n", hw_layers_mode_name(L->mode), L->min, L->max);
    hw_layers_append_(buf, buf_size, &len, "Número maior desenha POR CIMA.\n");
    hw_layers_append_(buf, buf_size, &len, "3D: 1..150 | 2D: 151..200 | 1D: 201 | 9L: 202..210\n");
    if (L->min <= HW_LAYER_3D_MAX) {
        bool any = false;
        for (int n = HW_LAYER_3D_MIN; n <= HW_LAYER_3D_MAX; ++n) if (L->name[n][0]) {
            hw_layers_append_(buf, buf_size, &len, any ? ", %d=%s" : "Nomes 3D: %d=%s", n, L->name[n]); any = true; }
        if (any) hw_layers_append_(buf, buf_size, &len, "\n");
        else hw_layers_append_(buf, buf_size, &len, "Camadas 3D sem nome (use name.N= no mode.conf).\n");
    }
    if (L->max >= HW_LAYER_2D_MIN) {
        bool any = false;
        for (int n = HW_LAYER_2D_MIN; n <= HW_LAYERS_2D_MAX; ++n) {
            const char *b = hw_layers_band(n);
            if (!b) continue;
            hw_layers_append_(buf, buf_size, &len, any ? ", %d %s" : "Bandas 2D: %d %s", n, b); any = true;
        }
        if (any) hw_layers_append_(buf, buf_size, &len, "\n");
    }
    for (int pass = 0; pass < 2; ++pass) {
        bool any = false;
        for (int n = HW_LAYER_MIN; n <= HW_LAYER_MAX; ++n) {
            bool flag = pass == 0 ? !L->visible[n] : L->locked[n];
            if (!flag) continue;
            hw_layers_append_(buf, buf_size, &len, any ? ", %d" : (pass == 0 ? "Escondidas: %d" : "Travadas: %d"), n); any = true;
        }
        if (any) hw_layers_append_(buf, buf_size, &len, "\n");
    }
    if (L->solo) hw_layers_append_(buf, buf_size, &len, "Solo: %u\n", L->solo);
    hw_layers_append_(buf, buf_size, &len, "Comandos: layer:mode:3d|2d|3dmax  layer:toggle:N  layer:solo:N  layer:range:A:B  layer:reset\n");
}

/* Resumo no stdout/log (como wf_layers_dump). */
static inline void hw_layers_dump(const HwLayerState *L, FILE *out) {
    if (!out) out = stdout;
    if (!L) { fprintf(out, "[layers] estado nulo\n"); return; }
    int c3 = 0, c2 = 0, c1 = 0, cl = 0, hidden = 0, lockd = 0;
    for (int n = HW_LAYER_MIN; n <= HW_LAYER_MAX; ++n) {
        switch (hw_layers_kind(n)) { case HW_LKIND_3D: c3++; break; case HW_LKIND_2D: c2++; break;
                                     case HW_LKIND_1D: c1++; break; case HW_LKIND_LIGHT: cl++; break; default: break; }
        if (!L->visible[n]) hidden++;
        if (L->locked[n]) lockd++;
    }
    fprintf(out, "[layers] modo=%s faixa=%u..%u | 3D:%d 2D:%d 1D:%d 9L:%d | escondidas:%d travadas:%d solo:%u | rev %u\n",
            hw_layers_mode_name(L->mode), L->min, L->max, c3, c2, c1, cl, hidden, lockd, L->solo, L->revision);
}

#ifdef __cplusplus
}
#endif

#endif /* HAMSTER_LAYERS_H */
