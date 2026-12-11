//	###################################################################
/*
🐹 Hamster_Input.h — Módulo de Input da engine VulkanFox
═══════════════════════════════════════════════════════════════════════
Responsabilidades:
• Dispatch de clicks (dropdowns, sidebars, controles de janela, SPA)
• Foco e navegação por teclado (Tab/Shift+Tab/Enter/Space/Esc)
• Sistema de eventos com bubbling/capturing (propagação tipo DOM)
• Animações/transições (fade, slide, scale) com easing

CORREÇÕES APLICADAS:
✅ Comentários quebrados corrigidos (barra-asterisco no lugar errado)
✅ Todos os comentários de seção agora usam comentarios de bloco corretamente
✅ Comentários de campo em HwEvent, HwEventListener, HwAnimation corrigidos

Dependências:
• Hamster_Types.h (tipos base)
• Hamster_Parse.h (para ler elementos/UI state)
• Hamster_Render.h (para hit-test e visibilidade)

ARQUITETURA:
Este módulo NÃO conhece Wayland nem Vulkan.
Ele recebe eventos via callbacks registrados pelo Hamster_Window.c.
═══════════════════════════════════════════════════════════════════════
*/
//	###################################################################

#ifndef HAMSTER_INPUT_H
#define HAMSTER_INPUT_H

#include "Hamster_Types.h"

#ifdef __cplusplus
extern "C" {
#endif

/* ===================================================================
Tipos de evento
=================================================================== */
typedef enum {
    HW_EVENT_POINTER_ENTER,
    HW_EVENT_POINTER_LEAVE,
    HW_EVENT_POINTER_MOVE,
    HW_EVENT_POINTER_BUTTON,
    HW_EVENT_KEY_DOWN,
    HW_EVENT_KEY_UP,
    HW_EVENT_FOCUS,
    HW_EVENT_BLUR,
    HW_EVENT_CHANGE,
    HW_EVENT_CUSTOM
} HwEventType;

/* ===================================================================
Fases de propagação (bubbling/capturing)
=================================================================== */
typedef enum {
    HW_PHASE_CAPTURING,   /* da raiz até o alvo (top-down) */
    HW_PHASE_TARGET,      /* no próprio alvo */
    HW_PHASE_BUBBLING     /* do alvo até a raiz (bottom-up) */
} HwEventPhase;

/* ===================================================================
Estrutura de evento
=================================================================== */
typedef struct {
    HwEventType   type;
    int           target_id;       /* elemento que originou o evento */
    int           current_id;      /* elemento sendo processado agora */
    HwEventPhase  phase;
    float         x, y;            /* coordenadas do pointer (se aplicável) */
    uint32_t      key;             /* keycode (se aplicável) */
    uint32_t      button;          /* botão do mouse */
    bool          default_prevented;
    bool          propagation_stopped;
} HwEvent;

/* ===================================================================
Handler de eventos (callback)
=================================================================== */
typedef void (*HwEventHandler)(HwContext *ctx, const HwEvent *ev, void *user_data);

/* ===================================================================
Registro de listener
=================================================================== */
#define HW_MAX_EVENT_LISTENERS 256

typedef struct {
    HwEventType    type;
    int            element_id;     /* -1 = global */
    bool           capture;        /* true = capturing phase */
    HwEventHandler handler;
    void          *user_data;
} HwEventListener;

/* ===================================================================
Tipos de animação
=================================================================== */
typedef enum {
    HW_ANIM_NONE,
    HW_ANIM_FADE_IN,
    HW_ANIM_FADE_OUT,
    HW_ANIM_SLIDE_LEFT,
    HW_ANIM_SLIDE_RIGHT,
    HW_ANIM_SLIDE_UP,
    HW_ANIM_SLIDE_DOWN,
    HW_ANIM_SCALE_IN,
    HW_ANIM_SCALE_OUT,
    HW_ANIM_COLOR_BLEND
} HwAnimType;

/* ===================================================================
Curvas de easing
=================================================================== */
typedef enum {
    HW_EASE_LINEAR,
    HW_EASE_IN_QUAD,
    HW_EASE_OUT_QUAD,
    HW_EASE_IN_OUT_QUAD,
    HW_EASE_IN_CUBIC,
    HW_EASE_OUT_CUBIC,
    HW_EASE_IN_OUT_CUBIC
} HwEasing;

/* ===================================================================
Estrutura de animação
=================================================================== */
typedef struct {
    int         element_id;
    HwAnimType  type;
    HwEasing    easing;
    float       duration_ms;
    float       elapsed_ms;
    float       start_value[4];   /* x, y, w, h OU rgba */
    float       end_value[4];
    bool        active;
    bool        loop;
} HwAnimation;

#define HW_MAX_ANIMATIONS 64

/* ===================================================================
Gerenciador de foco
=================================================================== */
#define HW_MAX_FOCUSABLE 256

typedef struct {
    int  focusable_ids[HW_MAX_FOCUSABLE];
    int  focusable_count;
    int  focused_index;
    bool dirty;                /* precisa recalcular a lista? */
} HwFocusManager;

/* ===================================================================
API PÚBLICA — Dispatch de eventos
=================================================================== */
/* Dispatch de click no elemento idx (chamado pelo Wayland após hit-test) */
void hw_input_dispatch_click(HwContext *ctx, int idx);
void hw_input_toggle_dropdown(HwContext *ctx, int element_id);
void hw_input_toggle_sidebar(HwContext *ctx, int element_id);

/* Dispatch de tecla pressionada (chamado pelo Wayland) */
void hw_input_dispatch_key(HwContext *ctx, uint32_t keysym);

/* Dispatch de pointer move (chamado pelo Wayland) */
void hw_input_dispatch_pointer_move(HwContext *ctx, float x, float y);

/* Dispatch de pointer button (chamado pelo Wayland) */
void hw_input_dispatch_pointer_button(HwContext *ctx, float x, float y,
                                      uint32_t button, bool pressed);

/* ===================================================================
API PÚBLICA — Sistema de eventos (bubbling/capturing)
=================================================================== */
/* Registra um listener de evento.
   element_id = -1 para listener global.
   capture = true para capturing phase, false para bubbling. */
bool hw_input_add_event_listener(HwContext *ctx, int element_id,
                                 HwEventType type, bool capture,
                                 HwEventHandler handler, void *user_data);

/* Remove um listener previamente registrado. */
bool hw_input_remove_event_listener(HwContext *ctx, int element_id,
                                    HwEventType type, HwEventHandler handler);

/* Dispatch manual de um evento (propaga capturing → target → bubbling). */
bool hw_input_dispatch_event(HwContext *ctx, HwEvent *ev);

/* Para a propagação do evento atual. */
void hw_input_stop_propagation(HwEvent *ev);

/* Previne o comportamento padrão do evento. */
void hw_input_prevent_default(HwEvent *ev);

/* ===================================================================
API PÚBLICA — Foco e navegação
=================================================================== */
/* Foca um elemento específico. */
bool hw_input_focus_element(HwContext *ctx, int element_id);

/* Foca o próximo elemento (Tab). */
bool hw_input_focus_next(HwContext *ctx);

/* Foca o elemento anterior (Shift+Tab). */
bool hw_input_focus_prev(HwContext *ctx);

/* Retorna o ID do elemento atualmente focado (-1 se nenhum). */
int hw_input_get_focused_id(const HwContext *ctx);

/* Verifica se um elemento é focável. */
bool hw_input_is_focusable(const HwContext *ctx, int element_id);

/* Invalida a lista de elementos focáveis (recalcula na próxima navegação). */
void hw_input_invalidate_focus_list(HwContext *ctx);

/* ===================================================================
API PÚBLICA — Animações
=================================================================== */
/* Inicia uma animação pré-definida em um elemento. */
bool hw_input_animate(HwContext *ctx, int element_id, HwAnimType type,
                      float duration_ms, HwEasing easing);

/* Inicia uma animação de retângulo (x, y, w, h). */
bool hw_input_animate_rect(HwContext *ctx, int element_id,
                           float x0, float y0, float w0, float h0,
                           float x1, float y1, float w1, float h1,
                           float duration_ms, HwEasing easing);

/* Inicia uma animação de cor (rgba). */
bool hw_input_animate_color(HwContext *ctx, int element_id,
                            const float rgba0[4], const float rgba1[4],
                            float duration_ms, HwEasing easing);

/* Para todas as animações de um elemento. */
void hw_input_stop_animation(HwContext *ctx, int element_id);

/* Para todas as animações. */
void hw_input_stop_all_animations(HwContext *ctx);

/* Retorna o número de animações ativas. */
int hw_input_get_animation_count(const HwContext *ctx);

/* Avança as animações pelo delta_ms (chamar no loop principal). */
void hw_input_tick_animations(HwContext *ctx, float delta_ms);

#ifdef __cplusplus
}
#endif

#endif /* HAMSTER_INPUT_H */
