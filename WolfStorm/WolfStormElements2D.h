/*
 * WolfStormElements2D.h — elementos 2D do WolfStorm (VulkanFoxC)
 * Traduzido quase 1 para 1 de WolfStorm/WolfStormElements2D.rs do
 * VulkanFoxRUST: os mesmos 68 elementos, o mesmo ElementCore
 * (id + html + style + script) e o mesmo BaseElement.
 * No Rust cada elemento e uma struct propria dentro do enum Element;
 * em C, um struct unico com tag + core + base, que e a traducao
 * natural sem perder nenhum campo.
 */
#ifndef WOLFSTORM_ELEMENTS_2D_H
#define WOLFSTORM_ELEMENTS_2D_H

#include "WolfStormAttributes2D.h"

typedef struct {
    const char *id;
    HtmlAttributes html;
    StyleAttributes style;
    ScriptAttributes script;
} ElementCore;

typedef struct {
    ElementCore core;
    Length width, height, x, y;
    int layer;
    bool visible;
    float opacity;
    int z_index;
} BaseElement;

static inline BaseElement base_element_default(void)
{
    BaseElement b = {0};
    b.width = length_vw(0); b.height = length_vw(0);
    b.x = length_vw(0); b.y = length_vh(0); /* lei vw/vh */
    b.layer = 0; b.visible = true; b.opacity = 1.0f; b.z_index = 0;
    return b;
}

typedef enum {
    ELEMENT_DIV, ELEMENT_SPAN, ELEMENT_HEAD, ELEMENT_FOOT, ELEMENT_HEADER, ELEMENT_FOOTER, ELEMENT_MAIN, ELEMENT_SECTION, ELEMENT_ARTICLE, ELEMENT_ASIDE, ELEMENT_NAV, ELEMENT_H1, ELEMENT_H2, ELEMENT_H3, ELEMENT_H4, ELEMENT_H5, ELEMENT_H6, ELEMENT_P, ELEMENT_BR, ELEMENT_HR, ELEMENT_UL, ELEMENT_OL, ELEMENT_LI, ELEMENT_DL, ELEMENT_DT, ELEMENT_DD, ELEMENT_TABLE, ELEMENT_TR, ELEMENT_TD, ELEMENT_TH, ELEMENT_FORM, ELEMENT_INPUT, ELEMENT_TEXTAREA, ELEMENT_SELECT, ELEMENT_OPTION, ELEMENT_BUTTON, ELEMENT_LABEL, ELEMENT_A, ELEMENT_IMG, ELEMENT_VIDEO, ELEMENT_AUDIO, ELEMENT_CANVAS, ELEMENT_SVG, ELEMENT_FIGURE, ELEMENT_FIGCAPTION, ELEMENT_BLOCKQUOTE, ELEMENT_PRE, ELEMENT_CODE, ELEMENT_EM, ELEMENT_STRONG, ELEMENT_SMALL, ELEMENT_SUB, ELEMENT_SUP, ELEMENT_I, ELEMENT_B, ELEMENT_U, ELEMENT_S, ELEMENT_MARK, ELEMENT_ABBR, ELEMENT_CITE, ELEMENT_Q, ELEMENT_TIME, ELEMENT_PROGRESS, ELEMENT_METER, ELEMENT_DETAILS, ELEMENT_SUMMARY, ELEMENT_DIALOG, ELEMENT_IFRAME, ELEMENT_DOCKAREA, ELEMENT_DOCKPANEL,
    ELEMENT_COUNT
} ElementTag;

/*
 * Bloco responsivo (propriedade do Anderson, feita no Rust):
 * o bloco declara o lado onde vive e, conforme tamanho/proporcao
 * da tela, o BatGalaxy o recolhe como hamburguer/menu de baixo.
 */
typedef enum {
    BLOCO_NENHUM = 0,
    BLOCO_ESQUERDA, /* vira hamburguer na esquerda */
    BLOCO_DIREITA,  /* vira hamburguer na direita */
    BLOCO_BAIXO     /* vira menu estilo Xubuntu/Windows antigo */
} BlocoResponsivo;

static inline const char *bloco_responsivo_nome(BlocoResponsivo bloco)
{
    switch (bloco) {
    case BLOCO_ESQUERDA: return "BlocoEsquerda";
    case BLOCO_DIREITA: return "BlocoDireita";
    case BLOCO_BAIXO: return "BlocoBaixo";
    default: return "";
    }
}

typedef struct Element Element;
struct Element {
    ElementTag tag;
    ElementCore core;
    BaseElement base;
    BlocoResponsivo bloco;
    DockAttributes dock; /* paineis tipo Photoshop (FoxDock) */
};

static inline const char *element_tag_name(ElementTag tag)
{
    static const char *names[] = { "div", "span", "head", "foot", "header", "footer", "main", "section", "article", "aside", "nav", "h1", "h2", "h3", "h4", "h5", "h6", "p", "br", "hr", "ul", "ol", "li", "dl", "dt", "dd", "table", "tr", "td", "th", "form", "input", "textarea", "select", "option", "button", "label", "a", "img", "video", "audio", "canvas", "svg", "figure", "figcaption", "blockquote", "pre", "code", "em", "strong", "small", "sub", "sup", "i", "b", "u", "s", "mark", "abbr", "cite", "q", "time", "progress", "meter", "details", "summary", "dialog", "iframe", "dockarea", "dockpanel" };
    if (tag < 0 || tag >= ELEMENT_COUNT) return "div";
    return names[tag];
}

static inline Element element_new(ElementTag tag, const char *id)
{
    Element e = {0};
    e.tag = tag;
    e.core.id = id;
    e.base = base_element_default();
    return e;
}

#endif /* WOLFSTORM_ELEMENTS_2D_H */
