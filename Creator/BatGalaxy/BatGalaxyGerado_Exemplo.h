/*
 * ARQUIVO GERADO — NAO EDITAR NA MAO.
 *
 * Exemplo do arquivo que o BatGalaxy gera para uma tela, no caminho
 * screen/backend/ da saida (equivalente ao
 * Output/2D/Screen/<n>/BackEnd/BatGalaxy.rs do VulkanFoxRUST).
 *
 * A tabela liga o id de cada elemento do WolfStorm a acao declarada
 * nele (onclick). O front-end inclui este arquivo e registra a
 * tabela com batgalaxy_start().
 */

#ifndef BATGALAXY_GERADO_EXEMPLO_H
#define BATGALAXY_GERADO_EXEMPLO_H

#include "BatGalaxy.h"

static const BatGalaxyEvent batgalaxy_eventos_tela0[] = {
    { "botao_hamburguer", "toggle_sidebar" },
    { "botao_menu",       "toggle_dropdown" },
    { "aba_inicio",       "screen:inicio" },
    { "aba_config",       "screen:config" },
    { "camada_fundo",     "layer:fundo" },
    { "botao_sair",       "window:close" },
    { "botao_salvar",     "salvar_documento" }, /* acao da aplicacao */
};

#define BATGALAXY_EVENTOS_TELA0_COUNT \
    (sizeof(batgalaxy_eventos_tela0) / sizeof(batgalaxy_eventos_tela0[0]))

#endif /* BATGALAXY_GERADO_EXEMPLO_H */
