#ifndef ESTATISTICAS_H
#define ESTATISTICAS_H

/*
 * estatisticas.h - numeros da partida para a tela de fim, calculados SO a
 * partir do historico (o VAR, src/historico.h), que e o registro oficial
 * da partida: a mao mais cara e quantas vezes cada jogador correu do truco.
 * Sem raylib (o teste confere contra o que foi jogado).
 */
#include "historico.h"

typedef struct {
    /* a mao mais cara: a que valeu mais pontos para quem levou (empate: a
       primeira); valor 0 se nenhuma mao foi levada */
    int valor;
    int numeroMao;
    int dupla;          /* quem levou, dupla interna 0/1 */
    int corridas[4];    /* por assento: quantas vezes correu do truco */
    /* por assento: quantos pedidos ele respondeu (aceitou, correu ou
       aumentou), para a taxa "correu 2 de 3" */
    int respondeu[4];
    int pedidos;        /* pedidos na partida (truco, seis e doze, aumentos inclusive) */

    /* Frente a frente na tela de fim, por time (dupla interna 0/1). */
    int maosGanhas[2];     /* maos levadas (a empatada nao conta para ninguem) */
    int pedidosTime[2];    /* pedidos feitos pelos dois jogadores do time */
    int corridasTime[2];   /* corridas do time ...                          */
    int respondeuTime[2];  /* pedidos que o time respondeu (a tela mostra so as corridas) */
    int maiorMao[2];       /* o maior valor de uma mao levada (0 = nenhuma) */
} EstatisticasPartida;

void estatisticas_calcular(const tp_listad *historico, EstatisticasPartida *e);

/* O texto da linha CORRERAM DO TRUCO: so o numero de vezes ("2"), sem o
   "de N" (o teste confere). */
void estatisticas_texto_corridas(int corridas, char *saida, int tamanho);

#endif
