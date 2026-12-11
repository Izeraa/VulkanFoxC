//	###################################################################
/*
🎨 WolfStorm2DATT.h — Sistema de Atributos 2D + WFscript
*/
//	###################################################################
#ifndef WOLFSTORM_2DATT_H
#define WOLFSTORM_2DATT_H

#include "WolfStormTypes.h"
#include <stdio.h>
#include <stdbool.h>
#include <string.h>

#ifdef __cplusplus
extern "C" {
#endif

/* ===================================================================
📊 ARRAYS DE STATUS — HTML
=================================================================== */
static const WfAttEntry WF_HTML_ATT_STATUS[] = {
    { "html.id",          WF_ATT_OK,              "✅ Identificador único",                 "1.0" },
    { "html.text",        WF_ATT_OK,              "✅ Texto/label do elemento",             "1.0" },
    { "html.name",        WF_ATT_OK,              "✅ Nome para formulários",               "1.0" },
    { "html.cssClass",    WF_ATT_NOT_TESTED,      "⚠️  Parse ok, não aplica estilo",       "1.0" },
    { "html.style",       WF_ATT_NOT_IMPLEMENTED, "❌ Inline style não parseia",            "—"   },
    { "html.title",       WF_ATT_NOT_IMPLEMENTED, "❌ Tooltip nativo (futuro)",             "—"   },
    { "html.value",       WF_ATT_NOT_IMPLEMENTED, "❌ Não vincula a input",                 "—"   },
    { "html.placeholder", WF_ATT_NOT_IMPLEMENTED, "❌ Não renderiza",                       "—"   },
    { "html.src",         WF_ATT_NOT_IMPLEMENTED, "❌ Não carrega imagem/mídia",            "—"   },
    { "html.href",        WF_ATT_NOT_IMPLEMENTED, "❌ Não navega",                          "—"   },
    { "html.readonly",    WF_ATT_NOT_IMPLEMENTED, "❌ Não implementado",                    "—"   },
    { "html.checked",     WF_ATT_NOT_IMPLEMENTED, "❌ Não implementado",                    "—"   },
    { "html.disabled",    WF_ATT_NOT_IMPLEMENTED, "❌ Não implementado",                    "—"   },
    { NULL, WF_ATT_OK, NULL, NULL }
};

/* ===================================================================
📊 ARRAYS DE STATUS — CSS
=================================================================== */
static const WfAttEntry WF_CSS_ATT_STATUS[] = {
    { "style.backgroundColor",     WF_ATT_OK,              "✅ Cor de fundo",                        "1.0" },
    { "style.color",               WF_ATT_OK,              "✅ Cor do texto",                        "1.0" },
    { "style.fontFamily",          WF_ATT_NOT_TESTED,      "⚠️  Parse ok, depende de Hamster_Font", "1.0" },
    { "style.fontSize",            WF_ATT_NOT_TESTED,      "⚠️  Parse ok, render parcial",          "1.0" },
    { "style.fontWeight",          WF_ATT_NOT_IMPLEMENTED, "❌ Não aplica",                          "—"   },
    { "style.fontStyle",           WF_ATT_NOT_IMPLEMENTED, "❌ Não aplica",                          "—"   },
    { "style.textAlign",           WF_ATT_NOT_IMPLEMENTED, "❌ Não aplica",                          "—"   },
    { "style.display",             WF_ATT_NOT_IMPLEMENTED, "❌ Não aplica",                          "—"   },
    { "style.position",            WF_ATT_NOT_IMPLEMENTED, "❌ Não aplica",                          "—"   },
    { "style.left/top",            WF_ATT_OK,              "px, %, vw e vh recalculados no resize", "1.2" },
    { "style.width",               WF_ATT_OK,              "px, %, vw e vh relativos ao pai/viewport", "1.2" },
    { "style.height",              WF_ATT_OK,              "px, %, vw e vh relativos ao pai/viewport", "1.2" },
    { "style.padding",             WF_ATT_NOT_IMPLEMENTED, "❌ Não aplica",                          "—"   },
    { "style.margin",              WF_ATT_NOT_IMPLEMENTED, "❌ Não aplica",                          "—"   },
    { "style.border",              WF_ATT_NOT_IMPLEMENTED, "❌ Não renderiza",                       "—"   },
    { "style.borderRadius",        WF_ATT_OK,              "✅ Cantos arredondados na Squirrel UI", "1.1" },
    { "style.boxShadow",           WF_ATT_NOT_IMPLEMENTED, "❌ Não renderiza",                       "—"   },
    { "style.opacity",             WF_ATT_NOT_IMPLEMENTED, "❌ Não aplica",                          "—"   },
    { "style.transform",           WF_ATT_NOT_IMPLEMENTED, "❌ Não aplica",                          "—"   },
    { "style.transition",          WF_ATT_NOT_IMPLEMENTED, "❌ Não anima",                           "—"   },
    { "style.animation",           WF_ATT_NOT_IMPLEMENTED, "❌ Não anima",                           "—"   },
    { "style.overflow",            WF_ATT_NOT_IMPLEMENTED, "❌ Não aplica",                          "—"   },
    { "style.cursor",              WF_ATT_NOT_IMPLEMENTED, "❌ Não aplica",                          "—"   },
    { "style.visibility",          WF_ATT_NOT_IMPLEMENTED, "❌ Não aplica",                          "—"   },
    { "style.zIndex",              WF_ATT_NOT_IMPLEMENTED, "❌ Não aplica",                          "—"   },
    { "style.flexDirection",       WF_ATT_NOT_IMPLEMENTED, "❌ Não aplica",                          "—"   },
    { "style.gridTemplateColumns", WF_ATT_NOT_IMPLEMENTED, "❌ Não aplica",                          "—"   },
    { "layout.mobileATT",           WF_ATT_OK,              "Geometria alternativa para presets no modo celular", "0.2" },
    { NULL, WF_ATT_OK, NULL, NULL }
};

/* ===================================================================
📊 FOXDOCK — atributos de encaixe da UI 2D
=================================================================== */
static const WfAttEntry WF_DOCK_ATT_STATUS[] = {
    { "dock.region",       WF_ATT_NOT_TESTED, "Região preferida do DockPanel", "0.1" },
    { "dock.width_height", WF_ATT_NOT_TESTED, "Dimensões do DockArea",         "0.1" },
    { "dock.movable",      WF_ATT_NOT_TESTED, "Permite mover entre áreas",     "0.1" },
    { "dock.resizable",    WF_ATT_NOT_TESTED, "Permite redimensionar",         "0.1" },
    { "dock.orientation",  WF_ATT_NOT_TESTED, "Orientação horizontal/vertical", "0.1" },
    { "dock.rotation",     WF_ATT_NOT_TESTED, "Rotação configurável",          "0.1" },
    { NULL, WF_ATT_OK, NULL, NULL }
};

/* ===================================================================
📊 ARRAYS DE STATUS — JS (WFscript 2D)
=================================================================== */ 
static const WfAttEntry WF_WFSCRIPT_ATT_STATUS[] = {
    { "wfscript.on_click",      WF_ATT_NOT_TESTED,      "Dispatch de clique; callback nomeado pendente", "1.0" },
    { "wfscript.onclick_screen",WF_ATT_NOT_TESTED,      "Navega para uma Screen pelo Hamster",         "0.1" },
    { "wfscript.on_dblclick",   WF_ATT_NOT_IMPLEMENTED, "❌ Não dispara",                         "—"   },
    { "wfscript.on_mousedown",  WF_ATT_NOT_IMPLEMENTED, "❌ Não dispara",                         "—"   },
    { "wfscript.on_mouseup",    WF_ATT_NOT_IMPLEMENTED, "❌ Não dispara",                         "—"   },
    { "wfscript.on_mousemove",  WF_ATT_NOT_IMPLEMENTED, "❌ Não dispara",                         "—"   },
    { "wfscript.on_mouseover",  WF_ATT_NOT_IMPLEMENTED, "❌ Não dispara",                         "—"   },
    { "wfscript.on_mouseout",   WF_ATT_NOT_IMPLEMENTED, "❌ Não dispara",                         "—"   },
    { "wfscript.on_mouseenter", WF_ATT_NOT_IMPLEMENTED, "❌ Não dispara",                         "—"   },
    { "wfscript.on_mouseleave", WF_ATT_NOT_IMPLEMENTED, "❌ Não dispara",                         "—"   },
    { "wfscript.on_keydown",    WF_ATT_NOT_IMPLEMENTED, "❌ Não dispara",                         "—"   },
    { "wfscript.on_keyup",      WF_ATT_NOT_IMPLEMENTED, "❌ Não dispara",                         "—"   },
    { "wfscript.on_input",      WF_ATT_NOT_IMPLEMENTED, "❌ Não dispara",                         "—"   },
    { "wfscript.on_change",     WF_ATT_NOT_IMPLEMENTED, "❌ Não dispara",                         "—"   },
    { "wfscript.on_focus",      WF_ATT_NOT_IMPLEMENTED, "❌ Não dispara",                         "—"   },
    { "wfscript.on_blur",       WF_ATT_NOT_IMPLEMENTED, "❌ Não dispara",                         "—"   },
    { "wfscript.on_scroll",     WF_ATT_NOT_IMPLEMENTED, "❌ Não dispara",                         "—"   },
    { "wfscript.on_drag",       WF_ATT_NOT_IMPLEMENTED, "❌ Não dispara",                         "—"   },
    { "wfscript.on_drop",       WF_ATT_NOT_IMPLEMENTED, "❌ Não dispara",                         "—"   },
    { NULL, WF_ATT_OK, NULL, NULL }
};

/* ===================================================================
🎨 MACROS DE ATRIBUTOS
=================================================================== */
#define htmlATT(...)      .base.html    = { __VA_ARGS__ }
#define styleATT(...)     .base.style   = { __VA_ARGS__ }
#define scriptATT(...)    .base.script  = { __VA_ARGS__ }
#define waylandATT(...)   .base.wayland = { __VA_ARGS__ }
#define vulkanATT(...)    .base.vulkan  = { __VA_ARGS__ }
#define dockATT(...)      .base.dock    = { .enabled = true, __VA_ARGS__ }
#define mobileATT(...)    .base.mobile  = { .enabled = true, __VA_ARGS__ }
#define END               };

/* ===================================================================
🎯 ATALHOS
=================================================================== */
#define ID(x)           .id = x
#define TEXT(x)         .text = x
#define CLASS(x)        .cssClass = x
#define BG(x)           .backgroundColor = x
#define COLOR(x)        .color = x
#define FSIZE(x)        .fontSize = x
#define WIDTH(x)        .width = x
#define HEIGHT(x)       .height = x
#define ONCLICK(x)      .onclick = x
/* Em Uva: scriptATT(ONCLICK_SCREEN(1)),
   Em Banana: .base.script.onclick = WF_ONCLICK_SCREEN(1) */
#define WF_ONCLICK_SCREEN(screen_id) "screen:" #screen_id
#define ONCLICK_SCREEN(screen_id) .onclick = WF_ONCLICK_SCREEN(screen_id)

/* ===================================================================
🔍 LOG — UI NUNCA PARA
=================================================================== */
#define WF_LOG_WARN(category, name, msg) \
    fprintf(stderr, "[WolfStorm] ⚠️  %s.%s: %s\n", category, name, msg)

#define WF_LOG_ERROR(category, name, msg) \
    fprintf(stderr, "[WolfStorm] ❌ %s.%s: %s\n", category, name, msg)

#define WF_LOG_INFO(msg) \
    fprintf(stderr, "[WolfStorm] ℹ️  %s\n", msg)

/* ===================================================================
🔧 FUNÇÕES DE VALIDAÇÃO
=================================================================== */
static inline const WfAttEntry* wf_att_find_(const WfAttEntry *arr, const char *name) {
    if (!arr || !name) return NULL;
    for (const WfAttEntry *e = arr; e->name != NULL; e++) {
        if (strcmp(e->name, name) == 0) return e;
    }
    return NULL;
}

static inline bool wf_att_check_(const WfAttEntry *arr, const char *category, const char *name) {
    const WfAttEntry *e = wf_att_find_(arr, name);
    if (!e) {
        WF_LOG_WARN(category, name, "atributo desconhecido (ignorando)");
        return false;
    }
    switch (e->status) {
        case WF_ATT_OK:
            return true;
        case WF_ATT_NOT_IMPLEMENTED:
            WF_LOG_WARN(category, name, "não implementado (ignorando)");
            return false;
        case WF_ATT_NOT_TESTED:
            WF_LOG_WARN(category, name, "não testado (use com cuidado)");
            return true;
        case WF_ATT_DEPRECATED:
            WF_LOG_WARN(category, name, "depreciado");
            return true;
        case WF_ATT_BACKEND_UNAVAILABLE:
            WF_LOG_WARN(category, name, "backend indisponível (ignorando)");
            return false;
    }
    return false;
}

#define WF_HTML_CHECK(att_name) \
    wf_att_check_(WF_HTML_ATT_STATUS, "html", #att_name)

#define WF_CSS_CHECK(att_name) \
    wf_att_check_(WF_CSS_ATT_STATUS, "css", #att_name)
#define WF_DOCK_CHECK(att_name) \
    wf_att_check_(WF_DOCK_ATT_STATUS, "FoxDock", #att_name)

#define WF_WFSCRIPT_CHECK(att_name) \
    wf_att_check_(WF_WFSCRIPT_ATT_STATUS, "wfscript", #att_name)

/* ===================================================================
📊 DUMP
=================================================================== */
static inline void wf_att_dump(const WfAttEntry *arr, const char *category) {
    if (!arr || !category) return;
    printf("\n╔════════════════════════════════════════════════════════════╗\n");
    printf("║ 📊 Status dos Atributos — %-30s ║\n", category);
    printf("╠════════════════════════════════════════════════════════════╣\n");
    int ok = 0, not_impl = 0, not_tested = 0;
    for (const WfAttEntry *e = arr; e->name != NULL; e++) {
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
    printf("║ 📈 Resumo: ✅ %d | ❌ %d | ⚠️  %d                          ║\n", ok, not_impl, not_tested);
    printf("╚════════════════════════════════════════════════════════════╝\n");
}

static inline void wf_att_dump_all_2d(void) {
    printf("\n╔════════════════════════════════════════════════════════════╗\n");
    printf("║ 🎨 WolfStormATT — Status Completo de Atributos 2D         ║\n");
    printf("╚════════════════════════════════════════════════════════════╝\n");
    wf_att_dump(WF_HTML_ATT_STATUS, "HTML");
    wf_att_dump(WF_CSS_ATT_STATUS,  "CSS");
    wf_att_dump(WF_WFSCRIPT_ATT_STATUS, "WFscript (JS-like)");
    wf_att_dump(WF_DOCK_ATT_STATUS, "FoxDock");
}

/* ===================================================================
📋 ARRAYS ESTRUTURAIS — Containers da janela
=================================================================== */
typedef enum {
    WF_CONTAINER_HEAD = 0,
    WF_CONTAINER_FOOT,
    WF_CONTAINER_BODY,
    WF_CONTAINER_BODY3D,
    WF_CONTAINER_SIDEBAR_LEFT,
    WF_CONTAINER_SIDEBAR_RIGHT,
    WF_CONTAINER_DROPDOWN,
    WF_CONTAINER_LAYER,
    WF_CONTAINER_DIV,
    WF_CONTAINER_COUNT
} WfContainerType;

typedef struct {
    WfContainerType type;
    const char     *name;
    bool            required;
    bool            implemented;
} WfContainerSlot;

static const WfContainerSlot WF_WINDOW_CONTAINERS[] = {
    { WF_CONTAINER_HEAD,          "head",         false, true  },
    { WF_CONTAINER_FOOT,          "foot",         false, true  },
    { WF_CONTAINER_BODY,          "body",         true,  true  },
    { WF_CONTAINER_BODY3D,        "body3d",       false, true  },
    { WF_CONTAINER_SIDEBAR_LEFT,  "sidebarLeft",  false, true  },
    { WF_CONTAINER_SIDEBAR_RIGHT, "sidebarRight", false, true  },
    { WF_CONTAINER_DROPDOWN,      "dropdown",     false, true  },
    { WF_CONTAINER_LAYER,         "layer",        false, true  },
    { WF_CONTAINER_DIV,           "div",          false, true  },
    { WF_CONTAINER_COUNT, NULL, false, false }
};

static inline void wf_containers_dump(void) {
    printf("\n╔════════════════════════════════════════════════════════════╗\n");
    printf("║ 📋 Containers da Janela (wfWindow)                        ║\n");
    printf("╠════════════════════════════════════════════════════════════╣\n");
    for (const WfContainerSlot *s = WF_WINDOW_CONTAINERS; s->type != WF_CONTAINER_COUNT; s++) {
        const char *req = s->required ? "🔴 OBRIG" : "⚪ opcional";
        const char *impl = s->implemented ? "✅" : "❌";
        printf("║ %s [%s] %-20s                                ║\n", impl, req, s->name);
    }
    printf("╚════════════════════════════════════════════════════════════╝\n");
}

#ifdef __cplusplus
}
#endif
#endif /* WOLFSTORM_2DATT_H */
