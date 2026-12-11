//	###################################################################
/*
🎮 WolfTranslate3D.h — Tradução dos elementos 3D da WolfStorm para .txt
═══════════════════════════════════════════════════════════════════════
SINGLE-HEADER (estilo STB). Irmão do WolfTranslate.h (2D), só para 3D.
Traduz body3d, camera3d, light3d, mesh e material3d em arquivos leves:
• FrontEnd_Vulkan3D.txt  — Schema [ELEMENT_N] da cena 3D
• FrontEnd_Wayland3D.txt — Handlers de eventos dos elementos 3D

ARQUIVOS SEPARADOS DOS 2D (de propósito):
O Hamster ainda NÃO tem parser 3D (só conhece a tag body3d). Misturar tags
novas no FrontEnd_Vulkan.txt faria o parser atual marcá-las como UNKNOWN.
O formato é o mesmo do 2D (chave=valor no início da linha, seções
[ELEMENT_N]), então o futuro hw_parse_frontend_vulkan3d() pode reaproveitar
hw_find_kv_(). Se não houver nenhum elemento 3D, NADA é gerado.

USO:
    #define WOLFTRANSLATE3D_IMPLEMENTATION
    #include "WolfTranslate3D.h"
    wft3d_translate(&win, "Lib_Wolf/Output");        // o diretório precisa existir

COMO OS ELEMENTOS 3D SÃO LIGADOS À JANELA:
wfWindow só tem win->body3d (um) e win->layers[]. WFBody3D e WFLayer não têm
arrays de malhas/luzes/câmeras → a ligação é por base.children[]:

    mesh(cubo)    htmlATT(.id = "cubo"), .mesh_file = "cubo.obj", END
    camera3d(cam) htmlATT(.id = "cam"),  .fov = 60.0f,            END
    body3d(cena)
        htmlATT(.id = "cena"),
        WF3D_CHILDREN(&cam.base, &cubo.base),    // macro em WolfStormDSL3D.h
    END
    win.body3d = &cena;

    Layer_10()                                    // camada 3D (opcional)
        WF3D_CHILDREN(&outro.base),
    END

REGRAS DO FORMATO:
• Elemento dentro de Layer_N() fica EXATAMENTE na camada N (como no 2D).
  Fora de camada, mantém o próprio .base.layer (padrão 1; limitado a 1..200).
• Elemento filho de outro 3D recebe parent=<id do pai>; todo descendente de
  body3d recebe scene=<id da cena>. Transformações são locais ao pai.
• Câmeras: a PRIMEIRA sai com active=true, as demais active=false.
• mesh referencia material por id (material=<id do material3d>).
• Unidades de rotation não são definidas por WolfStormTypes.h: os valores
  saem exatamente como foram escritos.
• Elementos criados pelos macros Uva NÃO passam por wf_*_init(), então campos
  não escritos valem 0. Por isso 0 significa "NÃO DEFINIDO" e vira o padrão,
  em silêncio:
      camera: fov=60  near=0.1  far=near+1000  ortho_size=10
      light:  color=branco  range=10  spot_angle=45  direction=0,-1,0
              (direction só para directional/spot)
      mesh:   scale=1,1,1        material: opacity=1
  (consequência: opacity=0 exato não existe; use 0.001 para quase invisível)
  Valores explicitamente INVÁLIDOS (fov=400, near<0, far<=near, spot_angle
  fora de 0..180, metallic/roughness/opacity fora de 0..1, scale com um
  componente 0) são corrigidos COM AVISO, para o parser futuro nunca dividir
  por zero.
• Elementos 2D (button, text...) dentro de elemento 3D são ignorados com
  aviso: use WolfTranslate.h para eles.

REGRA #1 — UI NUNCA PARA: nada aqui dá exit()/abort(); problema vira aviso.
═══════════════════════════════════════════════════════════════════════
*/
//	###################################################################

#ifndef WOLFTRANSLATE3D_H
#define WOLFTRANSLATE3D_H

#include "WolfStormTypes.h"
#include <stdio.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

bool wft3d_translate(const wfWindow *win, const char *output_dir);
bool wft3d_write_vulkan(const wfWindow *win, const char *output_dir);
bool wft3d_write_wayland(const wfWindow *win, const char *output_dir);

#ifdef __cplusplus
}
#endif

#endif /* WOLFTRANSLATE3D_H */

/* ===================================================================
IMPLEMENTAÇÃO
=================================================================== */
#ifdef WOLFTRANSLATE3D_IMPLEMENTATION
#ifndef WOLFTRANSLATE3D_IMPLEMENTATION_DONE
#define WOLFTRANSLATE3D_IMPLEMENTATION_DONE

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include <ctype.h>
#include <math.h>
#include <time.h>

#ifdef __cplusplus
extern "C" {
#endif

#define WFT3D_MAX_NODES  1024
#define WFT3D_MAX_DEPTH  16

/* ===================================================================
Log
=================================================================== */
static void wft3d_log_error(const char *func, const char *msg) {
    fprintf(stderr, "[WolfTranslate3D] ❌ %s: %s\n", func, msg);
}

static void wft3d_log_info(const char *func, const char *msg) {
    fprintf(stderr, "[WolfTranslate3D] ℹ️  %s: %s\n", func, msg);
}

/* Aviso com formato. Só imprime se verbose (o mesmo aviso não sai 2 vezes). */
static void wft3d_warnf(bool verbose, const char *fmt, ...) {
    if (!verbose) return;
    va_list ap;
    va_start(ap, fmt);
    fprintf(stderr, "[WolfTranslate3D] ⚠️  ");
    vfprintf(stderr, fmt, ap);
    fputc('\n', stderr);
    va_end(ap);
}

static const char *wft3d_get_date(void) {
    static char date[64];
    time_t t = time(NULL);
    struct tm *tm = localtime(&t);
    if (!tm || !strftime(date, sizeof(date), "%Y-%m-%d", tm)) strcpy(date, "unknown");
    return date;
}

/* ===================================================================
Helpers — texto / números / cor
=================================================================== */
static void wft3d_copy(char *dst, size_t cap, const char *src) {
    if (!dst || cap == 0) return;
    if (!src) { dst[0] = '\0'; return; }
    size_t i = 0;
    for (; src[i] && i + 1 < cap; i++) {
        char c = src[i];
        dst[i] = (c == '\n' || c == '\r' || c == '\t') ? ' ' : c;   /* nunca quebra o formato */
    }
    dst[i] = '\0';
}

/* NaN/inf viram fallback (nunca chegam ao arquivo) */
static float wft3d_f(float v, float fallback) { return isfinite(v) ? v : fallback; }

static bool wft3d_hex(const char *s, int n, int *out) {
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
static bool wft3d_color(const char *s, float rgba[4]) {
    if (!s) return false;
    while (*s == ' ') s++;
    if (!*s) return false;

    if (*s == '#') {
        size_t len = strlen(s + 1);
        while (len > 0 && s[len] == ' ') len--;
        int r, g, b, a = 255;
        if (len == 3) {
            if (!wft3d_hex(s + 1, 1, &r) || !wft3d_hex(s + 2, 1, &g) || !wft3d_hex(s + 3, 1, &b)) return false;
            r *= 17; g *= 17; b *= 17;
        } else if (len == 6 || len == 8) {
            if (!wft3d_hex(s + 1, 2, &r) || !wft3d_hex(s + 3, 2, &g) || !wft3d_hex(s + 5, 2, &b)) return false;
            if (len == 8 && !wft3d_hex(s + 7, 2, &a)) return false;
        } else return false;
        rgba[0] = r / 255.0f; rgba[1] = g / 255.0f; rgba[2] = b / 255.0f; rgba[3] = a / 255.0f;
        return true;
    }

    if (strncmp(s, "rgb", 3) == 0) {
        const char *p = strchr(s, '(');
        float r, g, b, a = 1.0f;
        if (p && sscanf(p, "(%f,%f,%f,%f", &r, &g, &b, &a) >= 3) {
            rgba[0] = r / 255.0f; rgba[1] = g / 255.0f; rgba[2] = b / 255.0f; rgba[3] = a;
            return true;
        }
        return false;
    }

    static const struct { const char *n; float c[4]; } names[] = {
        { "transparent", {0, 0, 0, 0} }, { "white", {1, 1, 1, 1} }, { "black", {0, 0, 0, 1} },
        { "red", {1, 0, 0, 1} }, { "green", {0, 0.5f, 0, 1} }, { "blue", {0, 0, 1, 1} },
        { "gray", {0.5f, 0.5f, 0.5f, 1} }, { "grey", {0.5f, 0.5f, 0.5f, 1} },
    };
    for (size_t i = 0; i < sizeof(names) / sizeof(names[0]); i++)
        if (strcmp(s, names[i].n) == 0) { memcpy(rgba, names[i].c, sizeof(float) * 4); return true; }
    return false;
}

/* ===================================================================
Tipos 3D
=================================================================== */
static bool wft3d_is_3d(WfElemType t) {
    return t == WF_ELEM_BODY3D || t == WF_ELEM_MESH || t == WF_ELEM_LIGHT3D ||
           t == WF_ELEM_CAMERA3D || t == WF_ELEM_MATERIAL3D;
}

static const char *wft3d_tag(WfElemType t) {
    switch (t) {
        case WF_ELEM_BODY3D:     return "body3d";
        case WF_ELEM_MESH:       return "mesh";
        case WF_ELEM_LIGHT3D:    return "light3d";
        case WF_ELEM_CAMERA3D:   return "camera3d";
        case WF_ELEM_MATERIAL3D: return "material3d";
        default:                 return "unknown";
    }
}

/* ===================================================================
Coleta da árvore 3D em array plano (pai sempre antes dos filhos)
=================================================================== */
typedef struct {
    const WfElementBase *e;
    int         parent;       /* índice do pai 3D; -1 = nenhum */
    int         scene;        /* índice do body3d ancestral; -1 = nenhum */
    int         layer;        /* camada efetiva */
    char        id[64];
    const char *tag;
} Wft3dNode;

typedef struct {
    const wfWindow *win;
    Wft3dNode *n;
    int        count;
    bool       overflow;
} Wft3dTree;

static void wft3d_collect(Wft3dTree *t, const WfElementBase *e, int parent, int scene,
                          int from_layer, int depth, bool verbose) {
    if (!e) return;
    if (!wft3d_is_3d(e->type)) {
        wft3d_warnf(verbose, "elemento 2D '%s' dentro de elemento 3D ignorado (use WolfTranslate.h)",
                    e->html.id[0] ? e->html.id : "?");
        return;
    }
    if (depth > WFT3D_MAX_DEPTH) {
        wft3d_warnf(verbose, "hierarquia 3D acima de %d níveis (ciclo?): '%s' ignorado",
                    WFT3D_MAX_DEPTH, e->html.id[0] ? e->html.id : "?");
        return;
    }
    if (t->count >= WFT3D_MAX_NODES) { t->overflow = true; return; }

    int idx = t->count++;
    Wft3dNode *nd = &t->n[idx];
    memset(nd, 0, sizeof(*nd));
    nd->e      = e;
    nd->parent = parent;
    nd->scene  = scene;
    nd->tag    = wft3d_tag(e->type);

    if (e->html.id[0]) wft3d_copy(nd->id, sizeof(nd->id), e->html.id);
    else               snprintf(nd->id, sizeof(nd->id), "%s_%d", nd->tag, idx + 1);

    int layer = from_layer > 0 ? from_layer : e->layer;
    if (layer < 1)   layer = 1;
    if (layer > 200) layer = 200;
    nd->layer = layer;

    int child_scene = (e->type == WF_ELEM_BODY3D) ? idx : scene;
    for (int i = 0; i < e->child_count && i < WF_MAX_CHILDREN; i++)
        wft3d_collect(t, e->children[i], idx, child_scene, from_layer, depth + 1, verbose);
}

/* Verificações da cena inteira (uma vez só, quando verbose) */
static void wft3d_check(const Wft3dTree *t, bool verbose) {
    if (!verbose || t->count == 0) return;      /* sem 3D, nada a avisar */

    int cams = 0;
    for (int i = 0; i < t->count; i++) if (t->n[i].e->type == WF_ELEM_CAMERA3D) cams++;

    if (t->overflow)
        wft3d_warnf(true, "mais de %d elementos 3D: o excedente foi ignorado", WFT3D_MAX_NODES);
    if (!t->win->active_3d)
        wft3d_warnf(true, "active_3d=false: a engine esconde as camadas 1..150 (ative o 3D para ver a cena)");
    if (t->win->body3d && cams == 0 && !t->win->body3d->scene_file[0])
        wft3d_warnf(true, "cena sem camera3d: valerão camera_pos/camera_rot do body3d");
    if (cams > 1)
        wft3d_warnf(true, "%d câmeras: só a primeira fica active=true", cams);

    for (int i = 0; i < t->count; i++) {
        const Wft3dNode *a = &t->n[i];
        for (int j = 0; j < i; j++)
            if (strcmp(a->id, t->n[j].id) == 0) {
                wft3d_warnf(true, "id duplicado '%s' (a referência por id fica ambígua)", a->id);
                break;
            }
        if (a->e->type == WF_ELEM_MESH) {
            const WfMesh *m = (const WfMesh *)a->e;
            if (!m->mesh_file[0])
                wft3d_warnf(true, "mesh '%s' sem mesh_file", a->id);
            if (m->material_name[0]) {
                bool found = false;
                for (int k = 0; k < t->count && !found; k++)
                    found = t->n[k].e->type == WF_ELEM_MATERIAL3D &&
                            strcmp(t->n[k].id, m->material_name) == 0;
                if (!found)
                    wft3d_warnf(true, "mesh '%s' usa material '%s' que não existe na cena", a->id, m->material_name);
            }
        }
    }
}

static Wft3dTree *wft3d_build(const wfWindow *win, bool verbose) {
    Wft3dTree *t = (Wft3dTree *)calloc(1, sizeof(Wft3dTree));
    if (!t) return NULL;
    t->n = (Wft3dNode *)calloc(WFT3D_MAX_NODES, sizeof(Wft3dNode));
    if (!t->n) { free(t); return NULL; }
    t->win = win;

    if (win->body3d) wft3d_collect(t, &win->body3d->base, -1, -1, 0, 0, verbose);

    int nl = win->layer_count;
    if (nl < 0) nl = 0;
    if (nl > WF_MAX_LAYERS) nl = WF_MAX_LAYERS;
    for (int i = 0; i < nl; i++) {
        const WFLayer *l = win->layers[i];
        if (!l || l->base.child_count <= 0) continue;
        int num = l->layer_number;
        if (num < 1 || num > 200) {
            wft3d_warnf(verbose, "camada %d fora de 1..200: filhos 3D ignorados", num);
            continue;
        }
        int before = t->count;
        for (int c = 0; c < l->base.child_count && c < WF_MAX_CHILDREN; c++)
            wft3d_collect(t, l->base.children[c], -1, -1, num, 0, verbose);
        if (t->count > before && num >= 151)
            wft3d_warnf(verbose, "camada %d é 2D (151..200): seus elementos 3D fogem da faixa 3D (1..150)", num);
    }

    wft3d_check(t, verbose);
    return t;
}

static void wft3d_free(Wft3dTree *t) {
    if (!t) return;
    free(t->n);
    free(t);
}

/* ===================================================================
Escrita — FrontEnd_Vulkan3D.txt
=================================================================== */
static void wft3d_vec3(FILE *fp, const char *key, const float v[3]) {
    fprintf(fp, "%s=%.4f,%.4f,%.4f\n", key,
            wft3d_f(v[0], 0.0f), wft3d_f(v[1], 0.0f), wft3d_f(v[2], 0.0f));
}

static void wft3d_write_node(const Wft3dTree *t, int i, FILE *fp, int *camera_seen, bool verbose) {
    const Wft3dNode *nd = &t->n[i];
    const WfElementBase *e = nd->e;

    fprintf(fp, "\n[ELEMENT_%d]\n", i);
    fprintf(fp, "tag=%s\n", nd->tag);
    fprintf(fp, "id=%s\n", nd->id);
    fprintf(fp, "layer=%d\n", nd->layer);
    if (nd->parent >= 0) fprintf(fp, "parent=%s\n", t->n[nd->parent].id);
    if (nd->scene  >= 0) fprintf(fp, "scene=%s\n",  t->n[nd->scene].id);

    switch (e->type) {
        case WF_ELEM_BODY3D: {
            const WFBody3D *b = (const WFBody3D *)e;
            char sid[WF_MAX_ID];
            wft3d_copy(sid, sizeof(sid), b->scene_id[0] ? b->scene_id : nd->id);
            fprintf(fp, "scene_id=%s\n", sid);
            if (b->scene_file[0]) {
                char asset[WF_MAX_TEXT];
                wft3d_copy(asset, sizeof(asset), b->scene_file);
                fprintf(fp, "asset_format=gltf2\nasset_file=%s\n", asset);
            }
            wft3d_vec3(fp, "camera_pos", b->camera_pos);
            wft3d_vec3(fp, "camera_rot", b->camera_rot);
            fprintf(fp, "ambient_rgba=%.4f,%.4f,%.4f,%.4f\n",
                    wft3d_f(b->ambient_light[0], 0), wft3d_f(b->ambient_light[1], 0),
                    wft3d_f(b->ambient_light[2], 0), wft3d_f(b->ambient_light[3], 1));
            float clear[4];
            if (wft3d_color(e->style.backgroundColor, clear))
                fprintf(fp, "clear_rgba=%.4f,%.4f,%.4f,%.4f\n", clear[0], clear[1], clear[2], clear[3]);
            break;
        }
        case WF_ELEM_CAMERA3D: {
            const WfCamera3D *c = (const WfCamera3D *)e;
            bool ortho = c->camera_type == WF_CAMERA_ORTHOGRAPHIC;
            float fov = wft3d_f(c->fov, 0.0f), nr = wft3d_f(c->near_plane, 0.0f);
            float fr = wft3d_f(c->far_plane, 0.0f), os = wft3d_f(c->ortho_size, 0.0f);

            /* 0 = não definido → padrão silencioso; negativo/absurdo → aviso */
            if (fov == 0.0f) fov = 60.0f;
            else if (fov < 0.0f || fov >= 180.0f) {
                wft3d_warnf(verbose, "camera '%s': fov=%.2f inválido (0..180), usando 60", nd->id, fov);
                fov = 60.0f;
            }
            if (nr == 0.0f) nr = 0.1f;
            else if (nr < 0.0f) {
                wft3d_warnf(verbose, "camera '%s': near=%.4f inválido (>0), usando 0.1", nd->id, nr);
                nr = 0.1f;
            }
            if (fr == 0.0f) fr = nr + 1000.0f;
            else if (fr <= nr) {
                wft3d_warnf(verbose, "camera '%s': far=%.2f <= near=%.2f, usando near+1000", nd->id, fr, nr);
                fr = nr + 1000.0f;
            }
            if (os == 0.0f) os = 10.0f;
            else if (os < 0.0f) {
                wft3d_warnf(verbose, "camera '%s': ortho_size=%.2f inválido, usando 10", nd->id, os);
                os = 10.0f;
            }

            fprintf(fp, "type=%s\n", ortho ? "orthographic" : "perspective");
            wft3d_vec3(fp, "position", c->position);
            wft3d_vec3(fp, "rotation", c->rotation);
            fprintf(fp, "fov=%.4f\nnear=%.4f\nfar=%.4f\northo_size=%.4f\n", fov, nr, fr, os);
            fprintf(fp, "active=%s\n", (*camera_seen)++ == 0 ? "true" : "false");
            break;
        }
        case WF_ELEM_LIGHT3D: {
            const WfLight3D *l = (const WfLight3D *)e;
            static const char *types[] = { "point", "directional", "spot", "area" };
            int lt = (int)l->light_type;
            if (lt < 0 || lt > 3) lt = 0;
            bool needs_dir = (lt == 1 || lt == 2);
            bool has_range = (lt == 0 || lt == 2);

            float dir[3] = { wft3d_f(l->direction[0], 0), wft3d_f(l->direction[1], 0), wft3d_f(l->direction[2], 0) };
            if (needs_dir && dir[0] * dir[0] + dir[1] * dir[1] + dir[2] * dir[2] == 0.0f)
                dir[1] = -1.0f;                                  /* não definida → para baixo */

            float col[4] = { wft3d_f(l->color[0], 0), wft3d_f(l->color[1], 0), wft3d_f(l->color[2], 0), wft3d_f(l->color[3], 0) };
            if (col[0] == 0.0f && col[1] == 0.0f && col[2] == 0.0f && col[3] == 0.0f)
                col[0] = col[1] = col[2] = col[3] = 1.0f;        /* não definida → branco */

            float range = wft3d_f(l->range, 0.0f);
            if (has_range && range == 0.0f) range = 10.0f;       /* não definido */
            else if (has_range && range < 0.0f) {
                wft3d_warnf(verbose, "light3d '%s': range=%.2f inválido, usando 10", nd->id, range);
                range = 10.0f;
            }

            float spot = wft3d_f(l->spot_angle, 0.0f);
            if (lt == 2 && spot == 0.0f) spot = 45.0f;           /* não definido */
            else if (lt == 2 && (spot < 0.0f || spot > 180.0f)) {
                wft3d_warnf(verbose, "light3d '%s': spot_angle=%.2f inválido (0..180], usando 45", nd->id, spot);
                spot = 45.0f;
            }

            fprintf(fp, "type=%s\n", types[lt]);
            wft3d_vec3(fp, "position", l->position);
            fprintf(fp, "direction=%.4f,%.4f,%.4f\n", dir[0], dir[1], dir[2]);
            fprintf(fp, "color_rgba=%.4f,%.4f,%.4f,%.4f\n", col[0], col[1], col[2], col[3]);
            fprintf(fp, "range=%.4f\nspot_angle=%.4f\ncast_shadows=%s\n", range, spot,
                    l->cast_shadows ? "true" : "false");
            break;
        }
        case WF_ELEM_MATERIAL3D: {
            const WfMaterial3D *m = (const WfMaterial3D *)e;
            static const char *types[] = { "standard", "pbr", "unlit", "toon" };
            int mt = (int)m->material_type;
            if (mt < 0 || mt > 3) mt = 0;

            float met = wft3d_f(m->metallic, 0.0f), rou = wft3d_f(m->roughness, 0.5f), opa = wft3d_f(m->opacity, 1.0f);
            if (opa == 0.0f) opa = 1.0f;     /* 0 = não definido (use 0.001 para quase invisível) */
            if (met < 0.0f || met > 1.0f) { wft3d_warnf(verbose, "material '%s': metallic fora de 0..1, limitado", nd->id); met = met < 0.0f ? 0.0f : 1.0f; }
            if (rou < 0.0f || rou > 1.0f) { wft3d_warnf(verbose, "material '%s': roughness fora de 0..1, limitado", nd->id); rou = rou < 0.0f ? 0.0f : 1.0f; }
            if (opa < 0.0f || opa > 1.0f) { wft3d_warnf(verbose, "material '%s': opacity fora de 0..1, limitado", nd->id); opa = opa < 0.0f ? 0.0f : 1.0f; }

            fprintf(fp, "type=%s\n", types[mt]);
            char tex[WF_MAX_TEXT];
            if (m->albedo_texture[0])    { wft3d_copy(tex, sizeof(tex), m->albedo_texture);    fprintf(fp, "albedo_texture=%s\n", tex); }
            if (m->normal_texture[0])    { wft3d_copy(tex, sizeof(tex), m->normal_texture);    fprintf(fp, "normal_texture=%s\n", tex); }
            if (m->metallic_texture[0])  { wft3d_copy(tex, sizeof(tex), m->metallic_texture);  fprintf(fp, "metallic_texture=%s\n", tex); }
            if (m->roughness_texture[0]) { wft3d_copy(tex, sizeof(tex), m->roughness_texture); fprintf(fp, "roughness_texture=%s\n", tex); }
            fprintf(fp, "metallic=%.4f\nroughness=%.4f\nopacity=%.4f\n", met, rou, opa);
            break;
        }
        case WF_ELEM_MESH: {
            const WfMesh *m = (const WfMesh *)e;
            float sc[3] = { wft3d_f(m->scale[0], 0), wft3d_f(m->scale[1], 0), wft3d_f(m->scale[2], 0) };
            if (sc[0] == 0.0f && sc[1] == 0.0f && sc[2] == 0.0f) {
                sc[0] = sc[1] = sc[2] = 1.0f;                     /* não definida */
            } else if (sc[0] == 0.0f || sc[1] == 0.0f || sc[2] == 0.0f) {
                wft3d_warnf(verbose, "mesh '%s': scale com componente 0 (a malha fica achatada/invisível)", nd->id);
            }
            char buf[WF_MAX_TEXT];
            wft3d_copy(buf, sizeof(buf), m->mesh_file);
            fprintf(fp, "mesh_file=%s\n", buf);
            wft3d_vec3(fp, "position", m->position);
            wft3d_vec3(fp, "rotation", m->rotation);
            fprintf(fp, "scale=%.4f,%.4f,%.4f\n", sc[0], sc[1], sc[2]);
            if (m->material_name[0]) {
                wft3d_copy(buf, sizeof(buf), m->material_name);
                fprintf(fp, "material=%s\n", buf);
            }
            break;
        }
        default: break;
    }
}

static const char *wft3d_policy_name(WfPolicy3D p) {
    switch (p) {
        case WF_3D_FLAT:  return "flat";
        case WF_3D_MIXED: return "mixed";
        case WF_3D_FULL:  return "full";
        default:          return "unknown";
    }
}

static bool wft3d_write_vulkan_tree(const Wft3dTree *t, const char *output_dir, bool verbose) {
    char filepath[512];
    snprintf(filepath, sizeof(filepath), "%s/FrontEnd_Vulkan3D.txt", output_dir);
    FILE *fp = fopen(filepath, "w");
    if (!fp) {
        wft3d_log_error("wft3d_write_vulkan", "não pode abrir arquivo (o diretório existe?)");
        return false;
    }
    wft3d_log_info("wft3d_write_vulkan", filepath);

    const wfWindow *win = t->win;
    char title[WF_MAX_TEXT];
    wft3d_copy(title, sizeof(title), win->title);
    fprintf(fp, "# FrontEnd_Vulkan3D.txt — Gerado pelo WolfTranslate3D\n");
    fprintf(fp, "# Data: %s\n", wft3d_get_date());
    fprintf(fp, "# Janela: %s (%dx%d) — %d elementos 3D\n", title, win->width, win->height, t->count);
    fprintf(fp, "\n[WINDOW]\n");
    fprintf(fp, "title=%s\nwidth=%d\nheight=%d\n", title, win->width, win->height);
    fprintf(fp, "active_3d=%s\npolicy_3d=%s\n", win->active_3d ? "true" : "false",
            wft3d_policy_name(win->policy_3d));

    int camera_seen = 0;
    for (int i = 0; i < t->count; i++) wft3d_write_node(t, i, fp, &camera_seen, verbose);

    fclose(fp);
    wft3d_log_info("wft3d_write_vulkan", "arquivo gerado com sucesso");
    return true;
}

/* ===================================================================
Escrita — FrontEnd_Wayland3D.txt
=================================================================== */
static bool wft3d_write_wayland_tree(const Wft3dTree *t, const char *output_dir) {
    char filepath[512];
    snprintf(filepath, sizeof(filepath), "%s/FrontEnd_Wayland3D.txt", output_dir);
    FILE *fp = fopen(filepath, "w");
    if (!fp) {
        wft3d_log_error("wft3d_write_wayland", "não pode abrir arquivo (o diretório existe?)");
        return false;
    }
    wft3d_log_info("wft3d_write_wayland", filepath);

    fprintf(fp, "# FrontEnd_Wayland3D.txt — Gerado pelo WolfTranslate3D\n");
    fprintf(fp, "# Data: %s\n\n[EVENTS]\n", wft3d_get_date());

    char cb[WF_MAX_TEXT];
#define WFT3D_EV(name, field) do { \
        if (e->script.field[0]) { \
            wft3d_copy(cb, sizeof(cb), e->script.field); \
            fprintf(fp, "%s." name "=%s\n", nd->id, cb); \
        } \
    } while (0)

    for (int i = 0; i < t->count; i++) {
        const Wft3dNode *nd = &t->n[i];
        const WfElementBase *e = nd->e;
        WFT3D_EV("onclick",      onclick);      WFT3D_EV("ondblclick",   ondblclick);
        WFT3D_EV("onmouseenter", onmouseenter); WFT3D_EV("onmouseleave", onmouseleave);
        WFT3D_EV("onkeydown",    onkeydown);    WFT3D_EV("onkeyup",      onkeyup);
        WFT3D_EV("onfocus",      onfocus);      WFT3D_EV("onblur",       onblur);
    }
#undef WFT3D_EV

    fclose(fp);
    wft3d_log_info("wft3d_write_wayland", "arquivo gerado com sucesso");
    return true;
}

/* ===================================================================
API pública
=================================================================== */
bool wft3d_write_vulkan(const wfWindow *win, const char *output_dir) {
    if (!win || !output_dir) { wft3d_log_error("wft3d_write_vulkan", "ponteiro NULL"); return false; }
    Wft3dTree *t = wft3d_build(win, true);
    if (!t) { wft3d_log_error("wft3d_write_vulkan", "sem memória"); return false; }
    bool ok = true;
    if (t->count == 0) wft3d_log_info("wft3d_write_vulkan", "nenhum elemento 3D — nada gerado");
    else               ok = wft3d_write_vulkan_tree(t, output_dir, true);
    wft3d_free(t);
    return ok;
}

bool wft3d_write_wayland(const wfWindow *win, const char *output_dir) {
    if (!win || !output_dir) { wft3d_log_error("wft3d_write_wayland", "ponteiro NULL"); return false; }
    Wft3dTree *t = wft3d_build(win, false);
    if (!t) { wft3d_log_error("wft3d_write_wayland", "sem memória"); return false; }
    bool ok = true;
    if (t->count == 0) wft3d_log_info("wft3d_write_wayland", "nenhum elemento 3D — nada gerado");
    else               ok = wft3d_write_wayland_tree(t, output_dir);
    wft3d_free(t);
    return ok;
}

bool wft3d_translate(const wfWindow *win, const char *output_dir) {
    if (!win || !output_dir) { wft3d_log_error("wft3d_translate", "ponteiro NULL"); return false; }
    wft3d_log_info("wft3d_translate", "iniciando tradução 3D");

    Wft3dTree *t = wft3d_build(win, true);        /* uma única passada: avisos não duplicam */
    if (!t) { wft3d_log_error("wft3d_translate", "sem memória"); return false; }

    if (t->count == 0) {
        wft3d_log_info("wft3d_translate", "nenhum elemento 3D — nada gerado");
        wft3d_free(t);
        return true;
    }

    bool ok = true;
    if (!wft3d_write_vulkan_tree(t, output_dir, true))  ok = false;
    if (!wft3d_write_wayland_tree(t, output_dir))       ok = false;

    wft3d_log_info("wft3d_translate", ok ? "tradução 3D concluída com sucesso"
                                         : "tradução 3D concluída com alguns erros");
    wft3d_free(t);
    return ok;
}

#ifdef __cplusplus
}
#endif

#endif /* WOLFTRANSLATE3D_IMPLEMENTATION_DONE */
#endif /* WOLFTRANSLATE3D_IMPLEMENTATION */
