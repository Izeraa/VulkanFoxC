//	###################################################################
/*
🐹 Hamster_Paths.h — Sistema de caminhos dinâmicos para VulkanFox
═══════════════════════════════════════════════════════════════════════
Resolve o problema dos caminhos hardcoded usando /proc/self/exe.
Descobre o diretório do executável em runtime e constrói todos os
caminhos absolutos necessários.

Vantagens:
• Executável pode ser rodado de QUALQUER diretório
• Não depende de links simbólicos
• Não depende de variáveis de ambiente
• Descobre caminhos automaticamente no startup

CORREÇÕES APLICADAS:
✅ Comentários quebrados corrigidos (barra-asterisco no lugar errado)

USO:
    #include "Hamster_Paths.h"

    HwPaths paths;
    hw_paths_init(&paths);  // Descobre caminhos automaticamente

    // Agora use paths.font, paths.vulkan, etc.
    const char *font_path = paths.font;

    hw_paths_destroy(&paths);  // Libera memória
═══════════════════════════════════════════════════════════════════════
*/
//	###################################################################

#ifndef HAMSTER_PATHS_H
#define HAMSTER_PATHS_H

#include <stddef.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

/* ===================================================================
Estrutura de caminhos
=================================================================== */
typedef struct HwPaths {
    /* ---------------------------------------------------------------
    Root do executável (ex: /media/HDY/.../Output/VulkanFox)
    Descoberto via /proc/self/exe
    --------------------------------------------------------------- */
    char *root;

    /* ---------------------------------------------------------------
    FrontEnd
    --------------------------------------------------------------- */
    char *vulkan;              /* Libraries/FrontEnd/FrontEnd_Vulkan.txt */
    char *wayland;             /* Libraries/FrontEnd/FrontEnd_Wayland.txt */
    char *style;               /* Libraries/FrontEnd/Style.txt */
    char *vert_spv;            /* Libraries/FrontEnd/shaders/ghost.vert.spv */
    char *frag_spv;            /* Libraries/FrontEnd/shaders/ghost.frag.spv */
    char *textfrag_spv;        /* Libraries/FrontEnd/shaders/ghost.textfrag.spv */
    char *presets_dir;         /* Libraries/FrontEnd/shaders/presets/ */
    char *mesh3d_vert_spv;     /* Libraries/FrontEnd/shaders/mesh3d.vert.spv (3D) */
    char *unlit_frag_spv;      /* Libraries/FrontEnd/shaders/unlit.frag.spv  (3D) */

    /* ---------------------------------------------------------------
    BackEnd
    --------------------------------------------------------------- */
    char *backend_bin;         /* Libraries/BackEnd/BackEnD.bin */
    char *extras_bin;          /* Libraries/BackEnd/Extras.bin */
    char *basic_bin;           /* Libraries/BackEnd/Basic.bin */
    char *eagleheart_bin;      /* Libraries/BackEnd/egleheart.bin */
    char *dbheart_bin;         /* Libraries/BackEnd/DBHEART.bin */
    char *rabbit_txt;          /* Libraries/BackEnd/rabbit.txt */
    char *rabbit_db;           /* Libraries/BackEnd/rabbit.sqlite */
    char *module_fmt;          /* Libraries/BackEnd/Module%u.bin */

    /* ---------------------------------------------------------------
    Fonts
    --------------------------------------------------------------- */
    char *font;                /* Libraries/fonts/Comfortaa-Bold.ttf */
    char *emoji_font;          /* Libraries/fonts/Emoji.ttf */

    /* ---------------------------------------------------------------
    Config
    --------------------------------------------------------------- */
    char *conf_dir;            /* Libraries/conf/ */

    /* ---------------------------------------------------------------
    Screens
    --------------------------------------------------------------- */
    char *screen_base;         /* Screen/ */

    /* ---------------------------------------------------------------
    Filebox
    --------------------------------------------------------------- */
    char *filebox_dir;         /* Filebox/ */

    /* ---------------------------------------------------------------
    Music
    --------------------------------------------------------------- */
    char *music_dir;           /* Music/ */
} HwPaths;

/* ===================================================================
API PÚBLICA
=================================================================== */
/* Inicializa caminhos descobrindo o diretório do executável.
   Retorna 0 em sucesso, -1 em erro. */
int hw_paths_init(HwPaths *paths);

/* Libera todos os caminhos alocados. */
void hw_paths_destroy(HwPaths *paths);

/* Constrói caminho completo para uma screen específica.
   Ex: hw_paths_screen_path(paths, 0, "FrontEnd/FrontEnd_Vulkan.txt", buf, sizeof(buf))
       → "<root>/Screen/0/FrontEnd/FrontEnd_Vulkan.txt"
   Retorna 0 em sucesso, -1 em erro. */
int hw_paths_screen_path(const HwPaths *paths, unsigned int screen_id,
                         const char *file, char *buf, size_t buf_size);

/* Constrói caminho para módulo dinâmico.
   Ex: hw_paths_module_path(paths, 0, buf, sizeof(buf))  → Module1.bin
       hw_paths_module_path(paths, 1, buf, sizeof(buf))  → Module2.bin
   Retorna 0 em sucesso, -1 em erro. */
int hw_paths_module_path(const HwPaths *paths, unsigned int module_id,
                         char *buf, size_t buf_size);

/* Helper: concatena root + subpath.
   Retorna string alocada (caller deve free) ou NULL em erro. */
char *hw_paths_join(const char *root, const char *subpath);

#ifdef __cplusplus
}
#endif

#endif /* HAMSTER_PATHS_H */