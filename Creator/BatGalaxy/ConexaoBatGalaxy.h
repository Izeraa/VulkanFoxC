/*
 * ConexaoBatGalaxy.h — telefone do BatGalaxy para o Build (VulkanFoxC)
 * Espelha os Conexao<Nome>.rs do VulkanFoxRUST: cada pasta tem seu
 * telefone, e quem liga para quem e sempre o Build, no meio.
 * DogHat -> Build -> BatGalaxy -> Build -> Hamster.
 */
#ifndef CONEXAO_BATGALAXY_H
#define CONEXAO_BATGALAXY_H

#include "BatGalaxy.h"

static const char *const BATGALAXY_NOME = "BatGalaxy";

static const char *const BATGALAXY_OFERECE[] = {
    "BatGalaxy.h",
    "BatGalaxy.c",
    "respostas do front-end (toggle_sidebar, toggle_dropdown, ...)",
    "tabela de eventos id -> acao",
};

static inline const char *batgalaxy_ping(void) { return "pong"; }

#endif /* CONEXAO_BATGALAXY_H */
