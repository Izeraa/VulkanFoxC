/*
 * Teste minimo do DogHat (VulkanFoxC).
 * Compilar da raiz do repositorio:
 *   gcc -std=c11 -Wall -Wextra -I WolfStorm -I Creator/DogHat \
 *       WolfStorm/WolfStormTree2D.c WolfStorm/WolfStormTranslate2D.c \
 *       Creator/DogHat/DogHat.c Creator/DogHat/teste_doghat.c \
 *       -o teste_doghat
 */
#include "DogHat.h"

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
    Element hamburguer, errado;
    char *frontend, *backend;

    wolf_tree_init(&tree);
    wolf_tree_set_root(&tree, el(ELEMENT_DIV, "app", "", 100, 100));
    hamburguer = el(ELEMENT_BUTTON, "hamburguer", "=", 10, 6);
    hamburguer.core.script.onclick = "toggle_sidebar";
    wolf_tree_add_child(&tree, "app", hamburguer);
    wolf_tree_add_child(&tree, "app", el(ELEMENT_NAV, "menu", "", 28, 92));

    frontend = doghat_gerar_frontend(&tree, &resultado);
    assert(frontend != NULL);
    assert(resultado.elementos_traduzidos == 3);
    assert(resultado.violacoes_vw_vh == 0);
    assert(strstr(frontend, "[ELEMENT_1]") != NULL);
    assert(strstr(frontend, "tag=button") != NULL);
    assert(strstr(frontend, "width=10vw") != NULL);
    assert(strstr(frontend, "height=6vh") != NULL);
    assert(strstr(frontend, "onclick=toggle_sidebar") != NULL);

    backend = doghat_gerar_backend(&tree, &resultado);
    assert(backend != NULL);
    assert(resultado.eventos_gerados == 1);
    assert(strstr(backend, "{ \"hamburguer\", \"toggle_sidebar\" }") != NULL);

    /* Elemento fora da lei vw/vh e contado, nao quebra a traducao. */
    errado = el(ELEMENT_DIV, "errado", "", 100, 100);
    errado.base.width = length_px(280);
    wolf_tree_add_child(&tree, "app", errado);
    free(frontend);
    frontend = doghat_gerar_frontend(&tree, &resultado);
    assert(frontend != NULL);
    assert(resultado.violacoes_vw_vh == 1);

    free(frontend);
    free(backend);
    wolf_tree_clear(&tree);
    printf("DogHat: todos os testes passaram.\n");
    return 0;
}
