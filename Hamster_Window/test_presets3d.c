#define HAMSTER_PRESETS3D_IMPLEMENTATION
#include "Hamster_Presets3D.h"
#include <math.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

const char *other_scene_pipeline(void);
static int fails = 0;
#define CHECK(cond, msg) do { if (!(cond)) { printf("FALHOU: %s\n", msg); fails++; } else printf("ok: %s\n", msg); } while (0)

int main(void) {
    /* ---- árvore ---- */
    int problems = hw_p3d_tree_validate(stdout);
    CHECK(problems == 0, "árvore de presets válida (0 problemas)");
    printf("\n"); hw_p3d_tree_print(stdout); printf("\n");

    /* ---- busca ---- */
    CHECK(hw_p3d_find_scene("anime_16x9") != NULL, "acha cena existente");
    CHECK(hw_p3d_find_scene("nao_existe") == NULL, "cena inexistente -> NULL");
    CHECK(hw_p3d_find_pipeline(NULL) == NULL, "nome NULL -> NULL");
    CHECK(hw_p3d_find_look("anime3") && hw_p3d_find_look("anime3")->bands == 3, "look anime3 tem 3 faixas");
    CHECK(hw_p3d_find_sun("estudio") && hw_p3d_find_sun("estudio")->size > 0.0f, "sun 'estudio' é sol pequeno");
    CHECK(hw_p3d_find_sun("meio_dia") && hw_p3d_find_sun("meio_dia")->size == 0.0f, "sun 'meio_dia' é direcional");
    CHECK(strcmp(other_scene_pipeline(), "toon") == 0, "2º arquivo (só declarações) linka e resolve a cena");

    /* ---- todas as cenas resolvem ---- */
    size_t ns; const HwP3DScene *sc = hw_p3d_scenes(&ns); int all = 1;
    for (size_t i = 0; i < ns; ++i) { HwP3DResolved r; if (!hw_p3d_scene_resolve(&sc[i], &r)) all = 0; }
    CHECK(all && ns >= 5, "todas as cenas resolvem todas as referências");

    /* ---- referências quebradas ---- */
    HwP3DScene bad = { "ruim", "preview_720", "camera_fantasma", "meio_dia", "anime3", "toon" };
    HwP3DResolved rb;
    CHECK(!hw_p3d_scene_resolve(&bad, &rb) && rb.camera == NULL && rb.output != NULL, "cena com referência quebrada é rejeitada");
    CHECK(!hw_p3d_scene_resolve(NULL, &rb), "cena NULL é rejeitada");

    /* ---- checks das folhas (valores ruins) ---- */
    char err[160];
    HwP3DOutput o = { "o", 1920, 1080, 0 };           CHECK(!hw_p3d_output_check(&o, err, sizeof err), "output fps 0 rejeitado");
    o = (HwP3DOutput){ "o", 8, 1080, 30 };            CHECK(!hw_p3d_output_check(&o, err, sizeof err), "output largura 8 rejeitada");
    o = (HwP3DOutput){ "", 1920, 1080, 30 };          CHECK(!hw_p3d_output_check(&o, err, sizeof err), "output sem nome rejeitado");
    HwP3DCamera c = *hw_p3d_find_camera("frente");    c.cam.zfar = c.cam.znear;
    CHECK(!hw_p3d_camera_check(&c, err, sizeof err), "camera com zfar == znear rejeitada");
    c = *hw_p3d_find_camera("frente"); c.cam.fovy = 3.5f;
    CHECK(!hw_p3d_camera_check(&c, err, sizeof err), "camera com fov > 3.0 rejeitada");
    c = *hw_p3d_find_camera("frente"); c.margin = 0.5f;
    CHECK(!hw_p3d_camera_check(&c, err, sizeof err), "camera com margin < 1 rejeitada");
    HwP3DSun s = *hw_p3d_find_sun("meio_dia"); s.direction = hw_vec3(0, 0, 0);
    CHECK(!hw_p3d_sun_check(&s, err, sizeof err), "sol com direção nula rejeitado");
    HwP3DLook l = *hw_p3d_find_look("anime3"); l.bands = 0;
    CHECK(!hw_p3d_look_check(&l, err, sizeof err), "toon com 0 faixas rejeitado");
    l = *hw_p3d_find_look("anime3"); l.outline_px = 99.0f;
    CHECK(!hw_p3d_look_check(&l, err, sizeof err), "contorno de 99 px rejeitado");
    HwP3DPipeline p = *hw_p3d_find_pipeline("toon"); p.depth_test = false;
    CHECK(!hw_p3d_pipeline_check(&p, err, sizeof err), "depth_write sem depth_test rejeitado");
    CHECK(hw_p3d_pipeline_check(hw_p3d_find_pipeline("outline"), err, sizeof err) && hw_p3d_find_pipeline("outline")->cull == HW_P3D_CULL_FRONT,
          "pipeline 'outline' válido e com cull de frente");

    /* ---- caminho dos shaders ---- */
    char path[128];
    CHECK(hw_p3d_spv_path("/app/Libraries/FrontEnd/shaders/presets", "toon.frag.spv", path, sizeof path)
          && strcmp(path, "/app/Libraries/FrontEnd/shaders/presets/toon.frag.spv") == 0, "caminho do .spv montado");
    CHECK(!hw_p3d_spv_path("/app", "toon.frag.spv", path, 8), "caminho que não cabe no buffer -> false");

    /* ---- enquadramento: nenhum canto do modelo sai da tela ---- */
    struct { HwVec3 mn, mx; } boxes[] = {
        { {-1, -1, -1}, {1, 1, 1} },
        { { 2,  0, -3}, {4, 6, 1} },       /* fora da origem, alto e fino */
        { {-0.2f, 0, -0.2f}, {0.2f, 1.8f, 0.2f} },   /* "boneco" em pé */
    };
    size_t nc; const HwP3DCamera *cams = hw_p3d_cameras(&nc);
    size_t no; const HwP3DOutput *outs = hw_p3d_outputs(&no);
    int outside = 0, total = 0, depth_bad = 0;
    for (size_t b = 0; b < sizeof boxes / sizeof boxes[0]; ++b)
    for (size_t ci = 0; ci < nc; ++ci)
    for (size_t oi = 0; oi < no; ++oi) {
        HwP3DResolved r; memset(&r, 0, sizeof r);
        r.camera = &cams[ci]; r.output = &outs[oi];
        HwCamera cam; hw_p3d_build_camera(&r, boxes[b].mn, boxes[b].mx, &cam);
        float W = (float)outs[oi].width, H = (float)outs[oi].height, asp = hw_p3d_output_aspect(&outs[oi]);
        HwMat4 vp; hw_camera_view_proj(&cam, asp, &vp);
        HwVec3 c0 = hw_vec3((boxes[b].mn.x + boxes[b].mx.x) / 2, (boxes[b].mn.y + boxes[b].mx.y) / 2, (boxes[b].mn.z + boxes[b].mx.z) / 2);
        for (int k = 0; k < 6; ++k) {        /* 6 giros diferentes do modelo em volta do seu centro */
            HwMat4 R = hw_mat4_mul(hw_mat4_rotate_y(0.9f * (float)k), hw_mat4_rotate_x(0.5f * (float)k));
            HwMat4 M = hw_mat4_mul(hw_mat4_translate(c0), hw_mat4_mul(R, hw_mat4_translate(hw_vec3_scale(c0, -1.0f))));
            HwMat4 mvp = hw_mat4_mul(vp, M);
            for (int m = 0; m < 8; ++m) {
                HwVec3 q = hw_vec3((m & 1) ? boxes[b].mx.x : boxes[b].mn.x, (m & 2) ? boxes[b].mx.y : boxes[b].mn.y, (m & 4) ? boxes[b].mx.z : boxes[b].mn.z);
                float sx, sy, d; total++;
                if (!hw_project_point(&mvp, q, W, H, &sx, &sy, &d) || sx < 0 || sx > W || sy < 0 || sy > H) outside++;
                else if (!(d > 0.0f && d < 1.0f)) depth_bad++;
            }
        }
    }
    printf("  (%d cantos testados: caixas x câmeras x saídas x giros)\n", total);
    CHECK(outside == 0, "enquadramento: nenhum canto fora da tela (16:9, 9:16, 4K; perspectiva e ortho)");
    CHECK(depth_bad == 0, "enquadramento: profundidade sempre dentro de (0,1)");

    /* o modelo ocupa bem a tela (não fica minúsculo): esfera ≈ 1/margin da altura/largura menor */
    {
        HwP3DResolved r; hw_p3d_scene_resolve(hw_p3d_find_scene("anime_16x9"), &r);
        HwCamera cam; hw_p3d_build_camera(&r, hw_vec3(-1, -1, -1), hw_vec3(1, 1, 1), &cam);
        HwMat4 vp; hw_camera_view_proj(&cam, hw_p3d_output_aspect(r.output), &vp);
        float x0 = 0, y0 = 0, d = 0;
        hw_project_point(&vp, hw_vec3(0, 0, 0), 1920, 1080, &x0, &y0, &d);
        CHECK(fabsf(x0 - 960) < 0.5f && fabsf(y0 - 540) < 0.5f, "modelo centralizado na tela");
        CHECK(cam.distance > 2.0f && cam.distance < 20.0f, "distância calculada é razoável para um cubo de lado 2");
    }

    printf("\n%s (%d falha(s))\n", fails ? "COM FALHAS" : "TUDO OK", fails);
    return fails ? 1 : 0;
}
