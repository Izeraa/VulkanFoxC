/*
 * wolf.c — EXEMPLO da Screen 0 do VulkanFox (VulkanFoxC)
 *
 * Este arquivo e o exemplo padrao da primeira tela. Ele mostra o
 * caminho inteiro do projeto:
 *   WolfStorm declara -> DogHat traduz -> BatGalaxy responde.
 *
 * A tela: sidebar da esquerda (BlocoEsquerda) que, em tela
 * estreita/em pe, recolhe como hamburguer; botao para a Screen 1
 * (configuracao) e botao de fechar. Tudo em vw/vh, pela lei do
 * WolfStorm: sem isso nao ha responsividade.
 *
 * Para trocar o arquivo main da Screen 0, edite screen0.txt ou
 * use VULKANFOX_SCREEN0=<arquivo.c>. O wolf.c antigo, nas sintaxes
 * Uva/Banana, esta preservado em WolfStorm/antigos/wolf.c.
 *
 * Compilar manualmente (da raiz do repositorio):
 *   gcc -std=c11 -Wall -Wextra -I. wolf.c -o wolf_gen -lm
 *   ./wolf_gen [diretorio-de-saida]
 *
 * Gera no diretorio de saida:
 *   FrontEnd_Vulkan.txt   blocos [ELEMENT_i] que o Hamster le
 *   FrontEnd_Wayland.txt  handlers de eventos da tela
 *   BatGalaxyGerado.h     tabela de eventos id -> acao
 */
#define _POSIX_C_SOURCE 200809L

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <errno.h>

/* Telefone de cada parte; quem conhece os caminhos e o Build. */
#include "WolfStorm/WolfStormTree2D.h"
#include "WolfStorm/WolfStormTranslate2D.h"
#include "Creator/DogHat/DogHat.h"
#include "Creator/BatGalaxy/BatGalaxy.h"

/* Implementacoes incluidas: o build compila um .c so. */
#include "WolfStorm/WolfStormTree2D.c"
#include "WolfStorm/WolfStormTranslate2D.c"
#include "Creator/DogHat/DogHat.c"
#include "Creator/BatGalaxy/BatGalaxy.c"

static Element el(ElementTag tag, const char *id, const char *texto,
                  float x_vw, float y_vh, float w_vw, float h_vh,
                  const char *cor_fundo, const char *cor_texto)
{
    Element e = element_new(tag, id);
    e.core.html.text = texto;
    e.core.style.background_color = cor_fundo;
    e.core.style.color = cor_texto;
    e.base.x = length_vw(x_vw);
    e.base.y = length_vh(y_vh);
    e.base.width = length_vw(w_vw);
    e.base.height = length_vh(h_vh);
    return e;
}

static int wolf_gravar(const char *dir, const char *nome, const char *texto)
{
    char caminho[512];
    FILE *fp;
    snprintf(caminho, sizeof(caminho), "%s/%s", dir, nome);
    fp = fopen(caminho, "w");
    if (fp == NULL) {
        fprintf(stderr, "[wolf] nao consegui gravar %s\n", caminho);
        return 1;
    }
    fputs(texto, fp);
    fclose(fp);
    printf("[wolf] %s gerado\n", caminho);
    return 0;
}

int main(int argc, char **argv)
{
    const char *out_dir = argc > 1 && argv[1][0] ? argv[1] : "Lib_Wolf/Output";
    WolfTree tree;
    DogHatResultado resultado = {0, 0, 0};
    Element hamburguer, sidebar, btn_config, btn_fechar;
    char *frontend, *backend;
    int erro = 0;

    mkdir(out_dir, 0755);

    /* ---- WolfStorm declara a Screen 0 ---- */
    wolf_tree_init(&tree);
    wolf_tree_set_root(&tree, el(ELEMENT_DIV, "app", "", 0, 0, 100, 100,
                                 "#111827", "#f9fafb"));

    hamburguer = el(ELEMENT_BUTTON, "hamburguer", "=", 1, 1, 10, 6,
                    "#374151", "#f9fafb");
    hamburguer.core.script.onclick = "toggle_sidebar";
    wolf_tree_add_child(&tree, "app", hamburguer);

    sidebar = el(ELEMENT_NAV, "sidebar", "", 0, 0, 18, 100,
                 "#1f2937", "#f9fafb");
    sidebar.bloco = BLOCO_ESQUERDA; /* vira hamburguer na esquerda */
    wolf_tree_add_child(&tree, "app", sidebar);

    btn_config = el(ELEMENT_BUTTON, "btn_config", "Configuracoes",
                    1, 10, 16, 6, "#475569", "#ffffff");
    btn_config.core.script.onclick = "screen:1"; /* Screen 1: configuracao */
    wolf_tree_add_child(&tree, "sidebar", btn_config);

    btn_fechar = el(ELEMENT_BUTTON, "btn_fechar", "Fechar",
                    1, 18, 16, 6, "#ef777d", "#ffffff");
    btn_fechar.core.script.onclick = "window:close";
    wolf_tree_add_child(&tree, "sidebar", btn_fechar);

    wolf_tree_add_child(&tree, "app",
                        el(ELEMENT_DIV, "conteudo", "Bem-vindo ao VulkanFox",
                           20, 10, 78, 80, "#111827", "#f9fafb"));

    /* ---- DogHat traduz ---- */
    frontend = doghat_gerar_frontend(&tree, &resultado);
    backend = doghat_gerar_backend(&tree, &resultado);
    if (frontend == NULL || backend == NULL) {
        fprintf(stderr, "[wolf] traducao falhou\n");
        free(frontend);
        free(backend);
        wolf_tree_clear(&tree);
        return 1;
    }
    printf("[wolf] DogHat: %d elementos, %d eventos, %d violacoes vw/vh\n",
           resultado.elementos_traduzidos, resultado.eventos_gerados,
           resultado.violacoes_vw_vh);

    erro |= wolf_gravar(out_dir, "FrontEnd_Vulkan.txt", frontend);
    erro |= wolf_gravar(out_dir, "FrontEnd_Wayland.txt",
                   "# Handlers de eventos da Screen 0 (exemplo wolf.c)\n"
                   "hamburguer=toggle_sidebar\n"
                   "btn_config=screen:1\n"
                   "btn_fechar=window:close\n");
    erro |= wolf_gravar(out_dir, "BatGalaxyGerado.h", backend);

    free(frontend);
    free(backend);
    wolf_tree_clear(&tree);
    return erro;
}
