//	###################################################################
/*
🐺⚡ WolfTree.h — Validação e análise da árvore da DSL WolfStorm
═══════════════════════════════════════════════════════════════════════
SINGLE-HEADER (estilo STB).
Valida a estrutura da árvore (wfWindow) e gera um relatório detalhado.

CORREÇÕES APLICADAS:
✅ #include "WolfStormTypes.h" (sem dependência circular com WolfStorm.h)
✅ wf_tree_print_report corrigido (sem typo)
✅ Campos inexistentes removidos (miniapp, lightapp, modal, tooltip, toasts)
✅ Strings sem espaços no final ("Button" em vez de "Button ")
✅ wf_tree_free() 100% SEGURA: NÃO chama free() em elementos estáticos.
✅ CAMADAS (WolfStormStructure.h): wf_tree_print lista o CONTEÚDO de cada
   camada (botões/textos), em ordem crescente de número, com tipo (3D/2D),
   banda semântica e camada efetiva. Camadas são OPCIONAIS: sem nenhuma
   camada declarada nada muda e nada é impresso.
✅ wf_tree_validate conta o conteúdo das camadas (antes só a camada em si)
   e avisa: número fora de 1..210, camada > 200 (a engine não desenha),
   número duplicado, base.layer diferente de layer_number, e conteúdo em
   camada 3D com o 3D inativo (a engine o esconde).
✅ errors[] não estoura mais com muitas mensagens (limite de 64).

USO:
    #define WOLFTREE_IMPLEMENTATION
    #include "WolfTree.h"

    WfTreeReport report;
    bool valid = wf_tree_validate(&win, &report);
    wf_tree_print(&win);
    wf_tree_print_report(&report);
    wf_tree_free(&win); // Agora seguro para elementos 'static'
═══════════════════════════════════════════════════════════════════════
*/
//	###################################################################

#ifndef WOLFTREE_H
#define WOLFTREE_H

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
#define WF_MAX_ERRORS     64
#define WF_MAX_ERROR_LEN  256

/* ===================================================================
Struct — Relatório de validação
=================================================================== */
typedef struct {
    bool    valid;
    /* ─── Elementos base ─── */
    size_t  heads;
    size_t  foots;
    size_t  sidebars_left;
    size_t  sidebars_right;
    size_t  bodies;
    size_t  bodies3d;
    size_t  divs;
    size_t  buttons;
    size_t  texts;
    size_t  messages;
    size_t  dropdowns;
    size_t  hamburgers;
    size_t  dock_areas;
    size_t  dock_panels;
    size_t  special_docks;
    size_t  layers;
    size_t  layers_2d;
    size_t  layers_3d;
    size_t  layers_active;
    size_t  layers_with_content;   /* camadas com ao menos 1 elemento */
    size_t  layer_buttons;         /* botões declarados dentro de camadas */
    size_t  layer_texts;           /* textos declarados dentro de camadas */
    /* ─── Formulários e Interação ─── */
    size_t  inputs;
    size_t  checkboxes;
    size_t  radios;
    size_t  sliders;
    size_t  selects;
    size_t  toggles;
    size_t  progresses;
    size_t  spinners;
    /* ─── Multimídia ─── */
    size_t  images;
    size_t  canvases;
    size_t  videos;
    size_t  audios;
    /* ─── Layout Avançado ─── */
    size_t  grids;
    size_t  flexes;
    size_t  scrolls;
    size_t  tabs;
    size_t  accordions;
    size_t  cards;
    size_t  modals;
    size_t  tooltips;
    size_t  toasts;
    /* ─── Dados e Visualização ─── */
    size_t  tables;
    size_t  lists;
    size_t  treeviews;
    size_t  charts;
    /* ─── Elementos 3D ─── */
    size_t  meshes;
    size_t  lights3d;
    size_t  cameras3d;
    size_t  materials3d;
    /* ─── Programas Leves (futuro) ─── */
    size_t  miniapps;
    size_t  miniapps_active;
    size_t  lightapps;
    size_t  lightapps_active;
    /* ─── Totais e erros ─── */
    size_t  total;
    size_t  warnings;
    size_t  error_count;
    char    errors[WF_MAX_ERRORS][WF_MAX_ERROR_LEN];
} WfTreeReport;

/* ===================================================================
API PÚBLICA
=================================================================== */
bool wf_tree_validate(const wfWindow *win, WfTreeReport *report);
void wf_tree_print(const wfWindow *win);
void wf_tree_print_report(const WfTreeReport *report);
/* ✅ NOVA: Limpa a árvore com segurança (sem chamar free em estáticos) */
void wf_tree_free(wfWindow *win);

#ifdef __cplusplus
}
#endif

#endif /* WOLFTREE_H */

/* ===================================================================
IMPLEMENTAÇÃO
=================================================================== */
#ifdef WOLFTREE_IMPLEMENTATION
#ifndef WOLFTREE_IMPLEMENTATION_DONE
#define WOLFTREE_IMPLEMENTATION_DONE

#ifdef __cplusplus
extern "C" {
#endif

/* ===================================================================
Helpers — Contagem recursiva
=================================================================== */
static void wf_count_base_(const WfElementBase *base, WfTreeReport *r) {
    if (!base) return;
    r->total++;
    switch (base->type) {
        case WF_ELEM_BUTTON:     r->buttons++; break;
        case WF_ELEM_TEXT:        r->texts++; break;
        case WF_ELEM_MESSAGE:     r->messages++; break;
        case WF_ELEM_DIV:         r->divs++; break;
        case WF_ELEM_DROPDOWN:    r->dropdowns++; break;
        case WF_ELEM_SIDEBAR:     r->sidebars_left++; break;
        case WF_ELEM_HAMBURGER:   r->hamburgers++; break;
        case WF_ELEM_DOCK_AREA:   r->dock_areas++; break;
        case WF_ELEM_DOCK_PANEL:  r->dock_panels++; break;
        case WF_ELEM_SPECIAL_DOCK:r->special_docks++; break;
        case WF_ELEM_LAYER:
            r->layers++;
            if (base->layer >= 151 && base->layer <= 200) r->layers_2d++;
            else if (base->layer >= 1 && base->layer <= 150) r->layers_3d++;
            if (base->open) r->layers_active++;
            break;
        case WF_ELEM_HEAD:        r->heads++; break;
        case WF_ELEM_FOOT:        r->foots++; break;
        case WF_ELEM_BODY:        r->bodies++; break;
        case WF_ELEM_BODY3D:      r->bodies3d++; break;
        case WF_ELEM_INPUT:       r->inputs++; break;
        case WF_ELEM_CHECKBOX:    r->checkboxes++; break;
        case WF_ELEM_RADIO:       r->radios++; break;
        case WF_ELEM_SLIDER:      r->sliders++; break;
        case WF_ELEM_SELECT:      r->selects++; break;
        case WF_ELEM_TOGGLE:      r->toggles++; break;
        case WF_ELEM_PROGRESS:    r->progresses++; break;
        case WF_ELEM_SPINNER:     r->spinners++; break;
        case WF_ELEM_IMAGE:       r->images++; break;
        case WF_ELEM_CANVAS:      r->canvases++; break;
        case WF_ELEM_VIDEO:       r->videos++; break;
        case WF_ELEM_AUDIO:       r->audios++; break;
        case WF_ELEM_GRID:        r->grids++; break;
        case WF_ELEM_FLEX:        r->flexes++; break;
        case WF_ELEM_SCROLL:      r->scrolls++; break;
        case WF_ELEM_TABS:        r->tabs++; break;
        case WF_ELEM_ACCORDION:   r->accordions++; break;
        case WF_ELEM_CARD:        r->cards++; break;
        case WF_ELEM_MODAL:       r->modals++; break;
        case WF_ELEM_TOOLTIP:     r->tooltips++; break;
        case WF_ELEM_TOAST:       r->toasts++; break;
        case WF_ELEM_TABLE:       r->tables++; break;
        case WF_ELEM_LIST:        r->lists++; break;
        case WF_ELEM_TREEVIEW:    r->treeviews++; break;
        case WF_ELEM_CHART:       r->charts++; break;
        case WF_ELEM_MESH:        r->meshes++; break;
        case WF_ELEM_LIGHT3D:     r->lights3d++; break;
        case WF_ELEM_CAMERA3D:    r->cameras3d++; break;
        case WF_ELEM_MATERIAL3D:  r->materials3d++; break;
        case WF_ELEM_MINIAPP:
            r->miniapps++;
            if (base->open) r->miniapps_active++;
            break;
        case WF_ELEM_LIGHTAPP:
            r->lightapps++;
            if (base->open) r->lightapps_active++;
            break;
        default: break;
    }
    for (int i = 0; i < base->child_count; i++) {
        wf_count_base_(base->children[i], r);
    }
}

/* ===================================================================
Helpers — relatório e camadas
=================================================================== */
/* Adiciona mensagem ao relatório SEM estourar errors[] (Regra #1: nunca para). */
static void wf_report_add_(WfTreeReport *r, bool warning, const char *fmt, ...) {
    if (warning) r->warnings++;
    if (r->error_count >= WF_MAX_ERRORS) return;
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(r->errors[r->error_count++], WF_MAX_ERROR_LEN, fmt, ap);
    va_end(ap);
}

/* layer_count protegido contra valor corrompido */
static int wf_layers_n_(const wfWindow *win) {
    int n = win->layer_count;
    if (n < 0) n = 0;
    if (n > WF_MAX_LAYERS) n = WF_MAX_LAYERS;
    return n;
}

/* Conta botões e textos NÃO nulos de uma camada */
static void wf_layer_content_(const WFLayer *l, int *nb, int *nt) {
    int b = 0, t = 0;
    int mb = l->button_count < WF_MAX_ITEMS ? l->button_count : WF_MAX_ITEMS;
    int mt = l->text_count   < WF_MAX_ITEMS ? l->text_count   : WF_MAX_ITEMS;
    for (int i = 0; i < mb; i++) if (l->buttons[i]) b++;
    for (int i = 0; i < mt; i++) if (l->texts[i])   t++;
    *nb = b;
    *nt = t;
}

/* Contagem + validação das camadas (opcionais: sem camadas, não faz nada) */
static void wf_validate_layers_(const wfWindow *win, WfTreeReport *r) {
    int n = wf_layers_n_(win);
    for (int i = 0; i < n; i++) {
        const WFLayer *l = win->layers[i];
        if (!l) continue;

        wf_count_base_(&l->base, r);                 /* a camada em si (como antes) */
        int nb, nt;
        wf_layer_content_(l, &nb, &nt);
        r->layer_buttons += (size_t)nb;
        r->layer_texts   += (size_t)nt;
        r->buttons       += (size_t)nb;
        r->texts         += (size_t)nt;
        r->total         += (size_t)(nb + nt);
        if (nb + nt > 0) r->layers_with_content++;

        int num = l->layer_number;
        if (!wf_layer_is_valid(num)) {
            wf_report_add_(r, true, "camada %d fora de 1..%d (ignorada na validacao)", num, WF_LAYER_MAX);
            continue;
        }
        if (num > WF_LAYER_2D_MAX)
            wf_report_add_(r, true, "camada %d (%s) nao e desenhada pela engine (limite %d)",
                           num, wf_layer_kind_name(wf_layer_kind(num)), WF_LAYER_2D_MAX);
        for (int j = 0; j < i; j++)
            if (win->layers[j] && win->layers[j]->layer_number == num) {
                wf_report_add_(r, true, "camada %d registrada mais de uma vez", num);
                break;
            }
        if (l->base.layer != num)
            wf_report_add_(r, true, "camada %d: base.layer=%d diferente de layer_number", num, l->base.layer);
        if (num <= WF_LAYER_3D_MAX && !win->active_3d && (nb + nt) > 0)
            wf_report_add_(r, true, "camada 3D %d tem %d elemento(s) mas o 3D esta inativo (a engine os esconde)",
                           num, nb + nt);
    }
}

/* ===================================================================
API — Validação
=================================================================== */
bool wf_tree_validate(const wfWindow *win, WfTreeReport *report) {
    if (!win || !report) return false;
    memset(report, 0, sizeof(*report));
    report->valid = true;

    /* ─── Validação estrutural ─── */
    if (!win->head && !win->body) {
        report->valid = false;
        wf_report_add_(report, false, "janela sem head nem body");
    }
    if (win->head && win->head->height < 20) {
        wf_report_add_(report, true, "head muito baixa (%d < 20)", win->head->height);
    }
    if (win->sidebarLeft && win->sidebarLeft->width < 50) {
        wf_report_add_(report, true, "sidebar esquerda muito estreita (%d < 50)", win->sidebarLeft->width);
    }
    if (win->width < 320 || win->height < 240) {
        wf_report_add_(report, true, "janela muito pequena (%dx%d < 320x240)", win->width, win->height);
    }

    /* ─── Contagem — head ─── */
    if (win->head) {
        report->heads++;
        for (int i = 0; i < win->head->button_count; i++)
            if (win->head->buttons[i]) { report->buttons++; report->total++; }
        for (int i = 0; i < win->head->text_count; i++)
            if (win->head->texts[i]) { report->texts++; report->total++; }
    }

    /* ─── Contagem — foot ─── */
    if (win->foot) {
        report->foots++;
        for (int i = 0; i < win->foot->button_count; i++)
            if (win->foot->buttons[i]) { report->buttons++; report->total++; }
        for (int i = 0; i < win->foot->text_count; i++)
            if (win->foot->texts[i]) { report->texts++; report->total++; }
    }

    /* ─── Contagem — body ─── */
    if (win->body) {
        report->bodies++;
        for (int i = 0; i < win->body->button_count; i++)
            if (win->body->buttons[i]) { report->buttons++; report->total++; }
        for (int i = 0; i < win->body->text_count; i++)
            if (win->body->texts[i]) { report->texts++; report->total++; }
        for (int i = 0; i < win->body->message_count; i++)
            if (win->body->messages[i]) { report->messages++; report->total++; }
        for (int i = 0; i < win->body->div_count; i++)
            if (win->body->divs[i]) wf_count_base_(&win->body->divs[i]->base, report);
    }

    if (win->body3d) { report->bodies3d++; report->total++; }

    if (win->sidebarLeft) {
        report->sidebars_left++;
        for (int i = 0; i < win->sidebarLeft->button_count; i++)
            if (win->sidebarLeft->buttons[i]) { report->buttons++; report->total++; }
    }
    if (win->sidebarRight) {
        report->sidebars_right++;
        for (int i = 0; i < win->sidebarRight->button_count; i++)
            if (win->sidebarRight->buttons[i]) { report->buttons++; report->total++; }
    }
    if (win->dropdownDown) {
        report->dropdowns++;
        for (int i = 0; i < win->dropdownDown->item_count; i++)
            if (win->dropdownDown->items[i]) { report->buttons++; report->total++; }
    }
    if (win->hamburgerLeft) {
        report->hamburgers++;
        for (int i = 0; i < win->hamburgerLeft->button_count; i++)
            if (win->hamburgerLeft->buttons[i]) { report->buttons++; report->total++; }
    }

    int ndock = win->dock_element_count;
    if (ndock < 0) ndock = 0;
    if (ndock > WF_MAX_ITEMS) ndock = WF_MAX_ITEMS;
    for (int i = 0; i < ndock; i++)
        if (win->dock_elements[i]) wf_count_base_(win->dock_elements[i], report);

    wf_validate_layers_(win, report);

    return report->valid;
}

/* ===================================================================
API — Impressão da árvore
=================================================================== */
static const char *wf_type_name_(WfElemType t) {
    switch (t) {
        case WF_ELEM_BUTTON:     return "Button";
        case WF_ELEM_TEXT:        return "Text";
        case WF_ELEM_MESSAGE:     return "Message";
        case WF_ELEM_DIV:         return "Div";
        case WF_ELEM_DROPDOWN:    return "Dropdown";
        case WF_ELEM_SIDEBAR:     return "Sidebar";
        case WF_ELEM_HAMBURGER:   return "Hamburger";
        case WF_ELEM_DOCK_AREA:   return "DockArea";
        case WF_ELEM_DOCK_PANEL:  return "DockPanel";
        case WF_ELEM_SPECIAL_DOCK:return "SpecialDock";
        case WF_ELEM_TIMELINE:    return "Timeline";
        case WF_ELEM_LAYER:       return "Layer";
        case WF_ELEM_HEAD:        return "Head";
        case WF_ELEM_FOOT:        return "Foot";
        case WF_ELEM_BODY:        return "Body";
        case WF_ELEM_BODY3D:      return "Body3D";
        case WF_ELEM_INPUT:       return "Input";
        case WF_ELEM_CHECKBOX:    return "Checkbox";
        case WF_ELEM_RADIO:       return "Radio";
        case WF_ELEM_SLIDER:      return "Slider";
        case WF_ELEM_SELECT:      return "Select";
        case WF_ELEM_TOGGLE:      return "Toggle";
        case WF_ELEM_PROGRESS:    return "Progress";
        case WF_ELEM_SPINNER:     return "Spinner";
        case WF_ELEM_IMAGE:       return "Image";
        case WF_ELEM_CANVAS:      return "Canvas";
        case WF_ELEM_VIDEO:       return "Video";
        case WF_ELEM_AUDIO:       return "Audio";
        case WF_ELEM_GRID:        return "Grid";
        case WF_ELEM_FLEX:        return "Flex";
        case WF_ELEM_SCROLL:      return "Scroll";
        case WF_ELEM_TABS:        return "Tabs";
        case WF_ELEM_ACCORDION:   return "Accordion";
        case WF_ELEM_CARD:        return "Card";
        case WF_ELEM_MODAL:       return "Modal";
        case WF_ELEM_TOOLTIP:     return "Tooltip";
        case WF_ELEM_TOAST:       return "Toast";
        case WF_ELEM_TABLE:       return "Table";
        case WF_ELEM_LIST:        return "List";
        case WF_ELEM_TREEVIEW:    return "TreeView";
        case WF_ELEM_CHART:       return "Chart";
        case WF_ELEM_MESH:        return "Mesh";
        case WF_ELEM_LIGHT3D:     return "Light3D";
        case WF_ELEM_CAMERA3D:    return "Camera3D";
        case WF_ELEM_MATERIAL3D:  return "Material3D";
        case WF_ELEM_MINIAPP:     return "MiniApp";
        case WF_ELEM_LIGHTAPP:    return "LightApp";
        default:                  return "UNKNOWN";
    }
}

static void wf_print_base_(const WfElementBase *base, int indent) {
    if (!base) return;
    for (int i = 0; i < indent; i++) printf("   ");
    printf("├─ %s [%s] (layer=%d", wf_type_name_(base->type),
           base->html.id[0] ? base->html.id : "-", base->layer);
    if (base->open) printf(", OPEN");
    printf(", children=%d)\n", base->child_count);
    for (int i = 0; i < base->child_count; i++) {
        wf_print_base_(base->children[i], indent + 1);
    }
}

/* Linha de um elemento dentro de uma camada. layer = camada que o contém. */
static void wf_print_layer_item_(const WfElementBase *b, const char *content,
                                 int layer, bool last) {
    const char *label = b->html.text[0] ? b->html.text
                      : (content && content[0]) ? content
                      : b->html.value;
    int eff = layer;     /* mesma regra do WolfTranslate: o elemento fica na camada que o contém */
    printf("║      %s %s [%s]", last ? "└─" : "├─", wf_type_name_(b->type),
           b->html.id[0] ? b->html.id : "-");
    if (label && label[0]) printf(" \"%s\"", label);
    printf(" (camada %d)\n", eff);
}

/* Lista as camadas em ordem crescente de número, com o conteúdo de cada uma.
   Camadas são opcionais: sem nenhuma, não imprime nada. */
static void wf_print_layers_(const wfWindow *win) {
    int n = wf_layers_n_(win);
    int order[WF_MAX_LAYERS];
    int cnt = 0;
    for (int i = 0; i < n; i++) {
        if (!win->layers[i]) continue;
        int j = cnt++;
        while (j > 0 && win->layers[order[j - 1]]->layer_number > win->layers[i]->layer_number) {
            order[j] = order[j - 1];
            j--;
        }
        order[j] = i;
    }
    if (cnt == 0) return;

    int total_b = 0, total_t = 0;
    printf("║ ── Layers (%d) ────────────────────────────────────────\n", cnt);
    for (int k = 0; k < cnt; k++) {
        const WFLayer *l = win->layers[order[k]];
        int nb, nt;
        wf_layer_content_(l, &nb, &nt);
        total_b += nb;
        total_t += nt;
        const char *band = wf_layer_band(l->layer_number);
        printf("║   Layer %-3d [%s]", l->layer_number, wf_layer_kind_name(wf_layer_kind(l->layer_number)));
        if (band) printf(" (%s)", band);
        if (l->base.html.id[0]) printf(" id=%s", l->base.html.id);
        if (l->base.open) printf(" OPEN");
        printf(" — %d botão(ões), %d texto(s)\n", nb, nt);

        int item = 0, items = nb + nt;
        int mb = l->button_count < WF_MAX_ITEMS ? l->button_count : WF_MAX_ITEMS;
        int mt = l->text_count   < WF_MAX_ITEMS ? l->text_count   : WF_MAX_ITEMS;
        for (int i = 0; i < mb; i++)
            if (l->buttons[i]) wf_print_layer_item_(&l->buttons[i]->base, NULL,
                                                    l->layer_number, ++item == items);
        for (int i = 0; i < mt; i++)
            if (l->texts[i]) wf_print_layer_item_(&l->texts[i]->base, l->texts[i]->content,
                                                  l->layer_number, ++item == items);
        if (items == 0) printf("║      (vazia)\n");

        for (int i = 0; i < l->base.child_count && i < WF_MAX_CHILDREN; i++)   /* filhos genéricos */
            wf_print_base_(l->base.children[i], 3);
    }
    printf("║   total nas camadas: %d botão(ões), %d texto(s)\n", total_b, total_t);
}

void wf_tree_print(const wfWindow *win) {
    if (!win) return;
    printf("\n");
    printf("╔═══════════════════════════════════════════════════════════╗\n");
    printf("║ 🌳 Árvore da DSL WolfStorm                                ║\n");
    printf("╠═══════════════════════════════════════════════════════════╣\n");
    printf("║ Janela: %s (%dx%d)\n", win->title, win->width, win->height);
    printf("║ 3D: %s (policy=%d)\n",
           win->active_3d ? "ativo" : "inativo", win->policy_3d);
    printf("╠═══════════════════════════════════════════════════════════╣\n");

    if (win->head) {
        printf("║ ── Head ──────────────────────────────────────────────\n");
        wf_print_base_(&win->head->base, 1);
    }
    if (win->sidebarLeft) {
        printf("║ ── Sidebar Left ──────────────────────────────────────\n");
        wf_print_base_(&win->sidebarLeft->base, 1);
    }
    if (win->body) {
        printf("║ ── Body ──────────────────────────────────────────────\n");
        wf_print_base_(&win->body->base, 1);
    }
    if (win->body3d) {
        printf("║ ── Body3D ────────────────────────────────────────────\n");
        wf_print_base_(&win->body3d->base, 1);
    }
    if (win->sidebarRight) {
        printf("║ ── Sidebar Right ─────────────────────────────────────\n");
        wf_print_base_(&win->sidebarRight->base, 1);
    }
    if (win->dropdownDown) {
        printf("║ ── Dropdown ──────────────────────────────────────────\n");
        wf_print_base_(&win->dropdownDown->base, 1);
    }
    if (win->hamburgerLeft) {
        printf("║ ── Hamburger ─────────────────────────────────────────\n");
        wf_print_base_(&win->hamburgerLeft->base, 1);
    }
    for (int i = 0; i < win->dock_element_count && i < WF_MAX_ITEMS; i++) {
        if (!win->dock_elements[i]) continue;
        printf("║ ── FoxDock ───────────────────────────────────────────\n");
        wf_print_base_(win->dock_elements[i], 1);
    }
    if (win->foot) {
        printf("║ ── Foot ──────────────────────────────────────────────\n");
        wf_print_base_(&win->foot->base, 1);
    }
    wf_print_layers_(win);
    printf("╚═══════════════════════════════════════════════════════════╝\n\n");
}

/* ===================================================================
API — Impressão do relatório
=================================================================== */
void wf_tree_print_report(const WfTreeReport *report) {
    if (!report) return;
    printf("\n");
    printf("╔═══════════════════════════════════════════════════════════╗\n");
    printf("║ 📊 Relatório de Validação — WolfTree                      ║\n");
    printf("╠═══════════════════════════════════════════════════════════╣\n");
    printf("║ valid          = %s\n", report->valid ? "✅ true" : "❌ false");
    printf("║ ─── Base ────────────────────────────────────────────────\n");
    printf("║ heads=%-3zu foots=%-3zu bodies=%-3zu bodies3d=%-3zu\n",
           report->heads, report->foots, report->bodies, report->bodies3d);
    printf("║ sidebars(L=%-3zu R=%-3zu) dropdowns=%-3zu hamburgers=%-3zu\n",
           report->sidebars_left, report->sidebars_right,
           report->dropdowns, report->hamburgers);
    printf("║ FoxDock areas=%-3zu panels=%-3zu special=%-3zu\n",
           report->dock_areas, report->dock_panels, report->special_docks);
    printf("║ buttons=%-3zu texts=%-3zu messages=%-3zu divs=%-3zu\n",
           report->buttons, report->texts, report->messages, report->divs);
    printf("║ layers=%-3zu (2d=%-3zu 3d=%-3zu active=%-3zu)\n",
           report->layers, report->layers_2d, report->layers_3d, report->layers_active);
    if (report->layers > 0)
        printf("║ conteúdo das layers: %zu com elementos | botões=%zu textos=%zu\n",
               report->layers_with_content, report->layer_buttons, report->layer_texts);
    printf("║ ─── Formulários ─────────────────────────────────────────\n");
    printf("║ inputs=%-3zu checkboxes=%-3zu radios=%-3zu sliders=%-3zu\n",
           report->inputs, report->checkboxes, report->radios, report->sliders);
    printf("║ selects=%-3zu toggles=%-3zu progress=%-3zu spinners=%-3zu\n",
           report->selects, report->toggles, report->progresses, report->spinners);
    printf("║ ─── Multimídia ──────────────────────────────────────────\n");
    printf("║ images=%-3zu canvases=%-3zu videos=%-3zu audios=%-3zu\n",
           report->images, report->canvases, report->videos, report->audios);
    printf("║ ─── Layout ──────────────────────────────────────────────\n");
    printf("║ grids=%-3zu flexes=%-3zu scrolls=%-3zu tabs=%-3zu\n",
           report->grids, report->flexes, report->scrolls, report->tabs);
    printf("║ accordions=%-3zu cards=%-3zu modals=%-3zu tooltips=%-3zu toasts=%-3zu\n",
           report->accordions, report->cards, report->modals,
           report->tooltips, report->toasts);
    printf("║ ─── Dados ───────────────────────────────────────────────\n");
    printf("║ tables=%-3zu lists=%-3zu treeviews=%-3zu charts=%-3zu\n",
           report->tables, report->lists, report->treeviews, report->charts);
    printf("║ ─── 3D ──────────────────────────────────────────────────\n");
    printf("║ meshes=%-3zu lights3d=%-3zu cameras3d=%-3zu materials3d=%-3zu\n",
           report->meshes, report->lights3d, report->cameras3d, report->materials3d);
    printf("║ ─── Programas Leves ─────────────────────────────────────\n");
    printf("║ miniapps=%-3zu (active=%-3zu)\n",
           report->miniapps, report->miniapps_active);
    printf("║ lightapps=%-3zu (active=%-3zu)\n",
           report->lightapps, report->lightapps_active);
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
✅ API — Liberação de Recursos (100% SEGURA para elementos estáticos)
=================================================================== */
void wf_tree_free(wfWindow *win) {
    if (!win) return;
    /* ⚠️  IMPORTANTE: NÃO chamamos free() nos elementos filhos.
       Eles são declarados como 'static' no wolf.c e pertencem ao 
       segmento de dados do programa, não ao heap. Chamar free() 
       neles causa "free(): invalid size" e mata o programa.
       Apenas zeramos os contadores para "limpar" a lógica. */
    if (win->head) {
        win->head->button_count = 0;
        win->head->text_count = 0;
    }
    if (win->foot) {
        win->foot->button_count = 0;
        win->foot->text_count = 0;
    }
    if (win->body) {
        win->body->button_count = 0;
        win->body->text_count = 0;
        win->body->message_count = 0;
        win->body->div_count = 0;
    }
    if (win->sidebarLeft) {
        win->sidebarLeft->button_count = 0;
    }
    if (win->sidebarRight) {
        win->sidebarRight->button_count = 0;
    }
    if (win->dropdownDown) {
        win->dropdownDown->item_count = 0;
    }
    if (win->hamburgerLeft) {
        win->hamburgerLeft->button_count = 0;
    }
    win->dock_element_count = 0;
    for (int i = 0; i < wf_layers_n_(win); i++) {
        if (win->layers[i]) {
            win->layers[i]->button_count = 0;
            win->layers[i]->text_count = 0;
        }
    }
    win->layer_count = 0;
    fprintf(stderr, "[WolfTree] ✅ Árvore limpa com segurança (sem free em estáticos)\n");
}

#ifdef __cplusplus
}
#endif

#endif /* WOLFTREE_IMPLEMENTATION_DONE */
#endif /* WOLFTREE_IMPLEMENTATION */
