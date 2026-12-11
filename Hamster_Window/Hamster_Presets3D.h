//	###################################################################
/*
🐹 Hamster_Presets3D.h — Árvore de presets do pipeline 3D (Vulkan)
═══════════════════════════════════════════════════════════════════════
Mesma ideia do WolfStorm (WolfTree.h): uma ÁRVORE estrutural, validável e
imprimível. Aqui descreve COMO renderizar 3D, sem depender de Vulkan:
o módulo Vulkan lê estes dados para montar pipelines/passes (a fazer).

    Hamster3D
    ├─ pipeline  shaders + estado fixo (cull, profundidade, blend)
    ├─ output    resolução e fps (16:9, 9:16, foto, vídeo)
    ├─ camera    ângulos, lente, enquadramento automático do modelo
    ├─ sun       luz: direção, tamanho (0 = distante), cor, ambiente
    ├─ look      aparência: unlit/flat/toon, faixas, contorno, saturação
    └─ scene     COMBINA um de cada acima, por NOME (as "arestas" da árvore)

Convenções:
• Vértice 3D = VfoxGltfVertex (12 floats = 48 bytes): pos3, normal3, uv2, cor4.
• Shaders nomeados aqui são .spv em <presets_dir> (Hamster_Paths.h).
  Os fontes GLSL ainda NÃO existem: precisam ser escritos e compilados
  (WolfStormGLSL ou glslangValidator).
• Direção do sol = vetor do objeto PARA o sol. size 0 = luz direcional;
  size > 0 = "sol pequeno" (a direção varia por ponto, ver Ideia_SVG.txt).
• look.outline_px > 0 pede um 2º passe com o pipeline "outline".

Uso (em UM .c do projeto):
    #define HAMSTER_PRESETS3D_IMPLEMENTATION
    #include "Hamster_Presets3D.h"

    HwP3DResolved r;
    hw_p3d_scene_resolve(hw_p3d_find_scene("anime_16x9"), &r);
    HwCamera cam; hw_p3d_build_camera(&r, bounds_min, bounds_max, &cam);
═══════════════════════════════════════════════════════════════════════
*/
//	###################################################################

#ifndef HAMSTER_PRESETS3D_H
#define HAMSTER_PRESETS3D_H

#include "Hamster_Camera.h"
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

#ifdef __cplusplus
extern "C" {
#endif

#define HW_P3D_VERTEX_STRIDE 48   /* sizeof(VfoxGltfVertex): 12 floats */

/* ===================================================================
Enums
=================================================================== */
typedef enum HwP3DShading {
    HW_P3D_SHADING_UNLIT = 0,   /* cor/textura sem luz */
    HW_P3D_SHADING_FLAT,        /* luz difusa suave */
    HW_P3D_SHADING_TOON,        /* luz em faixas (cel shading) */
    HW_P3D_SHADING_DEPTH        /* só profundidade (depuração) */
} HwP3DShading;

typedef enum HwP3DCull {
    HW_P3D_CULL_NONE = 0,
    HW_P3D_CULL_BACK,
    HW_P3D_CULL_FRONT           /* usado no passe de contorno */
} HwP3DCull;

typedef enum HwP3DVertexLayout {
    HW_P3D_VERTEX_POS3_NRM3_UV2_COL4 = 0
} HwP3DVertexLayout;

/* ===================================================================
Folhas da árvore
=================================================================== */
typedef struct HwP3DPipeline {
    const char       *name;
    const char       *vert_spv;     /* arquivo em <presets_dir> */
    const char       *frag_spv;
    HwP3DShading      shading;
    HwP3DCull         cull;
    bool              depth_test;
    bool              depth_write;
    bool              blend;
    HwP3DVertexLayout layout;
} HwP3DPipeline;

typedef struct HwP3DOutput {
    const char *name;
    uint32_t    width, height;
    uint32_t    fps;                /* foto: 1 */
} HwP3DOutput;

typedef struct HwP3DCamera {
    const char *name;
    HwCamera    cam;                /* ângulos e lente */
    bool        frame_to_model;     /* true: distância/alvo vêm do modelo */
    float       margin;             /* folga ao enquadrar (>= 1) */
} HwP3DCamera;

typedef struct HwP3DSun {
    const char *name;
    HwVec3      direction;          /* do objeto PARA o sol */
    float       size;               /* 0 = direcional; > 0 = sol pequeno */
    float       color[3];
    float       ambient[3];
} HwP3DSun;

typedef struct HwP3DLook {
    const char  *name;
    HwP3DShading shading;
    uint32_t     bands;             /* faixas de luz (toon) */
    float        outline_px;        /* 0 = sem contorno */
    float        outline_color[3];
    float        saturation;        /* 1 = normal */
    float        brightness;        /* 1 = normal */
} HwP3DLook;

/* Cena: combina folhas pelo NOME. */
typedef struct HwP3DScene {
    const char *name;
    const char *output;
    const char *camera;
    const char *sun;
    const char *look;
    const char *pipeline;
} HwP3DScene;

/* Cena com todas as referências resolvidas. */
typedef struct HwP3DResolved {
    const HwP3DScene    *scene;
    const HwP3DOutput   *output;
    const HwP3DCamera   *camera;
    const HwP3DSun      *sun;
    const HwP3DLook     *look;
    const HwP3DPipeline *pipeline;
} HwP3DResolved;

/* ===================================================================
Acesso às tabelas e busca por nome (NULL se não existir)
=================================================================== */
const HwP3DPipeline *hw_p3d_pipelines(size_t *count);
const HwP3DOutput   *hw_p3d_outputs(size_t *count);
const HwP3DCamera   *hw_p3d_cameras(size_t *count);
const HwP3DSun      *hw_p3d_suns(size_t *count);
const HwP3DLook     *hw_p3d_looks(size_t *count);
const HwP3DScene    *hw_p3d_scenes(size_t *count);

const HwP3DPipeline *hw_p3d_find_pipeline(const char *name);
const HwP3DOutput   *hw_p3d_find_output(const char *name);
const HwP3DCamera   *hw_p3d_find_camera(const char *name);
const HwP3DSun      *hw_p3d_find_sun(const char *name);
const HwP3DLook     *hw_p3d_find_look(const char *name);
const HwP3DScene    *hw_p3d_find_scene(const char *name);

/* ===================================================================
Resolução e uso
=================================================================== */
/* Resolve todas as referências da cena. false se alguma não existir. */
bool hw_p3d_scene_resolve(const HwP3DScene *scene, HwP3DResolved *out);

/* largura/altura da saída. */
float hw_p3d_output_aspect(const HwP3DOutput *o);

/* Enquadra o modelo: aponta para o centro da caixa e afasta a câmera até a
   esfera que contém a caixa caber na tela (qualquer rotação do modelo cabe).
   margin >= 1 dá folga. Ajusta znear/zfar. */
void hw_p3d_frame_bounds(HwCamera *cam, HwVec3 bmin, HwVec3 bmax, float aspect, float margin);

/* Monta a câmera final da cena para um modelo com a caixa [bmin, bmax]. */
bool hw_p3d_build_camera(const HwP3DResolved *r, HwVec3 bmin, HwVec3 bmax, HwCamera *out);

/* "<presets_dir>/<file>" em buf. false se não couber. */
bool hw_p3d_spv_path(const char *presets_dir, const char *file, char *buf, size_t buf_size);

/* ===================================================================
Validação (como wf_tree_validate) e impressão (como wf_tree_print)
=================================================================== */
/* Cada check devolve true se OK; senão escreve o motivo em err. */
bool hw_p3d_pipeline_check(const HwP3DPipeline *p, char *err, size_t n);
bool hw_p3d_output_check(const HwP3DOutput *o, char *err, size_t n);
bool hw_p3d_camera_check(const HwP3DCamera *c, char *err, size_t n);
bool hw_p3d_sun_check(const HwP3DSun *s, char *err, size_t n);
bool hw_p3d_look_check(const HwP3DLook *l, char *err, size_t n);

/* Valida a árvore inteira: faixas de valores, nomes únicos, referências das cenas,
   look.shading == pipeline.shading, e pipeline "outline" quando há contorno.
   Imprime cada problema em log (pode ser NULL). Retorna o nº de problemas. */
int hw_p3d_tree_validate(FILE *log);

/* Imprime a árvore. */
void hw_p3d_tree_print(FILE *out);

#ifdef __cplusplus
}
#endif

#endif /* HAMSTER_PRESETS3D_H */

/* ===================================================================
IMPLEMENTAÇÃO
=================================================================== */
#ifdef HAMSTER_PRESETS3D_IMPLEMENTATION
#ifndef HAMSTER_PRESETS3D_IMPLEMENTATION_DONE
#define HAMSTER_PRESETS3D_IMPLEMENTATION_DONE

#include <string.h>

/* ---------------------------------------------------------------
Tabelas de presets (edite aqui para criar/ajustar presets)
--------------------------------------------------------------- */
static const HwP3DPipeline hw_p3d_pipelines_[] = {
    /* nome       vert                frag             shading                 cull               ztest  zwrite blend  layout */
    { "unlit",   "mesh3d.vert.spv",  "unlit.frag.spv",  HW_P3D_SHADING_UNLIT, HW_P3D_CULL_BACK,  true,  true,  false, HW_P3D_VERTEX_POS3_NRM3_UV2_COL4 },
    { "flat",    "mesh3d.vert.spv",  "flat.frag.spv",   HW_P3D_SHADING_FLAT,  HW_P3D_CULL_BACK,  true,  true,  false, HW_P3D_VERTEX_POS3_NRM3_UV2_COL4 },
    { "toon",    "mesh3d.vert.spv",  "toon.frag.spv",   HW_P3D_SHADING_TOON,  HW_P3D_CULL_BACK,  true,  true,  false, HW_P3D_VERTEX_POS3_NRM3_UV2_COL4 },
    { "depth",   "mesh3d.vert.spv",  "depth.frag.spv",  HW_P3D_SHADING_DEPTH, HW_P3D_CULL_BACK,  true,  true,  false, HW_P3D_VERTEX_POS3_NRM3_UV2_COL4 },
    /* 2º passe do contorno: casco invertido (faces da frente descartadas) */
    { "outline", "outline.vert.spv", "outline.frag.spv",HW_P3D_SHADING_UNLIT, HW_P3D_CULL_FRONT, true,  true,  false, HW_P3D_VERTEX_POS3_NRM3_UV2_COL4 },
};

static const HwP3DOutput hw_p3d_outputs_[] = {
    /* nome              largura altura fps */
    { "preview_720",      1280,  720, 30 },
    { "tela_16x9_1080",   1920, 1080, 30 },
    { "tela_9x16_1080",   1080, 1920, 30 },
    { "video_16x9_24",    1920, 1080, 24 },
    { "foto_16x9_4k",     3840, 2160,  1 },
};

/* HwCamera: target, distance, yaw, pitch, fovy, znear, zfar, ortho, ortho_height */
static const HwP3DCamera hw_p3d_cameras_[] = {
    { "frente",       { {0, 0, 0}, 5.0f, 0.0f,    0.05f, 0.6109f, 0.05f, 200.0f, false, 4.0f }, true, 1.15f },
    { "tres_quartos", { {0, 0, 0}, 5.0f, 0.6f,    0.25f, 0.6109f, 0.05f, 200.0f, false, 4.0f }, true, 1.15f },
    { "perfil",       { {0, 0, 0}, 5.0f, 1.5708f, 0.0f,  0.6109f, 0.05f, 200.0f, false, 4.0f }, true, 1.15f },
    { "topo",         { {0, 0, 0}, 5.0f, 0.0f,    1.2f,  0.6109f, 0.05f, 200.0f, false, 4.0f }, true, 1.15f },
    { "ortho_frente", { {0, 0, 0}, 5.0f, 0.0f,    0.0f,  0.6109f, 0.05f, 200.0f, true,  4.0f }, true, 1.10f },
};

static const HwP3DSun hw_p3d_suns_[] = {
    /* nome         direção p/ o sol        tamanho  cor                 ambiente */
    { "meio_dia",  { 0.2f, 1.0f, 0.3f},      0.0f,  {1.00f, 0.98f, 0.92f}, {0.25f, 0.27f, 0.32f} },
    { "tarde",     { 0.8f, 0.45f, 0.5f},     0.0f,  {1.00f, 0.80f, 0.60f}, {0.22f, 0.22f, 0.30f} },
    { "contraluz", {-0.3f, 0.4f, -1.0f},     0.0f,  {1.00f, 0.95f, 0.85f}, {0.18f, 0.18f, 0.24f} },
    { "estudio",   { 0.5f, 0.7f, 0.6f},      0.15f, {1.00f, 1.00f, 1.00f}, {0.30f, 0.30f, 0.30f} },
};

static const HwP3DLook hw_p3d_looks_[] = {
    /* nome            shading               faixas contorno cor do contorno          sat   brilho */
    { "unlit",        HW_P3D_SHADING_UNLIT,  1, 0.0f, {0.00f, 0.00f, 0.00f},          1.0f, 1.0f },
    { "flat_suave",   HW_P3D_SHADING_FLAT,   1, 0.0f, {0.00f, 0.00f, 0.00f},          1.0f, 1.0f },
    { "anime3",       HW_P3D_SHADING_TOON,   3, 1.5f, {0.05f, 0.04f, 0.06f},          1.1f, 1.0f },
    { "anime2",       HW_P3D_SHADING_TOON,   2, 2.0f, {0.05f, 0.04f, 0.06f},          1.1f, 1.0f },
    { "profundidade", HW_P3D_SHADING_DEPTH,  1, 0.0f, {0.00f, 0.00f, 0.00f},          1.0f, 1.0f },
};

static const HwP3DScene hw_p3d_scenes_[] = {
    /* nome           output            camera          sun         look           pipeline */
    { "preview",      "preview_720",    "tres_quartos", "meio_dia", "flat_suave",  "flat"  },
    { "anime_16x9",   "tela_16x9_1080", "tres_quartos", "tarde",    "anime3",      "toon"  },
    { "anime_9x16",   "tela_9x16_1080", "frente",       "tarde",    "anime3",      "toon"  },
    { "foto_16x9",    "foto_16x9_4k",   "frente",       "estudio",  "flat_suave",  "flat"  },
    { "depth_debug",  "preview_720",    "frente",       "meio_dia", "profundidade","depth" },
};

#define HW_P3D_COUNT_(a) (sizeof(a) / sizeof((a)[0]))

const HwP3DPipeline *hw_p3d_pipelines(size_t *count) { if (count) *count = HW_P3D_COUNT_(hw_p3d_pipelines_); return hw_p3d_pipelines_; }
const HwP3DOutput   *hw_p3d_outputs(size_t *count)   { if (count) *count = HW_P3D_COUNT_(hw_p3d_outputs_);   return hw_p3d_outputs_; }
const HwP3DCamera   *hw_p3d_cameras(size_t *count)   { if (count) *count = HW_P3D_COUNT_(hw_p3d_cameras_);   return hw_p3d_cameras_; }
const HwP3DSun      *hw_p3d_suns(size_t *count)      { if (count) *count = HW_P3D_COUNT_(hw_p3d_suns_);      return hw_p3d_suns_; }
const HwP3DLook     *hw_p3d_looks(size_t *count)     { if (count) *count = HW_P3D_COUNT_(hw_p3d_looks_);     return hw_p3d_looks_; }
const HwP3DScene    *hw_p3d_scenes(size_t *count)    { if (count) *count = HW_P3D_COUNT_(hw_p3d_scenes_);    return hw_p3d_scenes_; }

#define HW_P3D_FIND_(fn, type, table)                                           \
    const type *fn(const char *name) {                                          \
        if (!name) return NULL;                                                 \
        for (size_t i = 0; i < HW_P3D_COUNT_(table); ++i)                       \
            if (strcmp(table[i].name, name) == 0) return &table[i];             \
        return NULL;                                                            \
    }
HW_P3D_FIND_(hw_p3d_find_pipeline, HwP3DPipeline, hw_p3d_pipelines_)
HW_P3D_FIND_(hw_p3d_find_output,   HwP3DOutput,   hw_p3d_outputs_)
HW_P3D_FIND_(hw_p3d_find_camera,   HwP3DCamera,   hw_p3d_cameras_)
HW_P3D_FIND_(hw_p3d_find_sun,      HwP3DSun,      hw_p3d_suns_)
HW_P3D_FIND_(hw_p3d_find_look,     HwP3DLook,     hw_p3d_looks_)
HW_P3D_FIND_(hw_p3d_find_scene,    HwP3DScene,    hw_p3d_scenes_)

bool hw_p3d_scene_resolve(const HwP3DScene *scene, HwP3DResolved *out) {
    if (!scene || !out) return false;
    memset(out, 0, sizeof(*out));
    out->scene    = scene;
    out->output   = hw_p3d_find_output(scene->output);
    out->camera   = hw_p3d_find_camera(scene->camera);
    out->sun      = hw_p3d_find_sun(scene->sun);
    out->look     = hw_p3d_find_look(scene->look);
    out->pipeline = hw_p3d_find_pipeline(scene->pipeline);
    return out->output && out->camera && out->sun && out->look && out->pipeline;
}

float hw_p3d_output_aspect(const HwP3DOutput *o) {
    if (!o || o->height == 0) return 1.0f;
    return (float)o->width / (float)o->height;
}

void hw_p3d_frame_bounds(HwCamera *cam, HwVec3 bmin, HwVec3 bmax, float aspect, float margin) {
    if (!cam) return;
    if (margin < 1.0f) margin = 1.0f;
    if (aspect <= 0.0f) aspect = 1.0f;
    HwVec3 center = hw_vec3((bmin.x + bmax.x) * 0.5f, (bmin.y + bmax.y) * 0.5f, (bmin.z + bmax.z) * 0.5f);
    HwVec3 half = hw_vec3((bmax.x - bmin.x) * 0.5f, (bmax.y - bmin.y) * 0.5f, (bmax.z - bmin.z) * 0.5f);
    float radius = sqrtf(hw_vec3_dot(half, half));
    if (radius < 1e-4f) radius = 1e-4f;
    float r = radius * margin;
    cam->target = center;
    if (cam->ortho) {
        float diam = 2.0f * r;
        cam->ortho_height = diam > diam / aspect ? diam : diam / aspect;
        cam->distance = r * 3.0f;
    } else {
        float vhalf = cam->fovy * 0.5f;
        float hhalf = atanf(tanf(vhalf) * aspect);
        float h = vhalf < hhalf ? vhalf : hhalf;
        cam->distance = r / sinf(h);
    }
    float near_ = cam->distance - r;
    cam->znear = near_ > 0.01f ? near_ * 0.5f : 0.01f;
    cam->zfar = cam->distance + r * 2.0f;
}

bool hw_p3d_build_camera(const HwP3DResolved *r, HwVec3 bmin, HwVec3 bmax, HwCamera *out) {
    if (!r || !r->camera || !r->output || !out) return false;
    *out = r->camera->cam;
    if (r->camera->frame_to_model)
        hw_p3d_frame_bounds(out, bmin, bmax, hw_p3d_output_aspect(r->output), r->camera->margin);
    return true;
}

bool hw_p3d_spv_path(const char *presets_dir, const char *file, char *buf, size_t buf_size) {
    if (!presets_dir || !file || !buf || buf_size == 0) return false;
    int n = snprintf(buf, buf_size, "%s/%s", presets_dir, file);
    return n > 0 && (size_t)n < buf_size;
}

/* ---------------------------------------------------------------
Checks das folhas
--------------------------------------------------------------- */
static bool hw_p3d_fail_(char *err, size_t n, const char *fmt, const char *name) {
    if (err && n) snprintf(err, n, fmt, name ? name : "(sem nome)");
    return false;
}
static bool hw_p3d_has_text_(const char *s) { return s && s[0]; }

bool hw_p3d_pipeline_check(const HwP3DPipeline *p, char *err, size_t n) {
    if (!p || !hw_p3d_has_text_(p->name)) return hw_p3d_fail_(err, n, "pipeline sem nome (%s)", NULL);
    if (!hw_p3d_has_text_(p->vert_spv) || !hw_p3d_has_text_(p->frag_spv))
        return hw_p3d_fail_(err, n, "pipeline '%s': vert_spv/frag_spv vazio", p->name);
    if (p->depth_write && !p->depth_test)
        return hw_p3d_fail_(err, n, "pipeline '%s': depth_write exige depth_test", p->name);
    return true;
}

bool hw_p3d_output_check(const HwP3DOutput *o, char *err, size_t n) {
    if (!o || !hw_p3d_has_text_(o->name)) return hw_p3d_fail_(err, n, "output sem nome (%s)", NULL);
    if (o->width < 16 || o->height < 16 || o->width > 16384 || o->height > 16384)
        return hw_p3d_fail_(err, n, "output '%s': largura/altura fora de 16..16384", o->name);
    if (o->fps < 1 || o->fps > 240) return hw_p3d_fail_(err, n, "output '%s': fps fora de 1..240", o->name);
    return true;
}

bool hw_p3d_camera_check(const HwP3DCamera *c, char *err, size_t n) {
    if (!c || !hw_p3d_has_text_(c->name)) return hw_p3d_fail_(err, n, "camera sem nome (%s)", NULL);
    if (c->cam.znear <= 0.0f || c->cam.zfar <= c->cam.znear)
        return hw_p3d_fail_(err, n, "camera '%s': exige 0 < znear < zfar", c->name);
    if (!c->cam.ortho && (c->cam.fovy < 0.05f || c->cam.fovy > 3.0f))
        return hw_p3d_fail_(err, n, "camera '%s': fovy fora de 0.05..3.0 rad", c->name);
    if (c->cam.ortho && c->cam.ortho_height <= 0.0f)
        return hw_p3d_fail_(err, n, "camera '%s': ortho_height deve ser > 0", c->name);
    if (c->cam.distance <= 0.0f) return hw_p3d_fail_(err, n, "camera '%s': distance deve ser > 0", c->name);
    if (c->frame_to_model && c->margin < 1.0f)
        return hw_p3d_fail_(err, n, "camera '%s': margin deve ser >= 1", c->name);
    return true;
}

bool hw_p3d_sun_check(const HwP3DSun *s, char *err, size_t n) {
    if (!s || !hw_p3d_has_text_(s->name)) return hw_p3d_fail_(err, n, "sun sem nome (%s)", NULL);
    if (hw_vec3_dot(s->direction, s->direction) < 1e-8f)
        return hw_p3d_fail_(err, n, "sun '%s': direção nula", s->name);
    if (s->size < 0.0f) return hw_p3d_fail_(err, n, "sun '%s': size negativo", s->name);
    for (int i = 0; i < 3; ++i)
        if (s->color[i] < 0.0f || s->ambient[i] < 0.0f)
            return hw_p3d_fail_(err, n, "sun '%s': cor/ambiente negativos", s->name);
    return true;
}

bool hw_p3d_look_check(const HwP3DLook *l, char *err, size_t n) {
    if (!l || !hw_p3d_has_text_(l->name)) return hw_p3d_fail_(err, n, "look sem nome (%s)", NULL);
    if (l->shading == HW_P3D_SHADING_TOON && (l->bands < 1 || l->bands > 8))
        return hw_p3d_fail_(err, n, "look '%s': faixas fora de 1..8", l->name);
    if (l->outline_px < 0.0f || l->outline_px > 16.0f)
        return hw_p3d_fail_(err, n, "look '%s': outline_px fora de 0..16", l->name);
    if (l->saturation < 0.0f || l->saturation > 3.0f || l->brightness < 0.0f || l->brightness > 3.0f)
        return hw_p3d_fail_(err, n, "look '%s': saturation/brightness fora de 0..3", l->name);
    return true;
}

/* ---------------------------------------------------------------
Validação da árvore
--------------------------------------------------------------- */
#define HW_P3D_VALIDATE_GROUP_(label, table, checkfn)                                       \
    for (size_t i = 0; i < HW_P3D_COUNT_(table); ++i) {                                     \
        char err[160] = {0};                                                                \
        if (!checkfn(&table[i], err, sizeof(err))) { problems++; if (log) fprintf(log, "[presets3d] %s: %s\n", label, err); } \
        for (size_t j = 0; j < i; ++j)                                                      \
            if (table[i].name && table[j].name && strcmp(table[i].name, table[j].name) == 0) { \
                problems++; if (log) fprintf(log, "[presets3d] %s: nome duplicado '%s'\n", label, table[i].name); } \
    }

int hw_p3d_tree_validate(FILE *log) {
    int problems = 0;
    HW_P3D_VALIDATE_GROUP_("pipeline", hw_p3d_pipelines_, hw_p3d_pipeline_check)
    HW_P3D_VALIDATE_GROUP_("output",   hw_p3d_outputs_,   hw_p3d_output_check)
    HW_P3D_VALIDATE_GROUP_("camera",   hw_p3d_cameras_,   hw_p3d_camera_check)
    HW_P3D_VALIDATE_GROUP_("sun",      hw_p3d_suns_,      hw_p3d_sun_check)
    HW_P3D_VALIDATE_GROUP_("look",     hw_p3d_looks_,     hw_p3d_look_check)

    for (size_t i = 0; i < HW_P3D_COUNT_(hw_p3d_scenes_); ++i) {
        const HwP3DScene *s = &hw_p3d_scenes_[i];
        if (!hw_p3d_has_text_(s->name)) { problems++; if (log) fprintf(log, "[presets3d] scene: sem nome\n"); continue; }
        for (size_t j = 0; j < i; ++j)
            if (strcmp(hw_p3d_scenes_[j].name, s->name) == 0) {
                problems++; if (log) fprintf(log, "[presets3d] scene: nome duplicado '%s'\n", s->name); }
        HwP3DResolved r;
        if (!hw_p3d_scene_resolve(s, &r)) {
            problems++;
            if (log) {
                fprintf(log, "[presets3d] scene '%s': referência inexistente:", s->name);
                if (!r.output)   fprintf(log, " output='%s'", s->output ? s->output : "(null)");
                if (!r.camera)   fprintf(log, " camera='%s'", s->camera ? s->camera : "(null)");
                if (!r.sun)      fprintf(log, " sun='%s'", s->sun ? s->sun : "(null)");
                if (!r.look)     fprintf(log, " look='%s'", s->look ? s->look : "(null)");
                if (!r.pipeline) fprintf(log, " pipeline='%s'", s->pipeline ? s->pipeline : "(null)");
                fprintf(log, "\n");
            }
            continue;
        }
        if (r.look->shading != r.pipeline->shading) {
            problems++;
            if (log) fprintf(log, "[presets3d] scene '%s': look '%s' e pipeline '%s' têm shading diferente\n",
                             s->name, r.look->name, r.pipeline->name);
        }
        if (r.look->outline_px > 0.0f && !hw_p3d_find_pipeline("outline")) {
            problems++;
            if (log) fprintf(log, "[presets3d] scene '%s': contorno pedido, mas não há pipeline 'outline'\n", s->name);
        }
    }
    return problems;
}

/* ---------------------------------------------------------------
Impressão da árvore
--------------------------------------------------------------- */
static const char *hw_p3d_shading_name_(HwP3DShading s) {
    switch (s) {
        case HW_P3D_SHADING_UNLIT: return "unlit";
        case HW_P3D_SHADING_FLAT:  return "flat";
        case HW_P3D_SHADING_TOON:  return "toon";
        case HW_P3D_SHADING_DEPTH: return "depth";
    }
    return "?";
}
static const char *hw_p3d_cull_name_(HwP3DCull c) {
    switch (c) {
        case HW_P3D_CULL_NONE:  return "sem cull";
        case HW_P3D_CULL_BACK:  return "cull trás";
        case HW_P3D_CULL_FRONT: return "cull frente";
    }
    return "?";
}

#define HW_P3D_BRANCH_(i, n) (((i) + 1 == (n)) ? "└─" : "├─")

void hw_p3d_tree_print(FILE *out) {
    if (!out) out = stdout;
    fprintf(out, "Hamster3D\n");

    size_t n = HW_P3D_COUNT_(hw_p3d_pipelines_);
    fprintf(out, "├─ pipeline (%zu)\n", n);
    for (size_t i = 0; i < n; ++i) {
        const HwP3DPipeline *p = &hw_p3d_pipelines_[i];
        fprintf(out, "│   %s %-8s %s + %s | %s | %s | z:%s%s\n", HW_P3D_BRANCH_(i, n), p->name,
                p->vert_spv, p->frag_spv, hw_p3d_shading_name_(p->shading), hw_p3d_cull_name_(p->cull),
                p->depth_test ? "teste" : "-", p->depth_write ? "+escrita" : "");
    }
    n = HW_P3D_COUNT_(hw_p3d_outputs_);
    fprintf(out, "├─ output (%zu)\n", n);
    for (size_t i = 0; i < n; ++i) {
        const HwP3DOutput *o = &hw_p3d_outputs_[i];
        fprintf(out, "│   %s %-16s %ux%u @ %u fps\n", HW_P3D_BRANCH_(i, n), o->name, o->width, o->height, o->fps);
    }
    n = HW_P3D_COUNT_(hw_p3d_cameras_);
    fprintf(out, "├─ camera (%zu)\n", n);
    for (size_t i = 0; i < n; ++i) {
        const HwP3DCamera *c = &hw_p3d_cameras_[i];
        fprintf(out, "│   %s %-14s yaw %.2f pitch %.2f | %s%s\n", HW_P3D_BRANCH_(i, n), c->name, c->cam.yaw,
                c->cam.pitch, c->cam.ortho ? "ortográfica" : "perspectiva",
                c->frame_to_model ? " | enquadra o modelo" : "");
    }
    n = HW_P3D_COUNT_(hw_p3d_suns_);
    fprintf(out, "├─ sun (%zu)\n", n);
    for (size_t i = 0; i < n; ++i) {
        const HwP3DSun *s = &hw_p3d_suns_[i];
        fprintf(out, "│   %s %-10s %s\n", HW_P3D_BRANCH_(i, n), s->name, s->size > 0.0f ? "sol pequeno" : "direcional");
    }
    n = HW_P3D_COUNT_(hw_p3d_looks_);
    fprintf(out, "├─ look (%zu)\n", n);
    for (size_t i = 0; i < n; ++i) {
        const HwP3DLook *l = &hw_p3d_looks_[i];
        fprintf(out, "│   %s %-13s %s | faixas %u | contorno %.1f px\n", HW_P3D_BRANCH_(i, n), l->name,
                hw_p3d_shading_name_(l->shading), l->bands, l->outline_px);
    }
    n = HW_P3D_COUNT_(hw_p3d_scenes_);
    fprintf(out, "└─ scene (%zu)\n", n);
    for (size_t i = 0; i < n; ++i) {
        const HwP3DScene *s = &hw_p3d_scenes_[i];
        fprintf(out, "    %s %-12s → output=%s camera=%s sun=%s look=%s pipeline=%s\n", HW_P3D_BRANCH_(i, n),
                s->name, s->output, s->camera, s->sun, s->look, s->pipeline);
    }
}

#endif /* HAMSTER_PRESETS3D_IMPLEMENTATION_DONE */
#endif /* HAMSTER_PRESETS3D_IMPLEMENTATION */
