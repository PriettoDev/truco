#ifndef RETRATO_H
#define RETRATO_H

/*
 * retrato.h - o rosto pequeno de cada jogador (placar, crachas, tela de
 * preparo, trofeus). O retrato e ligado ao ASSENTO (assets/retratos/
 * pN_neutro.png, N = assento + 1, 256x256 com fundo transparente); o nome
 * vem de quem joga e pode ter sido digitado.
 *
 * Sem a imagem: circulo na cor da dupla com a inicial do nome.
 */
#include "raylib.h"

/* anel: espessura do anel na cor da dupla em volta (0 = sem anel). */
void retrato_desenhar(int assento, const char *nome, Vector2 centro, float raio, float anel);

#endif
