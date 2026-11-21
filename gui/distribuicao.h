#ifndef DISTRIBUICAO_H
#define DISTRIBUICAO_H

/*
 * distribuicao.h - a mao nova chegando na mesa (estado PARTIDA_DISTRIBUINDO).
 *
 * A partida ja deu as cartas (partida_gui.c): aqui e so o que a mesa mostra
 * em cada instante dos 2,2 s, a partir do tempo do estado. Nada de
 * relogio proprio: pular a animacao (um clique) e so a partida sair do
 * estado.
 *
 *   0,05 s .. 1,50 s  as 12 cartas saem do topo do monte, de costas, uma a
 *                     cada 0,10 s, em 3 voltas de 4 a partir de quem abre, e
 *                     voam 0,35 s em arco ate o leque deitado de cada um (os
 *                     leques crescem carta a carta; o monte baixa);
 *   1,55 s .. 2,05 s  a vira: a carta de cima do monte levanta, gira
 *                     mostrando a face e pousa deslocada no monte;
 *   2,05 s            a vira assenta: estouro e brilho (main_gui.c).
 * Nenhuma face de carta de mao aparece: os leques ficam de costas.
 */
#include "partida_gui.h"
#include "cartas_mesa.h"

#define DIST_PRIMEIRA      0.05f   /* a primeira carta sai */
#define DIST_INTERVALO     0.10f   /* entre uma carta e a seguinte */
#define DIST_VOO           0.35f
#define DIST_ARCO          0.10f   /* altura do arco no meio do voo (mundo) */
#define DIST_VIRA_INICIO   1.55f
#define DIST_VIRA_DURACAO  0.50f
#define DIST_VIRA_POUSA    (DIST_VIRA_INICIO + DIST_VIRA_DURACAO)
#define DIST_VIRA_ALTURA   0.09f   /* quanto a vira sobe para girar */

#define DIST_MAX_SOLTAS 16

/* Monta a mesa do instante t (segundos desde o comeco da distribuicao):
   quantas cartas cada leque ja tem, o tamanho do monte, se a vira ja esta
   no lugar e as cartas no ar (em soltas, que precisa de DIST_MAX_SOLTAS). */
void distribuicao_montar(const PartidaGui *p, float t, MesaTela *m, CartaSolta soltas[DIST_MAX_SOLTAS]);

#endif
