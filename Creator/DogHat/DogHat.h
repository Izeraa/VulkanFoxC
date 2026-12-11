/*
 * DogHat — tradutor do WolfStorm (VulkanFoxC)
 *
 * Espelha o papel do tradutor no VulkanFoxRUST
 * (WolfStormTranslate2D + presets Creator/DogRock): percorre a
 * arvore de elementos descrita em WolfStorm e traduz cada elemento
 * para as estruturas que o Hamster desenha em Vulkan, gerando
 * tambem a tabela de eventos do BatGalaxy para a tela.
 *
 * Na versao em C o WolfStorm ja traduz (no Rust ele e so
 * declarativo); o DogHat organiza essa traducao num lugar so,
 * separada da DSL e do backend.
 *
 * Estado: interface definida no espelhamento Rust -> C. A traducao
 * que hoje vive em Lib_Wolf/WolfTranslate.h migra para ca.
 */

#ifndef DOGHAT_H
#define DOGHAT_H

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Elemento da arvore WolfStorm (definicao completa em WolfStorm/). */
typedef struct WolfElemento WolfElemento;

/* Resultado da traducao de uma tela. */
typedef struct {
    int elementos_traduzidos;
    int eventos_gerados; /* linhas da tabela do BatGalaxy */
} DogHatResultado;

/*
 * Traduz a arvore de uma tela.
 * destino_frontend: caminho do arquivo gerado do front-end
 *                   (Output/2D/Screen/<n>/FrontEnd/).
 * destino_backend:  caminho do arquivo gerado do backend
 *                   (screen/backend/), com a tabela de eventos.
 * Retorna 0 em sucesso, diferente de 0 em erro.
 */
int doghat_traduzir_tela(const WolfElemento *raiz,
                         const char *destino_frontend,
                         const char *destino_backend,
                         DogHatResultado *resultado);

#ifdef __cplusplus
}
#endif

#endif /* DOGHAT_H */
