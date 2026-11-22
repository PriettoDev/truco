#ifndef RECOLHIMENTO_H
#define RECOLHIMENTO_H

/*
 * recolhimento.h - o fim da mao na mesa (estado PARTIDA_RECOLHENDO, 1,2 s).
 *
 * A partida nao muda nada aqui e o inventario (inventario.c) diz quais
 * cartas ja sairam, quais estao no ar e quais chegaram: aqui e so a POSE
 * de cada uma no caminho (pular = a partida sair do estado). Tempos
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

/* A carta k que volta ao monte (a ordem do inventario: jogadas da mesa,
   depois os leques a partir de quem abriu) na fracao u do voo dela (0 =
   onde estava, 1 = no topo do monte). */
void recolhimento_carta(const PartidaGui *p, unsigned semente, int k, float u, CartaSolta *s);
/* FIM DE RODADA (a mao continua): a k-esima carta da rodada que acabou (a
   partir da vencedora, partida.rodadaVoltando) na fracao u: sai da pose
   em que pousou, levanta um pouco e vira de costas, e desliza para o topo
   do monte, por baixo da vira. monteAntes: cartas no monte antes da
   primeira chegar (o monte cresce uma camada a cada 3). */
void recolhimento_fim_rodada(const PartidaGui *p, int k, float u, int monteAntes, CartaSolta *s);

/* A vira voltando ao monte na fracao u; devolve 1 quando ela ja esta rente
   ao monte e deve ser desenhada entre as metades. */
int recolhimento_vira(const PartidaGui *p, float u, CartaSolta *s);
/* Quanto o monte esta aberto (0 a 1) no instante t do embaralhar. */
float recolhimento_abertura(float t);

#endif
