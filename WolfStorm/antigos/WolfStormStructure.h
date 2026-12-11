//	###################################################################
/*
🧱 WolfStormStructure.h — Estrutura de camadas da DSL WolfStorm
═══════════════════════════════════════════════════════════════════════
Contém:
• Constantes de faixa (3D / 2D / 1D / Light)
• WF_LAYERS[]  — tabela com as 210 camadas (número, tipo, nome, banda)
• Layer_1() … Layer_200() — container de camada em 🍇 Uva Sintaxe
• Helpers: wf_layer_kind(), wf_layer_active_in_mode(), wf_window_add_layer()

FAIXAS (Regra #5 — 210 camadas):
1..150    3D        jogos 3D
151..200  2D        apps HTML-like (padrão)
201       1D        MiniApp
202..210  Light     LightApps

USO (🍇 Uva Sintaxe — igual aos outros containers: abre com Layer_N(), fecha com END):
    button(btnA) htmlATT(.id = "a", .text = "A"), END
    text(txtA)   htmlATT(.id = "t"),              END
    Layer_157()                                  // ← camada 157
        htmlATT(.id = "layer_main"),
        LAYER_BUTTONS(&btnA),                    // elementos DESTA camada
        LAYER_TEXTS(&txtA),
    END
    wf_window_add_layer(&win, &WF_LAYER_VAR(157));

• Layer_N() declara a variável  WFLayer wf_layer_N  (o número é único, então
  o nome também é — por isso os parênteses ficam vazios).
• Layer_N() é o mesmo tipo WFLayer de Types.h e de win->layers[], então
  WolfTree e WolfTranslate já enxergam as camadas sem mudança.
• Os elementos são declarados ANTES (escopo de arquivo) e listados com
  LAYER_BUTTONS / LAYER_TEXTS. Não dá para declarar elementos DENTRO do
  inicializador: macros como button() viram declarações e isso não é C válido.

LIMITES:
• wfWindow guarda no máximo WF_MAX_LAYERS (16) camadas ao mesmo tempo.
• A engine (Hamster) só desenha 1..200; 201..210 existem na tabela mas
  não têm macro Layer_N() (MiniApp/LightApp ainda não implementados).
• WFLayer hoje aceita botões e textos (arrays de Types.h).

REGRA #1 — UI NUNCA PARA: funções daqui só avisam no stderr e retornam.
═══════════════════════════════════════════════════════════════════════
*/
//	###################################################################

#ifndef WOLFSTORM_STRUCTURE_H
#define WOLFSTORM_STRUCTURE_H

#include "WolfStormTypes.h"
#include <stdio.h>
#include <stdbool.h>
#include <string.h>

#ifdef __cplusplus
extern "C" {
#endif

/* ===================================================================
📐 FAIXAS DE CAMADAS
=================================================================== */
#define WF_LAYER_MIN         1
#define WF_LAYER_3D_MIN      1
#define WF_LAYER_3D_MAX      150
#define WF_LAYER_2D_MIN      151
#define WF_LAYER_2D_MAX      200
#define WF_LAYER_1D          201
#define WF_LAYER_LIGHT_MIN   202
#define WF_LAYER_LIGHT_MAX   210
#define WF_LAYER_MAX         210
#define WF_LAYER_TABLE_SIZE  210

typedef enum {
    WF_LAYER_INVALID = 0,
    WF_LAYER_3D,
    WF_LAYER_2D,
    WF_LAYER_1D_KIND,
    WF_LAYER_LIGHT_KIND
} WfLayerKind;

/* ===================================================================
📋 ARRAY DE CAMADAS — índice = número - 1
status: 2D = OK; 3D = NOT_TESTED (container ok, sem malha/luz/câmera);
1D/Light = NOT_IMPLEMENTED (ver WF_DSL_ELEM_STATUS)
band:   nome da banda semântica (WF_L2D_*) quando existe, senão NULL
=================================================================== */
typedef struct {
    int           number;
    WfLayerKind   kind;
    const char   *name;
    const char   *band;
    WfAttStatus   status;
} WfLayerSlot;

static const WfLayerSlot WF_LAYERS[] = {
    {   1, WF_LAYER_3D   , "layer_1", NULL            , WF_ATT_NOT_TESTED },
    {   2, WF_LAYER_3D   , "layer_2", NULL            , WF_ATT_NOT_TESTED },
    {   3, WF_LAYER_3D   , "layer_3", NULL            , WF_ATT_NOT_TESTED },
    {   4, WF_LAYER_3D   , "layer_4", NULL            , WF_ATT_NOT_TESTED },
    {   5, WF_LAYER_3D   , "layer_5", NULL            , WF_ATT_NOT_TESTED },
    {   6, WF_LAYER_3D   , "layer_6", NULL            , WF_ATT_NOT_TESTED },
    {   7, WF_LAYER_3D   , "layer_7", NULL            , WF_ATT_NOT_TESTED },
    {   8, WF_LAYER_3D   , "layer_8", NULL            , WF_ATT_NOT_TESTED },
    {   9, WF_LAYER_3D   , "layer_9", NULL            , WF_ATT_NOT_TESTED },
    {  10, WF_LAYER_3D   , "layer_10", NULL            , WF_ATT_NOT_TESTED },
    {  11, WF_LAYER_3D   , "layer_11", NULL            , WF_ATT_NOT_TESTED },
    {  12, WF_LAYER_3D   , "layer_12", NULL            , WF_ATT_NOT_TESTED },
    {  13, WF_LAYER_3D   , "layer_13", NULL            , WF_ATT_NOT_TESTED },
    {  14, WF_LAYER_3D   , "layer_14", NULL            , WF_ATT_NOT_TESTED },
    {  15, WF_LAYER_3D   , "layer_15", NULL            , WF_ATT_NOT_TESTED },
    {  16, WF_LAYER_3D   , "layer_16", NULL            , WF_ATT_NOT_TESTED },
    {  17, WF_LAYER_3D   , "layer_17", NULL            , WF_ATT_NOT_TESTED },
    {  18, WF_LAYER_3D   , "layer_18", NULL            , WF_ATT_NOT_TESTED },
    {  19, WF_LAYER_3D   , "layer_19", NULL            , WF_ATT_NOT_TESTED },
    {  20, WF_LAYER_3D   , "layer_20", NULL            , WF_ATT_NOT_TESTED },
    {  21, WF_LAYER_3D   , "layer_21", NULL            , WF_ATT_NOT_TESTED },
    {  22, WF_LAYER_3D   , "layer_22", NULL            , WF_ATT_NOT_TESTED },
    {  23, WF_LAYER_3D   , "layer_23", NULL            , WF_ATT_NOT_TESTED },
    {  24, WF_LAYER_3D   , "layer_24", NULL            , WF_ATT_NOT_TESTED },
    {  25, WF_LAYER_3D   , "layer_25", NULL            , WF_ATT_NOT_TESTED },
    {  26, WF_LAYER_3D   , "layer_26", NULL            , WF_ATT_NOT_TESTED },
    {  27, WF_LAYER_3D   , "layer_27", NULL            , WF_ATT_NOT_TESTED },
    {  28, WF_LAYER_3D   , "layer_28", NULL            , WF_ATT_NOT_TESTED },
    {  29, WF_LAYER_3D   , "layer_29", NULL            , WF_ATT_NOT_TESTED },
    {  30, WF_LAYER_3D   , "layer_30", NULL            , WF_ATT_NOT_TESTED },
    {  31, WF_LAYER_3D   , "layer_31", NULL            , WF_ATT_NOT_TESTED },
    {  32, WF_LAYER_3D   , "layer_32", NULL            , WF_ATT_NOT_TESTED },
    {  33, WF_LAYER_3D   , "layer_33", NULL            , WF_ATT_NOT_TESTED },
    {  34, WF_LAYER_3D   , "layer_34", NULL            , WF_ATT_NOT_TESTED },
    {  35, WF_LAYER_3D   , "layer_35", NULL            , WF_ATT_NOT_TESTED },
    {  36, WF_LAYER_3D   , "layer_36", NULL            , WF_ATT_NOT_TESTED },
    {  37, WF_LAYER_3D   , "layer_37", NULL            , WF_ATT_NOT_TESTED },
    {  38, WF_LAYER_3D   , "layer_38", NULL            , WF_ATT_NOT_TESTED },
    {  39, WF_LAYER_3D   , "layer_39", NULL            , WF_ATT_NOT_TESTED },
    {  40, WF_LAYER_3D   , "layer_40", NULL            , WF_ATT_NOT_TESTED },
    {  41, WF_LAYER_3D   , "layer_41", NULL            , WF_ATT_NOT_TESTED },
    {  42, WF_LAYER_3D   , "layer_42", NULL            , WF_ATT_NOT_TESTED },
    {  43, WF_LAYER_3D   , "layer_43", NULL            , WF_ATT_NOT_TESTED },
    {  44, WF_LAYER_3D   , "layer_44", NULL            , WF_ATT_NOT_TESTED },
    {  45, WF_LAYER_3D   , "layer_45", NULL            , WF_ATT_NOT_TESTED },
    {  46, WF_LAYER_3D   , "layer_46", NULL            , WF_ATT_NOT_TESTED },
    {  47, WF_LAYER_3D   , "layer_47", NULL            , WF_ATT_NOT_TESTED },
    {  48, WF_LAYER_3D   , "layer_48", NULL            , WF_ATT_NOT_TESTED },
    {  49, WF_LAYER_3D   , "layer_49", NULL            , WF_ATT_NOT_TESTED },
    {  50, WF_LAYER_3D   , "layer_50", NULL            , WF_ATT_NOT_TESTED },
    {  51, WF_LAYER_3D   , "layer_51", NULL            , WF_ATT_NOT_TESTED },
    {  52, WF_LAYER_3D   , "layer_52", NULL            , WF_ATT_NOT_TESTED },
    {  53, WF_LAYER_3D   , "layer_53", NULL            , WF_ATT_NOT_TESTED },
    {  54, WF_LAYER_3D   , "layer_54", NULL            , WF_ATT_NOT_TESTED },
    {  55, WF_LAYER_3D   , "layer_55", NULL            , WF_ATT_NOT_TESTED },
    {  56, WF_LAYER_3D   , "layer_56", NULL            , WF_ATT_NOT_TESTED },
    {  57, WF_LAYER_3D   , "layer_57", NULL            , WF_ATT_NOT_TESTED },
    {  58, WF_LAYER_3D   , "layer_58", NULL            , WF_ATT_NOT_TESTED },
    {  59, WF_LAYER_3D   , "layer_59", NULL            , WF_ATT_NOT_TESTED },
    {  60, WF_LAYER_3D   , "layer_60", NULL            , WF_ATT_NOT_TESTED },
    {  61, WF_LAYER_3D   , "layer_61", NULL            , WF_ATT_NOT_TESTED },
    {  62, WF_LAYER_3D   , "layer_62", NULL            , WF_ATT_NOT_TESTED },
    {  63, WF_LAYER_3D   , "layer_63", NULL            , WF_ATT_NOT_TESTED },
    {  64, WF_LAYER_3D   , "layer_64", NULL            , WF_ATT_NOT_TESTED },
    {  65, WF_LAYER_3D   , "layer_65", NULL            , WF_ATT_NOT_TESTED },
    {  66, WF_LAYER_3D   , "layer_66", NULL            , WF_ATT_NOT_TESTED },
    {  67, WF_LAYER_3D   , "layer_67", NULL            , WF_ATT_NOT_TESTED },
    {  68, WF_LAYER_3D   , "layer_68", NULL            , WF_ATT_NOT_TESTED },
    {  69, WF_LAYER_3D   , "layer_69", NULL            , WF_ATT_NOT_TESTED },
    {  70, WF_LAYER_3D   , "layer_70", NULL            , WF_ATT_NOT_TESTED },
    {  71, WF_LAYER_3D   , "layer_71", NULL            , WF_ATT_NOT_TESTED },
    {  72, WF_LAYER_3D   , "layer_72", NULL            , WF_ATT_NOT_TESTED },
    {  73, WF_LAYER_3D   , "layer_73", NULL            , WF_ATT_NOT_TESTED },
    {  74, WF_LAYER_3D   , "layer_74", NULL            , WF_ATT_NOT_TESTED },
    {  75, WF_LAYER_3D   , "layer_75", NULL            , WF_ATT_NOT_TESTED },
    {  76, WF_LAYER_3D   , "layer_76", NULL            , WF_ATT_NOT_TESTED },
    {  77, WF_LAYER_3D   , "layer_77", NULL            , WF_ATT_NOT_TESTED },
    {  78, WF_LAYER_3D   , "layer_78", NULL            , WF_ATT_NOT_TESTED },
    {  79, WF_LAYER_3D   , "layer_79", NULL            , WF_ATT_NOT_TESTED },
    {  80, WF_LAYER_3D   , "layer_80", NULL            , WF_ATT_NOT_TESTED },
    {  81, WF_LAYER_3D   , "layer_81", NULL            , WF_ATT_NOT_TESTED },
    {  82, WF_LAYER_3D   , "layer_82", NULL            , WF_ATT_NOT_TESTED },
    {  83, WF_LAYER_3D   , "layer_83", NULL            , WF_ATT_NOT_TESTED },
    {  84, WF_LAYER_3D   , "layer_84", NULL            , WF_ATT_NOT_TESTED },
    {  85, WF_LAYER_3D   , "layer_85", NULL            , WF_ATT_NOT_TESTED },
    {  86, WF_LAYER_3D   , "layer_86", NULL            , WF_ATT_NOT_TESTED },
    {  87, WF_LAYER_3D   , "layer_87", NULL            , WF_ATT_NOT_TESTED },
    {  88, WF_LAYER_3D   , "layer_88", NULL            , WF_ATT_NOT_TESTED },
    {  89, WF_LAYER_3D   , "layer_89", NULL            , WF_ATT_NOT_TESTED },
    {  90, WF_LAYER_3D   , "layer_90", NULL            , WF_ATT_NOT_TESTED },
    {  91, WF_LAYER_3D   , "layer_91", NULL            , WF_ATT_NOT_TESTED },
    {  92, WF_LAYER_3D   , "layer_92", NULL            , WF_ATT_NOT_TESTED },
    {  93, WF_LAYER_3D   , "layer_93", NULL            , WF_ATT_NOT_TESTED },
    {  94, WF_LAYER_3D   , "layer_94", NULL            , WF_ATT_NOT_TESTED },
    {  95, WF_LAYER_3D   , "layer_95", NULL            , WF_ATT_NOT_TESTED },
    {  96, WF_LAYER_3D   , "layer_96", NULL            , WF_ATT_NOT_TESTED },
    {  97, WF_LAYER_3D   , "layer_97", NULL            , WF_ATT_NOT_TESTED },
    {  98, WF_LAYER_3D   , "layer_98", NULL            , WF_ATT_NOT_TESTED },
    {  99, WF_LAYER_3D   , "layer_99", NULL            , WF_ATT_NOT_TESTED },
    { 100, WF_LAYER_3D   , "layer_100", NULL            , WF_ATT_NOT_TESTED },
    { 101, WF_LAYER_3D   , "layer_101", NULL            , WF_ATT_NOT_TESTED },
    { 102, WF_LAYER_3D   , "layer_102", NULL            , WF_ATT_NOT_TESTED },
    { 103, WF_LAYER_3D   , "layer_103", NULL            , WF_ATT_NOT_TESTED },
    { 104, WF_LAYER_3D   , "layer_104", NULL            , WF_ATT_NOT_TESTED },
    { 105, WF_LAYER_3D   , "layer_105", NULL            , WF_ATT_NOT_TESTED },
    { 106, WF_LAYER_3D   , "layer_106", NULL            , WF_ATT_NOT_TESTED },
    { 107, WF_LAYER_3D   , "layer_107", NULL            , WF_ATT_NOT_TESTED },
    { 108, WF_LAYER_3D   , "layer_108", NULL            , WF_ATT_NOT_TESTED },
    { 109, WF_LAYER_3D   , "layer_109", NULL            , WF_ATT_NOT_TESTED },
    { 110, WF_LAYER_3D   , "layer_110", NULL            , WF_ATT_NOT_TESTED },
    { 111, WF_LAYER_3D   , "layer_111", NULL            , WF_ATT_NOT_TESTED },
    { 112, WF_LAYER_3D   , "layer_112", NULL            , WF_ATT_NOT_TESTED },
    { 113, WF_LAYER_3D   , "layer_113", NULL            , WF_ATT_NOT_TESTED },
    { 114, WF_LAYER_3D   , "layer_114", NULL            , WF_ATT_NOT_TESTED },
    { 115, WF_LAYER_3D   , "layer_115", NULL            , WF_ATT_NOT_TESTED },
    { 116, WF_LAYER_3D   , "layer_116", NULL            , WF_ATT_NOT_TESTED },
    { 117, WF_LAYER_3D   , "layer_117", NULL            , WF_ATT_NOT_TESTED },
    { 118, WF_LAYER_3D   , "layer_118", NULL            , WF_ATT_NOT_TESTED },
    { 119, WF_LAYER_3D   , "layer_119", NULL            , WF_ATT_NOT_TESTED },
    { 120, WF_LAYER_3D   , "layer_120", NULL            , WF_ATT_NOT_TESTED },
    { 121, WF_LAYER_3D   , "layer_121", NULL            , WF_ATT_NOT_TESTED },
    { 122, WF_LAYER_3D   , "layer_122", NULL            , WF_ATT_NOT_TESTED },
    { 123, WF_LAYER_3D   , "layer_123", NULL            , WF_ATT_NOT_TESTED },
    { 124, WF_LAYER_3D   , "layer_124", NULL            , WF_ATT_NOT_TESTED },
    { 125, WF_LAYER_3D   , "layer_125", NULL            , WF_ATT_NOT_TESTED },
    { 126, WF_LAYER_3D   , "layer_126", NULL            , WF_ATT_NOT_TESTED },
    { 127, WF_LAYER_3D   , "layer_127", NULL            , WF_ATT_NOT_TESTED },
    { 128, WF_LAYER_3D   , "layer_128", NULL            , WF_ATT_NOT_TESTED },
    { 129, WF_LAYER_3D   , "layer_129", NULL            , WF_ATT_NOT_TESTED },
    { 130, WF_LAYER_3D   , "layer_130", NULL            , WF_ATT_NOT_TESTED },
    { 131, WF_LAYER_3D   , "layer_131", NULL            , WF_ATT_NOT_TESTED },
    { 132, WF_LAYER_3D   , "layer_132", NULL            , WF_ATT_NOT_TESTED },
    { 133, WF_LAYER_3D   , "layer_133", NULL            , WF_ATT_NOT_TESTED },
    { 134, WF_LAYER_3D   , "layer_134", NULL            , WF_ATT_NOT_TESTED },
    { 135, WF_LAYER_3D   , "layer_135", NULL            , WF_ATT_NOT_TESTED },
    { 136, WF_LAYER_3D   , "layer_136", NULL            , WF_ATT_NOT_TESTED },
    { 137, WF_LAYER_3D   , "layer_137", NULL            , WF_ATT_NOT_TESTED },
    { 138, WF_LAYER_3D   , "layer_138", NULL            , WF_ATT_NOT_TESTED },
    { 139, WF_LAYER_3D   , "layer_139", NULL            , WF_ATT_NOT_TESTED },
    { 140, WF_LAYER_3D   , "layer_140", NULL            , WF_ATT_NOT_TESTED },
    { 141, WF_LAYER_3D   , "layer_141", NULL            , WF_ATT_NOT_TESTED },
    { 142, WF_LAYER_3D   , "layer_142", NULL            , WF_ATT_NOT_TESTED },
    { 143, WF_LAYER_3D   , "layer_143", NULL            , WF_ATT_NOT_TESTED },
    { 144, WF_LAYER_3D   , "layer_144", NULL            , WF_ATT_NOT_TESTED },
    { 145, WF_LAYER_3D   , "layer_145", NULL            , WF_ATT_NOT_TESTED },
    { 146, WF_LAYER_3D   , "layer_146", NULL            , WF_ATT_NOT_TESTED },
    { 147, WF_LAYER_3D   , "layer_147", NULL            , WF_ATT_NOT_TESTED },
    { 148, WF_LAYER_3D   , "layer_148", NULL            , WF_ATT_NOT_TESTED },
    { 149, WF_LAYER_3D   , "layer_149", NULL            , WF_ATT_NOT_TESTED },
    { 150, WF_LAYER_3D   , "layer_150", NULL            , WF_ATT_NOT_TESTED },
    { 151, WF_LAYER_2D   , "layer_151", "SHADOW"        , WF_ATT_OK },
    { 152, WF_LAYER_2D   , "layer_152", "CHROME"        , WF_ATT_OK },
    { 153, WF_LAYER_2D   , "layer_153", "STRUCT"        , WF_ATT_OK },
    { 154, WF_LAYER_2D   , "layer_154", "STRUCT_TOP"    , WF_ATT_OK },
    { 155, WF_LAYER_2D   , "layer_155", NULL            , WF_ATT_OK },
    { 156, WF_LAYER_2D   , "layer_156", "SIDEBAR"       , WF_ATT_OK },
    { 157, WF_LAYER_2D   , "layer_157", "ELEMENT"       , WF_ATT_OK },
    { 158, WF_LAYER_2D   , "layer_158", "BOX"           , WF_ATT_OK },
    { 159, WF_LAYER_2D   , "layer_159", "CONTENT"       , WF_ATT_OK },
    { 160, WF_LAYER_2D   , "layer_160", NULL            , WF_ATT_OK },
    { 161, WF_LAYER_2D   , "layer_161", NULL            , WF_ATT_OK },
    { 162, WF_LAYER_2D   , "layer_162", NULL            , WF_ATT_OK },
    { 163, WF_LAYER_2D   , "layer_163", NULL            , WF_ATT_OK },
    { 164, WF_LAYER_2D   , "layer_164", NULL            , WF_ATT_OK },
    { 165, WF_LAYER_2D   , "layer_165", NULL            , WF_ATT_OK },
    { 166, WF_LAYER_2D   , "layer_166", "TRIGGER"       , WF_ATT_OK },
    { 167, WF_LAYER_2D   , "layer_167", "POPOVER"       , WF_ATT_OK },
    { 168, WF_LAYER_2D   , "layer_168", NULL            , WF_ATT_OK },
    { 169, WF_LAYER_2D   , "layer_169", NULL            , WF_ATT_OK },
    { 170, WF_LAYER_2D   , "layer_170", NULL            , WF_ATT_OK },
    { 171, WF_LAYER_2D   , "layer_171", NULL            , WF_ATT_OK },
    { 172, WF_LAYER_2D   , "layer_172", NULL            , WF_ATT_OK },
    { 173, WF_LAYER_2D   , "layer_173", "OVERLAY"       , WF_ATT_OK },
    { 174, WF_LAYER_2D   , "layer_174", "BACKDROP"      , WF_ATT_OK },
    { 175, WF_LAYER_2D   , "layer_175", "MODAL"         , WF_ATT_OK },
    { 176, WF_LAYER_2D   , "layer_176", NULL            , WF_ATT_OK },
    { 177, WF_LAYER_2D   , "layer_177", NULL            , WF_ATT_OK },
    { 178, WF_LAYER_2D   , "layer_178", NULL            , WF_ATT_OK },
    { 179, WF_LAYER_2D   , "layer_179", NULL            , WF_ATT_OK },
    { 180, WF_LAYER_2D   , "layer_180", NULL            , WF_ATT_OK },
    { 181, WF_LAYER_2D   , "layer_181", NULL            , WF_ATT_OK },
    { 182, WF_LAYER_2D   , "layer_182", NULL            , WF_ATT_OK },
    { 183, WF_LAYER_2D   , "layer_183", "TEXT"          , WF_ATT_OK },
    { 184, WF_LAYER_2D   , "layer_184", "TEXT_POPOVER"  , WF_ATT_OK },
    { 185, WF_LAYER_2D   , "layer_185", "TEXT_OVERLAY"  , WF_ATT_OK },
    { 186, WF_LAYER_2D   , "layer_186", "TEXT_MODAL"    , WF_ATT_OK },
    { 187, WF_LAYER_2D   , "layer_187", NULL            , WF_ATT_OK },
    { 188, WF_LAYER_2D   , "layer_188", NULL            , WF_ATT_OK },
    { 189, WF_LAYER_2D   , "layer_189", NULL            , WF_ATT_OK },
    { 190, WF_LAYER_2D   , "layer_190", NULL            , WF_ATT_OK },
    { 191, WF_LAYER_2D   , "layer_191", "TOOLTIP"       , WF_ATT_OK },
    { 192, WF_LAYER_2D   , "layer_192", "TOAST"         , WF_ATT_OK },
    { 193, WF_LAYER_2D   , "layer_193", NULL            , WF_ATT_OK },
    { 194, WF_LAYER_2D   , "layer_194", NULL            , WF_ATT_OK },
    { 195, WF_LAYER_2D   , "layer_195", NULL            , WF_ATT_OK },
    { 196, WF_LAYER_2D   , "layer_196", NULL            , WF_ATT_OK },
    { 197, WF_LAYER_2D   , "layer_197", NULL            , WF_ATT_OK },
    { 198, WF_LAYER_2D   , "layer_198", NULL            , WF_ATT_OK },
    { 199, WF_LAYER_2D   , "layer_199", NULL            , WF_ATT_OK },
    { 200, WF_LAYER_2D   , "layer_200", "DEBUG"         , WF_ATT_OK },
    { 201, WF_LAYER_1D_KIND   , "layer_201", "MINIAPP"       , WF_ATT_NOT_IMPLEMENTED },
    { 202, WF_LAYER_LIGHT_KIND, "layer_202", "LIGHTAPP_BASE" , WF_ATT_NOT_IMPLEMENTED },
    { 203, WF_LAYER_LIGHT_KIND, "layer_203", NULL            , WF_ATT_NOT_IMPLEMENTED },
    { 204, WF_LAYER_LIGHT_KIND, "layer_204", NULL            , WF_ATT_NOT_IMPLEMENTED },
    { 205, WF_LAYER_LIGHT_KIND, "layer_205", NULL            , WF_ATT_NOT_IMPLEMENTED },
    { 206, WF_LAYER_LIGHT_KIND, "layer_206", NULL            , WF_ATT_NOT_IMPLEMENTED },
    { 207, WF_LAYER_LIGHT_KIND, "layer_207", NULL            , WF_ATT_NOT_IMPLEMENTED },
    { 208, WF_LAYER_LIGHT_KIND, "layer_208", NULL            , WF_ATT_NOT_IMPLEMENTED },
    { 209, WF_LAYER_LIGHT_KIND, "layer_209", NULL            , WF_ATT_NOT_IMPLEMENTED },
    { 210, WF_LAYER_LIGHT_KIND, "layer_210", NULL            , WF_ATT_NOT_IMPLEMENTED },
    { 0, WF_LAYER_INVALID, NULL, NULL, WF_ATT_OK }
};

_Static_assert(sizeof(WF_LAYERS) / sizeof(WF_LAYERS[0]) == WF_LAYER_TABLE_SIZE + 1,
               "WF_LAYERS deve ter 210 camadas + sentinela");

/* ===================================================================
🔍 HELPERS
=================================================================== */
static inline bool wf_layer_is_valid(int n) {
    return n >= WF_LAYER_MIN && n <= WF_LAYER_MAX;
}

static inline const WfLayerSlot *wf_layer_slot(int n) {
    return wf_layer_is_valid(n) ? &WF_LAYERS[n - 1] : NULL;
}

static inline WfLayerKind wf_layer_kind(int n) {
    const WfLayerSlot *s = wf_layer_slot(n);
    return s ? s->kind : WF_LAYER_INVALID;
}

static inline const char *wf_layer_kind_name(WfLayerKind k) {
    switch (k) {
        case WF_LAYER_3D:         return "3D";
        case WF_LAYER_2D:         return "2D";
        case WF_LAYER_1D_KIND:    return "1D";
        case WF_LAYER_LIGHT_KIND: return "Light";
        default:                  return "inválida";
    }
}

static inline const char *wf_layer_name(int n) {
    const WfLayerSlot *s = wf_layer_slot(n);
    return s ? s->name : "layer_invalida";
}

/* Nome da banda semântica (ex.: 157 → "ELEMENT"); NULL se não houver. */
static inline const char *wf_layer_band(int n) {
    const WfLayerSlot *s = wf_layer_slot(n);
    return s ? s->band : NULL;
}

/* Camada n é desenhada no modo dado? (Regra #5)
   3D=1..150 | 2D=151..200 | MiniApp=201 | LightApp=202..210 | Edit3D=1..200 */
static inline bool wf_layer_active_in_mode(int n, WfWindowMode mode) {
    if (!wf_layer_is_valid(n)) return false;
    switch (mode) {
        case WF_MODE_3D:       return n >= WF_LAYER_3D_MIN    && n <= WF_LAYER_3D_MAX;
        case WF_MODE_2D:       return n >= WF_LAYER_2D_MIN    && n <= WF_LAYER_2D_MAX;
        case WF_MODE_MINIAPP:  return n == WF_LAYER_1D;
        case WF_MODE_LIGHTAPP: return n >= WF_LAYER_LIGHT_MIN && n <= WF_LAYER_LIGHT_MAX;
        case WF_MODE_EDIT3D:   return n >= WF_LAYER_3D_MIN    && n <= WF_LAYER_2D_MAX;
        default:               return false;
    }
}

/* ===================================================================
🍇 UVA SINTAXE — Layer_N()
Layer_N() ... END   →   WFLayer wf_layer_N = { ... };
=================================================================== */
#define WF_LAYER_VAR(n)  wf_layer_##n
#define WF_LAYER_DECL(n) \
    WFLayer wf_layer_##n = { .base.type = WF_ELEM_LAYER, .base.layer = (n), .layer_number = (n),

/* Lista de elementos da camada (conta sozinho). Use DENTRO de Layer_N() */
#define LAYER_BUTTONS(...) \
    .buttons = { __VA_ARGS__ }, \
    .button_count = (int)(sizeof((WfButton *[]){ __VA_ARGS__ }) / sizeof(WfButton *))

#define LAYER_TEXTS(...) \
    .texts = { __VA_ARGS__ }, \
    .text_count = (int)(sizeof((wfText *[]){ __VA_ARGS__ }) / sizeof(wfText *))

/* Layer_1() … Layer_200() */
#define Layer_1()   WF_LAYER_DECL(1)
#define Layer_2()   WF_LAYER_DECL(2)
#define Layer_3()   WF_LAYER_DECL(3)
#define Layer_4()   WF_LAYER_DECL(4)
#define Layer_5()   WF_LAYER_DECL(5)
#define Layer_6()   WF_LAYER_DECL(6)
#define Layer_7()   WF_LAYER_DECL(7)
#define Layer_8()   WF_LAYER_DECL(8)
#define Layer_9()   WF_LAYER_DECL(9)
#define Layer_10()  WF_LAYER_DECL(10)
#define Layer_11()  WF_LAYER_DECL(11)
#define Layer_12()  WF_LAYER_DECL(12)
#define Layer_13()  WF_LAYER_DECL(13)
#define Layer_14()  WF_LAYER_DECL(14)
#define Layer_15()  WF_LAYER_DECL(15)
#define Layer_16()  WF_LAYER_DECL(16)
#define Layer_17()  WF_LAYER_DECL(17)
#define Layer_18()  WF_LAYER_DECL(18)
#define Layer_19()  WF_LAYER_DECL(19)
#define Layer_20()  WF_LAYER_DECL(20)
#define Layer_21()  WF_LAYER_DECL(21)
#define Layer_22()  WF_LAYER_DECL(22)
#define Layer_23()  WF_LAYER_DECL(23)
#define Layer_24()  WF_LAYER_DECL(24)
#define Layer_25()  WF_LAYER_DECL(25)
#define Layer_26()  WF_LAYER_DECL(26)
#define Layer_27()  WF_LAYER_DECL(27)
#define Layer_28()  WF_LAYER_DECL(28)
#define Layer_29()  WF_LAYER_DECL(29)
#define Layer_30()  WF_LAYER_DECL(30)
#define Layer_31()  WF_LAYER_DECL(31)
#define Layer_32()  WF_LAYER_DECL(32)
#define Layer_33()  WF_LAYER_DECL(33)
#define Layer_34()  WF_LAYER_DECL(34)
#define Layer_35()  WF_LAYER_DECL(35)
#define Layer_36()  WF_LAYER_DECL(36)
#define Layer_37()  WF_LAYER_DECL(37)
#define Layer_38()  WF_LAYER_DECL(38)
#define Layer_39()  WF_LAYER_DECL(39)
#define Layer_40()  WF_LAYER_DECL(40)
#define Layer_41()  WF_LAYER_DECL(41)
#define Layer_42()  WF_LAYER_DECL(42)
#define Layer_43()  WF_LAYER_DECL(43)
#define Layer_44()  WF_LAYER_DECL(44)
#define Layer_45()  WF_LAYER_DECL(45)
#define Layer_46()  WF_LAYER_DECL(46)
#define Layer_47()  WF_LAYER_DECL(47)
#define Layer_48()  WF_LAYER_DECL(48)
#define Layer_49()  WF_LAYER_DECL(49)
#define Layer_50()  WF_LAYER_DECL(50)
#define Layer_51()  WF_LAYER_DECL(51)
#define Layer_52()  WF_LAYER_DECL(52)
#define Layer_53()  WF_LAYER_DECL(53)
#define Layer_54()  WF_LAYER_DECL(54)
#define Layer_55()  WF_LAYER_DECL(55)
#define Layer_56()  WF_LAYER_DECL(56)
#define Layer_57()  WF_LAYER_DECL(57)
#define Layer_58()  WF_LAYER_DECL(58)
#define Layer_59()  WF_LAYER_DECL(59)
#define Layer_60()  WF_LAYER_DECL(60)
#define Layer_61()  WF_LAYER_DECL(61)
#define Layer_62()  WF_LAYER_DECL(62)
#define Layer_63()  WF_LAYER_DECL(63)
#define Layer_64()  WF_LAYER_DECL(64)
#define Layer_65()  WF_LAYER_DECL(65)
#define Layer_66()  WF_LAYER_DECL(66)
#define Layer_67()  WF_LAYER_DECL(67)
#define Layer_68()  WF_LAYER_DECL(68)
#define Layer_69()  WF_LAYER_DECL(69)
#define Layer_70()  WF_LAYER_DECL(70)
#define Layer_71()  WF_LAYER_DECL(71)
#define Layer_72()  WF_LAYER_DECL(72)
#define Layer_73()  WF_LAYER_DECL(73)
#define Layer_74()  WF_LAYER_DECL(74)
#define Layer_75()  WF_LAYER_DECL(75)
#define Layer_76()  WF_LAYER_DECL(76)
#define Layer_77()  WF_LAYER_DECL(77)
#define Layer_78()  WF_LAYER_DECL(78)
#define Layer_79()  WF_LAYER_DECL(79)
#define Layer_80()  WF_LAYER_DECL(80)
#define Layer_81()  WF_LAYER_DECL(81)
#define Layer_82()  WF_LAYER_DECL(82)
#define Layer_83()  WF_LAYER_DECL(83)
#define Layer_84()  WF_LAYER_DECL(84)
#define Layer_85()  WF_LAYER_DECL(85)
#define Layer_86()  WF_LAYER_DECL(86)
#define Layer_87()  WF_LAYER_DECL(87)
#define Layer_88()  WF_LAYER_DECL(88)
#define Layer_89()  WF_LAYER_DECL(89)
#define Layer_90()  WF_LAYER_DECL(90)
#define Layer_91()  WF_LAYER_DECL(91)
#define Layer_92()  WF_LAYER_DECL(92)
#define Layer_93()  WF_LAYER_DECL(93)
#define Layer_94()  WF_LAYER_DECL(94)
#define Layer_95()  WF_LAYER_DECL(95)
#define Layer_96()  WF_LAYER_DECL(96)
#define Layer_97()  WF_LAYER_DECL(97)
#define Layer_98()  WF_LAYER_DECL(98)
#define Layer_99()  WF_LAYER_DECL(99)
#define Layer_100() WF_LAYER_DECL(100)
#define Layer_101() WF_LAYER_DECL(101)
#define Layer_102() WF_LAYER_DECL(102)
#define Layer_103() WF_LAYER_DECL(103)
#define Layer_104() WF_LAYER_DECL(104)
#define Layer_105() WF_LAYER_DECL(105)
#define Layer_106() WF_LAYER_DECL(106)
#define Layer_107() WF_LAYER_DECL(107)
#define Layer_108() WF_LAYER_DECL(108)
#define Layer_109() WF_LAYER_DECL(109)
#define Layer_110() WF_LAYER_DECL(110)
#define Layer_111() WF_LAYER_DECL(111)
#define Layer_112() WF_LAYER_DECL(112)
#define Layer_113() WF_LAYER_DECL(113)
#define Layer_114() WF_LAYER_DECL(114)
#define Layer_115() WF_LAYER_DECL(115)
#define Layer_116() WF_LAYER_DECL(116)
#define Layer_117() WF_LAYER_DECL(117)
#define Layer_118() WF_LAYER_DECL(118)
#define Layer_119() WF_LAYER_DECL(119)
#define Layer_120() WF_LAYER_DECL(120)
#define Layer_121() WF_LAYER_DECL(121)
#define Layer_122() WF_LAYER_DECL(122)
#define Layer_123() WF_LAYER_DECL(123)
#define Layer_124() WF_LAYER_DECL(124)
#define Layer_125() WF_LAYER_DECL(125)
#define Layer_126() WF_LAYER_DECL(126)
#define Layer_127() WF_LAYER_DECL(127)
#define Layer_128() WF_LAYER_DECL(128)
#define Layer_129() WF_LAYER_DECL(129)
#define Layer_130() WF_LAYER_DECL(130)
#define Layer_131() WF_LAYER_DECL(131)
#define Layer_132() WF_LAYER_DECL(132)
#define Layer_133() WF_LAYER_DECL(133)
#define Layer_134() WF_LAYER_DECL(134)
#define Layer_135() WF_LAYER_DECL(135)
#define Layer_136() WF_LAYER_DECL(136)
#define Layer_137() WF_LAYER_DECL(137)
#define Layer_138() WF_LAYER_DECL(138)
#define Layer_139() WF_LAYER_DECL(139)
#define Layer_140() WF_LAYER_DECL(140)
#define Layer_141() WF_LAYER_DECL(141)
#define Layer_142() WF_LAYER_DECL(142)
#define Layer_143() WF_LAYER_DECL(143)
#define Layer_144() WF_LAYER_DECL(144)
#define Layer_145() WF_LAYER_DECL(145)
#define Layer_146() WF_LAYER_DECL(146)
#define Layer_147() WF_LAYER_DECL(147)
#define Layer_148() WF_LAYER_DECL(148)
#define Layer_149() WF_LAYER_DECL(149)
#define Layer_150() WF_LAYER_DECL(150)
#define Layer_151() WF_LAYER_DECL(151)
#define Layer_152() WF_LAYER_DECL(152)
#define Layer_153() WF_LAYER_DECL(153)
#define Layer_154() WF_LAYER_DECL(154)
#define Layer_155() WF_LAYER_DECL(155)
#define Layer_156() WF_LAYER_DECL(156)
#define Layer_157() WF_LAYER_DECL(157)
#define Layer_158() WF_LAYER_DECL(158)
#define Layer_159() WF_LAYER_DECL(159)
#define Layer_160() WF_LAYER_DECL(160)
#define Layer_161() WF_LAYER_DECL(161)
#define Layer_162() WF_LAYER_DECL(162)
#define Layer_163() WF_LAYER_DECL(163)
#define Layer_164() WF_LAYER_DECL(164)
#define Layer_165() WF_LAYER_DECL(165)
#define Layer_166() WF_LAYER_DECL(166)
#define Layer_167() WF_LAYER_DECL(167)
#define Layer_168() WF_LAYER_DECL(168)
#define Layer_169() WF_LAYER_DECL(169)
#define Layer_170() WF_LAYER_DECL(170)
#define Layer_171() WF_LAYER_DECL(171)
#define Layer_172() WF_LAYER_DECL(172)
#define Layer_173() WF_LAYER_DECL(173)
#define Layer_174() WF_LAYER_DECL(174)
#define Layer_175() WF_LAYER_DECL(175)
#define Layer_176() WF_LAYER_DECL(176)
#define Layer_177() WF_LAYER_DECL(177)
#define Layer_178() WF_LAYER_DECL(178)
#define Layer_179() WF_LAYER_DECL(179)
#define Layer_180() WF_LAYER_DECL(180)
#define Layer_181() WF_LAYER_DECL(181)
#define Layer_182() WF_LAYER_DECL(182)
#define Layer_183() WF_LAYER_DECL(183)
#define Layer_184() WF_LAYER_DECL(184)
#define Layer_185() WF_LAYER_DECL(185)
#define Layer_186() WF_LAYER_DECL(186)
#define Layer_187() WF_LAYER_DECL(187)
#define Layer_188() WF_LAYER_DECL(188)
#define Layer_189() WF_LAYER_DECL(189)
#define Layer_190() WF_LAYER_DECL(190)
#define Layer_191() WF_LAYER_DECL(191)
#define Layer_192() WF_LAYER_DECL(192)
#define Layer_193() WF_LAYER_DECL(193)
#define Layer_194() WF_LAYER_DECL(194)
#define Layer_195() WF_LAYER_DECL(195)
#define Layer_196() WF_LAYER_DECL(196)
#define Layer_197() WF_LAYER_DECL(197)
#define Layer_198() WF_LAYER_DECL(198)
#define Layer_199() WF_LAYER_DECL(199)
#define Layer_200() WF_LAYER_DECL(200)

/* ===================================================================
🪟 REGISTRO NA JANELA
=================================================================== */
static inline void wf_window_add_layer(wfWindow *win, WFLayer *lyr) {
    if (!win || !lyr) {
        fprintf(stderr, "[WolfStormStructure] ⚠️  add_layer: ponteiro NULL (ignorado)\n");
        return;
    }
    int n = lyr->layer_number;
    if (!wf_layer_is_valid(n)) {
        fprintf(stderr, "[WolfStormStructure] ⚠️  camada %d fora de 1..%d (ignorada)\n", n, WF_LAYER_MAX);
        return;
    }
    for (int i = 0; i < win->layer_count; i++) {
        if (win->layers[i] && win->layers[i]->layer_number == n) {
            fprintf(stderr, "[WolfStormStructure] ⚠️  camada %d já registrada (ignorada)\n", n);
            return;
        }
    }
    if (win->layer_count >= WF_MAX_LAYERS) {
        fprintf(stderr, "[WolfStormStructure] ⚠️  limite de %d camadas por janela (camada %d ignorada)\n",
                WF_MAX_LAYERS, n);
        return;
    }
    if (lyr->base.layer != n) lyr->base.layer = n;      /* mantém base.layer coerente */
    win->layers[win->layer_count++] = lyr;
}

/* ===================================================================
📊 DUMP
=================================================================== */
static inline void wf_layers_dump(void) {
    int c3 = 0, c2 = 0, c1 = 0, cl = 0;
    for (const WfLayerSlot *s = WF_LAYERS; s->number != 0; s++) {
        switch (s->kind) {
            case WF_LAYER_3D:         c3++; break;
            case WF_LAYER_2D:         c2++; break;
            case WF_LAYER_1D_KIND:    c1++; break;
            case WF_LAYER_LIGHT_KIND: cl++; break;
            default: break;
        }
    }
    printf("\n╔════════════════════════════════════════════════════════════╗\n");
    printf("║ 🧱 Camadas da DSL WolfStorm (WF_LAYERS)                   ║\n");
    printf("╠════════════════════════════════════════════════════════════╣\n");
    printf("║ 🎮 3D     1..150    : %3d camadas                          ║\n", c3);
    printf("║ 🖼️  2D     151..200  : %3d camadas                          ║\n", c2);
    printf("║ 📱 1D     201       : %3d camada                           ║\n", c1);
    printf("║ 💡 Light  202..210  : %3d camadas                          ║\n", cl);
    printf("╠════════════════════════════════════════════════════════════╣\n");
    for (const WfLayerSlot *s = WF_LAYERS; s->number != 0; s++)
        if (s->band) printf("║    %3d  %-14s (%-5s)                              ║\n",
                            s->number, s->band, wf_layer_kind_name(s->kind));
    printf("╚════════════════════════════════════════════════════════════╝\n");
}

#ifdef __cplusplus
}
#endif

#endif /* WOLFSTORM_STRUCTURE_H */