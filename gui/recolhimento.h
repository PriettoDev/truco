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
 *   as cartas voltam ao monte UMA DEPOIS DA OUTRA (uma a cada 0,08 s, voo
 *   de 0,35 s), cada uma um objeto so (sai exatamente da pose em que esta
 *   e chega exatamente no topo do monte, por baixo da vira): primeiro as
 *   da ultima rodada (viram de costas no ar), depois as que sobraram nos
 *   leques, a partir de quem abriu, sempre a de cima; o caminho e um arco
 *   que sai rapido e chega freando, com altura e lado sorteados pela mao;
 *   o monte cresce;
 *   por ultimo a vira levanta, vira de costas e entra no MEIO do monte
 *   (desenhada entre as duas metades); o monte tem 40;
 *   EMBARALHAR (1,3 s): cortar (as metades lado a lado), cascata (inclinam
 *   uma para a outra e as cartas caem intercaladas no meio) e bater (um
 *   pulinho e assenta). A distribuicao seguinte comeca dessa pilha.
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
/* Segundos desde o comeco do embaralhar (-1 antes dele): cortar, cascata
   e bater (ANIMA_EMBARALHAR_*), desenhados pelo monte (cartas_mesa.c). */
float recolhimento_embaralhar(const PartidaGui *p);

#endif
