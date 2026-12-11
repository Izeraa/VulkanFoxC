/*
 * ConexaoDogHat.h — telefone do DogHat para o Build (VulkanFoxC)
 * Espelha os Conexao<Nome>.rs do VulkanFoxRUST: cada pasta tem seu
 * telefone, e quem liga para quem e sempre o Build, no meio.
 * WolfStorm -> Build -> DogHat -> Build -> BatGalaxy.
 */
#ifndef CONEXAO_DOGHAT_H
#define CONEXAO_DOGHAT_H

#include "DogHat.h"

static const char *const DOGHAT_NOME = "DogHat";

static const char *const DOGHAT_OFERECE[] = {
    "DogHat.h",
    "traducao da arvore WolfStorm para FrontEnd_Vulkan.txt",
    "geracao da tabela de eventos do BatGalaxy",
    "garantia da lei vw/vh na saida",
};

static inline const char *doghat_ping(void) { return "pong"; }

#endif /* CONEXAO_DOGHAT_H */
