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
} EstatisticasPartida;

void estatisticas_calcular(const tp_listad *historico, EstatisticasPartida *e);

#endif
