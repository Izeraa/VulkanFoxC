/*
 * WolfStorm — exemplo: menu hamburguer (VulkanFoxC)
 * Traduzido de WolfStorm/Examples/menu_hamburguer.rs do
 * VulkanFoxRUST, quase 1 para 1: mesma árvore, mesmos ids,
 * mesmos tamanhos em vw/vh e mesmas cores.
 * Acrescentado o onclick="toggle_sidebar" no botão hambúrguer,
 * ligando com o BatGalaxy (no Rust o exemplo ainda não tinha).
 *
 * Compilar (da raiz do repositório):
 *   gcc -std=c11 -Wall -Wextra WolfStorm/WolfStormTree2D.c \
 *       WolfStorm/WolfStormTranslate2D.c \
 *       WolfStorm/Examples/menu_hamburguer.c -o menu_hamburguer
 */
#include "../ConexaoWolfStorm.h"

#include <stdio.h>
#include <stdlib.h>

static Element el(ElementTag tag, const char *id, const char *texto,
                  float largura_vw, float altura_vh,
                  const char *cor_fundo, const char *cor_texto)
{
    Element e = element_new(tag, id);
    e.core.html.text = texto;
    e.core.style.background_color = cor_fundo;
    e.core.style.color = cor_texto;
    e.base.width = length_vw(largura_vw);
    e.base.height = length_vh(altura_vh);
    e.base.visible = true;
    e.base.opacity = 1.0f;
    return e;
}

static Element el_link(const char *id, const char *texto, const char *href)
{
    Element e = el(ELEMENT_A, id, texto, 24, 6, "#1f2937", "#f9fafb");
    e.core.html.href = href;
    return e;
}

int main(void)
{
    WolfTree tree;
    Element hamburguer;
    char *texto;

    wolf_tree_init(&tree);
    wolf_tree_set_root(&tree, el(ELEMENT_DIV, "app", "", 100, 100,
                                 "#111827", "#f9fafb"));
    wolf_tree_add_child(&tree, "app", el(ELEMENT_HEAD, "topo", "", 100, 8,
                                         "#1f2937", "#f9fafb"));
    hamburguer = el(ELEMENT_BUTTON, "hamburguer", "=", 10, 6,
                    "#374151", "#f9fafb");
    hamburguer.core.script.onclick = "toggle_sidebar";
    wolf_tree_add_child(&tree, "topo", hamburguer);
    wolf_tree_add_child(&tree, "topo", el(ELEMENT_DIV, "titulo", "Meu App",
                                          80, 6, "#1f2937", "#f9fafb"));
    wolf_tree_add_child(&tree, "app", el(ELEMENT_NAV, "menu", "", 28, 92,
                                         "#1f2937", "#f9fafb"));
    wolf_tree_add_child(&tree, "menu", el_link("link_inicio", "Inicio", "#inicio"));
    wolf_tree_add_child(&tree, "menu", el_link("link_sobre", "Sobre", "#sobre"));
    wolf_tree_add_child(&tree, "menu", el_link("link_contato", "Contato", "#contato"));
    wolf_tree_add_child(&tree, "app", el(ELEMENT_DIV, "conteudo", "Bem-vindo",
                                         72, 92, "#111827", "#f9fafb"));

    texto = wolfstorm_traduzir(&tree);
    if (texto != NULL) {
        fputs(texto, stdout);
        free(texto);
    }
    wolf_tree_clear(&tree);
    return 0;
}
