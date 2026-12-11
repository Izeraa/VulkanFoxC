/*
 * BatGalaxy — backend do WolfStorm (VulkanFoxC)
 *
 * Espelha o contrato do VulkanFoxRUST:
 *   - o elemento do front-end carrega a acao como texto
 *     (ex.: onclick = "toggle_sidebar");
 *   - o BatGalaxy guarda a tabela de eventos da tela
 *     (id do elemento -> nome da acao);
 *   - o runtime pergunta a acao de um elemento e despacha a resposta.
 *
 * No Rust, essa tabela e gerada em
 * Output/2D/Screen/<n>/BackEnd/BatGalaxy.rs e compilada para
 * BatGalaxy.bin, carregado em tempo de execucao com os simbolos
 * batgalaxy_start, batgalaxy_action_for, batgalaxy_stop e
 * batgalaxy_abi_version. Aqui em C, os mesmos nomes e o mesmo
 * contrato, sem biblioteca dinamica obrigatoria: a tabela gerada
 * (screen/backend/) e incluida e registrada com batgalaxy_start.
 *
 * Acoes internas ja prontas (iguais as do HamsterInput do Rust):
 *   "toggle_sidebar"    abre/fecha a sidebar (hamburguer esquerda)
 *   "toggle_sidebar_right" abre/fecha a sidebar da direita
 *   "toggle_menu_baixo" menu de baixo estilo Xubuntu/Windows antigo
 *   "toggle_dropdown"   abre/fecha o dropdown
 *   "layer:<nome>"      troca a camada atual
 *   "screen:<nome>"     troca a tela atual (SPA)
 *   "window:close"      pede o fechamento da janela
 * Qualquer outra acao e devolvida como "nao tratada" para a
 * aplicacao decidir o que fazer (logica propria do programador).
 */

#ifndef BATGALAXY_H
#define BATGALAXY_H

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

/*
 * Tamanhos padrao dos blocos responsivos (decisao do Anderson):
 * hamburguer aberto ocupa 30% da tela — largura de 30vw, altura
 * cheia de 100vh. Vale para BlocoEsquerda e BlocoDireita.
 * O menu de baixo estilo Windows/Xubuntu ainda nao tem tamanho
 * decidido; a proposta registrada e largura de ate 30vw e altura
 * de ate 60vh, abrindo para cima a partir da barra de baixo.
 */
#define BATGALAXY_HAMBURGUER_ABERTO_VW 30.0f
#define BATGALAXY_HAMBURGUER_ABERTO_VH 100.0f
#define BATGALAXY_MENU_BAIXO_LARGURA_VW 30.0f /* proposta, a decidir */
#define BATGALAXY_MENU_BAIXO_ALTURA_MAX_VH 60.0f /* proposta, a decidir */

/* Uma linha da tabela de eventos gerada para uma tela. */
typedef struct {
    const char *element_id; /* id do elemento no WolfStorm */
    const char *action;     /* nome da acao, ex.: "toggle_sidebar" */
} BatGalaxyEvent;

/* Estado minimo das respostas internas do front-end. */
typedef struct {
    int sidebar_open;          /* 1 = sidebar esquerda aberta */
    int sidebar_right_open;    /* 1 = sidebar direita aberta */
    int menu_baixo_open;       /* 1 = menu de baixo aberto */
    int dropdown_open;         /* 1 = dropdown aberto */
    const char *current_layer; /* camada atual ("layer:<nome>") */
    const char *current_screen;/* tela atual ("screen:<nome>") */
    int should_close;          /* 1 = janela deve fechar */
} BatGalaxyState;

/* Breakpoint padrao: abaixo dele, bloco vira hamburguer/menu. */
#define BATGALAXY_BREAKPOINT_PX 720.0f

/*
 * Decide se um bloco responsivo esta recolhido (hamburguer/menu de
 * baixo) para o tamanho/proporcao da tela: recolhe em tela
 * estreita (largura < breakpoint) ou em pe (altura > largura,
 * celular em pe). Retorna 1 recolhido, 0 aberto como sidebar/menu.
 */
int batgalaxy_bloco_recolhido(float largura_px, float altura_px);

/* Versao do contrato (ABI). Espelha batgalaxy_abi_version do Rust. */
int batgalaxy_abi_version(void);

/*
 * Registra a tabela de eventos da tela atual.
 * A tabela nao e copiada: ela deve viver enquanto estiver registrada
 * (normalmente e uma tabela estatica gerada em screen/backend/).
 */
void batgalaxy_start(const BatGalaxyEvent *events, size_t count);

/* Esquece a tabela registrada. */
void batgalaxy_stop(void);

/*
 * Devolve a acao registrada para o elemento, ou NULL se o elemento
 * nao tiver acao. Espelha batgalaxy_action_for do Rust.
 */
const char *batgalaxy_action_for(const char *element_id);

/*
 * Executa a resposta interna de uma acao sobre o estado.
 * Retorna 1 se a acao era interna e foi tratada, 0 se e uma acao
 * propria da aplicacao (quem chamou decide o que fazer).
 */
int batgalaxy_dispatch(BatGalaxyState *state, const char *action);

/*
 * Atalho do fluxo de clique: descobre a acao do elemento na tabela
 * registrada e despacha a resposta interna.
 * Retorna 1 se tratou, 0 se o elemento nao tem acao ou se a acao e
 * propria da aplicacao (nesse caso, *action_out recebe a acao).
 */
int batgalaxy_click(BatGalaxyState *state, const char *element_id,
                    const char **action_out);

#ifdef __cplusplus
}
#endif

#endif /* BATGALAXY_H */
