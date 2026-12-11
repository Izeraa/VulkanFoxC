/*
 * DogHat — tradutor do WolfStorm (VulkanFoxC)
 *
 * Papel: receber a arvore de elementos descrita em WolfStorm e
 * traduzir para o que o Hamster le, gerando:
 *   - FrontEnd_Vulkan.txt: blocos [ELEMENT_i] com as chaves do
 *     Hamster (tag=, label=, x=, y=, width=, height=...), como a
 *     traducao antiga ja fazia (WolfStorm/antigos/WolfTranslate.h);
 *   - o arquivo do backend em screen/backend/, com a tabela de
 *     eventos do BatGalaxy (id do elemento -> acao do onclick).
 *
 * LEI DO WOLFSTORM: os elementos do front-end sao TODOS em vw e vh
 * (largura/x em vw, altura/y em vh), porque sem isso nao ha
 * responsividade. O DogHat garante a lei: conta as violacoes e
 * reporta no resultado, em vez de gerar tela que nao responde.
 *
 * Telefone: Creator/DogHat/ConexaoDogHat.h. Quem liga para o
 * DogHat e o Build; o DogHat nao conhece caminho de outra pasta.
 * Os includes abaixo sao resolvidos pelo Build com -I.
 */
#ifndef DOGHAT_H
#define DOGHAT_H

#include "WolfStormTree2D.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    int elementos_traduzidos;
    int eventos_gerados;      /* linhas da tabela do BatGalaxy */
    int violacoes_vw_vh;      /* 0 = tela dentro da lei */
} DogHatResultado;

/*
 * Gera o texto do FrontEnd_Vulkan.txt a partir da arvore.
 * Devolve string alocada com malloc (quem chama libera), ou NULL.
 */
char *doghat_gerar_frontend(const WolfTree *tree, DogHatResultado *resultado);

/*
 * Gera o arquivo do backend (screen/backend/BatGalaxyGerado.h) com
 * a tabela de eventos: todo elemento com onclick vira uma linha
 * { "id", "acao" }. Devolve string alocada com malloc, ou NULL.
 */
char *doghat_gerar_backend(const WolfTree *tree, DogHatResultado *resultado);

/*
 * Traduz a tela inteira e grava os dois arquivos.
 * destino_frontend: caminho do FrontEnd_Vulkan.txt
 * destino_backend:  caminho do BatGalaxyGerado.h (screen/backend/)
 * Retorna 0 em sucesso, diferente de 0 em erro de escrita.
 * Regra do projeto: UI nunca para — violacao da lei vw/vh e
 * reportada no resultado, nao vira exit/abort.
 */
int doghat_traduzir_tela(const WolfTree *tree,
                         const char *destino_frontend,
                         const char *destino_backend,
                         DogHatResultado *resultado);

#ifdef __cplusplus
}
#endif

#endif /* DOGHAT_H */
