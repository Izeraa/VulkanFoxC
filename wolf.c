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
#include "WolfStorm/WolfStormSyntax.h"
#include "WolfStorm/WolfStormTranslate2D.h"
#include "Creator/DogHat/DogHat.h"
#include "Creator/BatGalaxy/BatGalaxy.h"

/* Implementacoes incluidas: o build compila um .c so. */
#include "WolfStorm/WolfStormTree2D.c"
#include "WolfStorm/WolfStormTranslate2D.c"
#include "Creator/DogHat/DogHat.c"
#include "Creator/BatGalaxy/BatGalaxy.c"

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
    char *frontend, *backend;
    int erro = 0;

    mkdir(out_dir, 0755);

    /* ---- WolfStorm declara a Screen 0, em blocos { } ---- */
    DIV(app) {
        styleatt(.background_color = "#111827", .color = "#f9fafb");
        tamanho(100, 100);

        BUTTON(hamburguer) {
            htmlatt(.text = "=");
            styleatt(.background_color = "#374151", .color = "#f9fafb");
            scriptatt(.onclick = "toggle_sidebar");
            posicao(1, 1);
            tamanho(10, 6);
        }

        NAV(sidebar) {
            bloco(BLOCO_ESQUERDA); /* vira hamburguer na esquerda */
            styleatt(.background_color = "#1f2937", .color = "#f9fafb");
            tamanho(18, 100);

            BUTTON(btn_config) {
                htmlatt(.text = "Configuracoes");
                styleatt(.background_color = "#475569", .color = "#ffffff");
                scriptatt(.onclick = "screen:1"); /* Screen 1: configuracao */
                posicao(1, 10);
                tamanho(16, 6);
            }

            BUTTON(btn_fechar) {
                htmlatt(.text = "Fechar");
                styleatt(.background_color = "#ef777d", .color = "#ffffff");
                scriptatt(.onclick = "window:close");
                posicao(1, 18);
                tamanho(16, 6);
            }
        }

        DIV(conteudo) {
            htmlatt(.text = "Bem-vindo ao VulkanFox");
            styleatt(.background_color = "#111827", .color = "#f9fafb");
            posicao(20, 10);
            tamanho(78, 80);
        }
    }
    wolf_syntax_montar(&tree);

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
