/*
 * wolf.c — primeira tela (Screen 0) do VulkanFox.
 *
 * Esta fonte é compilada sem abrir uma janela. Ela declara os elementos,
 * WolfTree organiza a árvore e WolfTranslate gera os presets FrontEnd_*.
 * A janela wfWindow permanece como raiz interna do tradutor.
 *
 * O exemplo usa Uva (macros declarativas) e Banana (inicializador C).
 * Para compilar manualmente:
 *   gcc -std=c11 -I. -ILib_Wolf -Ibackend -ILibs wolf.c -o wolf_gen -lm
 *   ./wolf_gen [diretorio-de-saida]
 */
#define _POSIX_C_SOURCE 200809L

/* Inclua headers do sistema antes de WolfStorm: a DSL possui macros como
   text, input, head e select. */
#include <errno.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>

#define WOLFSTORM_IMPLEMENTATION
#include "WolfStorm.h"

#define WOLF_DEFAULT_OUT "Lib_Wolf/Output"

static int make_dirs(const char *path) {
    char tmp[512];
    size_t n = strlen(path);
    if (n == 0 || n >= sizeof(tmp)) return -1;
    memcpy(tmp, path, n + 1);

    for (size_t i = 1; i < n; i++) {
        if (tmp[i] == '/') {
            tmp[i] = '\0';
            if (mkdir(tmp, 0755) != 0 && errno != EEXIST) return -1;
            tmp[i] = '/';
        }
    }
    if (mkdir(tmp, 0755) != 0 && errno != EEXIST) return -1;
    return 0;
}

/* ── Conteúdo da sidebar (Uva) ─────────────────────────────────────── */
static button(btnHome)
    htmlATT(.id = "nav_home", .text = "Início"),
    styleATT(.backgroundColor = "#3b82f6", .color = "#ffffff",
             .width = "184px", .height = "42px", .borderRadius = "8px"),
    .engine_action = "screen:0",
END

static button(btnSettings)
    htmlATT(.id = "nav_settings", .text = "Configurações"),
    styleATT(.backgroundColor = "#475569", .color = "#ffffff",
             .width = "184px", .height = "42px", .borderRadius = "8px"),
    .engine_action = "screen:1",
END

static button(btnClose)
    htmlATT(.id = "nav_close", .text = "Fechar"),
    styleATT(.backgroundColor = "#ef777d", .color = "#ffffff",
             .width = "184px", .height = "42px", .borderRadius = "8px"),
    .engine_action = "hw_stop",
END

static sidebar(mainSidebar)
    htmlATT(.id = "main_sidebar"),
    styleATT(.backgroundColor = "#596574"),
    .width = 220,
    .buttons = { &btnHome, &btnSettings, &btnClose },
    .button_count = 3,
END

/* ── Faixa superior (Uva) ──────────────────────────────────────────── */
static text(brandTitle)
    htmlATT(.id = "brand_title", .text = "VulkanFox"),
    styleATT(.color = "#f8fafc", .fontSize = "20px", .fontWeight = "bold"),
END

static head(appHeader)
    htmlATT(.id = "app_header"),
    styleATT(.backgroundColor = "#778394"),
    .height = 44,
    .texts = { &brandTitle },
    .text_count = 1,
END

/* ── Área principal ───────────────────────────────────────────────── */
static text(welcomeTitle)
    htmlATT(.id = "welcome_title", .text = "Bem-vindo ao VulkanFox"),
    styleATT(.color = "#f1f5f9", .fontSize = "24px", .fontWeight = "bold"),
END

static message(welcomeMessage)
    htmlATT(.id = "welcome_message",
            .text = "Sua primeira tela está declarada em WolfStorm."),
    styleATT(.color = "#cbd5e1", .fontSize = "16px"),
END

/* Banana: inicializador designado de C para demonstrar a segunda sintaxe. */
static WfButton openSettingsButton = {
    .base.type = WF_ELEM_BUTTON,
    .base.layer = WF_L2D_ELEMENT,
    .base.html = {
        .id = "open_settings",
        .text = "Abrir configurações"
    },
    .base.style = {
        .backgroundColor = "#70c9a5",
        .color = "#ffffff",
        .width = "220px",
        .height = "46px",
        .borderRadius = "8px"
    },
    .engine_action = "screen:1"
};

static body(mainBody)
    htmlATT(.id = "main_body"),
    styleATT(.backgroundColor = "#505563"),
    .texts = { &welcomeTitle },
    .text_count = 1,
    .messages = { &welcomeMessage },
    .message_count = 1,
    .buttons = { &openSettingsButton },
    .button_count = 1,
END

/* ── Rodapé (Uva) ──────────────────────────────────────────────────── */
static text(statusText)
    htmlATT(.id = "status_text", .text = "VulkanFox — Espaço de trabalho 2D"),
    styleATT(.color = "#d1d5db", .fontSize = "14px"),
END

static foot(appFooter)
    htmlATT(.id = "app_footer"),
    styleATT(.backgroundColor = "#778394"),
    .height = 32,
    .texts = { &statusText },
    .text_count = 1,
END

int main(int argc, char **argv) {
    const char *out_dir = (argc > 1 && argv[1][0]) ? argv[1] : WOLF_DEFAULT_OUT;

    wfWindow screen0;
    wf_window_init(&screen0);
    snprintf(screen0.title, sizeof(screen0.title), "%s", "VulkanFox");
    screen0.width = 1280;
    screen0.height = 720;
    screen0.head = &appHeader;
    screen0.sidebarLeft = &mainSidebar;
    screen0.body = &mainBody;
    screen0.foot = &appFooter;

    WfTreeReport report;
    bool valid = wf_tree_validate(&screen0, &report);
    wf_tree_print(&screen0);
    wf_tree_print_report(&report);
    if (!valid) {
        fprintf(stderr, "[wolf] aviso: Screen 0 contém elementos inválidos; seguindo com a tradução.\n");
    }

    if (make_dirs(out_dir) != 0) {
        fprintf(stderr, "[wolf] não foi possível criar '%s': %s\n",
                out_dir, strerror(errno));
        wf_tree_free(&screen0);
        return 1;
    }

    bool translated = wft_translate(&screen0, out_dir);
    wf_tree_free(&screen0);
    if (!translated) {
        fprintf(stderr, "[wolf] erro ao traduzir Screen 0.\n");
        return 1;
    }

    fprintf(stderr, "[wolf] Screen 0 gerada em %s\n", out_dir);
    return 0;
}
