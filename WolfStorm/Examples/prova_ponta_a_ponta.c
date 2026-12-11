/*
 * Prova de ponta a ponta do VulkanFoxC:
 *   WolfStorm declara -> DogHat traduz -> BatGalaxy responde.
 *
 * Tela do menu hamburguer com BlocoEsquerda: em tela larga a
 * sidebar aparece aberta; em tela estreita/em pe ela recolhe como
 * hamburguer, e o clique abre nos 30vw padrao.
 *
 * Compilar da raiz do repositorio:
 *   gcc -std=c11 -Wall -Wextra -I WolfStorm -I Creator/DogHat \
 *       -I Creator/BatGalaxy WolfStorm/WolfStormTree2D.c \
 *       WolfStorm/WolfStormTranslate2D.c Creator/DogHat/DogHat.c \
 *       Creator/BatGalaxy/BatGalaxy.c \
 *       WolfStorm/Examples/prova_ponta_a_ponta.c -o prova
 */
#include "DogHat.h"
#include "BatGalaxy.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static Element el(ElementTag tag, const char *id, const char *texto,
                  float w_vw, float h_vh)
{
    Element e = element_new(tag, id);
    e.core.html.text = texto;
    e.base.width = length_vw(w_vw);
    e.base.height = length_vh(h_vh);
    return e;
}

int main(void)
{
    WolfTree tree;
    DogHatResultado resultado = {0, 0, 0};
    Element hamburguer, sidebar;
    char *frontend, *backend;
    BatGalaxyState estado = {0};
    const char *acao = NULL;

    /* 1. WolfStorm declara a tela (tudo em vw/vh, lei do projeto). */
    wolf_tree_init(&tree);
    wolf_tree_set_root(&tree, el(ELEMENT_DIV, "app", "", 100, 100));
    hamburguer = el(ELEMENT_BUTTON, "hamburguer", "=", 10, 6);
    hamburguer.core.script.onclick = "toggle_sidebar";
    wolf_tree_add_child(&tree, "app", hamburguer);
    sidebar = el(ELEMENT_NAV, "menu", "", 28, 92);
    sidebar.bloco = BLOCO_ESQUERDA;
    wolf_tree_add_child(&tree, "app", sidebar);
    wolf_tree_add_child(&tree, "menu",
                        el(ELEMENT_A, "link_inicio", "Inicio", 24, 6));
    wolf_tree_add_child(&tree, "app",
                        el(ELEMENT_DIV, "conteudo", "Bem-vindo", 72, 92));

    /* 2. DogHat traduz: frontend + tabela de eventos do backend. */
    frontend = doghat_gerar_frontend(&tree, &resultado);
    backend = doghat_gerar_backend(&tree, &resultado);
    assert(frontend != NULL && backend != NULL);
    assert(resultado.violacoes_vw_vh == 0);
    assert(strstr(frontend, "bloco=BlocoEsquerda") != NULL);
    assert(strstr(backend, "{ \"hamburguer\", \"toggle_sidebar\" }") != NULL);
    printf("DogHat: %d elementos, %d evento(s), %d violacao(oes) vw/vh\n",
           resultado.elementos_traduzidos, resultado.eventos_gerados,
           resultado.violacoes_vw_vh);

    /* 3. BatGalaxy decide conforme a tela e responde ao clique. */
    assert(batgalaxy_bloco_recolhido(1280, 720) == 0); /* desktop: aberto */
    assert(batgalaxy_bloco_recolhido(390, 844) == 1);  /* celular: hamburguer */
    printf("BatGalaxy: desktop aberto, celular recolhido como hamburguer\n");

    {
        static const BatGalaxyEvent eventos[] = {
            { "hamburguer", "toggle_sidebar" },
        };
        batgalaxy_start(eventos, 1);
        assert(batgalaxy_click(&estado, "hamburguer", &acao) == 1);
        assert(estado.sidebar_open == 1);
        printf("Clique no hamburguer: sidebar abriu com %.0fvw x %.0fvh\n",
               (double)BATGALAXY_HAMBURGUER_ABERTO_VW,
               (double)BATGALAXY_HAMBURGUER_ABERTO_VH);
        assert(batgalaxy_click(&estado, "hamburguer", &acao) == 1);
        assert(estado.sidebar_open == 0);
        batgalaxy_stop();
    }

    free(frontend);
    free(backend);
    wolf_tree_clear(&tree);
    printf("PROVA DE PONTA A PONTA: WolfStorm -> DogHat -> BatGalaxy OK\n");
    return 0;
}
