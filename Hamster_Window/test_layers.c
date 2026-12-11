#include "Hamster_Layers.h"
#include <stdio.h>
#include <string.h>

static int fails = 0;
#define CHECK(cond, msg) do { if (!(cond)) { printf("FALHOU: %s\n", msg); fails++; } else printf("ok: %s\n", msg); } while (0)

int main(int argc, char **argv) {
    HwLayerState L;

    /* ---- tipos e faixas ---- */
    int k3 = 0, k2 = 0, k1 = 0, kl = 0;
    for (int n = 1; n <= 210; ++n) switch (hw_layers_kind(n)) { case HW_LKIND_3D: k3++; break; case HW_LKIND_2D: k2++; break;
        case HW_LKIND_1D: k1++; break; case HW_LKIND_LIGHT: kl++; break; default: break; }
    CHECK(k3 == 150 && k2 == 50 && k1 == 1 && kl == 9, "210 camadas: 150 (3D) + 50 (2D) + 1 (1D) + 9 (9L)");
    CHECK(hw_layers_kind(0) == HW_LKIND_INVALID && hw_layers_kind(211) == HW_LKIND_INVALID && hw_layers_kind(-5) == HW_LKIND_INVALID, "0, 211 e negativos são inválidos");
    CHECK(hw_layers_kind(150) == HW_LKIND_3D && hw_layers_kind(151) == HW_LKIND_2D && hw_layers_kind(200) == HW_LKIND_2D && hw_layers_kind(201) == HW_LKIND_1D && hw_layers_kind(202) == HW_LKIND_LIGHT, "limites 150/151, 200/201, 201/202");

    /* ---- modos ---- */
    hw_layers_init(&L, HW_LMODE_2D);
    CHECK(L.min == 151 && L.max == 200, "modo 2D = 151..200");
    CHECK(!hw_layers_is_drawn(&L, 150) && hw_layers_is_drawn(&L, 157) && hw_layers_is_drawn(&L, 200) && !hw_layers_is_drawn(&L, 201), "2D desenha 157 e 200, não 150 nem 201");
    CHECK(!hw_layers_needs_3d(&L), "2D não precisa do 3D");
    CHECK(hw_layers_set_mode(&L, HW_LMODE_3D) && L.min == 1 && L.max == 150, "modo 3D = 1..150");
    CHECK(hw_layers_is_drawn(&L, 1) && hw_layers_is_drawn(&L, 150) && !hw_layers_is_drawn(&L, 151), "3D desenha 1 e 150, não 151");
    CHECK(hw_layers_needs_3d(&L), "3D precisa do 3D");
    CHECK(hw_layers_set_mode(&L, HW_LMODE_3DMAX) && L.min == 1 && L.max == 200, "modo 3DMAX = 1..200");
    CHECK(hw_layers_is_drawn(&L, 1) && hw_layers_is_drawn(&L, 157) && hw_layers_is_drawn(&L, 200) && !hw_layers_is_drawn(&L, 201), "3DMAX desenha 3D e 2D juntos");
    CHECK(hw_layers_set_mode(&L, HW_LMODE_1D) && hw_layers_is_drawn(&L, 201) && !hw_layers_is_drawn(&L, 200), "modo 1D = só a 201");
    CHECK(hw_layers_set_mode(&L, HW_LMODE_9L) && L.min == 202 && L.max == 210, "modo 9L = 202..210");
    CHECK(!hw_layers_set_mode(&L, HW_LMODE_CUSTOM), "set_mode(CUSTOM) é recusado (use set_range)");

    /* ---- faixa livre ---- */
    hw_layers_init(&L, HW_LMODE_3DMAX);
    CHECK(hw_layers_set_range(&L, 10, 20) && L.mode == HW_LMODE_CUSTOM && L.min == 10 && L.max == 20, "faixa livre 10..20 vira CUSTOM");
    CHECK(!hw_layers_set_range(&L, 0, 20) && !hw_layers_set_range(&L, 30, 20) && !hw_layers_set_range(&L, 1, 211), "faixas inválidas recusadas");
    CHECK(L.min == 10 && L.max == 20, "faixa inválida não altera o estado");

    /* ---- importar faixa de um mode.conf antigo ---- */
    hw_layers_init(&L, HW_LMODE_3DMAX);
    CHECK(hw_layers_import_range(&L, 151, 200) && L.mode == HW_LMODE_2D, "importar 151..200 reconhece o modo 2D");
    CHECK(hw_layers_import_range(&L, 1, 150) && L.mode == HW_LMODE_3D, "importar 1..150 reconhece o modo 3D");
    CHECK(hw_layers_import_range(&L, 1, 200) && L.mode == HW_LMODE_3DMAX, "importar 1..200 reconhece 3DMAX");
    CHECK(hw_layers_import_range(&L, 202, 210) && L.mode == HW_LMODE_9L, "importar 202..210 reconhece 9L");
    CHECK(hw_layers_import_range(&L, 5, 60) && L.mode == HW_LMODE_CUSTOM && !hw_layers_import_range(&L, 0, 5) && L.min == 5, "faixa estranha vira CUSTOM; inválida não muda nada");

    /* ---- visibilidade, trava, solo ---- */
    hw_layers_init(&L, HW_LMODE_3DMAX);
    uint32_t r0 = L.revision;
    CHECK(hw_layers_set_visible(&L, 157, false) && !hw_layers_is_drawn(&L, 157) && hw_layers_is_drawn(&L, 158), "esconder 157 não afeta 158");
    CHECK(L.revision > r0, "revisão sobe a cada mudança");
    CHECK(hw_layers_toggle(&L, 157) && hw_layers_is_drawn(&L, 157), "toggle volta a mostrar");
    CHECK(!hw_layers_set_visible(&L, 0, false) && !hw_layers_toggle(&L, 999), "camada inválida recusada");
    hw_layers_set_locked(&L, 160, true);
    CHECK(hw_layers_is_drawn(&L, 160) && !hw_layers_accepts_input(&L, 160) && hw_layers_accepts_input(&L, 161), "travada desenha mas não recebe input");
    hw_layers_set_visible(&L, 170, false);
    CHECK(!hw_layers_accepts_input(&L, 170), "escondida não recebe input");
    CHECK(hw_layers_set_solo(&L, 157) && hw_layers_is_drawn(&L, 157) && !hw_layers_is_drawn(&L, 158) && !hw_layers_is_drawn(&L, 1), "solo 157: só ela aparece");
    CHECK(hw_layers_set_mode(&L, HW_LMODE_2D) && L.solo == 0, "trocar de modo limpa o solo");
    hw_layers_set_solo(&L, 157); hw_layers_set_visible(&L, 157, false);
    CHECK(!hw_layers_is_drawn(&L, 157), "solo numa camada escondida: continua escondida");
    CHECK(hw_layers_set_solo(&L, 0) && !hw_layers_set_solo(&L, 300), "solo 0 desliga; 300 recusado");

    /* ---- nomes ---- */
    hw_layers_init(&L, HW_LMODE_3DMAX);
    char nm[64];
    CHECK(strcmp(hw_layers_name(&L, 5, nm, sizeof nm), "layer_5") == 0, "nome padrão: layer_5");
    CHECK(hw_layers_set_name(&L, 5, "cenário") && strcmp(hw_layers_name(&L, 5, nm, sizeof nm), "cenário") == 0, "renomear com acento");
    CHECK(hw_layers_set_name(&L, 5, NULL) && strcmp(hw_layers_name(&L, 5, nm, sizeof nm), "layer_5") == 0, "NULL volta ao nome padrão");
    CHECK(!hw_layers_set_name(&L, 5, "linha\nquebrada") && !hw_layers_set_name(&L, 999, "x"), "controle e camada inválida recusados");
    hw_layers_set_name(&L, 6, "personagens-principais-do-jogo-2D-3D");
    CHECK(strlen(L.name[6]) <= HW_LAYERS_NAME_MAX - 1, "nome longo é cortado");
    hw_layers_set_name(&L, 7, "aaaaaaaaaaaaaaaaaaaaaaá");   /* 22 'a' + 'á' (2 bytes) = 24 bytes: o 'á' não cabe inteiro */
    int utf8_ok = 1; for (const unsigned char *q = (const unsigned char *)L.name[7]; *q; ++q) if (*q >= 0x80 && *q != 0xC3) utf8_ok = 0;
    CHECK(utf8_ok && strlen(L.name[7]) <= 23, "corte não quebra um caractere UTF-8 ao meio");

    /* ---- comandos de texto ---- */
    hw_layers_init(&L, HW_LMODE_3DMAX);
    CHECK(hw_layers_action(&L, "ui_mode:pc") == HW_LACT_NOT_MINE && hw_layers_action(&L, "timeline:cut") == HW_LACT_NOT_MINE && hw_layers_action(&L, NULL) == HW_LACT_NOT_MINE && hw_layers_action(&L, "") == HW_LACT_NOT_MINE,
          "ações de outros módulos NÃO são tomadas");
    CHECK(hw_layers_action(&L, "layer:mode:3d") == HW_LACT_OK && L.mode == HW_LMODE_3D, "layer:mode:3d");
    CHECK(hw_layers_action(&L, "layer:mode:2d") == HW_LACT_OK && L.mode == HW_LMODE_2D, "layer:mode:2d");
    CHECK(hw_layers_action(&L, "layer:mode:3dmax") == HW_LACT_OK && L.mode == HW_LMODE_3DMAX, "layer:mode:3dmax");
    CHECK(hw_layers_action(&L, "layer:mode:custom") == HW_LACT_INVALID && hw_layers_action(&L, "layer:mode:xyz") == HW_LACT_INVALID, "modo inválido");
    CHECK(hw_layers_action(&L, "layer:range:1:150") == HW_LACT_OK && L.min == 1 && L.max == 150 && L.mode == HW_LMODE_CUSTOM, "layer:range:1:150");
    CHECK(hw_layers_action(&L, "layer:range:5") == HW_LACT_INVALID && hw_layers_action(&L, "layer:range:9:3") == HW_LACT_INVALID && hw_layers_action(&L, "layer:range:a:b") == HW_LACT_INVALID, "range inválido");
    hw_layers_set_mode(&L, HW_LMODE_3DMAX);
    CHECK(hw_layers_action(&L, "layer:hide:157") == HW_LACT_OK && !L.visible[157], "layer:hide:157");
    CHECK(hw_layers_action(&L, "layer:show:157") == HW_LACT_OK && L.visible[157], "layer:show:157");
    CHECK(hw_layers_action(&L, "layer:toggle:157") == HW_LACT_OK && !L.visible[157], "layer:toggle:157");
    CHECK(hw_layers_action(&L, "layer:lock:12") == HW_LACT_OK && L.locked[12] && hw_layers_action(&L, "layer:unlock:12") == HW_LACT_OK && !L.locked[12], "lock/unlock");
    CHECK(hw_layers_action(&L, "layer:solo:157") == HW_LACT_OK && L.solo == 157 && hw_layers_action(&L, "layer:solo:off") == HW_LACT_OK && L.solo == 0, "solo / solo:off");
    CHECK(hw_layers_action(&L, "layer:solo:0") == HW_LACT_INVALID, "solo:0 é inválido (use solo:off)");
    CHECK(hw_layers_action(&L, "layer:hide:") == HW_LACT_INVALID && hw_layers_action(&L, "layer:hide:abc") == HW_LACT_INVALID && hw_layers_action(&L, "layer:hide:12345") == HW_LACT_INVALID && hw_layers_action(&L, "layer:hide:-3") == HW_LACT_INVALID && hw_layers_action(&L, "layer:hide:999") == HW_LACT_INVALID, "números inválidos");
    CHECK(hw_layers_action(&L, "layer:bobagem") == HW_LACT_INVALID, "comando desconhecido com prefixo layer: é inválido (não vaza para outro módulo)");
    CHECK(hw_layers_action(&L, "layer:hide:157000000000000000000000000") == HW_LACT_INVALID, "texto acima de 31 caracteres é recusado");
    hw_layers_action(&L, "layer:hide:20"); hw_layers_set_name(&L, 3, "x");
    CHECK(hw_layers_action(&L, "layer:reset") == HW_LACT_OK && L.visible[20] && L.name[3][0] == '\0' && L.mode == HW_LMODE_3DMAX, "layer:reset limpa tudo e mantém o modo");
    /* todos os comandos documentados cabem em HW_MAX_ACTION - 1 */
    const char *docs[] = { "layer:mode:3dmax", "layer:range:200:200", "layer:range:1000:1000", "layer:toggle:210", "layer:unlock:210", "layer:solo:off", "layer:reset" };
    int fit = 1; for (size_t i = 0; i < sizeof docs / sizeof docs[0]; ++i) if (strlen(docs[i]) > HW_MAX_ACTION - 1) fit = 0;
    CHECK(fit, "comandos documentados cabem em engine_action (31 caracteres)");

    /* ---- elementos ---- */
    HwElement e; memset(&e, 0, sizeof e); e.layer = 157; e.element_index = 7; e.sort_key = hw_layers_sort_key(157, 7);
    uint64_t k_old = e.sort_key;
    CHECK(hw_layers_assign(&e, 183, false) && e.layer == 183 && e.sort_key == (((uint64_t)183 << 40) | (7u << 8)) && e.sort_key > k_old, "mover 157 → 183: layer e sort_key (maior = por cima)");
    CHECK(!hw_layers_assign(&e, 20, false) && e.layer == 183, "2D → 3D recusado sem permissão (nada muda)");
    CHECK(hw_layers_assign(&e, 20, true) && e.layer == 20, "2D → 3D permitido com allow_cross_kind");
    CHECK(!hw_layers_assign(&e, 0, true) && !hw_layers_assign(&e, 211, true) && !hw_layers_assign(NULL, 5, true), "destino inválido / elemento NULL recusados");
    HwElement els[5]; memset(els, 0, sizeof els);
    els[0].layer = 157; els[1].layer = 157; els[2].layer = 183; els[3].layer = 5; els[4].layer = 999;
    uint16_t counts[HW_LAYER_MAX + 1];
    CHECK(hw_layers_count(els, 5, counts) == 4 && counts[157] == 2 && counts[183] == 1 && counts[5] == 1 && counts[999 % 211] == 0, "contagem por camada (ignora camada inválida)");

    /* ---- ligação com HwUiState ---- */
    HwUiState ui; memset(&ui, 0, sizeof ui); bool a3d = false;
    hw_layers_init(&L, HW_LMODE_3D); hw_layers_apply_ui(&L, &ui, &a3d);
    CHECK(ui.active_layer_min == 1 && ui.active_layer_max == 150 && a3d, "apply_ui: copia a faixa e liga o 3D");
    a3d = false; hw_layers_init(&L, HW_LMODE_2D); hw_layers_apply_ui(&L, &ui, &a3d);
    CHECK(ui.active_layer_min == 151 && ui.active_layer_max == 200 && !a3d, "apply_ui: 2D não liga o 3D");

    /* ---- salvar e ler ---- */
    hw_layers_init(&L, HW_LMODE_3DMAX);
    hw_layers_set_visible(&L, 157, false); hw_layers_set_visible(&L, 3, false); hw_layers_set_locked(&L, 160, true);
    hw_layers_set_solo(&L, 0); hw_layers_set_name(&L, 1, "cenário"); hw_layers_set_name(&L, 2, "personagens");
    hw_layers_set_range(&L, 1, 150);
    CHECK(hw_layers_save(&L, "t_mode.conf"), "salvar mode.conf");
    HwLayerState M; hw_layers_init(&M, HW_LMODE_2D);
    CHECK(hw_layers_load(&M, "t_mode.conf"), "ler mode.conf");
    CHECK(M.mode == HW_LMODE_CUSTOM && M.min == 1 && M.max == 150 && !M.visible[157] && !M.visible[3] && M.visible[4] && M.locked[160] && !M.locked[161]
          && strcmp(M.name[1], "cenário") == 0 && strcmp(M.name[2], "personagens") == 0, "ida e volta preserva modo, faixa, escondidas, travadas e nomes");
    /* o leitor ANTIGO do Hamster_Window.c (só layer_min/layer_max) ainda entende o arquivo novo */
    {
        FILE *f = fopen("t_mode.conf", "r"); char line[256]; uint32_t mn = 99, mx = 99;
        while (fgets(line, sizeof line, f)) { if (!strncmp(line, "layer_min=", 10)) mn = (uint32_t)strtoul(line + 10, NULL, 10); else if (!strncmp(line, "layer_max=", 10)) mx = (uint32_t)strtoul(line + 10, NULL, 10); }
        fclose(f);
        CHECK(mn == 1 && mx == 150, "leitor antigo (layer_min/layer_max) continua funcionando");
    }
    /* arquivo no formato ANTIGO (só layer_min/max) */
    { FILE *f = fopen("t_antigo.conf", "w"); fputs("layer_min=151\nlayer_max=200\n", f); fclose(f); }
    hw_layers_init(&M, HW_LMODE_3DMAX);
    CHECK(hw_layers_load(&M, "t_antigo.conf") && M.min == 151 && M.max == 200 && M.visible[157], "ler arquivo no formato antigo");
    /* arquivo ruim: faixa inválida e linhas de lixo */
    { FILE *f = fopen("t_ruim.conf", "w"); fputs("layer_min=300\nlayer_max=5\nhidden=abc,,12x,999,7\nname.9999=zzz\nname.4=ok\nlixo sem igual\nsolo=999\n", f); fclose(f); }
    hw_layers_init(&M, HW_LMODE_3D);
    CHECK(hw_layers_load(&M, "t_ruim.conf") && M.min == 1 && M.max == 150, "faixa inválida no arquivo é ignorada (mantém a anterior)");
    CHECK(!M.visible[7] && strcmp(M.name[4], "ok") == 0 && M.solo == 0, "linhas boas aproveitadas, lixo e solo 999 ignorados");
    CHECK(!hw_layers_load(&M, "/nao/existe.conf") && !hw_layers_save(&M, "/nao/existe/x.conf"), "arquivo inexistente: false (sem travar)");

    /* ---- texto de ajuda (caixa dinâmica) ---- */
    char help[2048];
    hw_layers_init(&L, HW_LMODE_3DMAX); hw_layers_set_name(&L, 1, "cenário"); hw_layers_set_visible(&L, 157, false);
    hw_layers_help(&L, help, sizeof help);
    CHECK(strstr(help, "3dmax") && strstr(help, "1..200") && strstr(help, "POR CIMA") && strstr(help, "1=cenário") && strstr(help, "157 ELEMENT") && strstr(help, "Escondidas: 157") && strstr(help, "layer:toggle:N"),
          "texto de ajuda traz modo, faixa, ordem, nomes 3D, bandas 2D, escondidas e comandos");
    printf("---- exemplo do texto ----\n%s--------------------------\n", help);
    char tiny[40]; hw_layers_help(&L, tiny, sizeof tiny);
    CHECK(strlen(tiny) < sizeof tiny, "ajuda em buffer pequeno não estoura");
    hw_layers_help(&L, help, 1); CHECK(help[0] == '\0', "buffer de 1 byte -> string vazia");
    hw_layers_dump(&L, stdout);

    /* ---- bandas: imprime 1..210 para comparar com o WolfStormStructure.h ---- */
    if (argc > 1 && strcmp(argv[1], "bandas") == 0) {
        FILE *f = fopen("bandas_c.txt", "w");
        for (int n = 1; n <= 210; ++n) { const char *b = hw_layers_band(n); fprintf(f, "%d %s\n", n, b ? b : "-"); }
        fclose(f);
    }
    printf("\n%s (%d falha(s))\n", fails ? "COM FALHAS" : "TUDO OK", fails);
    return fails ? 1 : 0;
}
