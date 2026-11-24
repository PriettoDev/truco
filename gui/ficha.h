#ifndef FICHA_H
#define FICHA_H

/*
 * ficha.h - a FICHA de um lance de aposta: retrato pequeno de quem agiu e
 * a palavra (TRUCO, SEIS, DOZE, ACEITOU, CORREU), numa pilula com a borda
 * na cor do time. A mesma peca na linha do tempo do VAR e no alto da tela
 * de VEZ DE quando alguem responde a um pedido: quem ve uma reconhece a
 * outra.
 */
#include "raylib.h"

typedef enum { FICHA_PEDIDO, FICHA_ACEITOU, FICHA_CORREU } TipoFicha;

#define FICHA_ALTURA 60.0f
#define FICHA_LETRA  30.0f

float ficha_largura(const char *palavra);
/* x = a borda esquerda, cy = o meio da altura. */
void ficha_desenhar(int assento, const char *nome, const char *palavra, TipoFicha tipo, float x, float cy, float alfa);

#endif
