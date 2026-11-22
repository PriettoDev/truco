#ifndef RETRATO_H
#define RETRATO_H

/*
 * retrato.h - o rosto pequeno de cada jogador (placar, crachas, tela de
 * preparo, trofeus). O retrato e ligado ao ASSENTO (assets/retratos/
 * pN_neutro.png, N = assento + 1, 256x256 com fundo transparente); o nome
 * vem de quem joga e pode ter sido digitado.
 *
 * Sem a imagem: circulo na cor da dupla com as duas primeiras letras do
 * nome e o numero do jogador (1 a 4) num circulo pequeno no canto.
 */
#include "raylib.h"

/* anel: espessura do anel na cor da dupla em volta (0 = sem anel). */
void retrato_desenhar(int assento, const char *nome, Vector2 centro, float raio, float anel);

/* O mesmo com transparencia (0 a 1), para as telas que entram aos poucos. */
void retrato_desenhar_ex(int assento, const char *nome, Vector2 centro, float raio, float anel, float alfa);

#endif
