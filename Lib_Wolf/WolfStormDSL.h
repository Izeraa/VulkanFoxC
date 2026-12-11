//	###################################################################
/*
🖼️  WolfStormDSL.h — Elementos 2D da DSL WolfStorm (🍇 Uva Sintaxe)
*/
//	###################################################################
#ifndef WOLFSTORM_DSL_H
#define WOLFSTORM_DSL_H

#include "WolfStormTypes.h"
#include "WolfStorm2DATT.h"
#include <stdio.h>
#include <stdbool.h>
#include <string.h>

#ifdef __cplusplus
extern "C" {
#endif

/* ===================================================================
📊 ARRAYS DE STATUS — ELEMENTOS 2D
=================================================================== */
static const WfAttEntry WF_DSL_ELEM_STATUS[] = {
    { "elem.head",          WF_ATT_OK,               "✅ Container do cabeçalho",               "1.0" },
    { "elem.foot",          WF_ATT_OK,               "✅ Container do rodapé",                  "1.0" },
    { "elem.body",          WF_ATT_OK,               "✅ Container principal",                  "1.0" },
    { "elem.sidebar",       WF_ATT_OK,               "✅ Sidebar esquerda",                     "1.0" },
    { "elem.sidebar_right", WF_ATT_OK,               "✅ Sidebar direita",                      "1.0" },
    { "elem.dropdown",      WF_ATT_OK,               "✅ Dropdown (down/up)",                   "1.0" },
    { "elem.hamburger",     WF_ATT_OK,               "✅ Menu hamburger",                       "1.0" },
    { "elem.layer",         WF_ATT_OK,               "✅ Camada customizada",                   "1.0" },
    { "elem.divbox",        WF_ATT_OK,               "✅ Div genérico",                         "1.0" },
    { "elem.button",        WF_ATT_OK,               "✅ Botão interativo",                     "1.0" },
    { "elem.text",          WF_ATT_OK,               "✅ Texto estático",                       "1.0" },
    { "elem.message",       WF_ATT_OK,               "✅ Mensagem (info/warn/error)",           "1.0" },
    { "elem.dockarea",      WF_ATT_NOT_TESTED,       "FoxDock: área que recebe DockPanels",     "0.1" },
    { "elem.dockpanel",     WF_ATT_NOT_TESTED,       "FoxDock: painel encaixável",              "0.1" },
    { "elem.specialdock",   WF_ATT_NOT_TESTED,       "FoxDock: área especial configurável",    "0.1" },
    { "elem.timeline",      WF_ATT_NOT_TESTED,       "Painel Timeline 2D acoplável",            "0.1" },
    { "elem.body3d",        WF_ATT_OK,               "✅ Container 3D",                         "1.0" },
    { "elem.mesh",          WF_ATT_NOT_IMPLEMENTED,  "❌ Malha 3D (futuro)",                    "—"   },
    { "elem.light3d",       WF_ATT_NOT_IMPLEMENTED,  "❌ Luz 3D (futuro)",                      "—"   },
    { "elem.camera3d",      WF_ATT_NOT_IMPLEMENTED,  "❌ Câmera 3D (futuro)",                   "—"   },
    { "elem.material3d",    WF_ATT_NOT_IMPLEMENTED,  "❌ Material 3D (futuro)",                  "—"   },
    { "elem.miniapp",       WF_ATT_NOT_IMPLEMENTED,  "❌ Mini-app (camada [201])",               "—"   },
    { "elem.lightapp",      WF_ATT_NOT_IMPLEMENTED,  "❌ Light-app (camadas [202-210])",         "—"   },
    { NULL, WF_ATT_OK, NULL, NULL }
};

/* ===================================================================
📋 ARRAYS ESTRUTURAIS — ELEMENTOS 2D
=================================================================== */
typedef enum {
    WF_DSL_ELEM_HEAD = 0,
    WF_DSL_ELEM_FOOT,
    WF_DSL_ELEM_BODY,
    WF_DSL_ELEM_SIDEBAR_LEFT,
    WF_DSL_ELEM_SIDEBAR_RIGHT,
    WF_DSL_ELEM_DROPDOWN,
    WF_DSL_ELEM_HAMBURGER,
    WF_DSL_ELEM_LAYER,
    WF_DSL_ELEM_DIV,
    WF_DSL_ELEM_BUTTON,
    WF_DSL_ELEM_TEXT,
    WF_DSL_ELEM_MESSAGE,
    WF_DSL_ELEM_DOCK_AREA,
    WF_DSL_ELEM_DOCK_PANEL,
    WF_DSL_ELEM_SPECIAL_DOCK,
    WF_DSL_ELEM_COUNT
} WfDslElemType;

typedef struct {
    WfDslElemType type;
    const char   *name;
    bool          is_container;
    bool          implemented;
    int           max_children;
} WfDslElemSlot;

static const WfDslElemSlot WF_DSL_ELEMENTS[] = {
    { WF_DSL_ELEM_HEAD,           "head",          true,  true, WF_MAX_ITEMS },
    { WF_DSL_ELEM_FOOT,           "foot",          true,  true, WF_MAX_ITEMS },
    { WF_DSL_ELEM_BODY,           "body",          true,  true, WF_MAX_ITEMS },
    { WF_DSL_ELEM_SIDEBAR_LEFT,   "sidebar",       true,  true, WF_MAX_ITEMS },
    { WF_DSL_ELEM_SIDEBAR_RIGHT,  "sidebar_right", true,  true, WF_MAX_ITEMS },
    { WF_DSL_ELEM_DROPDOWN,       "dropdown",      true,  true, WF_MAX_ITEMS },
    { WF_DSL_ELEM_HAMBURGER,      "hamburger",     true,  true, WF_MAX_ITEMS },
    { WF_DSL_ELEM_LAYER,          "layer",         true,  true, WF_MAX_ITEMS },
    { WF_DSL_ELEM_DIV,            "divbox",        true,  true, WF_MAX_ITEMS },
    { WF_DSL_ELEM_BUTTON,         "button",        false, true, 0 },
    { WF_DSL_ELEM_TEXT,           "text",          false, true, 0 },
    { WF_DSL_ELEM_MESSAGE,        "message",       false, true, 0 },
    { WF_DSL_ELEM_DOCK_AREA,      "dockarea",      true,  true, WF_MAX_CHILDREN },
    { WF_DSL_ELEM_DOCK_PANEL,     "dockpanel",     true,  true, WF_MAX_CHILDREN },
    { WF_DSL_ELEM_SPECIAL_DOCK,   "specialdock",   true,  true, WF_MAX_CHILDREN },
    { WF_DSL_ELEM_COUNT, NULL, false, false, 0 }
};

/* ===================================================================
🍇 UVA SINTAXE — MACROS DECLARATIVAS (elementos 2D)
=================================================================== */
#define head(name)          WFHead name = { .base.type = WF_ELEM_HEAD, .base.layer = WF_L2D_CHROME,
#define foot(name)          WFFoot name = { .base.type = WF_ELEM_FOOT, .base.layer = WF_L2D_CHROME,
#define body(name)          WFBody name = { .base.type = WF_ELEM_BODY, .base.layer = WF_L2D_CONTENT,
#define sidebar(name)       WFSidebarLeft name = { .base.type = WF_ELEM_SIDEBAR, .base.layer = WF_L2D_SIDEBAR,
#define sidebar_right(name) WFSidebarRight name = { .base.type = WF_ELEM_SIDEBAR, .base.layer = WF_L2D_SIDEBAR,
#define dropdown(name, dir) WFDropdownDown name = { .base.type = WF_ELEM_DROPDOWN, .base.layer = WF_L2D_TRIGGER, .direction = dir,
#define hamburger(name)     WFSidebarHamburgerLeft name = { .base.type = WF_ELEM_HAMBURGER, .base.layer = WF_L2D_TRIGGER,
#define layer(name, num)    WFLayer name = { .base.type = WF_ELEM_LAYER, .base.layer = num, .layer_number = num,
#define divbox(name)        WFDiv name = { .base.type = WF_ELEM_DIV, .base.layer = WF_L2D_BOX,
#define button(name)        WfButton name = { .base.type = WF_ELEM_BUTTON, .base.layer = WF_L2D_ELEMENT,
#define text(name)          wfText name = { .base.type = WF_ELEM_TEXT, .base.layer = WF_L2D_TEXT,
#define message(name)       wfMessage name = { .base.type = WF_ELEM_MESSAGE, .base.layer = WF_L2D_TEXT,
/* FoxDock — Uva. Registre a área raiz e ligue seus painéis com
   wf_window_add_dock_element() e wf_element_add_child().
   dockarea(rightDock)
       htmlATT(.id = "dock_right"),
       dockATT(.region = WF_DOCK_RIGHT, .accepts_panels = true,
               .resizable = true),
   END
   dockpanel(properties)
       htmlATT(.id = "properties"),
       dockATT(.region = WF_DOCK_RIGHT, .movable = true, .resizable = true),
   END */
/* FoxDock — Banana:
   WfDockPanel properties = {
       .base.type = WF_ELEM_DOCK_PANEL,
       .base.layer = WF_L2D_BOX,
       .base.html.id = "properties",
       .base.dock = { .enabled = true, .region = WF_DOCK_RIGHT,
                      .movable = true, .resizable = true }
   };
*/
#define dockarea(name)      WfDockArea name = { .base.type = WF_ELEM_DOCK_AREA, .base.layer = WF_L2D_BOX,
#define dockpanel(name)     WfDockPanel name = { .base.type = WF_ELEM_DOCK_PANEL, .base.layer = WF_L2D_BOX,
#define specialdock(name)   WfSpecialDock name = { .base.type = WF_ELEM_SPECIAL_DOCK, .base.layer = WF_L2D_BOX,
#define timeline(name)      WfTimeline name = { .base.type = WF_ELEM_TIMELINE, .base.layer = WF_L2D_BOX,

/* Formulários */
#define input(name)         WfInput name = { .base.type = WF_ELEM_INPUT, .base.layer = WF_L2D_ELEMENT,
#define checkbox(name)      WfCheckbox name = { .base.type = WF_ELEM_CHECKBOX, .base.layer = WF_L2D_ELEMENT,
#define radio(name)         WfRadio name = { .base.type = WF_ELEM_RADIO, .base.layer = WF_L2D_ELEMENT,
#define slider(name)        WfSlider name = { .base.type = WF_ELEM_SLIDER, .base.layer = WF_L2D_ELEMENT,
#define select(name)        WfSelect name = { .base.type = WF_ELEM_SELECT, .base.layer = WF_L2D_ELEMENT,
#define toggle(name)        WfToggle name = { .base.type = WF_ELEM_TOGGLE, .base.layer = WF_L2D_ELEMENT,
#define progress(name)      WfProgress name = { .base.type = WF_ELEM_PROGRESS, .base.layer = WF_L2D_ELEMENT,
#define spinner(name)       WfSpinner name = { .base.type = WF_ELEM_SPINNER, .base.layer = WF_L2D_ELEMENT,

/* Multimídia */
#define image(name)         WfImage name = { .base.type = WF_ELEM_IMAGE, .base.layer = WF_L2D_ELEMENT,
#define canvas(name)        WfCanvas name = { .base.type = WF_ELEM_CANVAS, .base.layer = WF_L2D_ELEMENT,
#define video(name)         WfVideo name = { .base.type = WF_ELEM_VIDEO, .base.layer = WF_L2D_ELEMENT,
#define audio(name)         WfAudio name = { .base.type = WF_ELEM_AUDIO, .base.layer = WF_L2D_ELEMENT,

/* 🆕 Layout Containers */
#define Layout_Grid(name)       WfGrid name = { .base.type = WF_ELEM_GRID, .base.layer = WF_L2D_BOX,
#define Layout_Flex(name)       WfFlex name = { .base.type = WF_ELEM_FLEX, .base.layer = WF_L2D_BOX,
#define Layout_Scroll(name)     WfScroll name = { .base.type = WF_ELEM_SCROLL, .base.layer = WF_L2D_BOX,
#define Layout_Tabs(name)       WfTabs name = { .base.type = WF_ELEM_TABS, .base.layer = WF_L2D_BOX,

/* Layout Containers — Versão com Bloco (experimental) */
#define Layout_Grid_Block(name) \
    WfGrid name; wf_grid_init(&name); {
#define Layout_Grid_End(name) \
    } wf_grid_finalize(&name)

#define Layout_Flex_Block(name) \
    WfFlex name; wf_flex_init(&name); {
#define Layout_Flex_End(name) \
    } wf_flex_finalize(&name)

#define Layout_Scroll_Block(name) \
    WfScroll name; wf_scroll_init(&name); {
#define Layout_Scroll_End(name) \
    } wf_scroll_finalize(&name)

#define Layout_Tabs_Block(name) \
    WfTabs name; wf_tabs_init(&name); {
#define Layout_Tabs_End(name) \
    } wf_tabs_finalize(&name)

/* ===================================================================
🔍 VALIDAÇÃO DE ELEMENTOS 2D
=================================================================== */
static inline bool wf_dsl_elem_is_valid(WfDslElemType type) {
    return type >= WF_DSL_ELEM_HEAD && type < WF_DSL_ELEM_COUNT;
}

static inline const char* wf_dsl_elem_name(WfDslElemType type) {
    if (!wf_dsl_elem_is_valid(type)) return "unknown";
    return WF_DSL_ELEMENTS[type].name;
}

static inline bool wf_dsl_elem_is_container(WfDslElemType type) {
    if (!wf_dsl_elem_is_valid(type)) return false;
    return WF_DSL_ELEMENTS[type].is_container;
}

static inline int wf_dsl_elem_max_children(WfDslElemType type) {
    if (!wf_dsl_elem_is_valid(type)) return 0;
    return WF_DSL_ELEMENTS[type].max_children;
}

static inline bool wf_dsl_elem_is_implemented(WfDslElemType type) {
    if (!wf_dsl_elem_is_valid(type)) return false;
    return WF_DSL_ELEMENTS[type].implemented;
}

/* ===================================================================
🔍 LOG — UI NUNCA PARA
=================================================================== */
#define WF_DSL_LOG_WARN(elem_name, msg) \
    fprintf(stderr, "[WolfStormDSL] ⚠️  %s: %s\n", elem_name, msg)

#define WF_DSL_LOG_ERROR(elem_name, msg) \
    fprintf(stderr, "[WolfStormDSL] ❌ %s: %s\n", elem_name, msg)

/* ===================================================================
📊 DUMP — Imprime tabela de elementos 2D
=================================================================== */
static inline void wf_dsl_elem_dump(void) {
    printf("\n╔════════════════════════════════════════════════════════════╗\n");
    printf("║ 🖼️  Elementos 2D da DSL WolfStorm                        ║\n");
    printf("╠════════════════════════════════════════════════════════════╣\n");
    int containers = 0, simple = 0, implemented = 0;
    for (const WfDslElemSlot *s = WF_DSL_ELEMENTS; s->type != WF_DSL_ELEM_COUNT; s++) {
        const char *kind = s->is_container ? "📦 container" : "📝 simples";
        const char *impl = s->implemented ? "✅" : "❌";
        printf("║ %s %-15s — %-15s (max: %2d filhos)        ║\n",
               impl, s->name, kind, s->max_children);
        if (s->is_container) containers++; else simple++;
        if (s->implemented) implemented++;
    }
    printf("╠════════════════════════════════════════════════════════════╣\n");
    printf("║ 📈 Total: %d elementos (%d containers, %d simples)         ║\n",
           containers + simple, containers, simple);
    printf("║ ✅ Implementados: %d/%d                                   ║\n",
           implemented, containers + simple);
    printf("╚════════════════════════════════════════════════════════════╝\n");
}

static inline void wf_dsl_status_dump(void) {
    printf("\n╔════════════════════════════════════════════════════════════╗\n");
    printf("║ 📊 Status dos Elementos 2D                                ║\n");
    printf("╠════════════════════════════════════════════════════════════╣\n");
    int ok = 0, not_impl = 0, not_tested = 0;
    for (const WfAttEntry *e = WF_DSL_ELEM_STATUS; e->name != NULL; e++) {
        const char *icon;
        switch (e->status) {
            case WF_ATT_OK:              icon = "✅"; ok++; break;
            case WF_ATT_NOT_IMPLEMENTED: icon = "❌"; not_impl++; break;
            case WF_ATT_NOT_TESTED:      icon = "⚠️ "; not_tested++; break;
            default: icon = "?"; break;
        }
        printf("║ %s %-28s — %-28s ║\n", icon, e->name, e->notes);
    }
    printf("╠════════════════════════════════════════════════════════════╣\n");
    printf("║ 📈 Resumo: ✅ %d | ❌ %d | ⚠️  %d                          ║\n",
           ok, not_impl, not_tested);
    printf("╚════════════════════════════════════════════════════════════╝\n");
}

#ifdef __cplusplus
}
#endif

#endif /* WOLFSTORM_DSL_H */
