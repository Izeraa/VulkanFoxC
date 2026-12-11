/*
 * WolfStormTranslate2D.h — tradução da árvore (VulkanFoxC)
 * Traduzido de WolfStorm/WolfStormTranslate2D.rs do VulkanFoxRUST:
 * percorre a árvore em pré-ordem e gera o texto INI-like
 * [ELEMENT_0], [ELEMENT_1], ... com parent_index, parent_id,
 * depth e child_count, mais o corpo do elemento.
 *
 * No Rust o corpo vem dos presets DogRock; aqui o corpo é gerado
 * pelo DogHat (Creator/DogHat/), usando como referência a tradução
 * antiga de WolfStorm/antigos/WolfTranslate.h, que já gerava as
 * chaves que o Hamster lê (tag=, label=, bg_rgba=, width=...).
 */
#ifndef WOLFSTORM_TRANSLATE_2D_H
#define WOLFSTORM_TRANSLATE_2D_H

#include "WolfStormTree2D.h"

/*
 * Traduz a árvore para texto. Devolve uma string alocada com
 * malloc (quem chama libera com free), ou NULL se a árvore
 * estiver vazia/sem memória. Não escreve arquivo: quem grava
 * é o chamador, igual ao Rust.
 */
char *wolfstorm_traduzir(const WolfTree *tree);

#endif /* WOLFSTORM_TRANSLATE_2D_H */
