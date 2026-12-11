//	###################################################################
/*
🔧 WolfStormAPI.h — API Procedural da DSL WolfStorm (🍅 TomateDSL)
═══════════════════════════════════════════════════════════════════════
Declara todas as funções de inicialização, manipulação e liberação
da DSL WolfStorm. A implementação está em WolfStormBackend.c.

USO:
    #include "WolfStormAPI.h"

    WfButton btn;
    wf_button_init(&btn);
    strncpy(btn.base.html.id, "btn_save", sizeof(btn.base.html.id) - 1);
═══════════════════════════════════════════════════════════════════════
*/
//	###################################################################

#ifndef WOLFSTORM_API_H
#define WOLFSTORM_API_H

#include "WolfStormTypes.h"
#include "WolfStormDSL.h"
#include "WolfStormDSL3D.h"
#include <stdio.h>
#include <stdbool.h>
#include <string.h>

#ifdef __cplusplus
extern "C" {
#endif

/* ===================================================================
🔍 LOG — UI NUNCA PARA (Regra #1)
=================================================================== */
#define WF_API_LOG_WARN(func_name, msg) \
    fprintf(stderr, "[WolfStormAPI] ⚠️  %s: %s\n", func_name, msg)

#define WF_API_LOG_ERROR(func_name, msg) \
    fprintf(stderr, "[WolfStormAPI] ❌ %s: %s\n", func_name, msg)

#define WF_API_LOG_INFO(msg) \
    fprintf(stderr, "[WolfStormAPI] ℹ️  %s\n", msg)

/* ===================================================================
🍅 TOMATEDSL — Inicialização da Janela
✅ NOVO: wf_window_init()
=================================================================== */
void wf_window_init(wfWindow *win);

/* ===================================================================
🍅 TOMATEDSL — Inicialização de Containers 2D
=================================================================== */
void wf_head_init(WFHead *head);
void wf_foot_init(WFFoot *foot);
void wf_body_init(WFBody *body);
void wf_sidebar_left_init(WFSidebarLeft *sl);
void wf_sidebar_right_init(WFSidebarRight *sr);
void wf_dropdown_down_init(WFDropdownDown *dd);
void wf_hamburger_left_init(WFSidebarHamburgerLeft *hb);
void wf_layer_init(WFLayer *layer, int layer_number);

/* FoxDock — elementos e composição 2D */
void wf_dock_area_init(WfDockArea *area, WfDockRegion region);
void wf_dock_panel_init(WfDockPanel *panel, WfDockRegion preferred_region);
void wf_special_dock_init(WfSpecialDock *dock, WfDockRegion region);
bool wf_window_add_dock_element(wfWindow *win, WfElementBase *element);
bool wf_element_add_child(WfElementBase *parent, WfElementBase *child);

/* ===================================================================
🍅 TOMATEDSL — Inicialização de Containers 3D
=================================================================== */
void wf_body3d_init(WFBody3D *body3d);
/* Define um asset glTF 2.0 (.gltf ou .glb) como fonte da cena body3d. */
bool wf_body3d_set_gltf_source(WFBody3D *body3d, const char *path);
void wf_mesh_init(WfMesh *mesh);
void wf_light3d_init(WfLight3D *light);
void wf_camera3d_init(WfCamera3D *camera);
void wf_material3d_init(WfMaterial3D *material);

/* ===================================================================
🍅 TOMATEDSL — Inicialização de Elementos Simples
=================================================================== */
void wf_button_init(WfButton *btn);
void wf_text_init(wfText *txt);
void wf_message_init(wfMessage *msg);
void wf_div_init(WFDiv *div);

/* ===================================================================
🍅 TOMATEDSL — Inicialização de Formulários
=================================================================== */
void wf_input_init(WfInput *input);
void wf_checkbox_init(WfCheckbox *checkbox);
void wf_radio_init(WfRadio *radio);
void wf_slider_init(WfSlider *slider);
void wf_select_init(WfSelect *select);
void wf_toggle_init(WfToggle *toggle);
void wf_progress_init(WfProgress *progress);
void wf_spinner_init(WfSpinner *spinner);

/* ===================================================================
🍅 TOMATEDSL — Inicialização de Multimídia
=================================================================== */
void wf_image_init(WfImage *image);
void wf_canvas_init(WfCanvas *canvas);
void wf_video_init(WfVideo *video);
void wf_audio_init(WfAudio *audio);

/* ===================================================================
🍅 TOMATEDSL — Inicialização de Layout Containers
=================================================================== */
void wf_grid_init(WfGrid *grid);
void wf_grid_finalize(WfGrid *grid);
void wf_flex_init(WfFlex *flex);
void wf_flex_finalize(WfFlex *flex);
void wf_scroll_init(WfScroll *scroll);
void wf_scroll_finalize(WfScroll *scroll);
void wf_tabs_init(WfTabs *tabs);
void wf_tabs_finalize(WfTabs *tabs);

/* Funções auxiliares */
void wf_grid_set_columns(WfGrid *grid, int columns);
void wf_grid_set_gap(WfGrid *grid, int gap);
void wf_flex_set_direction(WfFlex *flex, const char *direction);
void wf_scroll_set_overflow(WfScroll *scroll, const char *overflow_x, const char *overflow_y);
void wf_tabs_add_tab(WfTabs *tabs, const char *label);
void wf_tabs_set_active(WfTabs *tabs, int index);

/* ===================================================================
📜 WFscript — Funções para manipular callbacks JavaScript-like
=================================================================== */
void wf_script_set_onclick(WfElementBase *element, const char *callback);
void wf_script_set_onhover(WfElementBase *element, const char *callback);
void wf_script_set_onfocus(WfElementBase *element, const char *callback);
void wf_script_set_onblur(WfElementBase *element, const char *callback);
void wf_script_set_onkeydown(WfElementBase *element, const char *callback);
void wf_script_set_onkeyup(WfElementBase *element, const char *callback);
void wf_script_set_custom(WfElementBase *element, const char *event_name, const char *callback);

/* ===================================================================
🍅 TOMATEDSL — Liberação de Recursos
=================================================================== */
void wf_tree_free(wfWindow *win);

/* ===================================================================
🔧 FUNÇÕES AUXILIARES
=================================================================== */
const char* wf_elem_type_name(WfElemType type);
const char* wf_policy_3d_name(WfPolicy3D policy);
const char* wf_mode_name(WfWindowMode mode);

#ifdef __cplusplus
}
#endif

#endif /* WOLFSTORM_API_H */
