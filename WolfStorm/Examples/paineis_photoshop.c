/*
 * paineis_photoshop.c — prova de paineis tipo Photoshop (VulkanFoxC)
 *
 * O sonho do Anderson: paineis como os do Photoshop. Esta prova usa
 * SO o que ja existe hoje na sintaxe nova de blocos { }:
 *   - ferramentas a esquerda  (BlocoEsquerda, recolhe em hamburguer)
 *   - canvas no centro
 *   - camadas/propriedades a direita (BlocoDireita)
 *   - barra de baixo          (BlocoBaixo, menu estilo classico)
 * Tudo em vw/vh, pela lei do WolfStorm. WolfStorm declara,
 * DogHat traduz, BatGalaxy responde (toggle_sidebar,
 * toggle_sidebar_right, toggle_menu_baixo, window:close).
 *
 * Dock ligado: DOCKAREA/DOCKPANEL e dockatt(...) na sintaxe nova,
 * campo dock no Element e DogHat emitindo as chaves dock_* que o
 * Hamster le (FoxDock). O GLSL (Creator/GLSL) entra no visual.
 *
 * Compilar (da raiz do repositorio):
 *   gcc -std=c11 -Wall -Wextra -I WolfStorm -I Creator/DogHat \
 *       -I Creator/BatGalaxy WolfStorm/WolfStormTree2D.c \
 *       WolfStorm/WolfStormTranslate2D.c Creator/DogHat/DogHat.c \
 *       Creator/BatGalaxy/BatGalaxy.c \
 *       WolfStorm/Examples/paineis_photoshop.c -o paineis_photoshop
 *   ./paineis_photoshop [diretorio-de-saida]
 */
#define _POSIX_C_SOURCE 200809L

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#include "WolfStormTree2D.h"
#include "WolfStormSyntax.h"
#include "DogHat.h"
#include "BatGalaxy.h"

static int gravar(const char *dir, const char *nome, const char *texto)
{
    char caminho[512];
    FILE *fp;
    snprintf(caminho, sizeof(caminho), "%s/%s", dir, nome);
    fp = fopen(caminho, "w");
    if (fp == NULL) {
        fprintf(stderr, "[paineis] nao consegui gravar %s\n", caminho);
        return 1;
    }
    fputs(texto, fp);
    fclose(fp);
    printf("[paineis] %s gerado\n", caminho);
    return 0;
}

int main(int argc, char **argv)
{
    const char *out_dir = argc > 1 && argv[1][0] ? argv[1] : ".";
    WolfTree tree;
    DogHatResultado resultado = {0, 0, 0};
    char *frontend, *backend;
    int erro = 0;

    mkdir(out_dir, 0755);

    DIV(app) {
        styleatt(.background_color = "#111827", .color = "#f9fafb");
        tamanho(100, 100);

        HEAD(topo) {
            htmlatt(.text = "VulkanFox — paineis");
            styleatt(.background_color = "#1f2937", .color = "#f9fafb");
            posicao(0, 0);
            tamanho(100, 6);

            BUTTON(btn_fechar) {
                htmlatt(.text = "Fechar");
                styleatt(.background_color = "#ef777d", .color = "#ffffff");
                scriptatt(.onclick = "window:close");
                posicao(92, 1);
                tamanho(7, 4);
            }
        }

        DOCKAREA(area_ferramentas) {
            dockatt(.region = DOCK_LEFT, .orientation = DOCK_VERTICAL,
                    .dock_draggable = true, .dock_resizable = true);
            bloco(BLOCO_ESQUERDA); /* recolhe como hamburguer */
            styleatt(.background_color = "#1f2937", .color = "#f9fafb");
            posicao(0, 6);
            tamanho(12, 88);

            BUTTON(ferr_pincel) {
                htmlatt(.text = "Pincel");
                styleatt(.background_color = "#374151", .color = "#f9fafb");
                scriptatt(.onclick = "tool:pincel");
                posicao(1, 8);
                tamanho(10, 6);
            }
            BUTTON(ferr_borracha) {
                htmlatt(.text = "Borracha");
                styleatt(.background_color = "#374151", .color = "#f9fafb");
                scriptatt(.onclick = "tool:borracha");
                posicao(1, 16);
                tamanho(10, 6);
            }
            BUTTON(ferr_texto) {
                htmlatt(.text = "Texto");
                styleatt(.background_color = "#374151", .color = "#f9fafb");
                scriptatt(.onclick = "tool:texto");
                posicao(1, 24);
                tamanho(10, 6);
            }
        }

        CANVAS(tela) {
            htmlatt(.text = "Canvas");
            styleatt(.background_color = "#0b1220", .color = "#9ca3af");
            posicao(12, 6);
            tamanho(68, 88);
        }

        DOCKAREA(area_camadas) {
            dockatt(.region = DOCK_RIGHT, .orientation = DOCK_VERTICAL,
                    .dock_draggable = true, .dock_resizable = true);
            bloco(BLOCO_DIREITA); /* recolhe como hamburguer a direita */
            styleatt(.background_color = "#1f2937", .color = "#f9fafb");
            posicao(80, 6);
            tamanho(20, 88);

            BUTTON(camada_1) {
                htmlatt(.text = "Camada 1");
                styleatt(.background_color = "#475569", .color = "#ffffff");
                scriptatt(.onclick = "layer:1");
                posicao(81, 8);
                tamanho(18, 6);
            }
            BUTTON(camada_2) {
                htmlatt(.text = "Camada 2");
                styleatt(.background_color = "#374151", .color = "#f9fafb");
                scriptatt(.onclick = "layer:2");
                posicao(81, 16);
                tamanho(18, 6);
            }
            BUTTON(propriedades) {
                htmlatt(.text = "Propriedades");
                styleatt(.background_color = "#374151", .color = "#f9fafb");
                scriptatt(.onclick = "panel:propriedades");
                posicao(81, 24);
                tamanho(18, 6);
            }
        }

        FOOTER(rodape) {
            bloco(BLOCO_BAIXO); /* menu de baixo estilo classico */
            styleatt(.background_color = "#1f2937", .color = "#f9fafb");
            posicao(0, 94);
            tamanho(100, 6);

            BUTTON(btn_ferramentas) {
                htmlatt(.text = "Ferramentas");
                styleatt(.background_color = "#374151", .color = "#f9fafb");
                scriptatt(.onclick = "toggle_sidebar");
                posicao(1, 95);
                tamanho(14, 4);
            }
            BUTTON(btn_camadas) {
                htmlatt(.text = "Camadas");
                styleatt(.background_color = "#374151", .color = "#f9fafb");
                scriptatt(.onclick = "toggle_sidebar_right");
                posicao(16, 95);
                tamanho(14, 4);
            }
            BUTTON(btn_menu_baixo) {
                htmlatt(.text = "Menu");
                styleatt(.background_color = "#374151", .color = "#f9fafb");
                scriptatt(.onclick = "toggle_menu_baixo");
                posicao(31, 95);
                tamanho(14, 4);
            }
        }
    }
    wolf_syntax_montar(&tree);

    frontend = doghat_gerar_frontend(&tree, &resultado);
    backend = doghat_gerar_backend(&tree, &resultado);
    if (frontend == NULL || backend == NULL) {
        fprintf(stderr, "[paineis] traducao falhou\n");
        free(frontend);
        free(backend);
        wolf_tree_clear(&tree);
        return 1;
    }
    printf("[paineis] DogHat: %d elementos, %d eventos, %d violacoes vw/vh\n",
           resultado.elementos_traduzidos, resultado.eventos_gerados,
           resultado.violacoes_vw_vh);

    /* A prova: os tres blocos e as acoes que o Hamster le. */
    assert(resultado.violacoes_vw_vh == 0);
    assert(strstr(frontend, "bloco=BlocoEsquerda") != NULL);
    assert(strstr(frontend, "bloco=BlocoDireita") != NULL);
    assert(strstr(frontend, "bloco=BlocoBaixo") != NULL);
    assert(strstr(frontend, "engine_action=toggle_sidebar\n") != NULL);
    assert(strstr(frontend, "engine_action=toggle_sidebar_right") != NULL);
    assert(strstr(frontend, "engine_action=toggle_menu_baixo") != NULL);
    assert(strstr(frontend, "engine_action=window:close") != NULL);
    assert(strstr(frontend, "tag=dockarea") != NULL);
    assert(strstr(frontend, "dock_region=left") != NULL);
    assert(strstr(frontend, "dock_region=right") != NULL);
    assert(strstr(frontend, "dock_accepts_panels=true") != NULL);

    erro |= gravar(out_dir, "FrontEnd_Vulkan.txt", frontend);
    erro |= gravar(out_dir, "FrontEnd_Wayland.txt",
                   "# Handlers de eventos dos paineis\n"
                   "btn_fechar=window:close\n"
                   "btn_ferramentas=toggle_sidebar\n"
                   "btn_camadas=toggle_sidebar_right\n"
                   "btn_menu_baixo=toggle_menu_baixo\n");
    erro |= gravar(out_dir, "BatGalaxyGerado.h", backend);

    free(frontend);
    free(backend);
    wolf_tree_clear(&tree);
    printf("[paineis] prova passou\n");
    return erro;
}
