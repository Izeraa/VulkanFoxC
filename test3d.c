#define HAMSTER_PNG_IMPLEMENTATION
#include "Hamster_Png.h"
#include "Hamster_Camera.h"
#include "Hamster_Clock.h"
#include <stdio.h>
#include <stdlib.h>
#include <math.h>

static int fails = 0;
#define CHECK(cond, msg) do { if (!(cond)) { printf("FALHOU: %s\n", msg); fails++; } else printf("ok: %s\n", msg); } while (0)
static int near_(float a, float b, float eps) { return fabsf(a - b) <= eps; }

int main(void) {
    const float W = 1920.0f, H = 1080.0f, aspect = W / H;

    /* ---------- câmera ---------- */
    HwCamera cam; hw_camera_init(&cam);
    cam.target = hw_vec3(0, 1, 0); cam.distance = 5.0f; cam.yaw = 0.0f; cam.pitch = 0.0f;
    HwMat4 vp; hw_camera_view_proj(&cam, aspect, &vp);
    float sx, sy, d;

    CHECK(hw_project_point(&vp, cam.target, W, H, &sx, &sy, &d) && near_(sx, W/2, 0.01f) && near_(sy, H/2, 0.01f),
          "alvo cai no centro da tela");
    CHECK(d > 0.0f && d < 1.0f, "profundidade do alvo em (0,1)");

    float sx_up, sy_up;
    hw_project_point(&vp, hw_vec3(0, 2, 0), W, H, &sx_up, &sy_up, &d);
    CHECK(sy_up < H/2, "+Y do mundo aparece PARA CIMA na tela (Y invertido certo)");

    float sx_r, sy_r;
    hw_project_point(&vp, hw_vec3(1, 1, 0), W, H, &sx_r, &sy_r, &d);
    CHECK(sx_r > W/2, "+X do mundo aparece à DIREITA (yaw=0)");

    CHECK(!hw_project_point(&vp, hw_vec3(0, 1, 20), W, H, &sx, &sy, &d), "ponto atrás da câmera é rejeitado");

    /* plano near/far -> depth 0 e 1 */
    HwVec3 eye = hw_camera_eye(&cam);
    HwVec3 fwd = hw_vec3_normalize(hw_vec3_sub(cam.target, eye));
    hw_project_point(&vp, hw_vec3_add(eye, hw_vec3_scale(fwd, cam.znear)), W, H, &sx, &sy, &d);
    CHECK(near_(d, 0.0f, 1e-4f), "plano near -> depth 0");
    hw_project_point(&vp, hw_vec3_add(eye, hw_vec3_scale(fwd, cam.zfar)), W, H, &sx, &sy, &d);
    CHECK(near_(d, 1.0f, 1e-4f), "plano far -> depth 1");

    /* yaw 90°: câmera vai para +X; o que está em -Z passa a aparecer à direita */
    cam.yaw = 1.5707963f; hw_camera_view_proj(&cam, aspect, &vp);
    eye = hw_camera_eye(&cam);
    CHECK(near_(eye.x, 5.0f, 1e-3f) && near_(eye.z, 0.0f, 1e-3f), "yaw 90° coloca a câmera em +X");
    hw_project_point(&vp, hw_vec3(0, 1, -1), W, H, &sx_r, &sy_r, &d);
    CHECK(sx_r > W/2, "com a câmera em +X, o -Z fica à direita (mundo destro)");

    /* pitch: câmera acima olha para baixo, ponto no chão logo abaixo do alvo sobe/desce coerente */
    cam.yaw = 0.0f; cam.pitch = 0.5f; hw_camera_view_proj(&cam, aspect, &vp);
    eye = hw_camera_eye(&cam);
    CHECK(eye.y > cam.target.y, "pitch positivo coloca a câmera acima do alvo");

    /* ortográfica */
    HwCamera oc = cam; oc.ortho = true; oc.ortho_height = 4.0f; oc.pitch = 0; oc.yaw = 0;
    HwMat4 ovp; hw_camera_view_proj(&oc, aspect, &ovp);
    hw_project_point(&ovp, hw_vec3(0, 3, 0), W, H, &sx, &sy, &d);   /* 2 acima do alvo = topo da tela */
    CHECK(near_(sy, 0.0f, 0.01f), "ortho: 2 unidades acima do alvo = topo da tela (altura 4)");
    hw_project_point(&ovp, hw_vec3_add(hw_camera_eye(&oc), hw_vec3_scale(hw_vec3_normalize(hw_vec3_sub(oc.target, hw_camera_eye(&oc))), oc.znear)), W, H, &sx, &sy, &d);
    CHECK(near_(d, 0.0f, 1e-4f), "ortho: near -> depth 0");

    /* álgebra de matrizes */
    HwMat4 I = hw_mat4_identity(), M = hw_mat4_translate(hw_vec3(1, 2, 3));
    HwMat4 P = hw_mat4_mul(I, M); int same = 1; for (int i = 0; i < 16; ++i) if (!near_(P.m[i], M.m[i], 1e-6f)) same = 0;
    CHECK(same, "identidade * M = M");

    /* ---------- colocar modelos na cena (transformação) ---------- */
    {
        HwMat4 ry = hw_mat4_rotate_y(1.5707963f), rx = hw_mat4_rotate_x(1.5707963f), rz = hw_mat4_rotate_z(1.5707963f);
        HwVec3 a = hw_mat4_mul_point(&ry, hw_vec3(1, 0, 0));
        CHECK(near_(a.x, 0, 1e-5f) && near_(a.y, 0, 1e-5f) && near_(a.z, -1, 1e-5f), "rotate_y 90°: +X vira -Z (mão direita)");
        a = hw_mat4_mul_point(&rx, hw_vec3(0, 1, 0));
        CHECK(near_(a.x, 0, 1e-5f) && near_(a.y, 0, 1e-5f) && near_(a.z, 1, 1e-5f), "rotate_x 90°: +Y vira +Z");
        a = hw_mat4_mul_point(&rz, hw_vec3(1, 0, 0));
        CHECK(near_(a.x, 0, 1e-5f) && near_(a.y, 1, 1e-5f) && near_(a.z, 0, 1e-5f), "rotate_z 90°: +X vira +Y");

        HwTransform t = hw_transform_init();
        t.scale = hw_vec3(2, 2, 2); t.rotation = hw_vec3(0, 1.5707963f, 0); t.position = hw_vec3(10, 0, 0);
        HwMat4 tm = hw_transform_matrix(&t);
        a = hw_mat4_mul_point(&tm, hw_vec3(1, 0, 0));
        CHECK(near_(a.x, 10, 1e-4f) && near_(a.y, 0, 1e-4f) && near_(a.z, -2, 1e-4f), "TRS: escala, depois gira, depois move (1,0,0 -> 10,0,-2)");

        HwTransform id = hw_transform_init();
        HwMat4 idm = hw_transform_matrix(&id); int ident = 1;
        HwMat4 I2 = hw_mat4_identity(); for (int i = 0; i < 16; ++i) if (!near_(idm.m[i], I2.m[i], 1e-6f)) ident = 0;
        CHECK(ident, "transformação padrão = identidade");

        /* modelo colocado em +X aparece à direita na tela; em +Y, acima; mais longe, menor */
        HwCamera cc; hw_camera_init(&cc); cc.target = hw_vec3(0, 0, 0); cc.distance = 6.0f; cc.yaw = 0; cc.pitch = 0;
        HwTransform m0 = hw_transform_init(), mr = hw_transform_init(), mu = hw_transform_init(), mf = hw_transform_init();
        mr.position = hw_vec3(1.5f, 0, 0); mu.position = hw_vec3(0, 1.5f, 0); mf.position = hw_vec3(0, 0, -6.0f);
        HwMat4 mvp0 = hw_camera_mvp(&cc, aspect, &m0), mvpr = hw_camera_mvp(&cc, aspect, &mr),
               mvpu = hw_camera_mvp(&cc, aspect, &mu), mvpf = hw_camera_mvp(&cc, aspect, &mf);
        float ax, ay, bx, by, ad;
        hw_project_point(&mvp0, hw_vec3(0, 0, 0), W, H, &ax, &ay, &ad);
        CHECK(near_(ax, W/2, 0.01f) && near_(ay, H/2, 0.01f), "modelo na origem: centro da tela");
        hw_project_point(&mvpr, hw_vec3(0, 0, 0), W, H, &bx, &by, &ad);
        CHECK(bx > ax + 10.0f && near_(by, ay, 0.01f), "modelo movido +X aparece à direita, mesma altura");
        hw_project_point(&mvpu, hw_vec3(0, 0, 0), W, H, &bx, &by, &ad);
        CHECK(by < ay - 10.0f && near_(bx, ax, 0.01f), "modelo movido +Y aparece acima");
        /* tamanho na tela: ponto a 1 unidade do centro do modelo, perto x longe */
        float n1, n2, f1, f2, dd;
        hw_project_point(&mvp0, hw_vec3(1, 0, 0), W, H, &n1, &dd, &dd); hw_project_point(&mvp0, hw_vec3(0, 0, 0), W, H, &n2, &dd, &dd);
        hw_project_point(&mvpf, hw_vec3(1, 0, 0), W, H, &f1, &dd, &dd); hw_project_point(&mvpf, hw_vec3(0, 0, 0), W, H, &f2, &dd, &dd);
        CHECK(fabsf(f1 - f2) < fabsf(n1 - n2), "modelo mais longe fica menor na tela (perspectiva)");
    }

    /* ---------- relógio ---------- */
    HwClock c; hw_clock_init(&c, 30);
    srand(7); double t = 0; int steps = 0;
    while (t < 10.0) { double dt = 0.004 + (rand() % 40) / 1000.0; t += dt; steps += hw_clock_advance(&c, dt); }
    CHECK(c.frame >= 295 && c.frame <= 301, "tempo real: ~300 passos em 10 s com dt irregular");
    CHECK((int)c.frame == steps, "frame == soma dos passos devolvidos");
    hw_clock_init(&c, 30);
    CHECK(hw_clock_advance(&c, 100.0) == HW_CLOCK_MAX_STEPS && c.acc_s == 0.0, "pausa longa: limita passos e descarta o atraso");
    hw_clock_init(&c, 30);
    for (int i = 0; i < 90; ++i) hw_clock_capture_step(&c);
    CHECK(hw_clock_time(&c) == 3.0, "captura: 90 quadros a 30 fps = exatamente 3.0 s");
    hw_clock_init(&c, 24);
    for (int i = 0; i < 24 * 3600; ++i) hw_clock_capture_step(&c);
    CHECK(hw_clock_time(&c) == 3600.0, "captura: 1 hora a 24 fps sem deriva");

    /* ---------- PNG ---------- */
    const uint32_t w = 300, h = 200;
    uint8_t *px = malloc((size_t)w * h * 4);
    for (uint32_t y = 0; y < h; ++y) for (uint32_t x = 0; x < w; ++x) {
        uint8_t *p = px + ((size_t)y * w + x) * 4;
        p[0] = (uint8_t)(x * 255 / (w - 1)); p[1] = (uint8_t)(y * 255 / (h - 1));
        p[2] = (uint8_t)((x ^ y) & 0xFF);    p[3] = (uint8_t)(255 - x % 200);
    }
    CHECK(hw_png_write_rgba("t_grande.png", w, h, px, 0), "PNG 300x200 gravado (várias partes zlib)");
    uint8_t tiny[16 * 9 * 4]; for (int i = 0; i < 16 * 9; ++i) { tiny[i*4] = (uint8_t)i; tiny[i*4+1] = 10; tiny[i*4+2] = 200; tiny[i*4+3] = 255; }
    CHECK(hw_png_write_rgba("t_pequeno.png", 16, 9, tiny, 0), "PNG 16x9 gravado");
    uint8_t bg[8] = {1, 2, 3, 4, 10, 20, 30, 40}; hw_png_bgra_to_rgba(bg, 2);
    CHECK(bg[0] == 3 && bg[2] == 1 && bg[4] == 30 && bg[6] == 10, "BGRA -> RGBA");
    CHECK(!hw_png_write_rgba("/nao/existe/x.png", 1, 1, tiny, 0), "caminho inválido devolve false");
    CHECK(!hw_png_write_rgba("x.png", 0, 5, tiny, 0), "largura 0 devolve false");
    free(px);

    printf("\n%s (%d falha(s))\n", fails ? "COM FALHAS" : "TUDO OK", fails);
    return fails ? 1 : 0;
}
