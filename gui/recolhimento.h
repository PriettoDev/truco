#ifndef RECOLHIMENTO_H
#define RECOLHIMENTO_H

/*
 * recolhimento.h - o fim da mao na mesa (estado PARTIDA_RECOLHENDO, 1,2 s).
 *
 * A partida nao muda nada aqui: e so o que a mesa mostra em cada instante,
 * a partir do tempo do estado (pular = a partida sair do estado). Tempos
 * em anima.h (ANIMA_RECOLHER*, ANIMA_EMBARALHAR*):
 *
 *   as cartas voltam ao monte UMA DEPOIS DA OUTRA, cada uma um objeto so
 *   (sai exatamente da pose em que esta e chega exatamente no topo do
 *   monte): primeiro as jogadas da mesa (viram de costas no ar), depois as
 *   que sobraram nos leques, a partir de quem abriu, sempre a de cima; o
 *   caminho e um arco que sai rapido e chega freando, girando ate a direcao
 *   do monte; o monte cresce;
 *   a vira levanta, vira de costas e entra no MEIO do monte (desenhada
 *   entre as duas metades);
 *   o monte embaralha: as duas metades vao para os lados e voltam, e o
 *   monte fica do tamanho do baralho inteiro (a distribuicao seguinte
 *   comeca dali).
 * Nenhuma face de carta de mao aparece: as dos leques voltam de costas.
 */
#include "partida_gui.h"
#include "cartas_mesa.h"

#define RECOLHER_MAX_SOLTAS 16

/* Monta a mesa do instante t: leques que esvaziam, jogadas que ainda nao
   sairam (em jogadas, que precisa de TOTAL_CARTAS), monte, vira e as
   cartas no ar (em soltas). */
void recolhimento_montar(const PartidaGui *p, float t, MesaTela *m, CartaJogadaTela jogadas[],
                         CartaSolta soltas[RECOLHER_MAX_SOLTAS]);

/* Para a conferencia: quantas cartas voltam (sem a vira) e a carta k na
   fracao u do voo dela (0 = onde estava, 1 = no topo do monte). */
int recolhimento_quantas(const PartidaGui *p);
void recolhimento_carta(const PartidaGui *p, unsigned semente, int k, float u, CartaSolta *s);

#endif
