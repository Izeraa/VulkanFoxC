//	###################################################################
/*
🐹 Hamster_Camera.h — Matemática de câmera 3D (single-header, sem dependências)
═══════════════════════════════════════════════════════════════════════
Roadmap 3D, item 1 (câmera). Só matemática: NÃO usa Vulkan nem Wayland.

Convenções (batem com Vulkan + GLSL):
• Matrizes COLUNA-MAJOR: m[coluna*4 + linha]. Em GLSL: gl_Position = M * vec4(p,1).
• Mundo destro (right-handed): +X direita, +Y para cima, a câmera olha para -Z.
• Clip space do Vulkan: profundidade em [0,1] e Y para BAIXO. A projeção já
  inverte o Y, então "+Y para cima" no mundo aparece para cima na tela.
• Usar com depth compare = VK_COMPARE_OP_LESS e clear depth = 1.0.

Uso:
    #include "Hamster_Camera.h"
    HwCamera cam; hw_camera_init(&cam);
    cam.target = hw_vec3(0, 1, 0); cam.distance = 5; cam.yaw = 0.6f; cam.pitch = 0.3f;
    HwMat4 vp; hw_camera_view_proj(&cam, 1920.0f / 1080.0f, &vp);
    // enviar vp ao shader (push constant de 64 bytes ou uniform)
═══════════════════════════════════════════════════════════════════════
*/
//	###################################################################

#ifndef HAMSTER_CAMERA_H
#define HAMSTER_CAMERA_H

#include <math.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct HwVec3 { float x, y, z; } HwVec3;
typedef struct HwMat4 { float m[16]; } HwMat4;   /* coluna-major */

/* ===================================================================
Vetores
=================================================================== */
static inline HwVec3 hw_vec3(float x, float y, float z) { HwVec3 v = {x, y, z}; return v; }
static inline HwVec3 hw_vec3_add(HwVec3 a, HwVec3 b) { return hw_vec3(a.x + b.x, a.y + b.y, a.z + b.z); }
static inline HwVec3 hw_vec3_sub(HwVec3 a, HwVec3 b) { return hw_vec3(a.x - b.x, a.y - b.y, a.z - b.z); }
static inline HwVec3 hw_vec3_scale(HwVec3 a, float s) { return hw_vec3(a.x * s, a.y * s, a.z * s); }
static inline float  hw_vec3_dot(HwVec3 a, HwVec3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
static inline HwVec3 hw_vec3_cross(HwVec3 a, HwVec3 b) {
    return hw_vec3(a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x);
}
static inline HwVec3 hw_vec3_normalize(HwVec3 a) {
    float len = sqrtf(hw_vec3_dot(a, a));
    return len > 1e-12f ? hw_vec3_scale(a, 1.0f / len) : hw_vec3(0.0f, 0.0f, 0.0f);
}

/* ===================================================================
Matrizes
=================================================================== */
static inline HwMat4 hw_mat4_identity(void) {
    HwMat4 r = {{0}};
    r.m[0] = r.m[5] = r.m[10] = r.m[15] = 1.0f;
    return r;
}

/* r = a * b (aplica b primeiro, depois a) */
static inline HwMat4 hw_mat4_mul(HwMat4 a, HwMat4 b) {
    HwMat4 r;
    for (int c = 0; c < 4; ++c)
        for (int row = 0; row < 4; ++row) {
            float s = 0.0f;
            for (int k = 0; k < 4; ++k) s += a.m[k * 4 + row] * b.m[c * 4 + k];
            r.m[c * 4 + row] = s;
        }
    return r;
}

static inline HwMat4 hw_mat4_translate(HwVec3 t) {
    HwMat4 r = hw_mat4_identity();
    r.m[12] = t.x; r.m[13] = t.y; r.m[14] = t.z;
    return r;
}

static inline HwMat4 hw_mat4_scale(HwVec3 s) {
    HwMat4 r = hw_mat4_identity();
    r.m[0] = s.x; r.m[5] = s.y; r.m[10] = s.z;
    return r;
}

/* Rotações em torno dos eixos (radianos, regra da mão direita). */
static inline HwMat4 hw_mat4_rotate_x(float a) {
    HwMat4 r = hw_mat4_identity();
    float c = cosf(a), s = sinf(a);
    r.m[5] = c; r.m[6] = s; r.m[9] = -s; r.m[10] = c;
    return r;
}
static inline HwMat4 hw_mat4_rotate_y(float a) {
    HwMat4 r = hw_mat4_identity();
    float c = cosf(a), s = sinf(a);
    r.m[0] = c; r.m[2] = -s; r.m[8] = s; r.m[10] = c;
    return r;
}
static inline HwMat4 hw_mat4_rotate_z(float a) {
    HwMat4 r = hw_mat4_identity();
    float c = cosf(a), s = sinf(a);
    r.m[0] = c; r.m[1] = s; r.m[4] = -s; r.m[5] = c;
    return r;
}

/* Aplica a matriz a um ponto (w = 1). Só para matrizes afins (sem projeção). */
static inline HwVec3 hw_mat4_mul_point(const HwMat4 *a, HwVec3 p) {
    return hw_vec3(a->m[0] * p.x + a->m[4] * p.y + a->m[8]  * p.z + a->m[12],
                   a->m[1] * p.x + a->m[5] * p.y + a->m[9]  * p.z + a->m[13],
                   a->m[2] * p.x + a->m[6] * p.y + a->m[10] * p.z + a->m[14]);
}

/* ===================================================================
Transformação de um modelo na cena (posição, rotação, escala).
Matriz do modelo = T * Ry * Rx * Rz * S: primeiro escala, depois gira
(roll Z, pitch X, yaw Y) e por fim move para a posição.
rotation = ângulos em radianos: x = pitch, y = yaw, z = roll.
=================================================================== */
typedef struct HwTransform {
    HwVec3 position;
    HwVec3 rotation;
    HwVec3 scale;
} HwTransform;

static inline HwTransform hw_transform_init(void) {
    HwTransform t;
    t.position = hw_vec3(0.0f, 0.0f, 0.0f);
    t.rotation = hw_vec3(0.0f, 0.0f, 0.0f);
    t.scale    = hw_vec3(1.0f, 1.0f, 1.0f);
    return t;
}

static inline HwMat4 hw_transform_matrix(const HwTransform *t) {
    HwMat4 r = hw_mat4_mul(hw_mat4_rotate_x(t->rotation.x), hw_mat4_rotate_z(t->rotation.z));
    r = hw_mat4_mul(hw_mat4_rotate_y(t->rotation.y), r);
    r = hw_mat4_mul(r, hw_mat4_scale(t->scale));
    return hw_mat4_mul(hw_mat4_translate(t->position), r);
}

/* Matriz de visão (mundo → câmera), mundo destro, câmera olha para -Z. */
static inline HwMat4 hw_mat4_look_at(HwVec3 eye, HwVec3 center, HwVec3 up) {
    HwVec3 f = hw_vec3_normalize(hw_vec3_sub(center, eye));   /* frente */
    HwVec3 s = hw_vec3_normalize(hw_vec3_cross(f, up));       /* direita */
    HwVec3 u = hw_vec3_cross(s, f);                           /* cima real */
    HwMat4 r = hw_mat4_identity();
    r.m[0] = s.x;  r.m[4] = s.y;  r.m[8]  = s.z;
    r.m[1] = u.x;  r.m[5] = u.y;  r.m[9]  = u.z;
    r.m[2] = -f.x; r.m[6] = -f.y; r.m[10] = -f.z;
    r.m[12] = -hw_vec3_dot(s, eye);
    r.m[13] = -hw_vec3_dot(u, eye);
    r.m[14] =  hw_vec3_dot(f, eye);
    return r;
}

/* Perspectiva para Vulkan: profundidade [0,1], Y invertido. fovy em radianos. */
static inline HwMat4 hw_mat4_perspective(float fovy, float aspect, float znear, float zfar) {
    float f = 1.0f / tanf(fovy * 0.5f);
    HwMat4 r = {{0}};
    r.m[0]  = f / aspect;
    r.m[5]  = -f;
    r.m[10] = zfar / (znear - zfar);
    r.m[11] = -1.0f;
    r.m[14] = (znear * zfar) / (znear - zfar);
    return r;
}

/* Ortográfica para Vulkan: profundidade [0,1], Y invertido. */
static inline HwMat4 hw_mat4_ortho(float left, float right, float bottom, float top,
                                   float znear, float zfar) {
    HwMat4 r = {{0}};
    r.m[0]  = 2.0f / (right - left);
    r.m[5]  = -2.0f / (top - bottom);
    r.m[10] = -1.0f / (zfar - znear);
    r.m[12] = -(right + left) / (right - left);
    r.m[13] = (top + bottom) / (top - bottom);
    r.m[14] = -znear / (zfar - znear);
    r.m[15] = 1.0f;
    return r;
}

/* ===================================================================
Câmera orbital (gira em volta de um alvo — boa para "fotografar" modelos)
=================================================================== */
typedef struct HwCamera {
    HwVec3 target;      /* ponto observado */
    float  distance;    /* distância até o alvo */
    float  yaw;         /* rotação horizontal (rad), 0 = olhando de +Z para o alvo */
    float  pitch;       /* rotação vertical (rad), limitada a ±~89° */
    float  fovy;        /* campo de visão vertical (rad) — perspectiva */
    float  znear, zfar;
    bool   ortho;       /* true = ortográfica */
    float  ortho_height;/* altura visível (unidades do mundo) quando ortho */
} HwCamera;

static inline void hw_camera_init(HwCamera *c) {
    c->target = hw_vec3(0.0f, 0.0f, 0.0f);
    c->distance = 5.0f;
    c->yaw = 0.0f;
    c->pitch = 0.0f;
    c->fovy = 0.8726646f;   /* 50° */
    c->znear = 0.05f;
    c->zfar = 200.0f;
    c->ortho = false;
    c->ortho_height = 4.0f;
}

static inline HwVec3 hw_camera_eye(const HwCamera *c) {
    const float lim = 1.553343f;   /* ~89° */
    float p = c->pitch > lim ? lim : (c->pitch < -lim ? -lim : c->pitch);
    float cp = cosf(p);
    HwVec3 off = hw_vec3(c->distance * cp * sinf(c->yaw),
                         c->distance * sinf(p),
                         c->distance * cp * cosf(c->yaw));
    return hw_vec3_add(c->target, off);
}

static inline HwMat4 hw_camera_view(const HwCamera *c) {
    return hw_mat4_look_at(hw_camera_eye(c), c->target, hw_vec3(0.0f, 1.0f, 0.0f));
}

static inline HwMat4 hw_camera_proj(const HwCamera *c, float aspect) {
    if (c->ortho) {
        float h = c->ortho_height * 0.5f, w = h * aspect;
        return hw_mat4_ortho(-w, w, -h, h, c->znear, c->zfar);
    }
    return hw_mat4_perspective(c->fovy, aspect, c->znear, c->zfar);
}

/* proj * view — a matriz que o shader de vértices multiplica pela posição. */
static inline void hw_camera_view_proj(const HwCamera *c, float aspect, HwMat4 *out) {
    *out = hw_mat4_mul(hw_camera_proj(c, aspect), hw_camera_view(c));
}

/* MVP de um modelo: proj * view * model. Esta é a matriz que vai ao shader. */
static inline HwMat4 hw_camera_mvp(const HwCamera *c, float aspect, const HwTransform *model) {
    HwMat4 vp;
    hw_camera_view_proj(c, aspect, &vp);
    HwMat4 m = hw_transform_matrix(model);
    return hw_mat4_mul(vp, m);
}

/* ===================================================================
Projeção de ponto para a tela (útil para o conversor SVG e para testes).
Retorna false se o ponto está atrás da câmera (w <= 0).
sx, sy em pixels (0,0 = canto superior esquerdo); depth em [0,1].
=================================================================== */
static inline bool hw_project_point(const HwMat4 *vp, HwVec3 p, float width, float height,
                                    float *sx, float *sy, float *depth) {
    const float *m = vp->m;
    float x = m[0] * p.x + m[4] * p.y + m[8]  * p.z + m[12];
    float y = m[1] * p.x + m[5] * p.y + m[9]  * p.z + m[13];
    float z = m[2] * p.x + m[6] * p.y + m[10] * p.z + m[14];
    float w = m[3] * p.x + m[7] * p.y + m[11] * p.z + m[15];
    if (w <= 1e-9f) return false;
    float nx = x / w, ny = y / w, nz = z / w;
    if (sx) *sx = (nx * 0.5f + 0.5f) * width;
    if (sy) *sy = (ny * 0.5f + 0.5f) * height;   /* Y já invertido pela projeção */
    if (depth) *depth = nz;
    return true;
}

#ifdef __cplusplus
}
#endif

#endif /* HAMSTER_CAMERA_H */
