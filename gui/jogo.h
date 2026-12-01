#ifndef JOGO_H
#define JOGO_H

/*
 * jogo.h - a maquina de TELAS, acima da partida:
 *
 *   MENU -> ABERTURA -> PARTIDA -> FIM -> (jogar de novo) -> MENU
 *                          \-> (ESC, "Voltar ao menu?" Sim) -> MENU
 *   MENU -> (SAIR) -> fecha o jogo
 *
 * Sem raylib (o teste percorre o caminho inteiro): o main_gui.c le mouse e
 * teclado, chama as funcoes daqui e desenha a tela atual. A partida mora
 * fora (nunca copiar um PartidaGui): aqui fica so o ponteiro.
 *
 * Menu: seis campos de texto, o nome do time e os dois jogadores de cada
 * time (azul: assentos 0 e 2; vermelho: 1 e 3), ja preenchidos com os
 * padroes. Nome vazio volta ao padrao ao sair do campo e ao jogar. Os nomes
 * digitados ficam para a proxima partida (jogar de novo volta ao menu com
 * eles).
 */
#include "partida_gui.h"
#include "nomes.h"

typedef enum { JOGO_MENU, JOGO_ABERTURA, JOGO_PARTIDA, JOGO_FIM, JOGO_SAIR } TelaJogo;

/* Campos do menu, na ordem do TAB: o time azul de cima para baixo, depois
   o vermelho. */
enum {
    CAMPO_TIME_AZUL, CAMPO_ASSENTO_0, CAMPO_ASSENTO_2,
    CAMPO_TIME_VERMELHO, CAMPO_ASSENTO_1, CAMPO_ASSENTO_3,
    JOGO_CAMPOS
};

typedef struct {
    TelaJogo tela;
    float tempo;                           /* segundos na tela atual */
    char campo[JOGO_CAMPOS][NOME_TAMANHO];
    int foco;                              /* campo sendo editado, ou -1 */
    int cursor;                            /* no campo em foco, em bytes (nomes.h) */
    PartidaGui *partida;
    int partidas;                          /* quantas partidas ja comecaram */
    int perguntandoSair;                   /* painel "Voltar ao menu?" aberto (ESC): a partida para */
    /* ENTRADA PRESA: a tela acabou de mudar e o clique (ou a tecla) que a
       mudou ainda esta apertado. Nenhum botao da tela nova aceita esse
       clique: sem isto, o JOGAR DE NOVO do fim caia no JOGAR do menu, que
       fica quase no mesmo lugar. Solta quando nada esta apertado. */
    int entradaPresa;
    /* VAR aberto (por cima da partida, que fica parada, ou do fim): a
       rodada do historico que esta sendo mostrada. */
    int vendoVar;
    const tp_no *varAtual;
    /* MURAL aberto por cima do menu (a janela da caderneta): o menu
       para (nem campo, nem JOGAR) ate ela fechar. tempoMural: segundos
       desde que abriu, para a entrada. */
    int vendoMural;
    float tempoMural;
    /* "Voltar ao menu?" aberto ha tempoSaida segundos: a entrada dele (o
       jogo borrando e o quadro crescendo). */
    float tempoSaida;
} Jogo;

void jogo_iniciar(Jogo *j, PartidaGui *partida);

/* Menu */
const char *jogo_padrao_do_campo(int campo);
int jogo_assento_do_campo(int campo);      /* -1 para os nomes de time */
/* -1 = nenhum; o que saiu e arrumado. O cursor vai para o fim do campo
   novo (clicar no mesmo campo nao arruma nem move: use jogo_clicar). */
void jogo_focar(Jogo *j, int campo);
void jogo_proximo_campo(Jogo *j, int voltar);
/* Clique do mouse no campo, entre as letras: o main_gui.c mede o texto e
   diz antes de qual letra caiu (0 = antes da primeira). */
void jogo_clicar(Jogo *j, int campo, int letra);
/* Edicao na posicao do cursor: digitar, Backspace (antes) e Delete (depois). */
int jogo_digitar(Jogo *j, int codepoint);
int jogo_apagar(Jogo *j);
int jogo_apagar_frente(Jogo *j);
/* Setas (letras = -1 ou +1), Home e End. */
void jogo_mover_cursor(Jogo *j, int letras);
void jogo_cursor_inicio(Jogo *j);
void jogo_cursor_fim(Jogo *j);
/* JOGAR: arruma os nomes, entrega a partida e comeca uma nova do zero. */
void jogo_jogar(Jogo *j);
void jogo_sair(Jogo *j);
/* MURAL no menu: abre (o botao MURAL) e fecha (ESC,
   FECHAR ou clique fora). O clique que fecha fica preso (entradaPresa):
   nao vale no menu de baixo. Devolvem 1 se abriram/fecharam. */
int jogo_abrir_mural(Jogo *j);
int jogo_fechar_mural(Jogo *j);
/* Abertura (time contra time) e o resto */
void jogo_pular_abertura(Jogo *j);
void jogo_atualizar(Jogo *j, float dt);   /* anda a abertura e a partida */
/* Fim de partida: REVANCHE (os mesmos nomes, direto para a abertura e uma
   partida nova do zero) ou MENU PRINCIPAL (volta ao menu para trocar os
   nomes). */
void jogo_revanche(Jogo *j);
void jogo_menu_principal(Jogo *j);
/* Chamada todo quadro pelo main_gui: algoApertado = botao do mouse ou
   ENTER/ESPACO ainda para baixo. Com nada apertado, a entrada solta. */
void jogo_soltar_entrada(Jogo *j, int algoApertado);

/* VAR: o historico da partida, rodada por rodada, com as funcoes de
   navegacao de src/historico.h (atravessa de uma mao para a outra). Abre na
   rodada mais recente; so mostra rodadas ja guardadas (cartas ja jogadas),
   entao nao revela a mao de ninguem. Na partida, a partida para enquanto
   ele esta aberto. Devolve 0 se nao abriu (sem historico, ou fora da
   partida e do fim). */
int jogo_abrir_var(Jogo *j);
void jogo_fechar_var(Jogo *j);
int jogo_var_avancar(Jogo *j);   /* 0 na ultima rodada */
int jogo_var_voltar(Jogo *j);    /* 0 na primeira */
/* Posicao (1 = a primeira rodada da partida) e total, para "7 de 17". */
void jogo_var_posicao(const Jogo *j, int *posicao, int *total);
int jogo_aceita_entrada(const Jogo *j);
void jogo_voltar_ao_menu(Jogo *j);        /* ESC no meio da partida, "Sim" */
/* ESC na partida abre o painel "Voltar ao menu?"; enquanto ele esta aberto
   a partida nao anda (nem o tempo: nenhuma animacao corre por baixo).
   Sim volta ao menu com os nomes; Nao fecha e a partida segue de onde
   estava. */
void jogo_perguntar_saida(Jogo *j);
void jogo_responder_saida(Jogo *j, int sim);

#endif
