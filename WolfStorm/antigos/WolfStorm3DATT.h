//	###################################################################
/*
🎮 WolfStorm3DATT.h — Sistema de Atributos 3D + WFscript3D
*/
//	###################################################################
#ifndef WOLFSTORM_3DATT_H
#define WOLFSTORM_3DATT_H

#include "WolfStormTypes.h"
#include "WolfStorm2DATT.h"
#include <stdio.h>
#include <stdbool.h>
#include <string.h>

#ifdef __cplusplus
extern "C" {
#endif

/* ===================================================================
📜 WFscript3D — Sistema JavaScript-like para 3D
=================================================================== */
typedef struct {
    char on3d_click[WF_MAX_ACTION];
    char on3d_dblclick[WF_MAX_ACTION];
    char on3d_mousedown[WF_MAX_ACTION];
    char on3d_mouseup[WF_MAX_ACTION];
    char on3d_mousemove[WF_MAX_ACTION];
    char on3d_rotate[WF_MAX_ACTION];
    char on3d_scale[WF_MAX_ACTION];
    char on3d_translate[WF_MAX_ACTION];
    char on3d_collision[WF_MAX_ACTION];
    char on3d_enter[WF_MAX_ACTION];
    char on3d_leave[WF_MAX_ACTION];
    char on3d_hover[WF_MAX_ACTION];
    char on3d_pick[WF_MAX_ACTION];
    char on3d_unpick[WF_MAX_ACTION];
    char on3d_transform[WF_MAX_ACTION];
    char on3d_animate[WF_MAX_ACTION];
    char on3d_physics[WF_MAX_ACTION];
    char on3d_light[WF_MAX_ACTION];
    char on3d_camera[WF_MAX_ACTION];
    char on3d_material[WF_MAX_ACTION];
    char on3d_texture[WF_MAX_ACTION];
    char on3d_shader[WF_MAX_ACTION];
    char on3d_render[WF_MAX_ACTION];
    char on3d_update[WF_MAX_ACTION];
    char custom3d[WF_MAX_ACTION];
} WFscript3D;

#define wfscript3dATT(...) .wfscript3d = { __VA_ARGS__ }

/* ===================================================================
🎮 MACROS DE ATRIBUTOS 3D
=================================================================== */
#define vkATT(...) .base.vulkan = { __VA_ARGS__ }
#define wlATT(...) .base.wayland = { __VA_ARGS__ }
/* ⚠️  OpenGL não implementado — ignorado */
#define glATT(...)

/* ===================================================================
📊 ARRAYS DE STATUS — VULKAN
=================================================================== */
static const WfAttEntry WF_VK_ATT_STATUS[] = {
    { "vk.shader",          WF_ATT_OK,              "✅ Shader SPIR-V",                      "1.0" },
    { "vk.pipeline",        WF_ATT_OK,              "✅ Pipeline gráfico",                   "1.0" },
    { "vk.pipeline_layout", WF_ATT_OK,              "✅ Layout do pipeline",                 "1.0" },
    { "vk.descriptor_set",  WF_ATT_OK,              "✅ Descriptor set",                     "1.0" },
    { "vk.descriptor_pool", WF_ATT_OK,              "✅ Pool de descriptors",                "1.0" },
    { "vk.push_constant",   WF_ATT_OK,              "✅ Push constants",                     "1.0" },
    { "vk.viewport",        WF_ATT_OK,              "✅ Viewport dinâmico",                  "1.0" },
    { "vk.scissor",         WF_ATT_OK,              "✅ Scissor dinâmico",                   "1.0" },
    { "vk.vertex_buffer",   WF_ATT_OK,              "✅ Vertex buffer",                      "1.0" },
    { "vk.framebuffer",     WF_ATT_OK,              "✅ Framebuffer",                        "1.0" },
    { "vk.render_pass",     WF_ATT_OK,              "✅ Render pass",                        "1.0" },
    { "vk.swapchain",       WF_ATT_OK,              "✅ Swapchain",                          "1.0" },
    { "vk.image",           WF_ATT_OK,              "✅ Image",                              "1.0" },
    { "vk.image_view",      WF_ATT_OK,              "✅ Image view",                         "1.0" },
    { "vk.sampler",         WF_ATT_OK,              "✅ Sampler",                            "1.0" },
    { "vk.fence",           WF_ATT_OK,              "✅ Fence in-flight",                    "1.0" },
    { "vk.semaphore",       WF_ATT_OK,              "✅ Semaphores",                         "1.0" },
    { "vk.command_buffer",  WF_ATT_OK,              "✅ Command buffer",                     "1.0" },
    { "vk.command_pool",    WF_ATT_OK,              "✅ Command pool",                       "1.0" },
    { "vk.queue",           WF_ATT_OK,              "✅ Queue gráfica",                      "1.0" },
    { "vk.instance",        WF_ATT_OK,              "✅ VkInstance",                         "1.0" },
    { "vk.device",          WF_ATT_OK,              "✅ VkDevice",                           "1.0" },
    { "vk.physical_device", WF_ATT_OK,              "✅ VkPhysicalDevice",                   "1.0" },
    { "vk.surface",         WF_ATT_OK,              "✅ VkSurfaceKHR",                       "1.0" },
    { "vk.format",          WF_ATT_OK,              "✅ B8G8R8A8_SRGB",                      "1.0" },
    { "vk.extent",          WF_ATT_OK,              "✅ Extent dinâmico",                    "1.0" },
    { "vk.present_mode",    WF_ATT_NOT_TESTED,      "⚠️  FIFO (padrão)",                    "1.0" },
    { "vk.sample_count",    WF_ATT_NOT_IMPLEMENTED, "❌ Multisampling",                      "—"   },
    { "vk.depth_buffer",    WF_ATT_NOT_IMPLEMENTED, "❌ Buffer de profundidade",             "—"   },
    { "vk.stencil_buffer",  WF_ATT_NOT_IMPLEMENTED, "❌ Buffer de stencil",                  "—"   },
    { "vk.compute_pipeline",WF_ATT_NOT_IMPLEMENTED, "❌ Pipeline de compute",                "—"   },
    { "vk.ray_tracing",     WF_ATT_NOT_IMPLEMENTED, "❌ Ray tracing",                        "—"   },
    { "vk.mesh_shader",     WF_ATT_NOT_IMPLEMENTED, "❌ Mesh shader",                        "—"   },
    { NULL, WF_ATT_OK, NULL, NULL }
};

/* ===================================================================
📊 ARRAYS DE STATUS — WAYLAND
=================================================================== */
static const WfAttEntry WF_WL_ATT_STATUS[] = {
    { "wl.surface",          WF_ATT_OK,              "✅ wl_surface criada",                 "1.0" },
    { "wl.xdg_toplevel",     WF_ATT_OK,              "✅ xdg_toplevel",                      "1.0" },
    { "wl.xdg_surface",      WF_ATT_OK,              "✅ xdg_surface",                       "1.0" },
    { "wl.xdg_wm_base",      WF_ATT_OK,              "✅ xdg_wm_base",                       "1.0" },
    { "wl.compositor",       WF_ATT_OK,              "✅ wl_compositor",                     "1.0" },
    { "wl.registry",         WF_ATT_OK,              "✅ wl_registry",                       "1.0" },
    { "wl.display",          WF_ATT_OK,              "✅ wl_display",                        "1.0" },
    { "wl.seat",             WF_ATT_OK,              "✅ wl_seat",                           "1.0" },
    { "wl.pointer",          WF_ATT_OK,              "✅ wl_pointer",                        "1.0" },
    { "wl.keyboard",         WF_ATT_OK,              "✅ wl_keyboard",                       "1.0" },
    { "wl.xdg_positioner",   WF_ATT_NOT_TESTED,      "⚠️  Não testada",                     "1.0" },
    { "wl.anchor",           WF_ATT_NOT_TESTED,      "⚠️  Não testado",                     "1.0" },
    { "wl.offset_x",         WF_ATT_NOT_TESTED,      "⚠️  Não testado",                     "1.0" },
    { "wl.offset_y",         WF_ATT_NOT_TESTED,      "⚠️  Não testado",                     "1.0" },
    { "wl.width",            WF_ATT_OK,              "✅ Largura da janela",                 "1.0" },
    { "wl.height",           WF_ATT_OK,              "✅ Altura da janela",                  "1.0" },
    { "wl.xdg_role",         WF_ATT_NOT_IMPLEMENTED, "❌ Papel xdg não implementado",        "—"   },
    { "wl.input_region",     WF_ATT_NOT_IMPLEMENTED, "❌ Região de input",                   "—"   },
    { "wl.opaque_region",    WF_ATT_NOT_IMPLEMENTED, "❌ Região opaca",                      "—"   },
    { "wl.buffer_scale",     WF_ATT_NOT_IMPLEMENTED, "❌ Escala de buffer (HiDPI)",          "—"   },
    { "wl.buffer_transform", WF_ATT_NOT_IMPLEMENTED, "❌ Transformação de buffer",           "—"   },
    { "wl.frame_callback",   WF_ATT_NOT_IMPLEMENTED, "❌ Frame callback (vsync)",            "—"   },
    { "wl.touch",            WF_ATT_NOT_IMPLEMENTED, "❌ wl_touch",                          "—"   },
    { "wl.data_device",      WF_ATT_NOT_IMPLEMENTED, "❌ Clipboard/drag-drop",               "—"   },
    { "wl.viewporter",       WF_ATT_NOT_IMPLEMENTED, "❌ Viewporter",                        "—"   },
    { "wl.decoration",       WF_ATT_NOT_IMPLEMENTED, "❌ Decoração de janela",               "—"   },
    { NULL, WF_ATT_OK, NULL, NULL }
};

/* ===================================================================
📊 ARRAYS DE STATUS — WFscript3D
=================================================================== */
static const WfAttEntry WF_WFSCRIPT3D_ATT_STATUS[] = {
    { "wfscript3d.on3d_click",      WF_ATT_NOT_IMPLEMENTED, "❌ Não implementado",           "—"   },
    { "wfscript3d.on3d_dblclick",   WF_ATT_NOT_IMPLEMENTED, "❌ Não implementado",           "—"   },
    { "wfscript3d.on3d_mousedown",  WF_ATT_NOT_IMPLEMENTED, "❌ Não implementado",           "—"   },
    { "wfscript3d.on3d_mouseup",    WF_ATT_NOT_IMPLEMENTED, "❌ Não implementado",           "—"   },
    { "wfscript3d.on3d_mousemove",  WF_ATT_NOT_IMPLEMENTED, "❌ Não implementado",           "—"   },
    { "wfscript3d.on3d_rotate",     WF_ATT_NOT_IMPLEMENTED, "❌ Não implementado",           "—"   },
    { "wfscript3d.on3d_scale",      WF_ATT_NOT_IMPLEMENTED, "❌ Não implementado",           "—"   },
    { "wfscript3d.on3d_translate",  WF_ATT_NOT_IMPLEMENTED, "❌ Não implementado",           "—"   },
    { "wfscript3d.on3d_collision",  WF_ATT_NOT_IMPLEMENTED, "❌ Não implementado",           "—"   },
    { "wfscript3d.on3d_enter",      WF_ATT_NOT_IMPLEMENTED, "❌ Não implementado",           "—"   },
    { "wfscript3d.on3d_leave",      WF_ATT_NOT_IMPLEMENTED, "❌ Não implementado",           "—"   },
    { "wfscript3d.on3d_hover",      WF_ATT_NOT_IMPLEMENTED, "❌ Não implementado",           "—"   },
    { "wfscript3d.on3d_pick",       WF_ATT_NOT_IMPLEMENTED, "❌ Não implementado",           "—"   },
    { "wfscript3d.on3d_unpick",     WF_ATT_NOT_IMPLEMENTED, "❌ Não implementado",           "—"   },
    { "wfscript3d.on3d_transform",  WF_ATT_NOT_IMPLEMENTED, "❌ Não implementado",           "—"   },
    { "wfscript3d.on3d_animate",    WF_ATT_NOT_IMPLEMENTED, "❌ Não implementado",           "—"   },
    { "wfscript3d.on3d_physics",    WF_ATT_NOT_IMPLEMENTED, "❌ Não implementado",           "—"   },
    { "wfscript3d.on3d_light",      WF_ATT_NOT_IMPLEMENTED, "❌ Não implementado",           "—"   },
    { "wfscript3d.on3d_camera",     WF_ATT_NOT_IMPLEMENTED, "❌ Não implementado",           "—"   },
    { "wfscript3d.on3d_material",   WF_ATT_NOT_IMPLEMENTED, "❌ Não implementado",           "—"   },
    { "wfscript3d.on3d_texture",    WF_ATT_NOT_IMPLEMENTED, "❌ Não implementado",           "—"   },
    { "wfscript3d.on3d_shader",     WF_ATT_NOT_IMPLEMENTED, "❌ Não implementado",           "—"   },
    { "wfscript3d.on3d_render",     WF_ATT_NOT_IMPLEMENTED, "❌ Não implementado",           "—"   },
    { "wfscript3d.on3d_update",     WF_ATT_NOT_IMPLEMENTED, "❌ Não implementado",           "—"   },
    { "wfscript3d.custom3d",        WF_ATT_NOT_IMPLEMENTED, "❌ Evento 3D customizado",      "—"   },
    { NULL, WF_ATT_OK, NULL, NULL }
};

/* ===================================================================
📊 ARRAYS DE STATUS — OPENGL (PLACEHOLDER)
=================================================================== */
static const WfAttEntry WF_GL_ATT_STATUS[] = {
    { "gl.shader_gl",      WF_ATT_BACKEND_UNAVAILABLE, "🔌 OpenGL não disponível",           "—" },
    { "gl.program",        WF_ATT_BACKEND_UNAVAILABLE, "🔌 OpenGL não disponível",           "—" },
    { "gl.uniform",        WF_ATT_BACKEND_UNAVAILABLE, "🔌 OpenGL não disponível",           "—" },
    { "gl.vao",            WF_ATT_BACKEND_UNAVAILABLE, "🔌 OpenGL não disponível",           "—" },
    { "gl.vbo",            WF_ATT_BACKEND_UNAVAILABLE, "🔌 OpenGL não disponível",           "—" },
    { "gl.texture",        WF_ATT_BACKEND_UNAVAILABLE, "🔌 OpenGL não disponível",           "—" },
    { "gl.framebuffer_gl", WF_ATT_BACKEND_UNAVAILABLE, "🔌 OpenGL não disponível",           "—" },
    { "gl.renderbuffer",   WF_ATT_BACKEND_UNAVAILABLE, "🔌 OpenGL não disponível",           "—" },
    { "gl.blend_mode",     WF_ATT_BACKEND_UNAVAILABLE, "🔌 OpenGL não disponível",           "—" },
    { "gl.depth_test",     WF_ATT_BACKEND_UNAVAILABLE, "🔌 OpenGL não disponível",           "—" },
    { "gl.cull_face",      WF_ATT_BACKEND_UNAVAILABLE, "🔌 OpenGL não disponível",           "—" },
    { "gl.stencil_test",   WF_ATT_BACKEND_UNAVAILABLE, "🔌 OpenGL não disponível",           "—" },
    { "gl.scissor_test",   WF_ATT_BACKEND_UNAVAILABLE, "🔌 OpenGL não disponível",           "—" },
    { "gl.viewport_gl",    WF_ATT_BACKEND_UNAVAILABLE, "🔌 OpenGL não disponível",           "—" },
    { "gl.clear_color",    WF_ATT_BACKEND_UNAVAILABLE, "🔌 OpenGL não disponível",           "—" },
    { "gl.clear_depth",    WF_ATT_BACKEND_UNAVAILABLE, "🔌 OpenGL não disponível",           "—" },
    { NULL, WF_ATT_OK, NULL, NULL }
};

/* ===================================================================
🔍 MACROS DE VALIDAÇÃO
=================================================================== */
#define WF_VK_CHECK(att_name) \
    wf_att_check_(WF_VK_ATT_STATUS, "vk", #att_name)

#define WF_WL_CHECK(att_name) \
    wf_att_check_(WF_WL_ATT_STATUS, "wl", #att_name)

#define WF_WFSCRIPT3D_CHECK(att_name) \
    wf_att_check_(WF_WFSCRIPT3D_ATT_STATUS, "wfscript3d", #att_name)

#define WF_GL_CHECK(att_name) \
    wf_att_check_(WF_GL_ATT_STATUS, "gl", #att_name)

/* ===================================================================
📊 DUMP 3D
=================================================================== */
static inline void wf_3d_att_dump(const WfAttEntry *arr, const char *backend) {
    if (!arr || !backend) return;
    printf("\n╔════════════════════════════════════════════════════════════╗\n");
    printf("║ 🎮 Status dos Atributos 3D — %-24s ║\n", backend);
    printf("╠════════════════════════════════════════════════════════════╣\n");
    int ok = 0, not_impl = 0, not_tested = 0, no_backend = 0;
    for (const WfAttEntry *e = arr; e->name != NULL; e++) {
        const char *icon;
        switch (e->status) {
            case WF_ATT_OK:                  icon = "✅"; ok++; break;
            case WF_ATT_NOT_IMPLEMENTED:     icon = "❌"; not_impl++; break;
            case WF_ATT_NOT_TESTED:          icon = "⚠️ "; not_tested++; break;
            case WF_ATT_BACKEND_UNAVAILABLE: icon = "🔌"; no_backend++; break;
            default: icon = "?"; break;
        }
        printf("║ %s %-28s — %-28s ║\n", icon, e->name, e->notes);
    }
    printf("╠════════════════════════════════════════════════════════════╣\n");
    printf("║ 📈 Resumo: ✅ %d | ❌ %d | ⚠️  %d | 🔌 %d                 ║\n",
           ok, not_impl, not_tested, no_backend);
    printf("╚════════════════════════════════════════════════════════════╝\n");
}

static inline void wf_3d_att_dump_all(void) {
    printf("\n╔════════════════════════════════════════════════════════════╗\n");
    printf("║ 🎮 WolfStorm3DATT — Status Completo de Atributos 3D       ║\n");
    printf("╚════════════════════════════════════════════════════════════╝\n");
    wf_3d_att_dump(WF_VK_ATT_STATUS, "Vulkan");
    wf_3d_att_dump(WF_WL_ATT_STATUS, "Wayland");
    wf_3d_att_dump(WF_WFSCRIPT3D_ATT_STATUS, "WFscript3D (JS-like 3D)");
    wf_3d_att_dump(WF_GL_ATT_STATUS, "OpenGL (futuro)");
}

/* ===================================================================
📋 ARRAYS ESTRUTURAIS 3D — Containers 3D
=================================================================== */
typedef enum {
    WF_3D_CONTAINER_BODY3D = 0,
    WF_3D_CONTAINER_MESH,
    WF_3D_CONTAINER_LIGHT,
    WF_3D_CONTAINER_CAMERA,
    WF_3D_CONTAINER_MATERIAL,
    WF_3D_CONTAINER_COUNT
} Wf3DContainerType;

typedef struct {
    Wf3DContainerType type;
    const char       *name;
    bool              required;
    bool              implemented;
    const char       *notes;
} Wf3DContainerSlot;

static const Wf3DContainerSlot WF_3D_CONTAINERS[] = {
    { WF_3D_CONTAINER_BODY3D,   "body3d",     false, true,  "✅ Container 3D principal" },
    { WF_3D_CONTAINER_MESH,     "mesh",       false, false, "❌ Malha 3D (futuro)"      },
    { WF_3D_CONTAINER_LIGHT,    "light3d",    false, false, "❌ Luz 3D (futuro)"        },
    { WF_3D_CONTAINER_CAMERA,   "camera3d",   false, false, "❌ Câmera 3D (futuro)"     },
    { WF_3D_CONTAINER_MATERIAL, "material3d", false, false, "❌ Material 3D (futuro)"   },
    { WF_3D_CONTAINER_COUNT, NULL, false, false, NULL }
};

static inline void wf_3d_containers_dump(void) {
    printf("\n╔════════════════════════════════════════════════════════════╗\n");
    printf("║ 🎮 Containers 3D da DSL WolfStorm                         ║\n");
    printf("╠════════════════════════════════════════════════════════════╣\n");
    for (const Wf3DContainerSlot *s = WF_3D_CONTAINERS;
         s->type != WF_3D_CONTAINER_COUNT; s++) {
        const char *impl = s->implemented ? "✅" : "❌";
        printf("║ %s %-20s — %-34s ║\n", impl, s->name, s->notes);
    }
    printf("╚════════════════════════════════════════════════════════════╝\n");
}

/* ===================================================================
🎯 DETECÇÃO DE BACKEND
=================================================================== */
typedef enum {
    WF_BACKEND_NONE = 0,
    WF_BACKEND_VULKAN,
    WF_BACKEND_WAYLAND,
    WF_BACKEND_OPENGL,
    WF_BACKEND_MIXED
} WfBackendType;

static inline const char* wf_backend_name(WfBackendType backend) {
    switch (backend) {
        case WF_BACKEND_NONE:    return "Nenhum";
        case WF_BACKEND_VULKAN:  return "Vulkan";
        case WF_BACKEND_WAYLAND: return "Wayland";
        case WF_BACKEND_OPENGL:  return "OpenGL";
        case WF_BACKEND_MIXED:   return "Misto (Vulkan+Wayland)";
        default:                 return "Desconhecido";
    }
}

#ifdef __cplusplus
}
#endif
#endif /* WOLFSTORM_3DATT_H */