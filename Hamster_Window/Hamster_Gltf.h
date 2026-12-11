#ifndef HAMSTER_GLTF_H
#define HAMSTER_GLTF_H

#include "Hamster_Types.h"

/* Carrega/descarta a fonte glTF declarada por um body3d. Ausência do
   importador ou erro no asset é recuperável e não bloqueia a UI 2D. */
bool hw_gltf_load_element(HwContext *ctx, HwElement *element);
void hw_gltf_release_element(HwElement *element);
void hw_gltf_release_all(HwContext *ctx);
void hw_gltf_append_projected(const HwElement *element, float *vertex_data,
                              uint32_t *vertex_count, uint32_t max_vertices);

#endif
