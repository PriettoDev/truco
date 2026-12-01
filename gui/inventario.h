#ifndef INVENTARIO_H
#define INVENTARIO_H

/*
 * inventario.h - onde esta cada uma das 40 cartas, em todo quadro.
 *
 * REGRA GERAL (21/11/2026): o baralho tem 40 cartas e cada uma esta sempre
 * em exatamente um lugar: monte, leque, mao (no alto ou no caminho), mesa
 * (jogada), vira, ou em movimento entre dois lugares. Nenhuma carta
 * aparece nem desaparece.
 *
 * Sem raylib (o teste usa): sai so do estado da partida e do tempo dele.
 * Cada lugar e montado pela identidade da carta, de onde ela de fato esta
 * (o monte e o que sobrou no Baralho mais as cartas ja recolhidas), e nao
 * "o que falta para 40": assim o teste acusa carta repetida e carta
 * sumida. A tela (cena.c) desenha a mesa a partir daqui, e a conferencia
 * confere que a mesa desenhada bate com o inventario.
 */
#include "partida_gui.h"

#define INVENTARIO_CARTAS 40

typedef enum { LUGAR_MONTE, LUGAR_LEQUE, LUGAR_MAO, LUGAR_MESA, LUGAR_VIRA, LUGAR_MOVENDO, LUGARES } Lugar;

/* De onde para onde vai uma carta em movimento. */
typedef enum {
    TRAJETO_NENHUM,
    TRAJETO_DISTRIBUIR,    /* do monte ao leque (distribuicao) */
    TRAJETO_VIRA_SAI,      /* do monte ao lugar da vira (distribuicao) */
    TRAJETO_VOO,           /* da mao a mesa (carta jogada) */
    TRAJETO_FIM_RODADA,    /* da mesa ao monte, por baixo da vira (fim de rodada) */
    TRAJETO_RECOLHER,      /* da mesa ou do leque ao monte (fim da mao) */
    TRAJETO_VIRA_VOLTA     /* do lugar da vira ao monte (fim da mao) */
} Trajeto;

typedef struct {
    Carta carta;
    Lugar lugar;
    int assento;       /* LEQUE, MAO, MESA: de quem; MOVENDO: de quem era ou para quem vai */
    int indice;        /* LEQUE e MAO: posicao na mao; MESA: indice em naMesa (-1 = fora dela,
                          uma carta da rodada que acabou ainda na mesa) */
    Trajeto trajeto;   /* MOVENDO */
    int ordem;         /* MOVENDO: a k-esima carta do trajeto (a pose sai dai) */
    float u;           /* MOVENDO: fracao do caminho, de 0 a 1 */
} CartaNoLugar;

typedef struct {
    CartaNoLugar cartas[INVENTARIO_CARTAS + 16];   /* folga: um erro aparece como "mais de 40" */
    int qtd;
} Inventario;

void inventario_montar(const PartidaGui *p, Inventario *inv);

/* Confere a regra: exatamente 40 cartas, as 40 diferentes. Devolve 1 se
   esta certo; senao escreve o primeiro problema em erro. */
int inventario_conferir(const Inventario *inv, char *erro, int tamanho);

/* Quantas cartas num lugar (assento -1 = de todos). */
int inventario_contar(const Inventario *inv, Lugar lugar, int assento);

/* Dono da mao que esta fora do leque (subindo, no alto ou baixando), ou
   -1: as cartas dele estao em LUGAR_MAO e o leque dele nao aparece. */
int inventario_dono_da_mao(const PartidaGui *p);

/* Distribuicao: quando a k-esima carta (0 a 11) sai do monte. Variacao
   sorteada pela mao (semente), no maximo ANIMA_DIST_NO_AR no ar. */
float inventario_saida_distribuicao(unsigned semente, int k);

/* Fim de rodada: quando a k-esima (a partir da vencedora) sai, e quantas
   ja chegaram ao monte agora. */
float inventario_saida_fim_rodada(int k);
int inventario_fim_rodada_chegaram(const PartidaGui *p);

/* Fim da mao: quantas cartas voltam ao monte (sem a vira), quando a
   k-esima sai, quando a vira sai, quando o embaralhar comeca e quanto o
   estado RECOLHENDO dura. */
int inventario_quantas_recolher(const PartidaGui *p);
float inventario_saida_recolher(int k);
float inventario_recolher_vira_inicio(const PartidaGui *p);
float inventario_recolher_embaralhar_inicio(const PartidaGui *p);
float inventario_tempo_recolher(const PartidaGui *p);

/* Quem abriu a MAO (mesa.inicioDaRodada, nome enganoso): monte e vira
   ficam virados para ele a mao inteira. mao.jogador_abre NAO serve: o
   modulo muda para quem venceu cada rodada. */
int inventario_quem_abriu(const PartidaGui *p);

/* Numero que sorteia a mesa da mao (desalinho dos leques, monte, pouso):
   o numero da mao, que no fim da mao ainda e o da que acabou. */
unsigned inventario_semente(const PartidaGui *p);

#endif
