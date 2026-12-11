/*
 * ConexaoWolfStorm.h — conexão do WolfStorm (VulkanFoxC)
 * Traduzido de WolfStorm/ConexãoWolfStorm.rs do VulkanFoxRUST:
 * nome, lista do que oferece, ping/pong e delegação da tradução.
 * Nome de arquivo sem acento para não atrapalhar scripts.
 */
#ifndef CONEXAO_WOLFSTORM_H
#define CONEXAO_WOLFSTORM_H

#include "WolfStormTranslate2D.h"

static const char *const WOLFSTORM_NOME = "WolfStorm";

static const char *const WOLFSTORM_OFERECE[] = {
    "WolfStormAttributes2D.h",
    "WolfStormElements2D.h",
    "WolfStormLayers.h",
    "WolfStormSpecialElements.h",
    "WolfStormTree2D.h",
    "WolfStormTranslate2D.h",
    "Examples/calculadora.c",
    "Examples/cena3d.c",
    "Examples/menu_hamburguer.c",
};

static inline const char *wolfstorm_ping(void) { return "pong"; }

#endif /* CONEXAO_WOLFSTORM_H */
