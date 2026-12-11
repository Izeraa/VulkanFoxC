/*
 * WolfStorm — exemplo: menu hamburguer (VulkanFoxC)
 * Espelha WolfStorm/Examples/menu_hamburguer.rs do VulkanFoxRUST.
 *
 * A tela e descrita com blocos { } e propriedades dentro deles,
 * usando inicializadores designados do C11 — a forma mais proxima
 * da sintaxe declarativa que o C aceita nativamente, com glibc.
 *
 * O botao hamburguer declara onclick = "toggle_sidebar": quem
 * responde ao clique e o BatGalaxy (Creator/BatGalaxy/).
 */

#include <stddef.h>

typedef struct WolfElemento WolfElemento;

struct WolfElemento {
    const char *id;
    const char *tipo;
    float x_vw;      /* posicao/largura em % da largura da tela */
    float y_vh;      /* posicao/altura em % da altura da tela */
    float largura_vw;
    float altura_vh;
    const char *texto;
    const char *onclick; /* acao declarada, ex.: "toggle_sidebar" */
    const WolfElemento *filhos;
    size_t filhos_count;
};

static const WolfElemento botoes_sidebar[] = {
    { .id = "aba_inicio", .tipo = "Button",
      .x_vw = 1, .y_vh = 10, .largura_vw = 16, .altura_vh = 6,
      .texto = "Inicio", .onclick = "screen:inicio" },
    { .id = "aba_config", .tipo = "Button",
      .x_vw = 1, .y_vh = 18, .largura_vw = 16, .altura_vh = 6,
      .texto = "Config", .onclick = "screen:config" },
};

static const WolfElemento tela_menu_hamburguer = {
    .id = "tela0",
    .tipo = "Screen",
    .x_vw = 0, .y_vh = 0, .largura_vw = 100, .altura_vh = 100,
    .filhos = (const WolfElemento[]){
        { .id = "sidebar", .tipo = "Sidebar",
          .x_vw = 0, .y_vh = 0, .largura_vw = 18, .altura_vh = 100,
          .filhos = botoes_sidebar,
          .filhos_count = sizeof(botoes_sidebar) / sizeof(botoes_sidebar[0]) },
        { .id = "botao_hamburguer", .tipo = "Button",
          .x_vw = 1, .y_vh = 1, .largura_vw = 6, .altura_vh = 6,
          .texto = "=", .onclick = "toggle_sidebar" },
    },
    .filhos_count = 2,
};
