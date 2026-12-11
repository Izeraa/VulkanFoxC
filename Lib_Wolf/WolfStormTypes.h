//	###################################################################
/*
📋 WolfStormTypes.h — Tipos, constantes e estruturas da DSL WolfStorm
Arquivo BASE da DSL.
*/
//	###################################################################

#ifndef WOLFSTORM_TYPES_H
#define WOLFSTORM_TYPES_H

#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>

#ifdef __cplusplus
extern "C" {
#endif

/* ===================================================================
📊 ENUM — Status de Atributos
=================================================================== */
typedef enum {
    WF_ATT_OK = 0,
    WF_ATT_NOT_IMPLEMENTED,
    WF_ATT_NOT_TESTED,
    WF_ATT_DEPRECATED,
    WF_ATT_BACKEND_UNAVAILABLE
} WfAttStatus;

typedef struct {
    const char   *name;
    WfAttStatus   status;
    const char   *notes;
    const char   *since;
} WfAttEntry;

/* ===================================================================
📊 MATRIZ DE STATUS
=================================================================== */
typedef struct {
    const char *elem;
    const char *icon;
    const char *notes;
} WfStatusRow;

static const WfStatusRow WF_STATUS[] = {
    { "WF_ELEM_BUTTON",       "✔️",   "struct ok, render ok" },
    { "WF_ELEM_TEXT",         "✔️",   "struct ok, render ok" },
    { "WF_ELEM_MESSAGE",      "✔️",   "struct ok" },
    { "WF_ELEM_DIV",          "✔️",   "struct ok, render ok" },
    { "WF_ELEM_HEAD",         "✔️",   "struct ok, render ok" },
    { "WF_ELEM_FOOT",         "✔️",   "struct ok, render ok" },
    { "WF_ELEM_BODY",         "✔️",   "struct ok, render ok" },
    { "WF_ELEM_BODY3D",       "✔️",   "struct ok" },
    { "WF_ELEM_SIDEBAR",      "✔️",   "struct ok, render ok" },
    { "WF_ELEM_DROPDOWN",     "✔️",   "struct ok, render ok" },
    { "WF_ELEM_HAMBURGER",    "✔️",   "struct ok, render ok" },
    { "WF_ELEM_LAYER",        "✔️",   "struct ok, render ok" },
    { "WF_ELEM_DOCK_AREA",    "⚠️",   "DSL + metadados; runtime de layout" },
    { "WF_ELEM_DOCK_PANEL",   "⚠️",   "DSL + metadados; encaixe declarativo" },
    { "WF_ELEM_SPECIAL_DOCK", "⚠️",   "dimensões e rotação; redimensionamento manual futuro" },
    { "WF_ELEM_TIMELINE",     "⚠️",   "painel visual; ferramentas sem backend" },
    { "WF_ELEM_INPUT",        "⚠️",   "struct ok, render parcial" },
    { "WF_ELEM_CHECKBOX",     "⚠️",   "struct ok, render parcial" },
    { "WF_ELEM_RADIO",        "⚠️",   "struct ok, render parcial" },
    { "WF_ELEM_SLIDER",       "⚠️",   "struct ok, render parcial" },
    { "WF_ELEM_SELECT",       "⚠️",   "struct ok, render parcial" },
    { "WF_ELEM_TOGGLE",       "⚠️",   "struct ok, render parcial" },
    { "WF_ELEM_PROGRESS",     "⚠️",   "struct ok, render parcial" },
    { "WF_ELEM_SPINNER",      "⚠️",   "struct ok, render parcial" },
    { "WF_ELEM_IMAGE",        "⚠️",   "struct ok, render parcial" },
    { "WF_ELEM_CANVAS",       "❌",   "struct ok, render não implementado" },
    { "WF_ELEM_VIDEO",        "❌",   "struct ok, render não implementado" },
    { "WF_ELEM_AUDIO",        "❌",   "struct ok, render não implementado" },
    { "WF_ELEM_GRID",         "⚠️",   "struct ok, render parcial" },
    { "WF_ELEM_FLEX",         "⚠️",   "struct ok, render parcial" },
    { "WF_ELEM_SCROLL",       "⚠️",   "struct ok, render parcial" },
    { "WF_ELEM_TABS",         "⚠️",   "struct ok, render parcial" },
    { "WF_ELEM_MESH",         "❌",   "malha 3D — futuro" },
    { "WF_ELEM_LIGHT3D",      "❌",   "luz 3D — futuro" },
    { "WF_ELEM_CAMERA3D",     "❌",   "câmera 3D — futuro" },
    { "WF_ELEM_MATERIAL3D",   "❌",   "material 3D — futuro" },
    { NULL, NULL, NULL }
};

static inline void wf_status_print(void) {
    int total = 0, ok = 0, fail = 0, partial = 0;
    printf("\n");
    printf("╔═══════════════════════════════════════════════════════════╗\n");
    printf("║ 📊 MATRIZ DE STATUS — VulkanFox                         ║\n");
    printf("╠═══════════════════════════════════════════════════════════╣\n");
    for (int i = 0; WF_STATUS[i].elem != NULL; i++) {
        printf("║ %-32s  %s   %s\n",
               WF_STATUS[i].elem, WF_STATUS[i].icon, WF_STATUS[i].notes);
        total++;
        if      (strcmp(WF_STATUS[i].icon, "✔️") == 0) ok++;
        else if (strcmp(WF_STATUS[i].icon, "❌") == 0) fail++;
        else if (strcmp(WF_STATUS[i].icon, "⚠️") == 0) partial++;
    }
    printf("╠═══════════════════════════════════════════════════════════╣\n");
    printf("║ TOTAL: %-3d  |  ✔️ %-3d  |  ⚠️  %-3d  |  ❌ %-3d\n",
           total, ok, partial, fail);
    printf("╚═══════════════════════════════════════════════════════════╝\n\n");
}

/* ===================================================================
Constantes — Limites da DSL
=================================================================== */
#define WF_MAX_CHILDREN      64
#define WF_MAX_ITEMS         64
#define WF_MAX_LAYERS        16
#define WF_MAX_ID            128
#define WF_MAX_TEXT          256
#define WF_MAX_ACTION        256
#define WF_MAX_STYLE         128
#define WF_ATTR_SMALL        16
#define WF_ATTR_MEDIUM       32
#define WF_ATTR_LARGE        64
#define WF_ATTR_XLARGE       128
#define WF_CSS_SMALL         16
#define WF_CSS_MEDIUM        32
#define WF_CSS_LARGE         64
#define WF_CSS_XLARGE        128

/* ===================================================================
Constantes — Camadas 2D (151..200)
=================================================================== */
#define WF_L2D_SHADOW          151
#define WF_L2D_CHROME          152
#define WF_L2D_STRUCT          153
#define WF_L2D_STRUCT_TOP      154
#define WF_L2D_SIDEBAR         156
#define WF_L2D_ELEMENT         157
#define WF_L2D_BOX             158
#define WF_L2D_CONTENT         159
#define WF_L2D_TRIGGER         166
#define WF_L2D_POPOVER         167
#define WF_L2D_OVERLAY         173
#define WF_L2D_BACKDROP        174
#define WF_L2D_MODAL           175
#define WF_L2D_TEXT            183
#define WF_L2D_TEXT_POPOVER    184
#define WF_L2D_TEXT_OVERLAY    185
#define WF_L2D_TEXT_MODAL      186
#define WF_L2D_TOOLTIP         191
#define WF_L2D_TOAST           192
#define WF_L2D_APP_MIN         196
#define WF_L2D_DEBUG           200
#define WF_L1D_MINIAPP         201
#define WF_L2D_LIGHTAPP_BASE   202
#define WF_L2D_LIGHTAPP_02     203
#define WF_L2D_LIGHTAPP_03     204
#define WF_L2D_LIGHTAPP_04     205
#define WF_L2D_LIGHTAPP_05     206
#define WF_L2D_LIGHTAPP_07     208
#define WF_L2D_LIGHTAPP_08     209
#define WF_L2D_LIGHTAPP_09     210

/* ===================================================================
Enum — Tipos de elemento (EXPANDIDO)
=================================================================== */
typedef enum {
    /* Base */
    WF_ELEM_BUTTON = 0,
    WF_ELEM_TEXT,
    WF_ELEM_MESSAGE,
    WF_ELEM_DIV,
    WF_ELEM_DROPDOWN,
    WF_ELEM_SIDEBAR,
    WF_ELEM_HAMBURGER,
    WF_ELEM_LAYER,
    WF_ELEM_HEAD,
    WF_ELEM_FOOT,
    WF_ELEM_BODY,
    WF_ELEM_BODY3D,
    /* 3D */
    WF_ELEM_MESH,
    WF_ELEM_LIGHT3D,
    WF_ELEM_CAMERA3D,
    WF_ELEM_MATERIAL3D,
    /* Formulários */
    WF_ELEM_INPUT,
    WF_ELEM_CHECKBOX,
    WF_ELEM_RADIO,
    WF_ELEM_SLIDER,
    WF_ELEM_SELECT,
    WF_ELEM_TOGGLE,
    WF_ELEM_PROGRESS,
    WF_ELEM_SPINNER,
    /* Multimídia */
    WF_ELEM_IMAGE,
    WF_ELEM_CANVAS,
    WF_ELEM_VIDEO,
    WF_ELEM_AUDIO,
    /* Layout Containers */
    WF_ELEM_GRID,
    WF_ELEM_FLEX,
    WF_ELEM_SCROLL,
    WF_ELEM_TABS,
    /* Layout Futuro */
    WF_ELEM_ACCORDION,
    WF_ELEM_CARD,
    WF_ELEM_MODAL,
    WF_ELEM_TOOLTIP,
    WF_ELEM_TOAST,
    /* Dados Futuro */
    WF_ELEM_TABLE,
    WF_ELEM_LIST,
    WF_ELEM_TREEVIEW,
    WF_ELEM_CHART,
    /* Programas Leves Futuro */
    WF_ELEM_MINIAPP,
    WF_ELEM_LIGHTAPP,
    /* FoxDock 2D */
    WF_ELEM_DOCK_AREA,
    WF_ELEM_DOCK_PANEL,
    WF_ELEM_SPECIAL_DOCK,
    WF_ELEM_TIMELINE,
    /* Sentinel */
    WF_ELEM_UNKNOWN
} WfElemType;

typedef enum {
    WF_3D_FLAT = 0,
    WF_3D_MIXED,
    WF_3D_FULL
} WfPolicy3D;

/* ===================================================================
Enum — Modo de Ativação da Janela
=================================================================== */
typedef enum {
    WF_MODE_3D       = 0,
    WF_MODE_2D       = 1,
    WF_MODE_MINIAPP  = 2,
    WF_MODE_LIGHTAPP = 3,
    WF_MODE_EDIT3D   = 4
} WfWindowMode;

/* ===================================================================
Struct — HTML-like (wfHtmlATT)
✅ CORRIGIDO: adicionado campo 'alt'
=================================================================== */
typedef struct {
    char type[WF_ATTR_SMALL];
    char text[WF_ATTR_XLARGE];
    char name[WF_ATTR_MEDIUM];
    char id[WF_ATTR_MEDIUM];
    char cssClass[WF_ATTR_MEDIUM];
    char style[WF_ATTR_XLARGE];
    char title[WF_ATTR_XLARGE];
    char lang[WF_ATTR_SMALL];
    char dir[WF_ATTR_SMALL];
    char hidden[WF_ATTR_SMALL];
    char tabindex[WF_ATTR_SMALL];
    char accesskey[WF_ATTR_SMALL];
    char contenteditable[WF_ATTR_SMALL];
    char draggable[WF_ATTR_SMALL];
    char spellcheck[WF_ATTR_SMALL];
    char translate[WF_ATTR_SMALL];
    char inert[WF_ATTR_SMALL];
    char inputmode[WF_ATTR_SMALL];
    char enterkeyhint[WF_ATTR_SMALL];
    char popover[WF_ATTR_SMALL];
    char slot[WF_ATTR_MEDIUM];
    char part[WF_ATTR_MEDIUM];
    char slimeElement[WF_ATTR_MEDIUM];
    char value[WF_ATTR_XLARGE];
    char placeholder[WF_ATTR_XLARGE];
    char readonly[WF_ATTR_SMALL];
    char checked[WF_ATTR_SMALL];
    char multiple[WF_ATTR_SMALL];
    char minValor[WF_ATTR_SMALL];
    char maxValor[WF_ATTR_SMALL];
    char step[WF_ATTR_SMALL];
    char minlength[WF_ATTR_SMALL];
    char maxlength[WF_ATTR_SMALL];
    char pattern[WF_ATTR_XLARGE];
    char accept[WF_ATTR_XLARGE];
    char capture[WF_ATTR_MEDIUM];
    char list[WF_ATTR_MEDIUM];
    char size[WF_ATTR_SMALL];
    char form[WF_ATTR_MEDIUM];
    char dirname[WF_ATTR_MEDIUM];
    char href[WF_ATTR_XLARGE];
    char target[WF_ATTR_SMALL];
    char rel[WF_ATTR_MEDIUM];
    char download[WF_ATTR_MEDIUM];
    char hreflang[WF_ATTR_SMALL];
    char referrerpolicy[WF_ATTR_SMALL];
    char src[WF_ATTR_XLARGE];
    char alt[WF_ATTR_XLARGE];        /* ✅ NOVO: texto alternativo para imagens */
    char width[WF_ATTR_SMALL];
    char height[WF_ATTR_SMALL];
    char loading[WF_ATTR_SMALL];
    char decoding[WF_ATTR_SMALL];
    char fetchpriority[WF_ATTR_SMALL];
    char crossorigin[WF_ATTR_SMALL];
    char usemap[WF_ATTR_MEDIUM];
    char ismap[WF_ATTR_SMALL];
    char srcset[WF_ATTR_XLARGE];
    char sizes[WF_ATTR_MEDIUM];
    char controls[WF_ATTR_SMALL];
    char preload[WF_ATTR_SMALL];
    char poster[WF_ATTR_XLARGE];
    char colspan[WF_ATTR_SMALL];
    char rowspan[WF_ATTR_SMALL];
    char scope[WF_ATTR_SMALL];
    char headers[WF_ATTR_MEDIUM];
    char role[WF_ATTR_SMALL];
    char ariaAttrs[WF_ATTR_LARGE];
    char dataAttrs[WF_ATTR_LARGE];
} wfHtmlATT;

/* ===================================================================
Struct — Style (WFStyleATT)
=================================================================== */
typedef struct {
    char fontFamily[WF_CSS_LARGE];
    char fontSize[WF_CSS_SMALL];
    char fontWeight[WF_CSS_SMALL];
    char fontStyle[WF_CSS_SMALL];
    char fontVariant[WF_CSS_MEDIUM];
    char fontStretch[WF_CSS_SMALL];
    char font[WF_CSS_XLARGE];
    char lineHeight[WF_CSS_SMALL];
    char letterSpacing[WF_CSS_SMALL];
    char wordSpacing[WF_CSS_SMALL];
    char textAlign[WF_CSS_SMALL];
    char textAlignLast[WF_CSS_SMALL];
    char textIndent[WF_CSS_SMALL];
    char textJustify[WF_CSS_SMALL];
    char textTransform[WF_CSS_SMALL];
    char textWrap[WF_CSS_SMALL];
    char fontVariantCaps[WF_CSS_SMALL];
    char fontKerning[WF_CSS_SMALL];
    char fontFeatureSettings[WF_CSS_LARGE];
    char fontDisplay[WF_CSS_SMALL];
    char textRendering[WF_CSS_SMALL];
    char verticalAlign[WF_CSS_SMALL];
    char color[WF_CSS_SMALL];
    char textDecoration[WF_CSS_LARGE];
    char textDecorationColor[WF_CSS_SMALL];
    char textDecorationStyle[WF_CSS_SMALL];
    char textDecorationThickness[WF_CSS_SMALL];
    char textShadow[WF_CSS_LARGE];
    char textEmphasis[WF_CSS_MEDIUM];
    char textOverflow[WF_CSS_SMALL];
    char webkitTextStroke[WF_CSS_MEDIUM];
    char webkitTextFillColor[WF_CSS_SMALL];
    char display[WF_CSS_SMALL];
    char position[WF_CSS_SMALL];
    char top[WF_CSS_SMALL];
    char right[WF_CSS_SMALL];
    char bottom[WF_CSS_SMALL];
    char left[WF_CSS_SMALL];
    int  zIndex;
    char floatDir[WF_CSS_SMALL];
    char clear[WF_CSS_SMALL];
    char boxSizing[WF_CSS_SMALL];
    char flexDirection[WF_CSS_SMALL];
    char flexWrap[WF_CSS_SMALL];
    char justifyContent[WF_CSS_SMALL];
    char alignItems[WF_CSS_SMALL];
    char alignContent[WF_CSS_SMALL];
    char alignSelf[WF_CSS_SMALL];
    char flexGrow[WF_CSS_SMALL];
    char flexShrink[WF_CSS_SMALL];
    char flexBasis[WF_CSS_SMALL];
    char flex[WF_CSS_SMALL];
    char order[WF_CSS_SMALL];
    char gap[WF_CSS_SMALL];
    char rowGap[WF_CSS_SMALL];
    char columnGapCSS[WF_CSS_SMALL];
    char gridTemplateColumns[WF_CSS_LARGE];
    char gridTemplateRows[WF_CSS_LARGE];
    char gridTemplateAreas[WF_CSS_LARGE];
    char gridColumn[WF_CSS_SMALL];
    char gridRow[WF_CSS_SMALL];
    char gridArea[WF_CSS_SMALL];
    char gridAutoFlow[WF_CSS_SMALL];
    char gridAutoColumns[WF_CSS_SMALL];
    char gridAutoRows[WF_CSS_SMALL];
    char justifyItems[WF_CSS_SMALL];
    char placeItems[WF_CSS_SMALL];
    char placeContent[WF_CSS_SMALL];
    char placeSelf[WF_CSS_SMALL];
    char width[WF_CSS_SMALL];
    char height[WF_CSS_SMALL];
    char minWidth[WF_CSS_SMALL];
    char maxWidth[WF_CSS_SMALL];
    char minHeight[WF_CSS_SMALL];
    char maxHeight[WF_CSS_SMALL];
    char aspectRatio[WF_CSS_SMALL];
    char padding[WF_CSS_SMALL];
    char paddingTop[WF_CSS_SMALL];
    char paddingRight[WF_CSS_SMALL];
    char paddingBottom[WF_CSS_SMALL];
    char paddingLeft[WF_CSS_SMALL];
    char margin[WF_CSS_SMALL];
    char marginTop[WF_CSS_SMALL];
    char marginRight[WF_CSS_SMALL];
    char marginBottom[WF_CSS_SMALL];
    char marginLeft[WF_CSS_SMALL];
    char border[WF_CSS_LARGE];
    char borderTop[WF_CSS_MEDIUM];
    char borderRight[WF_CSS_MEDIUM];
    char borderBottom[WF_CSS_MEDIUM];
    char borderLeft[WF_CSS_MEDIUM];
    char borderColor[WF_CSS_SMALL];
    char borderWidth[WF_CSS_SMALL];
    char borderStyle[WF_CSS_SMALL];
    char borderRadius[WF_CSS_SMALL];
    char borderTopLeftRadius[WF_CSS_SMALL];
    char borderTopRightRadius[WF_CSS_SMALL];
    char borderBottomLeftRadius[WF_CSS_SMALL];
    char borderBottomRightRadius[WF_CSS_SMALL];
    char outline[WF_CSS_MEDIUM];
    char outlineOffset[WF_CSS_SMALL];
    char boxShadow[WF_CSS_LARGE];
    char backgroundColor[WF_CSS_SMALL];
    char background[WF_CSS_XLARGE];
    char backgroundImage[WF_CSS_XLARGE];
    char backgroundSize[WF_CSS_SMALL];
    char backgroundPosition[WF_CSS_SMALL];
    char backgroundRepeat[WF_CSS_SMALL];
    char backgroundClip[WF_CSS_SMALL];
    char opacity[WF_CSS_SMALL];
    char transform[WF_CSS_LARGE];
    char transformOrigin[WF_CSS_SMALL];
    char rotate[WF_CSS_SMALL];
    char scale[WF_CSS_SMALL];
    char translateX[WF_CSS_SMALL];
    char translateY[WF_CSS_SMALL];
    char perspective[WF_CSS_SMALL];
    char backfaceVisibility[WF_CSS_SMALL];
    char transition[WF_CSS_LARGE];
    char transitionProperty[WF_CSS_MEDIUM];
    char transitionDuration[WF_CSS_SMALL];
    char transitionTimingFunction[WF_CSS_MEDIUM];
    char transitionDelay[WF_CSS_SMALL];
    char animation[WF_CSS_LARGE];
    char animationName[WF_CSS_MEDIUM];
    char animationDuration[WF_CSS_SMALL];
    char animationTimingFunction[WF_CSS_MEDIUM];
    char animationDelay[WF_CSS_SMALL];
    char animationIterationCount[WF_CSS_SMALL];
    char animationDirection[WF_CSS_SMALL];
    char animationFillMode[WF_CSS_SMALL];
    char animationPlayState[WF_CSS_SMALL];
    char overflow[WF_CSS_SMALL];
    char overflowX[WF_CSS_SMALL];
    char overflowY[WF_CSS_SMALL];
    char overflowWrap[WF_CSS_SMALL];
    char wordBreak[WF_CSS_SMALL];
    char whiteSpace[WF_CSS_SMALL];
    int  webkitLineClamp;
    char cursor[WF_CSS_SMALL];
    bool userSelectEnabled;
    char userSelect[WF_CSS_SMALL];
    char caretColor[WF_CSS_SMALL];
    char pointerEvents[WF_CSS_SMALL];
    char resize[WF_CSS_SMALL];
    char listStyleType[WF_CSS_MEDIUM];
    char listStylePosition[WF_CSS_SMALL];
    char listStyleImage[WF_CSS_LARGE];
    int  columnCount;
    char columnWidth[WF_CSS_SMALL];
    char columnGap[WF_CSS_SMALL];
    char columnRule[WF_CSS_LARGE];
    char columnSpan[WF_CSS_SMALL];
    char visibility[WF_CSS_SMALL];
    char content[WF_CSS_XLARGE];
    char filter[WF_CSS_LARGE];
    char backdropFilter[WF_CSS_LARGE];
    char mixBlendMode[WF_CSS_SMALL];
    char isolation[WF_CSS_SMALL];
    char willChange[WF_CSS_MEDIUM];
    char direction[WF_CSS_SMALL];
    char writingMode[WF_CSS_SMALL];
    char unicodeBidi[WF_CSS_SMALL];
    char hyphens[WF_CSS_SMALL];
} WFStyleATT;

/* ===================================================================
Struct — Script (WFScriptATT)
=================================================================== */
typedef struct {
    char onclick[WF_ATTR_XLARGE];
    char ondblclick[WF_ATTR_XLARGE];
    char onmousedown[WF_ATTR_XLARGE];
    char onmouseup[WF_ATTR_XLARGE];
    char onmousemove[WF_ATTR_XLARGE];
    char onmouseover[WF_ATTR_XLARGE];
    char onmouseout[WF_ATTR_XLARGE];
    char onmouseenter[WF_ATTR_XLARGE];
    char onmouseleave[WF_ATTR_XLARGE];
    char oncontextmenu[WF_ATTR_XLARGE];
    char onwheel[WF_ATTR_XLARGE];
    char onpointerdown[WF_ATTR_XLARGE];
    char onpointerup[WF_ATTR_XLARGE];
    char onpointermove[WF_ATTR_XLARGE];
    char onpointerover[WF_ATTR_XLARGE];
    char onpointerout[WF_ATTR_XLARGE];
    char onpointerenter[WF_ATTR_XLARGE];
    char onpointerleave[WF_ATTR_XLARGE];
    char onpointercancel[WF_ATTR_XLARGE];
    char ontouchstart[WF_ATTR_XLARGE];
    char ontouchend[WF_ATTR_XLARGE];
    char ontouchmove[WF_ATTR_XLARGE];
    char ontouchcancel[WF_ATTR_XLARGE];
    char onkeydown[WF_ATTR_XLARGE];
    char onkeyup[WF_ATTR_XLARGE];
    char onkeypress[WF_ATTR_XLARGE];
    char oninput[WF_ATTR_XLARGE];
    char onchange[WF_ATTR_XLARGE];
    char onsubmit[WF_ATTR_XLARGE];
    char onreset[WF_ATTR_XLARGE];
    char onfocus[WF_ATTR_XLARGE];
    char onblur[WF_ATTR_XLARGE];
    char onfocusin[WF_ATTR_XLARGE];
    char onfocusout[WF_ATTR_XLARGE];
    char onselect[WF_ATTR_XLARGE];
    char oninvalid[WF_ATTR_XLARGE];
    char onsearch[WF_ATTR_XLARGE];
    char onload[WF_ATTR_XLARGE];
    char onerror[WF_ATTR_XLARGE];
    char onscroll[WF_ATTR_XLARGE];
    char onresize[WF_ATTR_XLARGE];
    char onbeforeunload[WF_ATTR_XLARGE];
    char onunload[WF_ATTR_XLARGE];
    char onhashchange[WF_ATTR_XLARGE];
    char onpopstate[WF_ATTR_XLARGE];
    char onabort[WF_ATTR_XLARGE];
    char oncopy[WF_ATTR_XLARGE];
    char oncut[WF_ATTR_XLARGE];
    char onpaste[WF_ATTR_XLARGE];
    char ondrag[WF_ATTR_XLARGE];
    char ondragstart[WF_ATTR_XLARGE];
    char ondragend[WF_ATTR_XLARGE];
    char ondragenter[WF_ATTR_XLARGE];
    char ondragleave[WF_ATTR_XLARGE];
    char ondragover[WF_ATTR_XLARGE];
    char ondrop[WF_ATTR_XLARGE];
    char onanimationstart[WF_ATTR_XLARGE];
    char onanimationend[WF_ATTR_XLARGE];
    char onanimationiteration[WF_ATTR_XLARGE];
    char onanimationcancel[WF_ATTR_XLARGE];
    char ontransitionstart[WF_ATTR_XLARGE];
    char ontransitionrun[WF_ATTR_XLARGE];
    char ontransitionend[WF_ATTR_XLARGE];
    char ontransitioncancel[WF_ATTR_XLARGE];
    char onplay[WF_ATTR_XLARGE];
    char onpause[WF_ATTR_XLARGE];
    char onended[WF_ATTR_XLARGE];
    char onvolumechange[WF_ATTR_XLARGE];
    char ontimeupdate[WF_ATTR_XLARGE];
    char oncanplay[WF_ATTR_XLARGE];
    char oncanplaythrough[WF_ATTR_XLARGE];
    char onloadeddata[WF_ATTR_XLARGE];
    char onloadedmetadata[WF_ATTR_XLARGE];
    char onwaiting[WF_ATTR_XLARGE];
    char onseeking[WF_ATTR_XLARGE];
    char onseeked[WF_ATTR_XLARGE];
} WFScriptATT;

typedef struct {
    float  x, y;
    float  offset_x, offset_y;
    float  width, height;
    void  *wl_surface;
    void  *xdg_positioner;
    int    anchor;
} WFWaylandATT;

typedef struct {
    float  z;
    float  scale_x, scale_y;
    float  rotation;
    float  viewport_x, viewport_y, viewport_w, viewport_h;
    int    rect_x, rect_y, rect_w, rect_h;
    int    offset_x, offset_y;
    int    extent_w, extent_h;
} WFVulkanATT;

/* ===================================================================
FoxDock — regiões e atributos de encaixe (metadados de autoria 2D)
=================================================================== */
typedef enum {
    WF_DOCK_NONE = 0,
    WF_DOCK_TOP,
    WF_DOCK_BOTTOM,
    WF_DOCK_LEFT,
    WF_DOCK_RIGHT,
    WF_DOCK_CENTER,
    WF_DOCK_HEAD,
    WF_DOCK_FOOT,
    WF_DOCK_SPECIAL
} WfDockRegion;

typedef enum {
    WF_DOCK_HORIZONTAL = 0,
    WF_DOCK_VERTICAL
} WfDockOrientation;

typedef struct {
    WfDockRegion      region;
    WfDockOrientation orientation;
    float             width;
    float             height;
    float             min_width;
    float             max_width;
    float             min_height;
    float             max_height;
    float             rotation_degrees;
    bool              enabled;
    bool              movable;
    bool              resizable;
    bool              accepts_panels;
    char              target_area[WF_MAX_ID];
} WfDockATT;

/* Geometria alternativa aplicada pela Hamster quando a tela entra em modo celular. */
typedef struct {
    float x, y, width, height;
    bool enabled;
} WfMobileATT;

/* ===================================================================
Struct — Base de elemento (comum a todos)
=================================================================== */
typedef struct WfElementBase {
    WfElemType     type;
    wfHtmlATT      html;
    WFStyleATT     style;
    WFScriptATT    script;
    WFWaylandATT   wayland;
    WFVulkanATT    vulkan;
    WfDockATT      dock;
    WfMobileATT    mobile;
    int            layer;
    bool           open;
    struct WfElementBase *parent;
    struct WfElementBase *children[WF_MAX_CHILDREN];
    int            child_count;
} WfElementBase;

/* ===================================================================
Structs — Elementos Base
=================================================================== */
typedef struct {
    WfElementBase base;
    char          icon[64];
    char          tooltip[WF_MAX_TEXT];
    bool          disabled;
    char          engine_action[WF_MAX_ACTION];
} WfButton;

typedef struct {
    WfElementBase base;
    const char   *content;
    char          font_family[64];
    bool          bold;
    bool          italic;
} wfText;

typedef struct {
    WfElementBase base;
    const char   *content;
    char          Event;
} wfMessage;

typedef struct {
    WfElementBase base;
} WFDiv;

typedef struct {
    WfElementBase base;
    int           height;
    char          title[WF_MAX_TEXT];
    WfButton     *buttons[WF_MAX_ITEMS];
    int           button_count;
    wfText       *texts[WF_MAX_ITEMS];
    int           text_count;
} WFHead;

typedef struct {
    WfElementBase base;
    int           height;
    char          title[WF_MAX_TEXT];
    WfButton     *buttons[WF_MAX_ITEMS];
    int           button_count;
    wfText       *texts[WF_MAX_ITEMS];
    int           text_count;
} WFFoot;

typedef struct {
    WfElementBase base;
    WfButton     *buttons[WF_MAX_ITEMS];
    int           button_count;
    wfText       *texts[WF_MAX_ITEMS];
    int           text_count;
    wfMessage    *messages[WF_MAX_ITEMS];
    int           message_count;
    WFDiv        *divs[WF_MAX_ITEMS];
    int           div_count;
} WFBody;

typedef struct {
    WfElementBase base;
    char          scene_id[WF_MAX_ID];
    char          scene_file[WF_MAX_TEXT]; /* .gltf/.glb exportado pelo Blender */
    float         camera_pos[3];
    float         camera_rot[3];
    float         ambient_light[4];
} WFBody3D;

typedef struct {
    WfElementBase base;
    int           width;
    char          side[16];
    WfButton     *buttons[WF_MAX_ITEMS];
    int           button_count;
} WFSidebarLeft;

typedef struct {
    WfElementBase base;
    int           width;
    char          side[16];
    WfButton     *buttons[WF_MAX_ITEMS];
    int           button_count;
} WFSidebarRight;

typedef struct {
    WfElementBase base;
    char          direction[16];
    WfButton     *items[WF_MAX_ITEMS];
    int           item_count;
} WFDropdownDown;

typedef struct {
    WfElementBase base;
    int           width;
    char          side[16];
    WfButton     *buttons[WF_MAX_ITEMS];
    int           button_count;
} WFSidebarHamburgerLeft;

typedef struct {
    WfElementBase base;
    int           layer_number;
    WfButton     *buttons[WF_MAX_ITEMS];
    int           button_count;
    wfText       *texts[WF_MAX_ITEMS];
    int           text_count;
} WFLayer;

/* ===================================================================
Structs — Elementos 3D
=================================================================== */
typedef struct {
    WfElementBase base;
    char          mesh_file[WF_MAX_TEXT];
    float         position[3];
    float         rotation[3];
    float         scale[3];
    char          material_name[WF_MAX_ID];
} WfMesh;

typedef enum {
    WF_LIGHT_POINT = 0,
    WF_LIGHT_DIRECTIONAL,
    WF_LIGHT_SPOT,
    WF_LIGHT_AREA
} WfLightType;

typedef struct {
    WfElementBase base;
    WfLightType   light_type;
    float         position[3];
    float         direction[3];
    float         color[4];
    float         range;
    float         spot_angle;
    bool          cast_shadows;
} WfLight3D;

typedef enum {
    WF_CAMERA_PERSPECTIVE = 0,
    WF_CAMERA_ORTHOGRAPHIC
} WfCameraType;

typedef struct {
    WfElementBase base;
    WfCameraType  camera_type;
    float         position[3];
    float         rotation[3];
    float         fov;
    float         near_plane;
    float         far_plane;
    float         ortho_size;
} WfCamera3D;

typedef enum {
    WF_MAT_STANDARD = 0,
    WF_MAT_PBR,
    WF_MAT_UNLIT,
    WF_MAT_TOON
} WfMaterialType;

typedef struct {
    WfElementBase base;
    WfMaterialType material_type;
    char           albedo_texture[WF_MAX_TEXT];
    char           normal_texture[WF_MAX_TEXT];
    char           metallic_texture[WF_MAX_TEXT];
    char           roughness_texture[WF_MAX_TEXT];
    float          metallic;
    float          roughness;
    float          opacity;
} WfMaterial3D;

/* ===================================================================
Structs — Formulários
=================================================================== */
typedef struct {
    WfElementBase base;
    char          value[WF_MAX_TEXT];
    char          placeholder[WF_MAX_TEXT];
    char          input_type[32];
    bool          readonly;
    bool          disabled;
    int           maxlength;
    char          pattern[WF_MAX_TEXT];
} WfInput;

typedef struct {
    WfElementBase base;
    bool          checked;
    bool          disabled;
    char          label[WF_MAX_TEXT];
    char          value[WF_MAX_TEXT];
} WfCheckbox;

typedef struct {
    WfElementBase base;
    bool          checked;
    bool          disabled;
    char          label[WF_MAX_TEXT];
    char          value[WF_MAX_TEXT];
    char          group[WF_MAX_ID];
} WfRadio;

typedef struct {
    WfElementBase base;
    float         value;
    float         min_value;
    float         max_value;
    float         step;
    bool          disabled;
    char          label[WF_MAX_TEXT];
} WfSlider;

typedef struct {
    WfElementBase base;
    int           selected_index;
    bool          disabled;
    bool          multiple;
    char          options[16][WF_MAX_TEXT];
    int           option_count;
    char          label[WF_MAX_TEXT];
} WfSelect;

typedef struct {
    WfElementBase base;
    bool          checked;
    bool          disabled;
    char          label[WF_MAX_TEXT];
    char          on_text[32];
    char          off_text[32];
} WfToggle;

typedef struct {
    WfElementBase base;
    float         value;
    float         max_value;
    bool          indeterminate;
    char          label[WF_MAX_TEXT];
} WfProgress;

typedef struct {
    WfElementBase base;
    bool          active;
    char          size[16];
    char          label[WF_MAX_TEXT];
} WfSpinner;

/* ===================================================================
Structs — Multimídia
=================================================================== */
typedef struct {
    WfElementBase base;
    char          src[WF_MAX_TEXT];
    char          alt[WF_MAX_TEXT];
    int           natural_width;
    int           natural_height;
    char          loading[16];
} WfImage;

typedef struct {
    WfElementBase base;
    int           width;
    int           height;
    char          context[32];
    void         *render_context;
} WfCanvas;

typedef struct {
    WfElementBase base;
    char          src[WF_MAX_TEXT];
    char          poster[WF_MAX_TEXT];
    bool          autoplay;
    bool          loop;
    bool          muted;
    bool          controls;
    float         volume;
    float         current_time;
    float         duration;
} WfVideo;

typedef struct {
    WfElementBase base;
    char          src[WF_MAX_TEXT];
    bool          autoplay;
    bool          loop;
    bool          muted;
    bool          controls;
    float         volume;
    float         current_time;
    float         duration;
} WfAudio;

/* ===================================================================
Structs — Layout Containers
=================================================================== */
typedef struct {
    WfElementBase base;
    int           columns;
    int           rows;
    int           gap;
    int           column_gap;
    int           row_gap;
    char          justify_items[32];
    char          align_items[32];
    char          template_columns[WF_MAX_TEXT];
    char          template_rows[WF_MAX_TEXT];
} WfGrid;

typedef struct {
    WfElementBase base;
    char          direction[16];
    char          wrap[16];
    char          justify_content[32];
    char          align_items[32];
    char          align_content[32];
    int           gap;
    bool          inline_flex;
} WfFlex;

typedef struct {
    WfElementBase base;
    char          overflow_x[16];
    char          overflow_y[16];
    int           scroll_x;
    int           scroll_y;
    bool          snap_to_item;
    char          scroll_behavior[16];
    bool          show_scrollbar;
} WfScroll;

typedef struct {
    WfElementBase base;
    int           active_tab;
    int           tab_count;
    char          tab_labels[16][WF_MAX_TEXT];
    char          position[16];
    bool          closable;
    bool          addable;
} WfTabs;

typedef struct { WfElementBase base; } WfDockArea;
typedef struct { WfElementBase base; } WfDockPanel;
typedef struct { WfElementBase base; } WfSpecialDock;
typedef struct { WfElementBase base; } WfTimeline;

/* ===================================================================
Struct — Janela principal (RAIZ INTERNA DA ÁRVORE — BACKEND)
=================================================================== */
typedef struct {
    char          title[WF_MAX_TEXT];
    int           width;
    int           height;
    bool          active_3d;
    WfPolicy3D    policy_3d;
    WFHead                   *head;
    WFFoot                   *foot;
    WFBody                   *body;
    WFBody3D                 *body3d;
    WFSidebarLeft            *sidebarLeft;
    WFSidebarRight           *sidebarRight;
    WFDropdownDown           *dropdownDown;
    WFSidebarHamburgerLeft   *hamburgerLeft;
    WfElementBase           *dock_elements[WF_MAX_ITEMS];
    int                      dock_element_count;
    WFLayer                  *layers[WF_MAX_LAYERS];
    int                       layer_count;
} wfWindow;

#ifdef __cplusplus
}
#endif

#endif /* WOLFSTORM_TYPES_H */
