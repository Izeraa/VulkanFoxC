//	###################################################################
/*
🐹 Hamster_Input_internal.h — Definição interna da estrutura HwInputState
═══════════════════════════════════════════════════════════════════════
Definição ÚNICA de HwInputState. Usado APENAS por:
• Hamster_Input.c   (acesso aos campos)
• Hamster_Window.c  (alocar/liberar o estado dentro do HwContext)
NÃO incluir em outros módulos — use Hamster_Input.h (API pública).

Antes esta struct estava copiada em Hamster_Input.c e Hamster_Window.c.
Se uma cópia mudasse sem a outra, a memória seria corrompida sem aviso.
═══════════════════════════════════════════════════════════════════════
*/
//	###################################################################

#ifndef HAMSTER_INPUT_INTERNAL_H
#define HAMSTER_INPUT_INTERNAL_H

#include "Hamster_Types.h"
#include "Hamster_Input.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct HwInputState {
    HwEventListener listeners[HW_MAX_EVENT_LISTENERS];
    int             listener_count;
    HwFocusManager  focus;
    HwAnimation     animations[HW_MAX_ANIMATIONS];
    int             animation_count;
} HwInputState;

#ifdef __cplusplus
}
#endif

#endif /* HAMSTER_INPUT_INTERNAL_H */
