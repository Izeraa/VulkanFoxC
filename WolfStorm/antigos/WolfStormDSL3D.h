//	###################################################################
/*
🎮 WolfStormDSL3D.h — Elementos 3D da DSL WolfStorm (🍇 Uva Sintaxe)
*/
//	###################################################################
#ifndef WOLFSTORM_DSL3D_H
#define WOLFSTORM_DSL3D_H

#include "WolfStormTypes.h"
#include "WolfStorm3DATT.h"
#include <stdio.h>
#include <stdbool.h>
#include <string.h>

#ifdef __cplusplus
extern "C" {
#endif

/* ===================================================================
📊 ARRAYS DE STATUS — ELEMENTOS 3D
=================================================================== */
static const WfAttEntry WF_DSL3D_ELEM_STATUS[] = {
    { "elem3d.body3d",     WF_ATT_OK,               "✅ Container 3D principal",               "1.0" },
    { "elem3d.gltf_source", WF_ATT_NOT_TESTED,       "Registra .gltf/.glb no body3d; importação Vulkan em implementação", "0.1" },
    { "elem3d.mesh",       WF_ATT_NOT_IMPLEMENTED,  "❌ Malha 3D (futuro)",                    "—"   },
    { "elem3d.light3d",    WF_ATT_NOT_IMPLEMENTED,  "❌ Luz 3D (point/directional/spot)",      "—"   },
    { "elem3d.camera3d",   WF_ATT_NOT_IMPLEMENTED,  "❌ Câmera 3D (perspectiva/ortográfica)",  "—"   },
    { "elem3d.material3d", WF_ATT_NOT_IMPLEMENTED,  "❌ Material 3D (standard/PBR)",            "—"   },
    { "elem3d.position",   WF_ATT_NOT_IMPLEMENTED,  "❌ Posição (x,y,z)",                      "—"   },
    { "elem3d.rotation",   WF_ATT_NOT_IMPLEMENTED,  "❌ Rotação (quaternion/euler)",            "—"   },
    { "elem3d.scale",      WF_ATT_NOT_IMPLEMENTED,  "❌ Escala (x,y,z)",                        "—"   },
    { "elem3d.texture",    WF_ATT_NOT_IMPLEMENTED,  "❌ Textura (image path)",                  "—"   },
    { "elem3d.shader",     WF_ATT_NOT_IMPLEMENTED,  "❌ Shader customizado",                    "—"   },
    { "elem3d.animation",  WF_ATT_NOT_IMPLEMENTED,  "❌ Animação 3D (keyframes)",               "—"   },
    { "elem3d.physics",    WF_ATT_NOT_IMPLEMENTED,  "❌ Física (rigidbody/collider)",           "—"   },
    { NULL, WF_ATT_OK, NULL, NULL }
};

/* ===================================================================
📋 ARRAYS ESTRUTURAIS — ELEMENTOS 3D
=================================================================== */
typedef enum {
    WF_DSL3D_ELEM_BODY3D = 0,
    WF_DSL3D_ELEM_MESH,
    WF_DSL3D_ELEM_LIGHT,
    WF_DSL3D_ELEM_CAMERA,
    WF_DSL3D_ELEM_MATERIAL,
    WF_DSL3D_ELEM_COUNT
} WfDsl3DElemType;

typedef struct {
    WfDsl3DElemType type;
    const char     *name;
    bool            is_container;
    bool            implemented;
    int             max_children;
} WfDsl3DElemSlot;

static const WfDsl3DElemSlot WF_DSL3D_ELEMENTS[] = {
    { WF_DSL3D_ELEM_BODY3D,   "body3d",     true,  true,  WF_MAX_CHILDREN },
    { WF_DSL3D_ELEM_MESH,     "mesh",       false, false, 0 },
    { WF_DSL3D_ELEM_LIGHT,    "light3d",    false, false, 0 },
    { WF_DSL3D_ELEM_CAMERA,   "camera3d",   false, false, 0 },
    { WF_DSL3D_ELEM_MATERIAL, "material3d", false, false, 0 },
    { WF_DSL3D_ELEM_COUNT, NULL, false, false, 0 }
};

/* ===================================================================
🍇 UVA SINTAXE 3D — MACROS DECLARATIVAS
=================================================================== */
#define body3d(name)      WFBody3D name = { .base.type = WF_ELEM_BODY3D, .base.layer = 1,
#define mesh(name)        WfMesh name = { .base.type = WF_ELEM_MESH, .base.layer = 1,
#define light3d(name)     WfLight3D name = { .base.type = WF_ELEM_LIGHT3D, .base.layer = 1,
#define camera3d(name)    WfCamera3D name = { .base.type = WF_ELEM_CAMERA3D, .base.layer = 1,
#define material3d(name)  WfMaterial3D name = { .base.type = WF_ELEM_MATERIAL3D, .base.layer = 1,

/* Fonte exportada do Blender. Pode ser usada dentro de body3d(...). */
#define WF3D_GLTF_SOURCE(path) .scene_file = path,

/* Liga elementos 3D a um container 3D (body3d ou Layer_N) por base.children[].
Os argumentos são ponteiros para o .base de cada elemento já declarado:
body3d(cena) htmlATT(.id = "cena"), WF3D_CHILDREN(&cam.base, &cubo.base), END
O número de filhos é contado sozinho. */
#define WF3D_CHILDREN(...) \
    .base.children = { __VA_ARGS__ }, \
    .base.child_count = (int)(sizeof((WfElementBase *[]){ __VA_ARGS__ }) / sizeof(WfElementBase *))

/* ===================================================================
🔍 VALIDAÇÃO DE ELEMENTOS 3D
=================================================================== */
static inline bool wf_dsl3d_elem_is_valid(WfDsl3DElemType type) {
    return type >= WF_DSL3D_ELEM_BODY3D && type < WF_DSL3D_ELEM_COUNT;
}

static inline const char* wf_dsl3d_elem_name(WfDsl3DElemType type) {
    if (!wf_dsl3d_elem_is_valid(type)) return "unknown";
    return WF_DSL3D_ELEMENTS[type].name;
}

static inline bool wf_dsl3d_elem_is_container(WfDsl3DElemType type) {
    if (!wf_dsl3d_elem_is_valid(type)) return false;
    return WF_DSL3D_ELEMENTS[type].is_container;
}

static inline int wf_dsl3d_elem_max_children(WfDsl3DElemType type) {
    if (!wf_dsl3d_elem_is_valid(type)) return 0;
    return WF_DSL3D_ELEMENTS[type].max_children;
}

static inline bool wf_dsl3d_elem_is_implemented(WfDsl3DElemType type) {
    if (!wf_dsl3d_elem_is_valid(type)) return false;
    return WF_DSL3D_ELEMENTS[type].implemented;
}

/* ===================================================================
🔍 LOG — UI NUNCA PARA
=================================================================== */
#define WF_DSL3D_LOG_WARN(elem_name, msg) \
    fprintf(stderr, "[WolfStorm3D] ⚠️  %s: %s\n", elem_name, msg)

#define WF_DSL3D_LOG_ERROR(elem_name, msg) \
    fprintf(stderr, "[WolfStorm3D] ❌ %s: %s\n", elem_name, msg)

/* ===================================================================
📊 DUMP — Imprime tabela de elementos 3D
=================================================================== */
static inline void wf_dsl3d_elem_dump(void) {
    printf("\n╔════════════════════════════════════════════════════════════╗\n");
    printf("║ 🎮 Elementos 3D da DSL WolfStorm                         ║\n");
    printf("╠════════════════════════════════════════════════════════════╣\n");
    int containers = 0, simple = 0, implemented = 0;
    for (const WfDsl3DElemSlot *s = WF_DSL3D_ELEMENTS;
         s->type != WF_DSL3D_ELEM_COUNT; s++) {
        const char *kind = s->is_container ? "📦 container" : "📝 simples";
        const char *impl = s->implemented ? "✅" : "❌";
        printf("║ %s %-15s — %-15s (max: %2d filhos)        ║\n",
               impl, s->name, kind, s->max_children);
        if (s->is_container) containers++; else simple++;
        if (s->implemented) implemented++;
    }
    printf("╠════════════════════════════════════════════════════════════╣\n");
    printf("║ 📈 Total: %d elementos (%d containers, %d simples)         ║\n",
           containers + simple, containers, simple);
    printf("║ ✅ Implementados: %d/%d                                   ║\n",
           implemented, containers + simple);
    printf("╚════════════════════════════════════════════════════════════╝\n");
}

static inline void wf_dsl3d_status_dump(void) {
    printf("\n╔════════════════════════════════════════════════════════════╗\n");
    printf("║ 📊 Status dos Elementos 3D                                ║\n");
    printf("╠════════════════════════════════════════════════════════════╣\n");
    int ok = 0, not_impl = 0, not_tested = 0;
    for (const WfAttEntry *e = WF_DSL3D_ELEM_STATUS; e->name != NULL; e++) {
        const char *icon;
        switch (e->status) {
            case WF_ATT_OK:              icon = "✅"; ok++; break;
            case WF_ATT_NOT_IMPLEMENTED: icon = "❌"; not_impl++; break;
            case WF_ATT_NOT_TESTED:      icon = "⚠️ "; not_tested++; break;
            default: icon = "?"; break;
        }
        printf("║ %s %-28s — %-28s ║\n", icon, e->name, e->notes);
    }
    printf("╠════════════════════════════════════════════════════════════╣\n");
    printf("║ 📈 Resumo: ✅ %d | ❌ %d | ⚠️  %d                          ║\n",
           ok, not_impl, not_tested);
    printf("╚════════════════════════════════════════════════════════════╝\n");
}

#ifdef __cplusplus
}
#endif

#endif /* WOLFSTORM_DSL3D_H */
