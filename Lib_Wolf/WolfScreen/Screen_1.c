/* Tela de Configurações da Squirrel, declarada em WolfStorm (Uva).
   WolfTree organiza a árvore; WolfTranslate gera o preset lido pelo Hamster. */
#define WOLFSTORM_IMPLEMENTATION
#include "WolfStorm.h"

#include <stdio.h>

static text(settingsTitle)
    htmlATT(.id = "settings_title", .text = "Responsividade"),
    styleATT(.left = "280px", .top = "128px", .width = "620px", .height = "48px",
             .fontSize = "28px", .color = "#f1f5f9"),
    mobileATT(.x = 24, .y = 112, .width = 327, .height = 48),
END

static text(settingsDescription)
    htmlATT(.id = "settings_description", .text = "Escolha como a interface se adapta à tela."),
    styleATT(.left = "280px", .top = "180px", .width = "700px", .height = "36px",
             .fontSize = "16px", .color = "#cbd5e1"),
    mobileATT(.x = 24, .y = 164, .width = 327, .height = 42),
END

static button(modeAuto)
    htmlATT(.id = "mode_auto", .text = "Automático"),
    styleATT(.left = "280px", .top = "248px", .width = "220px", .height = "52px",
             .backgroundColor = "#3b82f6", .color = "#ffffff", .borderRadius = "10px"),
    mobileATT(.x = 24, .y = 232, .width = 327, .height = 52),
    .engine_action = "ui_mode:auto",
END

static button(modePc)
    htmlATT(.id = "mode_pc", .text = "Computador"),
    styleATT(.left = "280px", .top = "316px", .width = "220px", .height = "52px",
             .backgroundColor = "#475569", .color = "#ffffff", .borderRadius = "10px"),
    mobileATT(.x = 24, .y = 296, .width = 327, .height = 52),
    .engine_action = "ui_mode:pc",
END

static button(modeCell)
    htmlATT(.id = "mode_cell", .text = "Celular"),
    styleATT(.left = "280px", .top = "384px", .width = "220px", .height = "52px",
             .backgroundColor = "#475569", .color = "#ffffff", .borderRadius = "10px"),
    mobileATT(.x = 24, .y = 360, .width = 327, .height = 52),
    .engine_action = "ui_mode:cell",
END

static body(settingsBody)
    .texts = { &settingsTitle, &settingsDescription },
    .text_count = 2,
    .buttons = { &modeAuto, &modePc, &modeCell },
    .button_count = 3,
END

int main(int argc, char **argv) {
    const char *out_dir = argc > 1 && argv[1][0] ? argv[1] : "Screen/1/FrontEnd";
    wfWindow win;
    wf_window_init(&win);
    snprintf(win.title, sizeof(win.title), "%s", "Squirrel — Configurações");
    win.width = 1280;
    win.height = 720;
    win.body = &settingsBody;
    WfTreeReport report;
    (void)wf_tree_validate(&win, &report);
    return wft_translate(&win, out_dir) ? 0 : 1;
}
