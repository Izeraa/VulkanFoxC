//	###################################################################
/*
🐹 Hamster_Parse_internal.h — Definição interna da estrutura HwParseState
═══════════════════════════════════════════════════════════════════════
Este header é usado APENAS pelo Hamster_Window.c para alocar/liberar o estado,
e pelo Hamster_Parse.c para acessar os campos internos.
NÃO deve ser incluído por outros módulos — use Hamster_Parse.h (API pública).

CORREÇÕES APLICADAS:
✅ Comentários quebrados corrigidos (barra-asterisco no lugar errado)
✅ Adicionados campos para screen_main_menus:
   • screen_main_menus (bool): flag para marcar screen como filha
   • main_menus[16] (HwElement[]): cache dos elementos de menu
   • main_menu_count (int): número de menus salvos
   • main_menus_loaded (bool): se os menus foram carregados

IMPORTANTE:
Esta estrutura é embutida em HwContext (definida em Hamster_Window.c).
Contém todos os dados carregados dos artefatos.
═══════════════════════════════════════════════════════════════════════
*/
//	###################################################################

#ifndef HAMSTER_PARSE_INTERNAL_H
#define HAMSTER_PARSE_INTERNAL_H

#include "Hamster_Types.h"
#include "Hamster_Parse.h"

#ifdef __cplusplus
extern "C" {
#endif

/* ===================================================================
Estrutura interna do estado de parsing
Esta estrutura é embutida em HwContext (definida em Hamster_Window.c).
Contém todos os dados carregados dos artefatos.
=================================================================== */
typedef struct HwParseState {
    /* ---------------------------------------------------------------
    Shaders SPIR-V (carregados do disco)
    IMPORTANTE:
    Estes ponteiros são "emprestados" para o módulo Vulkan
    via hw_parse_get_shaders(). O Parse é responsável por
    liberar eles em hw_destroy().
    --------------------------------------------------------------- */
    uint32_t     *vert_spv;
    size_t        vert_size;
    uint32_t     *frag_spv;
    size_t        frag_size;
    uint32_t     *textfrag_spv;
    size_t        textfrag_size;

    /* ---------------------------------------------------------------
    Blobs binários (BackEnd, Extras, Basic, etc.)
    São dados opacos carregados do disco. O módulo Parse não
    interpreta o conteúdo — apenas lê e mantém em memória.
    --------------------------------------------------------------- */
    unsigned char *backend_blob;
    size_t         backend_size;
    unsigned char *extras_blob;
    size_t         extras_size;
    unsigned char *basic_blob;
    size_t         basic_size;
    unsigned char *eagleheart_blob;
    size_t         eagleheart_size;
    unsigned char *dbheart_blob;
    size_t         dbheart_size;
    unsigned char *rabbit_txt_blob;
    size_t         rabbit_txt_size;
    void          *rabbit_db;   /* placeholder para sqlite3 */

    /* ---------------------------------------------------------------
    Style (linhas de configuração)
    Cada linha do Style.txt é armazenada como string separada.
    --------------------------------------------------------------- */
    char         **style_lines;
    size_t         style_line_count;

    /* ---------------------------------------------------------------
    Módulos dinâmicos (carregados via dlopen)
    --------------------------------------------------------------- */
    HwModule       modules[HW_MAX_MODULES];
    uint32_t       module_count;

    /* Backends compartilhados: Turtle (pastas) e Hare (objetos/FoxHat). */
    void          *turtle_backend_handle;
    void          *hare_backend_handle;

    /* ---------------------------------------------------------------
    Screen atual (sistema SPA)
    --------------------------------------------------------------- */
    uint32_t       current_screen;

    /* ---------------------------------------------------------------
    ✅ NOVO: Screen Main Menus (filhas da Screen 0)
    Quando uma screen é marcada como "filha" da main (via
    hw_set_screen_main_menus(ctx, true)), ela mantém os elementos
    de menu (head, foot, sidebar, hamburger) da Screen 0 e só
    atualiza o body.
    Isso permite que telas como "Configurações" compartilhem
    o mesmo menu da tela principal.
    --------------------------------------------------------------- */
    bool           screen_main_menus;        /* true = mantém menus da Screen 0 */
    HwElement      main_menus[16];           /* cache de head/foot/sidebar */
    int            main_menu_count;
    bool           main_menus_loaded;
} HwParseState;

#ifdef __cplusplus
}
#endif

#endif /* HAMSTER_PARSE_INTERNAL_H */
