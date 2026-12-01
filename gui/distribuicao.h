#ifndef DISTRIBUICAO_H
#define DISTRIBUICAO_H

/*
 * distribuicao.h - a mao nova chegando na mesa (estado PARTIDA_DISTRIBUINDO).
 *
 * A partida ja deu as cartas (partida_gui.c) e o inventario (inventario.c)
 * diz, em cada instante, quais cartas ja sairam do monte, quais estao no
 * ar e quais ja pousaram; aqui e so a POSE de uma carta no caminho. Nada
 * de relogio proprio: pular a animacao (um clique) e so a partida sair do
 * estado. Os tempos ficam em anima.h (ANIMA_DIST_*):
 *
 *   uma carta de cada vez, a cada 0,22 s (+-0,03 sorteado), no maximo 2
 *   no ar: sai do topo do monte de costas, levanta um pouco, sai rapido e
 *   chega freando, deslizando os ultimos centimetros no tampo ate parar,
 *   girando no proprio plano ate a orientacao do dono. 3 voltas de 4 a
 *   partir de quem abre; os leques crescem carta a carta, levemente
 *   desalinhados (o desalinho fica a mao inteira); o monte baixa;
 *   0,30 s depois da ultima, a vira: levanta, vira mostrando a face e
 *   pousa no monte (0,90 s), com o estouro no toque (main_gui.c).
 * Tudo que varia (intervalo, arco, ponto de pouso, giro) sai do numero da
 * mao: a mesma mao repete o mesmo caminho, e nenhuma carta faz o caminho
 * de outra. Nenhuma face de carta de mao aparece.
 */
#include "partida_gui.h"
#include "cartas_mesa.h"

/* A vira assenta aqui: o estouro (main_gui.c) e o painel das cartas mais
   fortes dependem disso. */
#define DIST_VIRA_POUSA ANIMA_DIST_VIRA_POUSA

/* A k-esima carta dada (0 a 11) na fracao u do voo dela (0 = no topo do
   monte, 1 = no lugar dela no leque). */
void distribuicao_carta(const PartidaGui *p, int k, float u, CartaSolta *s);
/* A vira na fracao u do caminho do monte ate o lugar dela. */
void distribuicao_vira(const PartidaGui *p, float u, CartaSolta *s);

#endif
