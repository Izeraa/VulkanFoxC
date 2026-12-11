//	###################################################################
/*
🐺⚡ WolfStormBackend.c — Implementação da DSL WolfStorm
═══════════════════════════════════════════════════════════════════════
SINGLE-HEADER (estilo STB). Incluído por WolfStorm.h quando
WOLFSTORM_IMPLEMENTATION está definido.

CORREÇÕES NESTA VERSÃO:
✅ Este arquivo NUNCA era compilado: o WolfStorm.h definia
   WOLFSTORM_IMPLEMENTATION_DONE antes de incluí-lo, e o guard abaixo
   pulava tudo. Isso escondia os erros seguintes.
✅ Alinhado com WolfStormTypes.h (a fonte única de tipos):
   • tipos corretos: WFHead, WFFoot, WFBody, WFDiv, WFLayer, WfMesh...
     (antes: wfHead, wfFoot, wfBody... que não existem)
   • removidos campos inexistentes (base->visible/enabled, txt->underline,
     cam->near/far, WF_MAX_TABS, tabs->tabs, wfAccordion/wfCard/...)
   • wfText.content / wfMessage.content são const char* → NULL
     (antes: strncpy() sobre ponteiro = escrita em memória inválida)
✅ Alinhado com WolfStormAPI.h: nomes e assinaturas (sidebar_left/right,
   dropdown_down, hamburger_left, tabs void, ...)
✅ Implementadas as funções declaradas e que faltavam: finalize,
   setters de grid/flex/scroll, wf_script_set, wf_elem_type_name,
   wf_policy_3d_name, wf_mode_name
✅ Camadas padrão usam as constantes WF_L2D_* (antes: 150, que é 3D)
✅ Cópia de strings sempre com terminador (helper wf_copy_)

REGRA #1 — UI NUNCA PARA: funções com ponteiro NULL só retornam.
═══════════════════════════════════════════════════════════════════════
*/
//	###################################################################

#ifdef WOLFSTORM_IMPLEMENTATION
#ifndef WOLFSTORM_IMPLEMENTATION_DONE
#define WOLFSTORM_IMPLEMENTATION_DONE

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

#ifdef __cplusplus
extern "C" {
#endif

/* ===================================================================
🔧 Helpers
=================================================================== */
/* Copia com truncamento seguro e SEMPRE termina em '\0' */
static void wf_copy_(char *dst, size_t cap, const char *src) {
    if (!dst || cap == 0) return;
    if (!src) { dst[0] = '\0'; return; }
    size_t n = strlen(src);
    if (n >= cap) n = cap - 1;
    memcpy(dst, src, n);
    dst[n] = '\0';
}

#define WF_COPY(field, src) wf_copy_((field), sizeof(field), (src))

/* Zera o elemento e preenche os padrões comuns */
static void wf_base_init_(WfElementBase *base, WfElemType type, int layer) {
    if (!base) return;
    memset(base, 0, sizeof(*base));
    base->type  = type;
    base->layer = layer;
    base->open  = false;
    base->parent = NULL;
    base->child_count = 0;
    WF_COPY(base->style.fontFamily, "Comfortaa");
    WF_COPY(base->style.fontSize,   "14px");
}

/* ===================================================================
🪟 Janela
=================================================================== */
void wf_window_init(wfWindow *win) {
    if (!win) return;
    memset(win, 0, sizeof(*win));
    WF_COPY(win->title, "VulkanFox");
    win->width      = 1280;
    win->height     = 720;
    win->active_3d  = false;
    win->policy_3d  = WF_3D_FLAT;
    win->layer_count = 0;
    fprintf(stderr, "[WolfStorm] janela inicializada (%s)\n", win->title);
}

/* ===================================================================
📦 Containers 2D
=================================================================== */
void wf_head_init(WFHead *head) {
    if (!head) return;
    wf_base_init_(&head->base, WF_ELEM_HEAD, WF_L2D_CHROME);
    head->height = 48;
    WF_COPY(head->base.style.backgroundColor, "#2d3748");
    WF_COPY(head->base.style.color,           "#ffffff");
}

void wf_foot_init(WFFoot *foot) {
    if (!foot) return;
    wf_base_init_(&foot->base, WF_ELEM_FOOT, WF_L2D_CHROME);
    foot->height = 32;
    WF_COPY(foot->base.style.backgroundColor, "#1a202c");
    WF_COPY(foot->base.style.color,           "#a0aec0");
}

void wf_body_init(WFBody *body) {
    if (!body) return;
    wf_base_init_(&body->base, WF_ELEM_BODY, WF_L2D_CONTENT);
}

void wf_sidebar_left_init(WFSidebarLeft *sl) {
    if (!sl) return;
    wf_base_init_(&sl->base, WF_ELEM_SIDEBAR, WF_L2D_SIDEBAR);
    sl->width = 200;
    WF_COPY(sl->side, "left");
    WF_COPY(sl->base.style.backgroundColor, "#4a5568");
}

void wf_sidebar_right_init(WFSidebarRight *sr) {
    if (!sr) return;
    wf_base_init_(&sr->base, WF_ELEM_SIDEBAR, WF_L2D_SIDEBAR);
    sr->width = 200;
    WF_COPY(sr->side, "right");
    WF_COPY(sr->base.style.backgroundColor, "#4a5568");
}

void wf_dropdown_down_init(WFDropdownDown *dd) {
    if (!dd) return;
    wf_base_init_(&dd->base, WF_ELEM_DROPDOWN, WF_L2D_TRIGGER);
    WF_COPY(dd->direction, "down");
    WF_COPY(dd->base.style.backgroundColor, "#2d3748");
}

void wf_hamburger_left_init(WFSidebarHamburgerLeft *hb) {
    if (!hb) return;
    wf_base_init_(&hb->base, WF_ELEM_HAMBURGER, WF_L2D_TRIGGER);
    hb->width = 48;
    WF_COPY(hb->side, "left");
    WF_COPY(hb->base.style.backgroundColor, "#3b82f6");
}

/* ===================================================================
FoxDock — inicialização e composição declarativa
=================================================================== */
static WfDockOrientation wf_dock_default_orientation_(WfDockRegion region) {
    return (region == WF_DOCK_LEFT || region == WF_DOCK_RIGHT)
        ? WF_DOCK_VERTICAL : WF_DOCK_HORIZONTAL;
}

void wf_dock_area_init(WfDockArea *area, WfDockRegion region) {
    if (!area) return;
    wf_base_init_(&area->base, WF_ELEM_DOCK_AREA, WF_L2D_BOX);
    area->base.dock.enabled = true;
    area->base.dock.accepts_panels = true;
    area->base.dock.resizable = true;
    area->base.dock.region = region;
    area->base.dock.orientation = wf_dock_default_orientation_(region);
}

void wf_dock_panel_init(WfDockPanel *panel, WfDockRegion preferred_region) {
    if (!panel) return;
    wf_base_init_(&panel->base, WF_ELEM_DOCK_PANEL, WF_L2D_BOX);
    panel->base.dock.enabled = true;
    panel->base.dock.movable = true;
    panel->base.dock.resizable = true;
    panel->base.dock.region = preferred_region;
    panel->base.dock.orientation = wf_dock_default_orientation_(preferred_region);
}

void wf_special_dock_init(WfSpecialDock *dock, WfDockRegion region) {
    if (!dock) return;
    wf_base_init_(&dock->base, WF_ELEM_SPECIAL_DOCK, WF_L2D_BOX);
    dock->base.dock.enabled = true;
    dock->base.dock.accepts_panels = true;
    dock->base.dock.movable = true;
    dock->base.dock.resizable = true;
    dock->base.dock.region = region;
    dock->base.dock.orientation = wf_dock_default_orientation_(region);
}

bool wf_window_add_dock_element(wfWindow *win, WfElementBase *element) {
    if (!win || !element) return false;
    if (element->type != WF_ELEM_DOCK_AREA &&
        element->type != WF_ELEM_DOCK_PANEL &&
        element->type != WF_ELEM_SPECIAL_DOCK &&
        element->type != WF_ELEM_TIMELINE) {
        fprintf(stderr, "[WolfStorm] aviso: elemento não é DockArea, DockPanel ou SpecialDock\n");
        return false;
    }
    for (int i = 0; i < win->dock_element_count; i++)
        if (win->dock_elements[i] == element) return true;
    if (win->dock_element_count >= WF_MAX_ITEMS) {
        fprintf(stderr, "[WolfStorm] aviso: limite de elementos FoxDock atingido\n");
        return false;
    }
    win->dock_elements[win->dock_element_count++] = element;
    return true;
}

bool wf_element_add_child(WfElementBase *parent, WfElementBase *child) {
    if (!parent || !child || parent == child) return false;
    for (int i = 0; i < parent->child_count; i++)
        if (parent->children[i] == child) return true;
    if (parent->child_count >= WF_MAX_CHILDREN) {
        fprintf(stderr, "[WolfStorm] aviso: limite de filhos do elemento atingido\n");
        return false;
    }
    if (child->parent && child->parent != parent) {
        fprintf(stderr, "[WolfStorm] aviso: elemento já pertence a outro pai\n");
        return false;
    }
    parent->children[parent->child_count++] = child;
    child->parent = parent;
    return true;
}

void wf_layer_init(WFLayer *layer, int layer_number) {
    if (!layer) return;
    wf_base_init_(&layer->base, WF_ELEM_LAYER, layer_number);
    layer->layer_number = layer_number;
}

/* ===================================================================
🎮 Containers / elementos 3D
=================================================================== */
void wf_body3d_init(WFBody3D *body3d) {
    if (!body3d) return;
    wf_base_init_(&body3d->base, WF_ELEM_BODY3D, 1);
    body3d->ambient_light[0] = 0.1f;
    body3d->ambient_light[1] = 0.1f;
    body3d->ambient_light[2] = 0.1f;
    body3d->ambient_light[3] = 1.0f;
}

bool wf_body3d_set_gltf_source(WFBody3D *body3d, const char *path) {
    if (!body3d || !path || !path[0]) return false;
    const char *ext = strrchr(path, '.');
    if (!ext || (strcasecmp(ext, ".gltf") != 0 && strcasecmp(ext, ".glb") != 0)) {
        WF_API_LOG_WARN("wf_body3d_set_gltf_source", "a fonte precisa terminar em .gltf ou .glb");
        return false;
    }
    if (strlen(path) >= sizeof(body3d->scene_file)) {
        WF_API_LOG_WARN("wf_body3d_set_gltf_source", "caminho do asset glTF longo demais");
        return false;
    }
    WF_COPY(body3d->scene_file, path);
    return true;
}

void wf_mesh_init(WfMesh *mesh) {
    if (!mesh) return;
    wf_base_init_(&mesh->base, WF_ELEM_MESH, 1);
    mesh->scale[0] = mesh->scale[1] = mesh->scale[2] = 1.0f;
}

void wf_light3d_init(WfLight3D *light) {
    if (!light) return;
    wf_base_init_(&light->base, WF_ELEM_LIGHT3D, 1);
    light->light_type = WF_LIGHT_POINT;
    light->color[0] = light->color[1] = light->color[2] = light->color[3] = 1.0f;
    light->range = 10.0f;
    light->spot_angle = 45.0f;
}

void wf_camera3d_init(WfCamera3D *camera) {
    if (!camera) return;
    wf_base_init_(&camera->base, WF_ELEM_CAMERA3D, 1);
    camera->camera_type = WF_CAMERA_PERSPECTIVE;
    camera->fov        = 60.0f;
    camera->near_plane = 0.1f;
    camera->far_plane  = 1000.0f;
    camera->ortho_size = 10.0f;
}

void wf_material3d_init(WfMaterial3D *material) {
    if (!material) return;
    wf_base_init_(&material->base, WF_ELEM_MATERIAL3D, 1);
    material->material_type = WF_MAT_STANDARD;
    material->metallic  = 0.0f;
    material->roughness = 0.5f;
    material->opacity   = 1.0f;
}

/* ===================================================================
📝 Elementos simples
=================================================================== */
void wf_button_init(WfButton *btn) {
    if (!btn) return;
    wf_base_init_(&btn->base, WF_ELEM_BUTTON, WF_L2D_ELEMENT);
    WF_COPY(btn->base.style.width,            "120px");
    WF_COPY(btn->base.style.height,           "40px");
    WF_COPY(btn->base.style.borderRadius,     "6px");
    WF_COPY(btn->base.style.backgroundColor,  "#3b82f6");
    WF_COPY(btn->base.style.color,            "#ffffff");
}

void wf_text_init(wfText *txt) {
    if (!txt) return;
    wf_base_init_(&txt->base, WF_ELEM_TEXT, WF_L2D_TEXT);
    txt->content = NULL;               /* const char*: aponta para literal do usuário */
    txt->bold = false;
    txt->italic = false;
    WF_COPY(txt->base.style.color, "#ffffff");
}

void wf_message_init(wfMessage *msg) {
    if (!msg) return;
    wf_base_init_(&msg->base, WF_ELEM_MESSAGE, WF_L2D_TEXT);
    msg->content = NULL;
    msg->Event = 'I';                  /* Info por padrão */
    WF_COPY(msg->base.style.backgroundColor, "#dbeafe");
    WF_COPY(msg->base.style.color,           "#1e40af");
}

void wf_div_init(WFDiv *div) {
    if (!div) return;
    wf_base_init_(&div->base, WF_ELEM_DIV, WF_L2D_BOX);
}

/* ===================================================================
📋 Formulários
=================================================================== */
void wf_input_init(WfInput *input) {
    if (!input) return;
    wf_base_init_(&input->base, WF_ELEM_INPUT, WF_L2D_ELEMENT);
    WF_COPY(input->input_type, "text");
    input->maxlength = 256;
}

void wf_checkbox_init(WfCheckbox *checkbox) {
    if (!checkbox) return;
    wf_base_init_(&checkbox->base, WF_ELEM_CHECKBOX, WF_L2D_ELEMENT);
}

void wf_radio_init(WfRadio *radio) {
    if (!radio) return;
    wf_base_init_(&radio->base, WF_ELEM_RADIO, WF_L2D_ELEMENT);
}

void wf_slider_init(WfSlider *slider) {
    if (!slider) return;
    wf_base_init_(&slider->base, WF_ELEM_SLIDER, WF_L2D_ELEMENT);
    slider->min_value = 0.0f;
    slider->max_value = 100.0f;
    slider->step = 1.0f;
}

void wf_select_init(WfSelect *select) {
    if (!select) return;
    wf_base_init_(&select->base, WF_ELEM_SELECT, WF_L2D_ELEMENT);
    select->selected_index = -1;
}

void wf_toggle_init(WfToggle *toggle) {
    if (!toggle) return;
    wf_base_init_(&toggle->base, WF_ELEM_TOGGLE, WF_L2D_ELEMENT);
    WF_COPY(toggle->on_text,  "ON");
    WF_COPY(toggle->off_text, "OFF");
}

void wf_progress_init(WfProgress *progress) {
    if (!progress) return;
    wf_base_init_(&progress->base, WF_ELEM_PROGRESS, WF_L2D_ELEMENT);
    progress->max_value = 100.0f;
}

void wf_spinner_init(WfSpinner *spinner) {
    if (!spinner) return;
    wf_base_init_(&spinner->base, WF_ELEM_SPINNER, WF_L2D_ELEMENT);
    spinner->active = true;
    WF_COPY(spinner->size, "medium");
}

/* ===================================================================
🖼️ Multimídia
=================================================================== */
void wf_image_init(WfImage *image) {
    if (!image) return;
    wf_base_init_(&image->base, WF_ELEM_IMAGE, WF_L2D_ELEMENT);
    WF_COPY(image->loading, "lazy");
}

void wf_canvas_init(WfCanvas *canvas) {
    if (!canvas) return;
    wf_base_init_(&canvas->base, WF_ELEM_CANVAS, WF_L2D_ELEMENT);
    canvas->width = 300;
    canvas->height = 150;
    WF_COPY(canvas->context, "2d");
    canvas->render_context = NULL;
}

void wf_video_init(WfVideo *video) {
    if (!video) return;
    wf_base_init_(&video->base, WF_ELEM_VIDEO, WF_L2D_ELEMENT);
    video->volume = 1.0f;
    video->controls = true;
}

void wf_audio_init(WfAudio *audio) {
    if (!audio) return;
    wf_base_init_(&audio->base, WF_ELEM_AUDIO, WF_L2D_ELEMENT);
    audio->volume = 1.0f;
    audio->controls = true;
}

/* ===================================================================
📐 Layout containers
=================================================================== */
void wf_grid_init(WfGrid *grid) {
    if (!grid) return;
    wf_base_init_(&grid->base, WF_ELEM_GRID, WF_L2D_BOX);
    grid->columns = 1;
    grid->rows = 1;
    grid->gap = 10;
    grid->column_gap = 10;
    grid->row_gap = 10;
    WF_COPY(grid->justify_items, "start");
    WF_COPY(grid->align_items,   "start");
}

void wf_flex_init(WfFlex *flex) {
    if (!flex) return;
    wf_base_init_(&flex->base, WF_ELEM_FLEX, WF_L2D_BOX);
    WF_COPY(flex->direction,        "row");
    WF_COPY(flex->wrap,             "nowrap");
    WF_COPY(flex->justify_content,  "flex-start");
    WF_COPY(flex->align_items,      "stretch");
    flex->gap = 0;
}

void wf_scroll_init(WfScroll *scroll) {
    if (!scroll) return;
    wf_base_init_(&scroll->base, WF_ELEM_SCROLL, WF_L2D_BOX);
    WF_COPY(scroll->overflow_x,      "hidden");
    WF_COPY(scroll->overflow_y,      "auto");
    WF_COPY(scroll->scroll_behavior, "auto");
    scroll->show_scrollbar = true;
}

void wf_tabs_init(WfTabs *tabs) {
    if (!tabs) return;
    wf_base_init_(&tabs->base, WF_ELEM_TABS, WF_L2D_BOX);
    tabs->tab_count = 0;
    tabs->active_tab = -1;
    WF_COPY(tabs->position, "top");
}

/* finalize: usados pelos macros Layout Block / Layout *_End.
   Normalizam valores inválidos (Regra #1: nunca falham). */
void wf_grid_finalize(WfGrid *grid) {
    if (!grid) return;
    if (grid->columns < 1) grid->columns = 1;
    if (grid->rows < 1)    grid->rows = 1;
}

void wf_flex_finalize(WfFlex *flex) {
    if (!flex) return;
    if (!flex->direction[0]) WF_COPY(flex->direction, "row");
}

void wf_scroll_finalize(WfScroll *scroll) { (void)scroll; }

void wf_tabs_finalize(WfTabs *tabs) {
    if (!tabs) return;
    if (tabs->tab_count > 0 && tabs->active_tab < 0) tabs->active_tab = 0;
}

/* ===================================================================
🔧 Auxiliares de layout
=================================================================== */
void wf_grid_set_columns(WfGrid *grid, int columns) {
    if (!grid) return;
    if (columns < 1) {
        fprintf(stderr, "[WolfStorm] ⚠️  grid: columns inválido (%d), ignorado\n", columns);
        return;
    }
    grid->columns = columns;
}

void wf_grid_set_gap(WfGrid *grid, int gap) {
    if (!grid) return;
    if (gap < 0) gap = 0;
    grid->gap = grid->column_gap = grid->row_gap = gap;
}

void wf_flex_set_direction(WfFlex *flex, const char *direction) {
    if (!flex || !direction) return;
    WF_COPY(flex->direction, direction);
}

void wf_scroll_set_overflow(WfScroll *scroll, const char *overflow_x, const char *overflow_y) {
    if (!scroll) return;
    if (overflow_x) WF_COPY(scroll->overflow_x, overflow_x);
    if (overflow_y) WF_COPY(scroll->overflow_y, overflow_y);
}

void wf_tabs_add_tab(WfTabs *tabs, const char *label) {
    if (!tabs || !label) return;
    int cap = (int)(sizeof(tabs->tab_labels) / sizeof(tabs->tab_labels[0]));
    if (tabs->tab_count >= cap) {
        fprintf(stderr, "[WolfStorm] ⚠️  tabs: limite de %d abas atingido, ignorada\n", cap);
        return;
    }
    wf_copy_(tabs->tab_labels[tabs->tab_count], sizeof(tabs->tab_labels[0]), label);
    tabs->tab_count++;
    if (tabs->active_tab < 0) tabs->active_tab = 0;
}

void wf_tabs_set_active(WfTabs *tabs, int index) {
    if (!tabs) return;
    if (index < 0 || index >= tabs->tab_count) {
        fprintf(stderr, "[WolfStorm] ⚠️  tabs: índice inválido (%d), ignorado\n", index);
        return;
    }
    tabs->active_tab = index;
}

/* ===================================================================
📜 WFscript — callbacks JavaScript-like
=================================================================== */
void wf_script_set_onclick(WfElementBase *e, const char *cb)   { if (e) WF_COPY(e->script.onclick,      cb); }
void wf_script_set_onhover(WfElementBase *e, const char *cb)   { if (e) WF_COPY(e->script.onmouseenter, cb); }
void wf_script_set_onfocus(WfElementBase *e, const char *cb)   { if (e) WF_COPY(e->script.onfocus,      cb); }
void wf_script_set_onblur(WfElementBase *e, const char *cb)    { if (e) WF_COPY(e->script.onblur,       cb); }
void wf_script_set_onkeydown(WfElementBase *e, const char *cb) { if (e) WF_COPY(e->script.onkeydown,    cb); }
void wf_script_set_onkeyup(WfElementBase *e, const char *cb)   { if (e) WF_COPY(e->script.onkeyup,      cb); }

void wf_script_set_custom(WfElementBase *e, const char *event_name, const char *cb) {
    if (!e || !event_name) return;
    struct { const char *name; char *dst; size_t cap; } map[] = {
        { "onclick",      e->script.onclick,      sizeof(e->script.onclick)      },
        { "ondblclick",   e->script.ondblclick,   sizeof(e->script.ondblclick)   },
        { "onmouseenter", e->script.onmouseenter, sizeof(e->script.onmouseenter) },
        { "onmouseleave", e->script.onmouseleave, sizeof(e->script.onmouseleave) },
        { "onkeydown",    e->script.onkeydown,    sizeof(e->script.onkeydown)    },
        { "onkeyup",      e->script.onkeyup,      sizeof(e->script.onkeyup)      },
        { "onfocus",      e->script.onfocus,      sizeof(e->script.onfocus)      },
        { "onblur",       e->script.onblur,       sizeof(e->script.onblur)       },
        { "onchange",     e->script.onchange,     sizeof(e->script.onchange)     },
        { "oninput",      e->script.oninput,      sizeof(e->script.oninput)      },
    };
    for (size_t i = 0; i < sizeof(map) / sizeof(map[0]); i++) {
        if (strcmp(map[i].name, event_name) == 0) {
            wf_copy_(map[i].dst, map[i].cap, cb);
            return;
        }
    }
    fprintf(stderr, "[WolfStorm] ⚠️  evento desconhecido '%s' (ignorado)\n", event_name);
}

/* ===================================================================
🏷️ Nomes
=================================================================== */
const char* wf_elem_type_name(WfElemType type) {
    switch (type) {
        case WF_ELEM_BUTTON:     return "button";
        case WF_ELEM_TEXT:       return "text";
        case WF_ELEM_MESSAGE:    return "message";
        case WF_ELEM_DIV:        return "div";
        case WF_ELEM_DROPDOWN:   return "dropdown";
        case WF_ELEM_SIDEBAR:    return "sidebar";
        case WF_ELEM_HAMBURGER:  return "hamburger";
        case WF_ELEM_LAYER:      return "layer";
        case WF_ELEM_HEAD:       return "head";
        case WF_ELEM_FOOT:       return "foot";
        case WF_ELEM_BODY:       return "body";
        case WF_ELEM_BODY3D:     return "body3d";
        case WF_ELEM_MESH:       return "mesh";
        case WF_ELEM_LIGHT3D:    return "light3d";
        case WF_ELEM_CAMERA3D:   return "camera3d";
        case WF_ELEM_MATERIAL3D: return "material3d";
        case WF_ELEM_INPUT:      return "input";
        case WF_ELEM_CHECKBOX:   return "checkbox";
        case WF_ELEM_RADIO:      return "radio";
        case WF_ELEM_SLIDER:     return "slider";
        case WF_ELEM_SELECT:     return "select";
        case WF_ELEM_TOGGLE:     return "toggle";
        case WF_ELEM_PROGRESS:   return "progress";
        case WF_ELEM_SPINNER:    return "spinner";
        case WF_ELEM_IMAGE:      return "image";
        case WF_ELEM_CANVAS:     return "canvas";
        case WF_ELEM_VIDEO:      return "video";
        case WF_ELEM_AUDIO:      return "audio";
        case WF_ELEM_GRID:       return "grid";
        case WF_ELEM_FLEX:       return "flex";
        case WF_ELEM_SCROLL:     return "scroll";
        case WF_ELEM_TABS:       return "tabs";
        case WF_ELEM_ACCORDION:  return "accordion";
        case WF_ELEM_CARD:       return "card";
        case WF_ELEM_MODAL:      return "modal";
        case WF_ELEM_TOOLTIP:    return "tooltip";
        case WF_ELEM_TOAST:      return "toast";
        case WF_ELEM_TABLE:      return "table";
        case WF_ELEM_LIST:       return "list";
        case WF_ELEM_TREEVIEW:   return "treeview";
        case WF_ELEM_CHART:      return "chart";
        case WF_ELEM_MINIAPP:    return "miniapp";
        case WF_ELEM_LIGHTAPP:   return "lightapp";
        case WF_ELEM_DOCK_AREA:  return "dockarea";
        case WF_ELEM_DOCK_PANEL: return "dockpanel";
        case WF_ELEM_SPECIAL_DOCK: return "specialdock";
        case WF_ELEM_TIMELINE: return "timeline";
        default:                 return "unknown";
    }
}

const char* wf_policy_3d_name(WfPolicy3D policy) {
    switch (policy) {
        case WF_3D_FLAT:  return "flat";
        case WF_3D_MIXED: return "mixed";
        case WF_3D_FULL:  return "full";
        default:          return "unknown";
    }
}

const char* wf_mode_name(WfWindowMode mode) {
    switch (mode) {
        case WF_MODE_3D:       return "3D";
        case WF_MODE_2D:       return "2D";
        case WF_MODE_MINIAPP:  return "MiniApp";
        case WF_MODE_LIGHTAPP: return "LightApp";
        case WF_MODE_EDIT3D:   return "Edit3D";
        default:               return "unknown";
    }
}

/* wf_tree_free() está em WolfTree.h (não dá free em elementos static). */

#ifdef __cplusplus
}
#endif

#endif /* WOLFSTORM_IMPLEMENTATION_DONE */
#endif /* WOLFSTORM_IMPLEMENTATION */
