/*
 * Teste minimo do BatGalaxy (VulkanFoxC).
 * Compilar: gcc -std=c11 -Wall -Wextra BatGalaxy.c teste_batgalaxy.c -o teste_batgalaxy
 */

#include "BatGalaxy.h"
#include "BatGalaxyGerado_Exemplo.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

int main(void)
{
    BatGalaxyState estado = {0};
    const char *acao = NULL;

    assert(batgalaxy_abi_version() == 1);

    batgalaxy_start(batgalaxy_eventos_tela0, BATGALAXY_EVENTOS_TELA0_COUNT);

    /* Hamburguer abre e fecha a sidebar. */
    assert(batgalaxy_click(&estado, "botao_hamburguer", &acao) == 1);
    assert(estado.sidebar_open == 1);
    assert(batgalaxy_click(&estado, "botao_hamburguer", &acao) == 1);
    assert(estado.sidebar_open == 0);

    /* Dropdown, tela e camada. */
    assert(batgalaxy_click(&estado, "botao_menu", &acao) == 1);
    assert(estado.dropdown_open == 1);
    assert(batgalaxy_click(&estado, "aba_config", &acao) == 1);
    assert(strcmp(estado.current_screen, "config") == 0);
    assert(batgalaxy_click(&estado, "camada_fundo", &acao) == 1);
    assert(strcmp(estado.current_layer, "fundo") == 0);

    /* Acao propria da aplicacao: nao tratada, mas devolvida. */
    assert(batgalaxy_click(&estado, "botao_salvar", &acao) == 0);
    assert(acao != NULL && strcmp(acao, "salvar_documento") == 0);

    /* Elemento sem acao e fechar a janela. */
    assert(batgalaxy_click(&estado, "nao_existe", &acao) == 0);
    assert(acao == NULL);
    assert(batgalaxy_click(&estado, "botao_sair", &acao) == 1);
    assert(estado.should_close == 1);

    batgalaxy_stop();
    assert(batgalaxy_action_for("botao_hamburguer") == NULL);

    printf("BatGalaxy: todos os testes passaram.\n");
    return 0;
}
