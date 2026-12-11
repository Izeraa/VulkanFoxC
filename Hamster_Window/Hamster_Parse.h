//	###################################################################
/*
🐹 Hamster_Parse.h — Módulo de parsing e loading da engine VulkanFox
═══════════════════════════════════════════════════════════════════════
Responsabilidades:
• Parsing de FrontEnd_Vulkan.txt (schema [ELEMENT_N])
• Validação de FrontEnd_Wayland.txt
• Carregamento de shaders SPIR-V (ghost.vert/frag/textfrag)
• Carregamento de Style.txt (linhas de configuração)
• Carregamento de blobs binários (BackEnD, Extras, Basic, etc.)
• Carregamento de módulos dinâmicos (.bin via dlopen)
• Sistema de Screens (SPA) com hw_switch_screen
• ✅ NOVO: Sistema screen_main_menus (filhas da Screen 0)
• Função unificada hw_load_default_artifacts

✅ CORREÇÃO DE CAMINHOS:
• Removidas macros HW_PATH_* hardcoded
• Agora usa HwPaths (caminhos dinâmicos via /proc/self/exe)
• Todos os caminhos são resolvidos em runtime
• Permite rodar o executável de qualquer diretório

CORREÇÕES APLICADAS:
✅ Comentários quebrados corrigidos (barra-asterisco no lugar errado)
✅ hw_parse_load_fonts agora recebe HwContext * (ponteiro)
✅ Adicionadas novas funções para screen_main_menus

Dependências:
• Hamster_Types.h (tipos base)
• Hamster_Paths.h (caminhos dinâmicos)

ARQUITETURA:
Este módulo NÃO conhece Vulkan nem Wayland.
Ele apenas lê arquivos e preenche estruturas de dados.
Os shaders SPIR-V ficam como uint32_t* brutos — o módulo Vulkan
consome eles quando cria os pipelines.
═══════════════════════════════════════════════════════════════════════
*/
//	###################################################################

#ifndef HAMSTER_PARSE_H
#define HAMSTER_PARSE_H

#include "Hamster_Types.h"
#include "Hamster_Paths.h"

#ifdef __cplusplus
extern "C" {
#endif

/* ===================================================================
✅ REMOVIDO: Constantes de caminho hardcoded
Os caminhos agora são resolvidos dinamicamente via HwPaths.
Veja Hamster_Paths.h para a estrutura completa.
Exemplos de caminhos resolvidos em runtime:
• paths->vulkan       →   <root>/Libraries/FrontEnd/FrontEnd_Vulkan.txt
• paths->font         →   <root>/Libraries/fonts/Comfortaa-Bold.ttf
• paths->vert_spv     →   <root>/Libraries/FrontEnd/shaders/ghost.vert.spv
• paths->screen_base  →   <root>/Screen/
• paths->module_fmt   →   <root>/Libraries/BackEnd/Module%u.bin
=================================================================== */

/* ===================================================================
API PÚBLICA — Parsing de FrontEnd
=================================================================== */
/* Carrega FrontEnd_Vulkan.txt e popula ctx->elements.
   Retorna true se pelo menos 1 elemento foi carregado. */
bool hw_parse_frontend_vulkan(HwContext *ctx, const char *path);

/* Recalcula regiões, docks e modo responsivo após parse/resize. */
void hw_ui_layout(HwContext *ctx, uint32_t width, uint32_t height);
void hw_ui_set_layout_mode(HwContext *ctx, HwLayoutMode mode);
void hw_auto_mode(HwContext *ctx);
void hw_pc_mode(HwContext *ctx);
void hw_cell_mode(HwContext *ctx);

/* Backends opcionais carregados por ABI ao criar a UI.
   Turtle fornece descoberta/manutenção das pastas Screen e Filebox;
   Hare permanece disponível para a camada dinâmica/FoxHat. */
bool hw_load_runtime_backends(HwContext *ctx);
void hw_unload_runtime_backends(HwContext *ctx);
bool hw_backend_is_loaded(const HwContext *ctx, const char *name);
void *hw_backend_lookup(HwContext *ctx, const char *backend, const char *symbol);
int hw_turtle_screen_next(HwContext *ctx);

/* Carrega FrontEnd_Wayland.txt (atualmente só valida que existe).
   Retorna true se o arquivo foi lido com sucesso. */
bool hw_parse_frontend_wayland(HwContext *ctx, const char *path);

/* ===================================================================
API PÚBLICA — Shaders SPIR-V
=================================================================== */
/* Carrega os 3 shaders SPIR-V (vert, frag, textfrag) dos caminhos
   resolvidos dinamicamente via ctx->paths.
   Os dados ficam em ctx->parse->vert_spv, frag_spv, textfrag_spv.
   Retorna true mesmo se alguns shaders estiverem ausentes (aviso impresso). */
bool hw_parse_load_shaders(HwContext *ctx);

/* ===================================================================
API PÚBLICA — Style e Blobs
=================================================================== */
/* Carrega Style.txt e popula ctx->parse->style_lines. */
bool hw_parse_load_style(HwContext *ctx, const char *path);

/* Carrega BackEnD.bin */
bool hw_parse_load_backend(HwContext *ctx, const char *path);

/* Carrega Extras.bin */
bool hw_parse_load_extras(HwContext *ctx, const char *path);

/* Carrega Basic.bin */
bool hw_parse_load_basic(HwContext *ctx, const char *path);

/* Carrega egleheart.bin */
bool hw_parse_load_eagleheart(HwContext *ctx, const char *path);

/* Carrega DBHEART.bin */
bool hw_parse_load_dbheart(HwContext *ctx, const char *path);

/* Carrega rabbit.txt */
bool hw_parse_load_rabbit_txt(HwContext *ctx, const char *path);

/* Carrega rabbit.sqlite (atualmente não integrado — placeholder) */
bool hw_parse_load_rabbit_db(HwContext *ctx, const char *path);

/* ✅ CORRIGIDO: agora recebe HwContext * (ponteiro) */
bool hw_parse_load_fonts(HwContext *ctx);

/* ===================================================================
API PÚBLICA — Artefatos padrão
=================================================================== */
/* Carrega TODOS os artefatos padrão (FrontEnd, shaders, style, blobs).
   Usa os caminhos resolvidos dinamicamente via ctx->paths.
   Retorna true se todos foram carregados com sucesso. */
bool hw_load_default_artifacts(HwContext *ctx);

/* ===================================================================
API PÚBLICA — Módulos dinâmicos
=================================================================== */
/* Carrega um módulo dinâmico (.bin) via dlopen.
   module_id é 0-indexado (arquivo Module1.bin, Module2.bin, ...).
   Usa o caminho resolvido via ctx->paths->module_fmt. */
bool hw_load_module(HwContext *ctx, uint32_t module_id);

/* Descarrega um módulo dinâmico. */
bool hw_unload_module(HwContext *ctx, uint32_t module_id);

/* ===================================================================
API PÚBLICA — Sistema de Screens (SPA)
=================================================================== */
/* Carrega uma screen específica (FrontEnd + Wayland + Style + blobs).
   Usa o caminho resolvido via ctx->paths->screen_base. */
bool hw_load_screen(HwContext *ctx, uint32_t screen_id);

/* Troca para outra screen (limpa estado atual e carrega nova).
   ✅ MODIFICADO: respeita screen_main_menus (filhas da Screen 0) */
bool hw_switch_screen(HwContext *ctx, uint32_t screen_id);

/* Retorna a screen atualmente carregada. */
uint32_t hw_current_screen(const HwContext *ctx);

/* ===================================================================
✅ NOVO: API PÚBLICA — Screen Main (Home)
=================================================================== */
/* Carrega Screen 0 (main/home) e salva os elementos de menu
   (head, foot, sidebar, hamburger) para uso por screens filhas.
   Deve ser chamada ANTES de hw_load_default_artifacts() no hw_run(). */
bool hw_load_main_screen(HwContext *ctx);

/* Marca a próxima screen como "filha" da main.
   Se enabled = true, ao chamar hw_switch_screen(), os elementos
   de menu da Screen 0 serão mantidos e só o body será atualizado. */
void hw_set_screen_main_menus(HwContext *ctx, bool enabled);

/* Retorna true se a screen atual é filha da main
   (usa screen_main_menus e só muda o body). */
bool hw_is_main_menu_screen(const HwContext *ctx);

/* Retorna o número de elementos de menu salvos da Screen 0. */
int hw_get_main_menu_count(const HwContext *ctx);

/* ===================================================================
✅ NOVO: API PÚBLICA — Navegação entre screens
=================================================================== */
/* Navega para a Screen 0 (main/home).
   Atalho para hw_switch_screen(ctx, 0) com flag resetada. */
void hw_go_to_home(HwContext *ctx);

/* Navega para a Screen 1 (configurações).
   Atalho para hw_switch_screen(ctx, 1) com screen_main_menus = true. */
void hw_go_to_config(HwContext *ctx);

/* ===================================================================
API PÚBLICA — Query de dados parseados
=================================================================== */
/* Retorna os shaders SPIR-V (para uso pelo módulo Vulkan). */
void hw_parse_get_shaders(HwContext *ctx,
                          uint32_t **out_vert, size_t *out_vert_size,
                          uint32_t **out_frag, size_t *out_frag_size,
                          uint32_t **out_textfrag, size_t *out_textfrag_size);

/* Retorna o blob do backend. */
void hw_parse_get_backend(HwContext *ctx,
                          unsigned char **out_blob, size_t *out_size);

/* Retorna as linhas do style. */
void hw_parse_get_style(HwContext *ctx,
                        char ***out_lines, size_t *out_count);

/* ✅ CORRIGIDO: agora recebe ctx e usa caminhos dinâmicos */
const char *hw_parse_get_font_path(HwContext *ctx);

#ifdef __cplusplus
}
#endif

#endif /* HAMSTER_PARSE_H */
