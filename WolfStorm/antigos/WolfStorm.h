//	###################################################################
/*
🐺⚡ WolfStorm.h — Master Header da DSL WolfStorm
═══════════════════════════════════════════════════════════════════════
Este é o header PRINCIPAL da DSL WolfStorm.
Ele inclui todos os outros headers na ordem correta.

ARQUITETURA MODULAR:
┌─────────────────────────────────────────────────────────────────┐
│ WolfStorm.h (master) — ESTE ARQUIVO                             │
│   ├── WolfStormTypes.h       (tipos base, constantes, enums)    │
│   ├── WolfStormStructure.h   (camadas: WF_LAYERS[], Layer_N())  │
│   ├── WolfStorm2DATT.h       (atributos 2D: HTML, CSS, JS)      │
│   ├── WolfStorm3DATT.h       (atributos 3D: Vulkan, Wayland, GL)│
│   ├── WolfStormDSL.h         (elementos 2D: button, text, etc.) │
│   ├── WolfStormDSL3D.h       (elementos 3D: body3d, mesh, etc.) │
│   ├── WolfTree.h             (validação da árvore 2D)           │
│   ├── WolfTree3D.h           (validação da árvore 3D)           │
│   ├── WolfTranslate.h        (tradução 2D → .txt)               │
│   ├── WolfTranslate3D.h      (tradução 3D → .txt)               │
│   ├── WolfStormAPI.h         (declarações wf_init, wf_push)     │
│   └── WolfStormBackend.c     (implementação)                    │
└─────────────────────────────────────────────────────────────────┘

REGRA #1 — UI NUNCA PARA:
• Atributos inválidos são IGNORADOS
• Apenas log no terminal: [WolfStorm] ⚠️ ...
• Nenhum exit(), abort(), ou return -1

USO BÁSICO:
    #include "WolfStorm.h"

USO COM IMPLEMENTAÇÃO (em UM arquivo .c):
    #define WOLFSTORM_IMPLEMENTATION
    #include "WolfStorm.h"

EXEMPLO:
    head(myHeader)
        htmlATT(.id = "header", .text = "VulkanFox"),
        styleATT(.backgroundColor = "#2d3748"),
    END

    body(myBody)
        button(btnSave)
            htmlATT(.id = "btn_save", .text = "Salvar"),
            styleATT(.backgroundColor = "#3b82f6"),
        END
    END
═══════════════════════════════════════════════════════════════════════
*/
//	###################################################################

#ifndef WOLFSTORM_H
#define WOLFSTORM_H

/* ===================================================================
📋 INCLUDES — Ordem de dependência
=================================================================== */
#include "WolfStormTypes.h"
#include "WolfStormStructure.h"
#include "WolfStorm2DATT.h"
#include "WolfStorm3DATT.h"
#include "WolfStormDSL.h"
#include "WolfStormDSL3D.h"
#include "WolfTree.h"
#include "WolfTree3D.h"
#include "WolfTranslate.h"
#include "WolfTranslate3D.h"
#include "WolfStormAPI.h"

/* ===================================================================
⚙️ IMPLEMENTAÇÃO (single-header)
=================================================================== */
#ifdef WOLFSTORM_IMPLEMENTATION
#ifndef WOLFSTORM_IMPLEMENTATION_DONE
/* CORREÇÃO: NÃO definir WOLFSTORM_IMPLEMENTATION_DONE aqui.
   O WolfStormBackend.c começa com "#ifndef WOLFSTORM_IMPLEMENTATION_DONE" e
   é ELE quem define a macro. Definindo antes, o corpo inteiro do Backend era
   pulado (nenhuma wf_*_init existia → "undefined reference" ao linkar). */
#include "WolfStormBackend.c"

#ifdef WOLFTREE_IMPLEMENTATION
#undef WOLFTREE_IMPLEMENTATION
#endif
#define WOLFTREE_IMPLEMENTATION
#include "WolfTree.h"

#ifdef WOLFTREE3D_IMPLEMENTATION
#undef WOLFTREE3D_IMPLEMENTATION
#endif
#define WOLFTREE3D_IMPLEMENTATION
#include "WolfTree3D.h"

#ifdef WOLFTRANSLATE_IMPLEMENTATION
#undef WOLFTRANSLATE_IMPLEMENTATION
#endif
#define WOLFTRANSLATE_IMPLEMENTATION
#include "WolfTranslate.h"

#ifdef WOLFTRANSLATE3D_IMPLEMENTATION
#undef WOLFTRANSLATE3D_IMPLEMENTATION
#endif
#define WOLFTRANSLATE3D_IMPLEMENTATION
#include "WolfTranslate3D.h"

#endif /* WOLFSTORM_IMPLEMENTATION_DONE */
#endif /* WOLFSTORM_IMPLEMENTATION */

/* ===================================================================
📊 ATALHO — Imprimir status completo
=================================================================== */
static inline void wolfstorm_status(void) {
    printf("\n");
    printf("╔════════════════════════════════════════════════════════════╗\n");
    printf("║ 🐺⚡  WolfStorm DSL — Status Completo                      ║\n");
    printf("╚════════════════════════════════════════════════════════════╝\n");
    wf_status_print();
    wf_layers_dump();
    wf_att_dump_all_2d();
    wf_3d_att_dump_all();
    wf_dsl_elem_dump();
    wf_dsl_status_dump();
    wf_dsl3d_elem_dump();
    wf_dsl3d_status_dump();
    wf_3d_containers_dump();
    wf_containers_dump();
}

#endif /* WOLFSTORM_H */