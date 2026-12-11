#define _POSIX_C_SOURCE 200809L
#include "Hamster_Gltf.h"
#include "Hamster_Paths.h"
#include "Hamster_Window.h"
#include <dlfcn.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct { float position[3], normal[3], uv0[2], color[4]; } VfoxGltfVertex;
typedef struct {
    const VfoxGltfVertex *vertices; size_t vertex_count;
    const uint32_t *indices; size_t index_count;
    float base_color[4], metallic, roughness;
} VfoxGltfPrimitiveView;
typedef struct { float min[3], max[3]; uint32_t valid; } VfoxGltfBounds;
typedef void *(*LoadFn)(const char *, char *, size_t);
typedef size_t (*CountFn)(const void *);
typedef bool (*BoundsFn)(const void *, VfoxGltfBounds *);
typedef void (*FreeFn)(void *);
typedef size_t (*CopyVerticesFn)(const void *, size_t, VfoxGltfVertex *, size_t);
typedef size_t (*CopyIndicesFn)(const void *, size_t, uint32_t *, size_t);
static void *gltf_lib;
static LoadFn gltf_load;
static CountFn gltf_count;
static BoundsFn gltf_bounds;
static FreeFn gltf_free;
static CopyVerticesFn gltf_copy_vertices;
static CopyIndicesFn gltf_copy_indices;

static HwPaths *paths_(HwContext *ctx) {
    return hw_context_get_paths(ctx);
}

static bool load_library_(HwContext *ctx) {
    if (gltf_lib) return true;
    HwPaths *p = paths_(ctx);
    if (!p || !p->root) return false;
    const char *candidates[] = {"BackEnd/libwolfstorm_gltf.so", "Libraries/BackEnd/libwolfstorm_gltf.so"};
    for (size_t i = 0; i < sizeof(candidates)/sizeof(candidates[0]); ++i) {
        char *path = hw_paths_join(p->root, candidates[i]);
        if (!path) continue;
        gltf_lib = dlopen(path, RTLD_NOW | RTLD_LOCAL);
        if (gltf_lib) { fprintf(stderr, "[gltf] importador carregado: %s\n", path); free(path); break; }
        free(path);
    }
    if (!gltf_lib) { fprintf(stderr, "[gltf] libwolfstorm_gltf.so indisponível: %s\n", dlerror()); return false; }
    gltf_load = (LoadFn)dlsym(gltf_lib, "vfox_gltf_load");
    gltf_count = (CountFn)dlsym(gltf_lib, "vfox_gltf_primitive_count");
    gltf_bounds = (BoundsFn)dlsym(gltf_lib, "vfox_gltf_get_bounds");
    gltf_free = (FreeFn)dlsym(gltf_lib, "vfox_gltf_free");
    gltf_copy_vertices = (CopyVerticesFn)dlsym(gltf_lib, "vfox_gltf_copy_primitive_vertices");
    gltf_copy_indices = (CopyIndicesFn)dlsym(gltf_lib, "vfox_gltf_copy_primitive_indices");
    if (!gltf_load || !gltf_count || !gltf_bounds || !gltf_free || !gltf_copy_vertices || !gltf_copy_indices) {
        fprintf(stderr, "[gltf] ABI incompleta na biblioteca Rust\n");
        dlclose(gltf_lib); gltf_lib = NULL; return false;
    }
    return true;
}

bool hw_gltf_load_element(HwContext *ctx, HwElement *element) {
    if (!ctx || !element || element->tag != HW_TAG_BODY3D || !element->asset_file[0]) return false;
    if (strcmp(element->asset_format, "gltf2") != 0) {
        fprintf(stderr, "[gltf] formato não reconhecido em %s\n", element->id); return false;
    }
    if (!load_library_(ctx)) return false;
    HwPaths *p = paths_(ctx);
    char *path = element->asset_file[0] == '/' ? strdup(element->asset_file) : hw_paths_join(p->root, element->asset_file);
    if (!path) return false;
    char error[512] = {0};
    void *scene = gltf_load(path, error, sizeof(error));
    if (!scene) {
        fprintf(stderr, "[gltf] %s: %s\n", path, error[0] ? error : "erro de importação");
        free(path); return false;
    }
    size_t primitive_count = gltf_count(scene);
    VfoxGltfBounds bounds = {0};
    gltf_bounds(scene, &bounds);
    element->gltf_scene = scene;
    element->gltf_primitive_count = primitive_count;
    memcpy(element->gltf_bounds_min, bounds.min, sizeof(bounds.min));
    memcpy(element->gltf_bounds_max, bounds.max, sizeof(bounds.max));
    fprintf(stderr, "[gltf] cena carregada: %s (%zu primitivas)\n", path, primitive_count);
    free(path);
    return true;
}

void hw_gltf_release_element(HwElement *element) {
    if (!element || !element->gltf_scene) return;
    if (gltf_free) gltf_free(element->gltf_scene);
    element->gltf_scene = NULL;
    element->gltf_primitive_count = 0;
}

void hw_gltf_release_all(HwContext *ctx) {
    if (!ctx) return;
    HwElement *elements = hw_context_get_elements(ctx);
    int count = hw_context_get_element_count(ctx);
    for (int i = 0; elements && i < count; ++i) hw_gltf_release_element(&elements[i]);
}

void hw_gltf_append_projected(const HwElement *e, float *data,
                              uint32_t *count, uint32_t max_vertices) {
    if (!e || !e->gltf_scene || !data || !count || !gltf_copy_vertices || !gltf_copy_indices) return;
    const float minx=e->gltf_bounds_min[0], miny=e->gltf_bounds_min[1], minz=e->gltf_bounds_min[2];
    const float maxx=e->gltf_bounds_max[0], maxy=e->gltf_bounds_max[1], maxz=e->gltf_bounds_max[2];
    float px0=1e30f, py0=1e30f, px1=-1e30f, py1=-1e30f;
    for (int mask=0; mask<8; ++mask) {
        float x=(mask&1)?maxx:minx, y=(mask&2)?maxy:miny, z=(mask&4)?maxz:minz;
        float px=x+z*0.5f, py=y+z*0.35f;
        if (px < px0) px0 = px;
        if (px > px1) px1 = px;
        if (py < py0) py0 = py;
        if (py > py1) py1 = py;
    }
    float sw=px1-px0, sh=py1-py0;
    if (sw < 1e-5f) sw = 1.0f;
    if (sh < 1e-5f) sh = 1.0f;
    float avail_w=e->w*0.86f, avail_h=e->h*0.86f;
    float scale=avail_w/sw; if(avail_h/sh<scale)scale=avail_h/sh;
    float draw_w=sw*scale, draw_h=sh*scale;
    float ox=e->x+(e->w-draw_w)*0.5f, oy=e->y+(e->h-draw_h)*0.5f;
    for(size_t p=0;p<e->gltf_primitive_count;p++) {
        /* Query counts through the exported borrowed view, represented by a tiny ABI mirror. */
        typedef struct { const VfoxGltfVertex *vertices; size_t vertex_count; const uint32_t *indices; size_t index_count; float base_color[4], metallic, roughness; } View;
        typedef bool (*GetPrimitiveFn)(const void *,size_t,View *);
        static GetPrimitiveFn get_primitive;
        if(!get_primitive) get_primitive=(GetPrimitiveFn)dlsym(gltf_lib,"vfox_gltf_get_primitive");
        if(!get_primitive) return;
        View view={0}; if(!get_primitive(e->gltf_scene,p,&view)) continue;
        VfoxGltfVertex *verts=malloc(view.vertex_count*sizeof(*verts));
        uint32_t *indices=malloc(view.index_count*sizeof(*indices));
        if(!verts||!indices){free(verts);free(indices);continue;}
        if(gltf_copy_vertices(e->gltf_scene,p,verts,view.vertex_count)!=view.vertex_count ||
           gltf_copy_indices(e->gltf_scene,p,indices,view.index_count)!=view.index_count){free(verts);free(indices);continue;}
        for(size_t i=0;i+2<view.index_count;i+=3) {
            if(*count+3>max_vertices) break;
            for(int j=0;j<3;j++) {
                uint32_t vi=indices[i+(size_t)j]; if(vi>=view.vertex_count) continue;
                const VfoxGltfVertex *v=&verts[vi];
                float sx=ox+((v->position[0]+v->position[2]*0.5f)-px0)*scale;
                float sy=oy+draw_h-((v->position[1]+v->position[2]*0.35f)-py0)*scale;
                size_t o=(size_t)(*count)*8;
                data[o]=sx; data[o+1]=sy; data[o+2]=0; data[o+3]=0;
                data[o+4]=v->color[0]; data[o+5]=v->color[1]; data[o+6]=v->color[2]; data[o+7]=v->color[3];
                (*count)++;
            }
        }
        free(verts); free(indices);
    }
}
