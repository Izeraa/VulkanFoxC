//	###################################################################
/*
🐹 Hamster_Render.h — Módulo de renderização da engine VulkanFox
═══════════════════════════════════════════════════════════════════════
Responsabilidades:
• Hit-testing (visibilidade de elementos)
• Upload de vértices de retângulos (backgrounds)
• Emissão de vértices de texto (usando atlas de fonte)
• Ordenação por camada (sort_key)

✅ CORREÇÕES APLICADAS:
• hw_render_hit_test agora recebe HwContext * (ponteiro)
• hw_render_element_visible agora recebe HwContext * (ponteiro)
• Comentários quebrados (barra-asterisco no lugar errado) corrigidos

Dependências:
• Hamster_Types.h (tipos base)
• Hamster_Font.h (estrutura HwFont)

ARQUITETURA:
Este módulo NÃO conhece Vulkan nem Wayland.
Ele apenas transforma elementos em vértices e faz hit-test.
O módulo Vulkan consome os vértices quando renderiza.
═══════════════════════════════════════════════════════════════════════
*/
//	###################################################################

#ifndef HAMSTER_RENDER_H
#define HAMSTER_RENDER_H

#include "Hamster_Types.h"

#ifdef __cplusplus
extern "C" {
#endif

/* ===================================================================
API PÚBLICA — Hit-testing
=================================================================== */
/* Verifica se um elemento está visível (considera 3D, dropdowns, etc.)
   Retorna true se o elemento deve ser renderizado. */
bool hw_render_element_visible(HwContext *ctx, int idx);

/* Hit-test: retorna o índice do elemento em (x,y) ou -1 se nenhum.
   Percorre elementos de trás para frente (último = topo). */
int hw_render_hit_test(HwContext *ctx, float x, float y);

/* ===================================================================
API PÚBLICA — Upload de vértices
=================================================================== */
/* Upload completo de vértices (retângulos + texto).
   Chamado no início de cada frame pelo Hamster_Vulkan.c.
   Popula os vertex buffers do Vulkan. */
void hw_render_upload_vertices(HwContext *ctx);

/* ===================================================================
API PÚBLICA — Query
=================================================================== */
/* Retorna o número de vértices de retângulos carregados. */
uint32_t hw_render_get_rect_vertex_count(const HwContext *ctx);

/* Retorna o número de vértices de texto carregados. */
uint32_t hw_render_get_text_vertex_count(const HwContext *ctx);

#ifdef __cplusplus
}
#endif

#endif /* HAMSTER_RENDER_H */