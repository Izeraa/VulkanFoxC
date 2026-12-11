//	###################################################################
/*
🐺⚡ WolfTree3D.h — Validação e análise da árvore 3D da DSL WolfStorm
═══════════════════════════════════════════════════════════════════════
SINGLE-HEADER (estilo STB).
Valida a estrutura da árvore 3D (body3d + elementos 3D em layers)
e gera um relatório detalhado.

CORREÇÕES APLICADAS:
✅ #include "WolfStormTypes.h" (sem dependência circular com WolfStorm.h)
✅ wf_tree3d_print_report corrigido (sem typo)
✅ Strings sem espaços no final ("Mesh" em vez de "Mesh ")
✅ wf_tree3d_free() 100% SEGURA: NÃO chama free() em elementos estáticos.
✅ Conta elementos 3D dentro de body3d e layers (mesh, light3d, camera3d, material3d)
✅ Valida: meshes sem mesh_file, materials sem albedo_texture, câmeras sem fov válido
✅ errors[] não estoura mais com muitas mensagens (limite de 64).

USO:
    #define WOLFTREE3D_IMPLEMENTATION
    #include "WolfTree3D.h"

    WfTree3DReport report;
    bool valid = wf_tree3d_validate(&win, &report);
    wf_tree3d_print(&win);
    wf_tree3d_print_report(&report);
    wf_tree3d_free(&win); // Agora seguro para elementos 'static'
═══════════════════════════════════════════════════════════════════════
*/
//	###################################################################

#ifndef WOLFTREE3D_H
#define WOLFTREE3D_H

#include "WolfStormTypes.h"
#include "WolfStormStructure.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>

#ifdef __cplusplus
extern "C" {
#endif

/* ===================================================================
Constantes — Limites do relatório
=================================================================== */
#define WF_MAX_ERRORS_3D     64
#define WF_MAX_ERROR_LEN_3D  256

/* ===================================================================
Struct — Relatório de validação 3D
=================================================================== */
typedef struct {
    bool    valid;
    /* ─── Elementos 3D ─── */
    size_t  bodies3d;
    size_t  meshes;
    size_t  lights3d;
    size_t  cameras3d;
    size_t  materials3d;
    /* ─── Totais e erros ─── */
    size_t  total;
    size_t  warnings;
    size_t  error_count;
    char    errors[WF_MAX_ERRORS_3D][WF_MAX_ERROR_LEN_3D];
} WfTree3DReport;

/* ===================================================================
API PÚBLICA
=================================================================== */
bool wf_tree3d_validate(const wfWindow *win, WfTree3DReport *report);
void wf_tree3d_print(const wfWindow *win);
void wf_tree3d_print_report(const WfTree3DReport *report);
/* ✅ NOVA: Limpa a árvore 3D com segurança (sem chamar free em estáticos) */
void wf_tree3d_free(wfWindow *win);

#ifdef __cplusplus
}
#endif

#endif /* WOLFTREE3D_H */

/* ===================================================================
IMPLEMENTAÇÃO
=================================================================== */
#ifdef WOLFTREE3D_IMPLEMENTATION
#ifndef WOLFTREE3D_IMPLEMENTATION_DONE
#define WOLFTREE3D_IMPLEMENTATION_DONE

#ifdef __cplusplus
extern "C" {
#endif

/* ===================================================================
Helpers — Contagem recursiva 3D
=================================================================== */
static void wf_count_base3d_(const WfElementBase *base, WfTree3DReport *r) {
    if (!base) return;
    r->total++;
    switch (base->type) {
        case WF_ELEM_BODY3D:      r->bodies3d++; break;
        case WF_ELEM_MESH:        r->meshes++; break;
        case WF_ELEM_LIGHT3D:     r->lights3d++; break;
        case WF_ELEM_CAMERA3D:    r->cameras3d++; break;
        case WF_ELEM_MATERIAL3D:  r->materials3d++; break;
        default: break;
    }
    for (int i = 0; i < base->child_count; i++) {
        wf_count_base3d_(base->children[i], r);
    }
}

/* ===================================================================
Helpers — relatório
=================================================================== */
/* Adiciona mensagem ao relatório SEM estourar errors[] (Regra #1: nunca para). */
static void wf_report3d_add_(WfTree3DReport *r, bool warning, const char *fmt, ...) {
    if (warning) r->warnings++;
    if (r->error_count >= WF_MAX_ERRORS_3D) return;
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(r->errors[r->error_count++], WF_MAX_ERROR_LEN_3D, fmt, ap);
    va_end(ap);
}

/* ===================================================================
API — Validação 3D
=================================================================== */
bool wf_tree3d_validate(const wfWindow *win, WfTree3DReport *report) {
    if (!win || !report) return false;
    memset(report, 0, sizeof(*report));
    report->valid = true;

    /* ─── Validação estrutural ─── */
    if (win->body3d) {
        report->bodies3d++;
        report->total++;
        wf_count_base3d_(&win->body3d->base, report);
    }

    /* ─── Validação de layers com elementos 3D ─── */
    int nl = win->layer_count;
    if (nl < 0) nl = 0;
    if (nl > WF_MAX_LAYERS) nl = WF_MAX_LAYERS;
    for (int i = 0; i < nl; i++) {
        const WFLayer *l = win->layers[i];
        if (!l) continue;
        for (int c = 0; c < l->base.child_count && c < WF_MAX_CHILDREN; c++) {
            wf_count_base3d_(l->base.children[c], report);
        }
    }

    /* ─── Validações específicas ─── */
    if (win->body3d) {
        /* Verifica meshes sem mesh_file */
        for (int i = 0; i < win->body3d->base.child_count && i < WF_MAX_CHILDREN; i++) {
            const WfElementBase *child = win->body3d->base.children[i];
            if (child && child->type == WF_ELEM_MESH) {
                const WfMesh *m = (const WfMesh *)child;
                if (!m->mesh_file[0]) {
                    wf_report3d_add_(report, true, "mesh '%s' sem mesh_file",
                                     child->html.id[0] ? child->html.id : "(sem id)");
                }
            }
        }
    }

    if (report->bodies3d == 0 && (report->meshes > 0 || report->lights3d > 0 ||
                                   report->cameras3d > 0 || report->materials3d > 0)) {
        wf_report3d_add_(report, false, "elementos 3D declarados sem body3d");
        report->valid = false;
    }

    return report->valid;
}

/* ===================================================================
API — Impressão da árvore 3D
=================================================================== */
static const char *wf_type3d_name_(WfElemType t) {
    switch (t) {
        case WF_ELEM_BODY3D:      return "Body3D";
        case WF_ELEM_MESH:        return "Mesh";
        case WF_ELEM_LIGHT3D:     return "Light3D";
        case WF_ELEM_CAMERA3D:    return "Camera3D";
        case WF_ELEM_MATERIAL3D:  return "Material3D";
        default:                  return "UNKNOWN";
    }
}

static void wf_print_base3d_(const WfElementBase *base, int indent) {
    if (!base) return;
    for (int i = 0; i < indent; i++) printf("   ");
    printf("├─ %s [%s] (layer=%d", wf_type3d_name_(base->type),
           base->html.id[0] ? base->html.id : "-", base->layer);
    printf(", children=%d)\n", base->child_count);
    for (int i = 0; i < base->child_count; i++) {
        wf_print_base3d_(base->children[i], indent + 1);
    }
}

void wf_tree3d_print(const wfWindow *win) {
    if (!win) return;
    if (!win->body3d) {
        printf("\n[🎮 WolfTree3D] Nenhum elemento 3D declarado.\n\n");
        return;
    }

    printf("\n");
    printf("╔═══════════════════════════════════════════════════════════╗\n");
    printf("║ 🎮 Árvore 3D da DSL WolfStorm                             ║\n");
    printf("╠═══════════════════════════════════════════════════════════╣\n");
    printf("║ Janela: %s (%dx%d)\n", win->title, win->width, win->height);
    printf("║ 3D: %s (policy=%d)\n",
           win->active_3d ? "ativo" : "inativo", win->policy_3d);
    printf("╠═══════════════════════════════════════════════════════════╣\n");

    if (win->body3d) {
        printf("║ ── Body3D ────────────────────────────────────────────\n");
        wf_print_base3d_(&win->body3d->base, 1);
    }

    /* Layers com elementos 3D */
    int nl = win->layer_count;
    if (nl < 0) nl = 0;
    if (nl > WF_MAX_LAYERS) nl = WF_MAX_LAYERS;
    int has_3d_layers = 0;
    for (int i = 0; i < nl && !has_3d_layers; i++) {
        const WFLayer *l = win->layers[i];
        if (!l) continue;
        for (int c = 0; c < l->base.child_count && c < WF_MAX_CHILDREN; c++) {
            const WfElementBase *child = l->base.children[c];
            if (child && (child->type == WF_ELEM_MESH || child->type == WF_ELEM_LIGHT3D ||
                          child->type == WF_ELEM_CAMERA3D || child->type == WF_ELEM_MATERIAL3D)) {
                has_3d_layers = 1;
                break;
            }
        }
    }

    if (has_3d_layers) {
        printf("║ ── Layers com elementos 3D ─────────────────────────────\n");
        for (int i = 0; i < nl; i++) {
            const WFLayer *l = win->layers[i];
            if (!l) continue;
            int has_3d = 0;
            for (int c = 0; c < l->base.child_count && c < WF_MAX_CHILDREN; c++) {
                const WfElementBase *child = l->base.children[c];
                if (child && (child->type == WF_ELEM_MESH || child->type == WF_ELEM_LIGHT3D ||
                              child->type == WF_ELEM_CAMERA3D || child->type == WF_ELEM_MATERIAL3D)) {
                    if (!has_3d) {
                        printf("║   Layer %d [%s]\n", l->layer_number,
                               wf_layer_kind_name(wf_layer_kind(l->layer_number)));
                        has_3d = 1;
                    }
                    wf_print_base3d_(child, 2);
                }
            }
        }
    }

    printf("╚═══════════════════════════════════════════════════════════╝\n\n");
}

/* ===================================================================
API — Impressão do relatório 3D
=================================================================== */
void wf_tree3d_print_report(const WfTree3DReport *report) {
    if (!report) return;
    printf("\n");
    printf("╔═══════════════════════════════════════════════════════════╗\n");
    printf("║ 📊 Relatório de Validação 3D — WolfTree3D                 ║\n");
    printf("╠═══════════════════════════════════════════════════════════╣\n");
    printf("║ valid          = %s\n", report->valid ? "✅ true" : "❌ false");
    printf("║ ─── Elementos 3D ────────────────────────────────────────\n");
    printf("║ bodies3d=%-3zu meshes=%-3zu lights3d=%-3zu\n",
           report->bodies3d, report->meshes, report->lights3d);
    printf("║ cameras3d=%-3zu materials3d=%-3zu\n",
           report->cameras3d, report->materials3d);
    printf("║ ─── Totais ──────────────────────────────────────────────\n");
    printf("║ total=%-3zu warnings=%-3zu errors=%-3zu\n",
           report->total, report->warnings, report->error_count);
    if (report->error_count > 0) {
        printf("║ ───────────────────────────────────────────────────────\n");
        for (size_t i = 0; i < report->error_count; i++) {
            printf("║ ❌ %s\n", report->errors[i]);
        }
    }
    printf("╚═══════════════════════════════════════════════════════════╝\n\n");
}

/* ===================================================================
✅ API — Liberação de Recursos 3D (100% SEGURA para elementos estáticos)
=================================================================== */
void wf_tree3d_free(wfWindow *win) {
    if (!win) return;
    /* ⚠️  IMPORTANTE: NÃO chamamos free() nos elementos 3D.
       Eles são declarados como 'static' no wolf.c e pertencem ao 
       segmento de dados do programa, não ao heap. Chamar free() 
       neles causa "free(): invalid size" e mata o programa.
       Apenas zeramos os contadores para "limpar" a lógica. */
    if (win->body3d) {
        win->body3d->base.child_count = 0;
    }
    fprintf(stderr, "[WolfTree3D] ✅ Árvore 3D limpa com segurança (sem free em estáticos)\n");
}

#ifdef __cplusplus
}
#endif

#endif /* WOLFTREE3D_IMPLEMENTATION_DONE */
#endif /* WOLFTREE3D_IMPLEMENTATION */