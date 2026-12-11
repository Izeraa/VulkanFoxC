#define _GNU_SOURCE
#include <limits.h>
#include <unistd.h>
#include <stdlib.h>
#include <string.h>
//	###################################################################
/*
🐹 Hamster_Paths.c — Implementação do sistema de caminhos dinâmicos
═══════════════════════════════════════════════════════════════════════
Resolve o problema dos caminhos hardcoded usando /proc/self/exe (Linux).
Descobre o diretório do executável em runtime e constrói todos os
caminhos absolutos necessários.

Vantagens:
• Executável pode ser rodado de QUALQUER diretório
• Não depende de links simbólicos
• Não depende de variáveis de ambiente
• Descobre caminhos automaticamente no startup

CORREÇÕES APLICADAS:
✅ Comentários quebrados corrigidos (barra-asterisco no lugar errado)
✅ Strings sem espaços no final
✅ Includes sem espaços

Dependências:
• Hamster_Paths.h (estrutura HwPaths)
• <unistd.h> (readlink)
• <stdio.h>, <stdlib.h>, <string.h>
═══════════════════════════════════════════════════════════════════════
*/
//	###################################################################

#include "Hamster_Paths.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <limits.h>

/* ===================================================================
Helper: Descobre o diretório do executável via /proc/self/exe
=================================================================== */
static char *discover_executable_dir(void) {
    char buf[PATH_MAX];
    ssize_t len = readlink("/proc/self/exe", buf, sizeof(buf) - 1);
    if (len < 0) {
        fprintf(stderr, "[paths] erro: não foi possível ler /proc/self/exe\n");
        return NULL;
    }
    buf[len] = '\0';

    /* Remove o nome do executável, deixando só o diretório */
    char *last_slash = strrchr(buf, '/');
    if (last_slash != NULL) {
        *last_slash = '\0';
    } else {
        fprintf(stderr, "[paths] erro: caminho inválido: %s\n", buf);
        return NULL;
    }

    return strdup(buf);
}

/* ===================================================================
Helper: Concatena root + subpath
Retorna string alocada (caller deve free) ou NULL em erro.
=================================================================== */
char *hw_paths_join(const char *root, const char *subpath) {
    if (!root || !subpath) return NULL;

    size_t root_len = strlen(root);
    size_t sub_len = strlen(subpath);
    size_t total = root_len + 1 + sub_len + 1;  /* +1 para '/', +1 para '\0' */

    char *result = (char *)malloc(total);
    if (!result) return NULL;

    snprintf(result, total, "%s/%s", root, subpath);
    return result;
}

/* ===================================================================
API: Inicialização
Descobre o diretório do executável e constrói todos os caminhos.
Retorna 0 em sucesso, -1 em erro.
=================================================================== */
int hw_paths_init(HwPaths *paths) {
    if (!paths) return -1;

    memset(paths, 0, sizeof(*paths));

    /* ─── Descobre o diretório do executável ─── */
    paths->root = discover_executable_dir();
    if (!paths->root) {
        fprintf(stderr, "[paths] erro: não foi possível descobrir o diretório do executável\n");
        return -1;
    }

    fprintf(stderr, "[paths] root do executável: %s\n", paths->root);

    /* ─── FrontEnd ─── */
    paths->vulkan         = hw_paths_join(paths->root, "Libraries/FrontEnd/FrontEnd_Vulkan.txt");
    paths->wayland        = hw_paths_join(paths->root, "Libraries/FrontEnd/FrontEnd_Wayland.txt");
    paths->style          = hw_paths_join(paths->root, "Libraries/FrontEnd/Style.txt");
    paths->vert_spv       = hw_paths_join(paths->root, "Libraries/FrontEnd/shaders/ghost.vert.spv");
    paths->frag_spv       = hw_paths_join(paths->root, "Libraries/FrontEnd/shaders/ghost.frag.spv");
    paths->textfrag_spv   = hw_paths_join(paths->root, "Libraries/FrontEnd/shaders/ghost.textfrag.spv");
    paths->presets_dir    = hw_paths_join(paths->root, "Libraries/FrontEnd/shaders/presets");
    paths->mesh3d_vert_spv = hw_paths_join(paths->root, "Libraries/FrontEnd/shaders/mesh3d.vert.spv");
    paths->unlit_frag_spv  = hw_paths_join(paths->root, "Libraries/FrontEnd/shaders/unlit.frag.spv");

    /* ─── BackEnd ─── */
    paths->backend_bin    = hw_paths_join(paths->root, "Libraries/BackEnd/BackEnD.bin");
    paths->extras_bin     = hw_paths_join(paths->root, "Libraries/BackEnd/Extras.bin");
    paths->basic_bin      = hw_paths_join(paths->root, "Libraries/BackEnd/Basic.bin");
    paths->eagleheart_bin = hw_paths_join(paths->root, "Libraries/BackEnd/egleheart.bin");
    paths->dbheart_bin    = hw_paths_join(paths->root, "Libraries/BackEnd/DBHEART.bin");
    paths->rabbit_txt     = hw_paths_join(paths->root, "Libraries/BackEnd/rabbit.txt");
    paths->rabbit_db      = hw_paths_join(paths->root, "Libraries/BackEnd/rabbit.sqlite");
    paths->module_fmt     = hw_paths_join(paths->root, "Libraries/BackEnd/Module%u.bin");

    /* ─── Fonts ─── */
    paths->font           = hw_paths_join(paths->root, "Libraries/fonts/Comfortaa-Bold.ttf");
    paths->emoji_font     = hw_paths_join(paths->root, "Libraries/fonts/Emoji.ttf");

    /* ─── Config ─── */
    paths->conf_dir       = hw_paths_join(paths->root, "Libraries/conf");

    /* ─── Screens ─── */
    paths->screen_base    = hw_paths_join(paths->root, "Screen");

    /* ─── Filebox ─── */
    paths->filebox_dir    = hw_paths_join(paths->root, "Filebox");

    /* ─── Music ─── */
    paths->music_dir      = hw_paths_join(paths->root, "Music");

    /* Layout Flat (1D/9L): os artefatos ficam em Screen/0/FrontEnd,
       fonts/ e conf/, sem a árvore Libraries usada por 2D/3D. */
    char *libraries_frontend = hw_paths_join(paths->root, "Libraries/FrontEnd/FrontEnd_Vulkan.txt");
    if (libraries_frontend && access(libraries_frontend, R_OK) != 0) {
        free(paths->vulkan); paths->vulkan = hw_paths_join(paths->root, "Screen/0/FrontEnd/FrontEnd_Vulkan.txt");
        free(paths->wayland); paths->wayland = hw_paths_join(paths->root, "Screen/0/FrontEnd/FrontEnd_Wayland.txt");
        free(paths->style); paths->style = hw_paths_join(paths->root, "Screen/0/FrontEnd/Style.txt");
        free(paths->vert_spv); paths->vert_spv = hw_paths_join(paths->root, "Screen/0/FrontEnd/shaders/ghost.vert.spv");
        free(paths->frag_spv); paths->frag_spv = hw_paths_join(paths->root, "Screen/0/FrontEnd/shaders/ghost.frag.spv");
        free(paths->textfrag_spv); paths->textfrag_spv = hw_paths_join(paths->root, "Screen/0/FrontEnd/shaders/ghost.textfrag.spv");
        free(paths->presets_dir); paths->presets_dir = hw_paths_join(paths->root, "Screen/0/FrontEnd/shaders/presets");
        free(paths->mesh3d_vert_spv); paths->mesh3d_vert_spv = hw_paths_join(paths->root, "Screen/0/FrontEnd/shaders/mesh3d.vert.spv");
        free(paths->unlit_frag_spv); paths->unlit_frag_spv = hw_paths_join(paths->root, "Screen/0/FrontEnd/shaders/unlit.frag.spv");
        free(paths->font); paths->font = hw_paths_join(paths->root, "fonts/Comfortaa-Bold.ttf");
        free(paths->emoji_font); paths->emoji_font = hw_paths_join(paths->root, "fonts/Emoji.ttf");
        free(paths->conf_dir); paths->conf_dir = hw_paths_join(paths->root, "conf");
    }
    free(libraries_frontend);

    /* ─── Verifica se todos os caminhos críticos foram alocados ─── */
    if (!paths->vulkan || !paths->wayland || !paths->style ||
        !paths->vert_spv || !paths->frag_spv || !paths->textfrag_spv ||
        !paths->backend_bin || !paths->font || !paths->screen_base) {
        fprintf(stderr, "[paths] erro: falha ao alocar caminhos\n");
        hw_paths_destroy(paths);
        return -1;
    }

    fprintf(stderr, "[paths] todos os caminhos inicializados com sucesso\n");
    return 0;
}

/* ===================================================================
API: Destruição
Libera todos os caminhos alocados.
=================================================================== */
void hw_paths_destroy(HwPaths *paths) {
    if (!paths) return;

    free(paths->root);
    free(paths->vulkan);
    free(paths->wayland);
    free(paths->style);
    free(paths->vert_spv);
    free(paths->frag_spv);
    free(paths->textfrag_spv);
    free(paths->presets_dir);
    free(paths->mesh3d_vert_spv);
    free(paths->unlit_frag_spv);
    free(paths->backend_bin);
    free(paths->extras_bin);
    free(paths->basic_bin);
    free(paths->eagleheart_bin);
    free(paths->dbheart_bin);
    free(paths->rabbit_txt);
    free(paths->rabbit_db);
    free(paths->module_fmt);
    free(paths->font);
    free(paths->emoji_font);
    free(paths->conf_dir);
    free(paths->screen_base);
    free(paths->filebox_dir);
    free(paths->music_dir);

    memset(paths, 0, sizeof(*paths));
}

/* ===================================================================
API: Caminho de screen
Constrói caminho completo para uma screen específica.
Ex: hw_paths_screen_path(paths, 0, "FrontEnd/FrontEnd_Vulkan.txt", buf, sizeof(buf))
    → "<root>/Screen/0/FrontEnd/FrontEnd_Vulkan.txt"
Retorna 0 em sucesso, -1 em erro.
=================================================================== */
int hw_paths_screen_path(const HwPaths *paths, unsigned int screen_id,
                         const char *file, char *buf, size_t buf_size) {
    if (!paths || !paths->screen_base || !file || !buf) return -1;

    snprintf(buf, buf_size, "%s/%u/%s", paths->screen_base, screen_id, file);
    return 0;
}

/* ===================================================================
API: Caminho de módulo
Constrói caminho para módulo dinâmico.
Ex: hw_paths_module_path(paths, 0, buf, sizeof(buf))  → Module1.bin
    hw_paths_module_path(paths, 1, buf, sizeof(buf))  → Module2.bin
Retorna 0 em sucesso, -1 em erro.
=================================================================== */
int hw_paths_module_path(const HwPaths *paths, unsigned int module_id,
                         char *buf, size_t buf_size) {
    if (!paths || !paths->module_fmt || !buf) return -1;

    /* module_id é 0-indexado, mas os arquivos são Module1.bin, Module2.bin, ... */
    snprintf(buf, buf_size, paths->module_fmt, module_id + 1);
    return 0;
}
