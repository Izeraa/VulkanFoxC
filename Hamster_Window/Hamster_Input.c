//	###################################################################
/*
🐹 Hamster_Input.c — Implementação do módulo Input
═══════════════════════════════════════════════════════════════════════
Responsabilidades:
• Dispatch de clicks (com navegação especial para btn_home/config/close)
• Dispatch de teclas (Tab, Shift+Tab, ESC)
• Foco e navegação por teclado
• Animações (placeholder — implementação simplificada)

CORREÇÕES APLICADAS:
✅ HwInputState *in (ponteiro, não valor)
✅ hw_input_tick_animations recebe HwContext *
✅ hw_input_dispatch_pointer_move recebe HwContext *
✅ Comentários quebrados corrigidos (barra-asterisco no lugar errado)
✅ Botões de navegação (btn_home, btn_config, btn_close)
✅ Tecla ESC fecha a aplicação
✅ Strings sem espaços no final
✅ Sem "extern" soltos: usa Hamster_Window.h e Hamster_Parse.h
✅ HwInputState vem de Hamster_Input_internal.h (definição única)
✅ focus_prev a partir de "nenhum foco" (-1) vai para o último elemento

Dependências:
• Hamster_Input.h (API pública)
• Hamster_Types.h (tipos base)
• <stdio.h>, <stdlib.h>, <string.h>, <math.h>
═══════════════════════════════════════════════════════════════════════
*/
//	###################################################################

#include "Hamster_Input.h"
#include "BatGalaxy.h"
#include "Hamster_Input_internal.h"
#include "Hamster_Window.h"
#include "Hamster_Parse.h"
#include "Hamster_Layers.h"
#include <errno.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

/* ===================================================================
Helpers — acesso ao estado Input
=================================================================== */
static inline HwInputState *hw_in_state(HwContext *ctx) {
    return hw_context_get_input(ctx);
}

/* ===================================================================
Event Listeners
=================================================================== */
int hw_input_register_listener(HwContext *ctx, HwEventListener listener) {
    if (!ctx) return -1;
    HwInputState *in = hw_in_state(ctx);
    if (!in) return -1;
    if (in->listener_count >= HW_MAX_EVENT_LISTENERS) return -1;
    in->listeners[in->listener_count++] = listener;
    return in->listener_count - 1;
}

/* ✅ CORRIGIDO: HwInputState *in (ponteiro) */
void hw_input_unregister_listener(HwContext *ctx, int id) {
    if (!ctx) return;
    HwInputState *in = hw_in_state(ctx);   /* ✅ Agora é ponteiro */
    if (!in || id < 0 || id >= in->listener_count) return;
    /* Marca como removido */
    in->listeners[id].element_id = -1;
}

/* ===================================================================
Focus Manager
=================================================================== */
bool hw_input_focus_next(HwContext *ctx) {
    if (!ctx) return false;
    HwUiState *ui = hw_context_get_ui_state(ctx);
    if (!ui) return false;
    int n = hw_context_get_element_count(ctx);
    if (n == 0) return false;
    ui->focused_id = (ui->focused_id + 1) % n;
    return true;
}

bool hw_input_focus_prev(HwContext *ctx) {
    if (!ctx) return false;
    HwUiState *ui = hw_context_get_ui_state(ctx);
    if (!ui) return false;
    int n = hw_context_get_element_count(ctx);
    if (n == 0) return false;
    ui->focused_id = (ui->focused_id <= 0) ? n - 1 : ui->focused_id - 1;
    return true;
}

void hw_input_set_focus(HwContext *ctx, int element_id) {
    if (!ctx) return;
    HwUiState *ui = hw_context_get_ui_state(ctx);
    if (ui) ui->focused_id = element_id;
}

int hw_input_get_focus(const HwContext *ctx) {
    if (!ctx) return -1;
    const HwUiState *ui = hw_context_get_ui_state_const(ctx);
    return ui ? ui->focused_id : -1;
}

/* ===================================================================
Animações
=================================================================== */
int hw_input_add_animation(HwContext *ctx, HwAnimation anim) {
    if (!ctx) return -1;
    HwInputState *in = hw_in_state(ctx);
    if (!in) return -1;
    if (in->animation_count >= HW_MAX_ANIMATIONS) return -1;
    in->animations[in->animation_count] = anim;
    return in->animation_count++;
}

/* ✅ CORRIGIDO: agora recebe HwContext * (ponteiro) */
void hw_input_tick_animations(HwContext *ctx, float delta_ms) {
    /* Implementação simplificada — não faz nada por enquanto */
    (void)ctx;
    (void)delta_ms;
}

int hw_input_get_animation_count(const HwContext *ctx) {
    if (!ctx) return 0;
    HwInputState *in = hw_in_state((HwContext *)ctx);
    return in ? in->animation_count : 0;
}

/* ===================================================================
Dispatch — Click
✅ NOVO: Botões de navegação especiais (btn_home, btn_config, btn_close)
=================================================================== */
static bool hw_input_dispatch_screen_action_(HwContext *ctx, const char *action) {
    static const char prefix[] = "screen:";
    if (!ctx || !action || strncmp(action, prefix, sizeof(prefix) - 1) != 0)
        return false;

    const char *number = action + sizeof(prefix) - 1;
    if (!*number || *number == '-') {
        fprintf(stderr, "[input] onclick screen inválido: '%s'\n", action);
        return true;
    }

    errno = 0;
    char *end = NULL;
    unsigned long parsed = strtoul(number, &end, 10);
    if (errno != 0 || end == number || *end != '\0' || parsed > UINT32_MAX) {
        fprintf(stderr, "[input] onclick screen inválido: '%s'\n", action);
        return true;
    }

    if (!hw_switch_screen(ctx, (uint32_t)parsed))
        fprintf(stderr, "[input] não foi possível abrir a screen %lu\n", parsed);
    else
        fprintf(stderr, "[input] onclick → screen %lu\n", parsed);
    return true;
}

static BatGalaxyState batgalaxy_estado;

void hw_input_dispatch_click(HwContext *ctx, int element_id) {
    if (!ctx || element_id < 0) return;
    HwElement *elements = hw_context_get_elements(ctx);
    int count = hw_context_get_element_count(ctx);
    HwUiState *ui = hw_context_get_ui_state(ctx);
    if (!elements || !ui || element_id >= count) return;
    HwElement *e = &elements[element_id];

    /* Comandos de camada (layer:mode:3d, layer:toggle:157, ...) vindos de engine_action. */
    {
        HwLayerState *layers = hw_context_get_layers(ctx);
        HwLayerActionResult lr = hw_layers_action(layers, e->engine_action);
        if (lr == HW_LACT_OK) { hw_context_layers_changed(ctx); return; }
        if (lr == HW_LACT_INVALID) {
            fprintf(stderr, "[input] comando de camada inválido: '%s'\n", e->engine_action);
            return;
        }
    }

    /* A navegação declarada no onclick tem precedência sobre os IDs reservados. */
    if (hw_input_dispatch_screen_action_(ctx, e->on_pointer_button)) return;

    /* Controles da janela inseridos automaticamente para toda Screen. */
    if (e->tag == HW_TAG_WINDOW_CONTROL && e->auto_generated) {
        if (e->generated_role == 4) {
            hw_context_minimize_window(ctx);
        } else if (e->generated_role == 5) {
            hw_context_toggle_maximize_window(ctx);
        } else if (e->generated_role == 6) {
            hw_stop(ctx);
        }
        return;
    }

    if (!strcmp(e->engine_action, "timeline:add_video")) {
        ui->timeline_video_added = true; return;
    }
    if (!strcmp(e->engine_action, "timeline:add_audio")) {
        ui->timeline_audio_added = true; return;
    }
    if (!strcmp(e->engine_action, "timeline:record") || !strcmp(e->engine_action, "timeline:cut")) {
        fprintf(stderr, "[input] ação visual da timeline: %s (backend não conectado)\n", e->engine_action);
        return;
    }
    if (!strcmp(e->engine_action, "ui_mode:auto")) {
        hw_auto_mode(ctx); return;
    }
    if (!strcmp(e->engine_action, "ui_mode:pc")) {
        hw_pc_mode(ctx); return;
    }
    if (!strcmp(e->engine_action, "ui_mode:cell")) {
        hw_cell_mode(ctx); return;
    }
    /* Triggers emitidos pela DSL e triggers móveis automáticos. */
    if (e->tag == HW_TAG_HAMBURGER_BUTTON && e->target_sidebar[0]) {
        for (int i = 0; i < count; ++i) if (!strcmp(elements[i].id, e->target_sidebar)) {
            hw_input_toggle_sidebar(ctx, i);
            elements[i].open = ui->sidebar_open_id == i;
            return;
        }
    }
    if (e->tag == HW_TAG_DROPDOWN_BUTTON && e->trigger_id[0]) {
        for (int i = 0; i < count; ++i) if (!strcmp(elements[i].id, e->trigger_id)) {
            hw_input_toggle_dropdown(ctx, i);
            elements[i].open = ui->dropdown_open_id == i;
            return;
        }
    }
    if (e->tag == HW_TAG_DROPDOWN_BUTTON) {
        for (int i = 0; i < count; ++i) if (elements[i].tag == HW_TAG_DROPDOWN &&
            !strcmp(elements[i].trigger_id, e->id)) {
            hw_input_toggle_dropdown(ctx, i);
            elements[i].open = ui->dropdown_open_id == i;
            return;
        }
    }

    /* Acoes prontas do BatGalaxy declaradas no onclick:
       window:close fecha, toggle_sidebar abre/fecha a sidebar. */
    {
        const char *acao = e->on_pointer_button[0] ? e->on_pointer_button
                                                   : e->engine_action;
        /* O BatGalaxy decide a resposta; o Hamster executa. */
        if (acao[0] && batgalaxy_dispatch(&batgalaxy_estado, acao))
            fprintf(stderr, "[batgalaxy] %s -> %s\n", e->id, acao);
        if (batgalaxy_estado.should_close) { hw_stop(ctx); return; }
        if (!strcmp(acao, "window:close")) {
            hw_stop(ctx);
            fprintf(stderr, "[input] window:close -> fechar\n");
            return;
        }
        if (!strcmp(acao, "toggle_sidebar") ||
            !strcmp(acao, "toggle_sidebar_right") ||
            !strcmp(acao, "toggle_menu_baixo")) {
            for (int i = 0; i < count; ++i) {
                if (elements[i].tag == HW_TAG_SIDEBAR ||
                    !strcmp(elements[i].id, "sidebar")) {
                    hw_input_toggle_sidebar(ctx, i);
                    elements[i].open = ui->sidebar_open_id == i;
                    fprintf(stderr, "[input] %s -> sidebar %s\n", acao,
                            elements[i].open ? "aberta" : "fechada");
                    return;
                }
            }
        }
    }

    /* ✅ NOVO: Botões de navegação especiais */
    if (strcmp(e->id, "btn_home") == 0) {
        hw_go_to_home(ctx);
        fprintf(stderr, "[input] 🏠 Home\n");
        return;
    }
    if (strcmp(e->id, "btn_config") == 0) {
        hw_go_to_config(ctx);
        fprintf(stderr, "[input] ⚙️  Config\n");
        return;
    }
    if (strcmp(e->id, "btn_close") == 0) {
        hw_stop(ctx);
        fprintf(stderr, "[input] ❌ Close\n");
        return;
    }

    /* Atualiza foco */
    ui->focused_id = element_id;
    fprintf(stderr, "[input] click no elemento %d (%s)\n", element_id, e->id);
}

/* ===================================================================
Dispatch — Pointer Move
✅ CORRIGIDO: agora recebe HwContext * (ponteiro)
=================================================================== */
void hw_input_dispatch_pointer_move(HwContext *ctx, float x, float y) {
    if (!ctx) return;
    /* TODO: implementar hit-test real */
    (void)x;
    (void)y;
}

/* ===================================================================
Dispatch — Key
✅ NOVO: ESC fecha a aplicação
=================================================================== */
void hw_input_dispatch_key(HwContext *ctx, uint32_t keysym) {
    if (!ctx) return;

    /* XKB_KEY_Tab = 0xff09 */
    if (keysym == 0xff09) {
        hw_input_focus_next(ctx);
        return;
    }

    /* XKB_KEY_ISO_Left_Tab = 0xfe20 */
    if (keysym == 0xfe20) {
        hw_input_focus_prev(ctx);
        return;
    }

    /* ✅ NOVO: XKB_KEY_Escape = 0xff1b → fecha app */
    if (keysym == 0xff1b) {
        hw_stop(ctx);
        fprintf(stderr, "[input] ESC → fechando app\n");
        return;
    }

    fprintf(stderr, "[input] tecla 0x%x\n", keysym);
}

/* ===================================================================
Dispatch — Dropdown Toggle
=================================================================== */
void hw_input_toggle_dropdown(HwContext *ctx, int element_id) {
    if (!ctx) return;
    HwUiState *ui = hw_context_get_ui_state(ctx);
    if (!ui) return;
    if (ui->dropdown_open_id == element_id) {
        ui->dropdown_open_id = -1;
    } else {
        ui->dropdown_open_id = element_id;
    }
}

/* ===================================================================
Dispatch — Sidebar Toggle
=================================================================== */
void hw_input_toggle_sidebar(HwContext *ctx, int element_id) {
    if (!ctx) return;
    HwUiState *ui = hw_context_get_ui_state(ctx);
    if (!ui) return;
    if (ui->sidebar_open_id == element_id) {
        ui->sidebar_open_id = -1;
    } else {
        ui->sidebar_open_id = element_id;
    }
    HwElement *elements = hw_context_get_elements(ctx);
    int count = hw_context_get_element_count(ctx);
    if (elements) for (int i = 0; i < count; ++i) {
        bool side_dock = elements[i].dock_enabled &&
            (!strcmp(elements[i].dock_region, "left") || !strcmp(elements[i].dock_region, "right")) &&
            (elements[i].tag == HW_TAG_DOCK_AREA || elements[i].tag == HW_TAG_DOCK_PANEL || elements[i].tag == HW_TAG_SPECIAL_DOCK);
        if (elements[i].tag == HW_TAG_SIDEBAR || side_dock)
            elements[i].open = (i == ui->sidebar_open_id);
    }
}
