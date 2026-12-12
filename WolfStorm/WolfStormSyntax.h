/*
 * WolfStormSyntax.h — sintaxe de blocos { } do WolfStorm em C
 *
 * O Anderson pediu uma sintaxe parecida com a do VulkanFoxRUST:
 * elemento com bloco, e dentro do bloco as propriedades agrupadas.
 * Em C nao da para ser identica, mas da para chegar bem perto:
 *
 *   HEAD(cabecalho) {
 *       htmlatt(.text = "Menu");
 *       styleatt(.color = "blue", .font_size = "2vh",
 *                .background_color = "#202938");
 *       tamanho(100, 8);        // largura vw, altura vh (lei vw/vh)
 *   }
 *
 *   NAV(sidebar) {
 *       bloco(BLOCO_ESQUERDA);  // vira hamburguer na esquerda
 *       BUTTON(btn_config) {
 *           htmlatt(.text = "Configuracoes");
 *           scriptatt(.onclick = "screen:1");
 *           tamanho(16, 6);
 *       }
 *   }
 *
 * Elemento dentro de elemento vira filho na arvore. Ao final,
 * wolf_syntax_montar(&tree) entrega a WolfTree pronta para o
 * DogHat traduzir.
 */
#ifndef WOLFSTORM_SYNTAX_H
#define WOLFSTORM_SYNTAX_H

#include "WolfStormTree2D.h"

#include <stdlib.h>
#include <string.h>

typedef struct WolfSyntaxNode WolfSyntaxNode;
struct WolfSyntaxNode {
    Element elemento;
    WolfSyntaxNode *filhos[64];
    int n_filhos;
};

static WolfSyntaxNode *wolf_syntax_raiz = NULL;
static WolfSyntaxNode *wolf_syntax_pilha[64];
static int wolf_syntax_profundidade = 0;

static inline WolfSyntaxNode *wolf_syntax_abrir(ElementTag tag, const char *id)
{
    WolfSyntaxNode *no = (WolfSyntaxNode *)calloc(1, sizeof(*no));
    no->elemento = element_new(tag, id);
    if (wolf_syntax_profundidade > 0) {
        WolfSyntaxNode *pai = wolf_syntax_pilha[wolf_syntax_profundidade - 1];
        if (pai->n_filhos < 64) pai->filhos[pai->n_filhos++] = no;
    } else {
        wolf_syntax_raiz = no;
    }
    if (wolf_syntax_profundidade < 64)
        wolf_syntax_pilha[wolf_syntax_profundidade++] = no;
    return no;
}

static inline void wolf_syntax_fechar(void)
{
    if (wolf_syntax_profundidade > 0) wolf_syntax_profundidade--;
}

static inline void wolf_syntax_converter(WolfTree *tree, WolfSyntaxNode *no,
                                         const char *pai_id)
{
    int i;
    if (pai_id == NULL) wolf_tree_set_root(tree, no->elemento);
    else wolf_tree_add_child(tree, pai_id, no->elemento);
    for (i = 0; i < no->n_filhos; i++)
        wolf_syntax_converter(tree, no->filhos[i], no->elemento.core.id);
}

static inline void wolf_syntax_liberar(WolfSyntaxNode *no)
{
    int i;
    if (no == NULL) return;
    for (i = 0; i < no->n_filhos; i++) wolf_syntax_liberar(no->filhos[i]);
    free(no);
}

/* Entrega a arvore montada pelos blocos e limpa a sintaxe. */
static inline void wolf_syntax_montar(WolfTree *tree)
{
    wolf_tree_init(tree);
    if (wolf_syntax_raiz != NULL)
        wolf_syntax_converter(tree, wolf_syntax_raiz, NULL);
    wolf_syntax_liberar(wolf_syntax_raiz);
    wolf_syntax_raiz = NULL;
    wolf_syntax_profundidade = 0;
}

/*
 * O bloco do elemento. Uso:
 *   HEAD(cabecalho) { ...propriedades e filhos... }
 * Dentro do bloco, _atual e o elemento corrente; as macros de
 * propriedade abaixo escrevem nele.
 */
#define WOLF_ELEMENTO(tag_, nome)                                            \
    for (WolfSyntaxNode *_atual = wolf_syntax_abrir(tag_, #nome);            \
         _atual != NULL;                                                     \
         _atual = NULL, wolf_syntax_fechar())

/* Propriedades agrupadas, como core.htmlatt/styleatt/scriptatt. */
#define htmlatt(...)   (_atual->elemento.core.html = (HtmlAttributes){__VA_ARGS__})
#define styleatt(...)  (_atual->elemento.core.style = (StyleAttributes){__VA_ARGS__})
#define scriptatt(...) (_atual->elemento.core.script = (ScriptAttributes){__VA_ARGS__})
#define dockatt(...)   (_atual->elemento.dock = (DockAttributes){__VA_ARGS__})

/* Lei vw/vh: largura/x em vw, altura/y em vh. */
#define tamanho(largura_vw, altura_vh)                                       \
    do {                                                                     \
        _atual->elemento.base.width = length_vw(largura_vw);                 \
        _atual->elemento.base.height = length_vh(altura_vh);                 \
    } while (0)
#define posicao(x_vw, y_vh)                                                  \
    do {                                                                     \
        _atual->elemento.base.x = length_vw(x_vw);                           \
        _atual->elemento.base.y = length_vh(y_vh);                           \
    } while (0)
#define bloco(lado) (_atual->elemento.bloco = (lado))

/* Elementos com bloco, nomes como no Rust. */
#define DIV(nome)     WOLF_ELEMENTO(ELEMENT_DIV, nome)
#define SPAN(nome)    WOLF_ELEMENTO(ELEMENT_SPAN, nome)
#define HEAD(nome)    WOLF_ELEMENTO(ELEMENT_HEAD, nome)
#define FOOT(nome)    WOLF_ELEMENTO(ELEMENT_FOOT, nome)
#define HEADER(nome)  WOLF_ELEMENTO(ELEMENT_HEADER, nome)
#define FOOTER(nome)  WOLF_ELEMENTO(ELEMENT_FOOTER, nome)
#define MAIN(nome)    WOLF_ELEMENTO(ELEMENT_MAIN, nome)
#define SECTION(nome) WOLF_ELEMENTO(ELEMENT_SECTION, nome)
#define ARTICLE(nome) WOLF_ELEMENTO(ELEMENT_ARTICLE, nome)
#define ASIDE(nome)   WOLF_ELEMENTO(ELEMENT_ASIDE, nome)
#define NAV(nome)     WOLF_ELEMENTO(ELEMENT_NAV, nome)
#define H1(nome)      WOLF_ELEMENTO(ELEMENT_H1, nome)
#define H2(nome)      WOLF_ELEMENTO(ELEMENT_H2, nome)
#define H3(nome)      WOLF_ELEMENTO(ELEMENT_H3, nome)
#define P(nome)       WOLF_ELEMENTO(ELEMENT_P, nome)
#define UL(nome)      WOLF_ELEMENTO(ELEMENT_UL, nome)
#define LI(nome)      WOLF_ELEMENTO(ELEMENT_LI, nome)
#define FORM(nome)    WOLF_ELEMENTO(ELEMENT_FORM, nome)
#define INPUT(nome)   WOLF_ELEMENTO(ELEMENT_INPUT, nome)
#define SELECT(nome)  WOLF_ELEMENTO(ELEMENT_SELECT, nome)
#define BUTTON(nome)  WOLF_ELEMENTO(ELEMENT_BUTTON, nome)
#define LABEL(nome)   WOLF_ELEMENTO(ELEMENT_LABEL, nome)
#define A(nome)       WOLF_ELEMENTO(ELEMENT_A, nome)
#define IMG(nome)     WOLF_ELEMENTO(ELEMENT_IMG, nome)
#define CANVAS(nome)  WOLF_ELEMENTO(ELEMENT_CANVAS, nome)
#define DOCKAREA(nome)  WOLF_ELEMENTO(ELEMENT_DOCKAREA, nome)
#define DOCKPANEL(nome) WOLF_ELEMENTO(ELEMENT_DOCKPANEL, nome)

#endif /* WOLFSTORM_SYNTAX_H */
