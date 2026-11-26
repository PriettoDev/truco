#ifndef RETRATO_H
#define RETRATO_H

/*
 * retrato.h - o rosto pequeno de cada jogador (placar, crachas, tela de
 * preparo, trofeus). O retrato e ligado ao ASSENTO (assets/retratos/
 * pN.png, N = assento + 1, 256x256 com fundo transparente); o nome
 * vem de quem joga e pode ter sido digitado.
 *
 * Sem a imagem: circulo na cor da dupla com as duas primeiras letras do
 * nome.
 */
#include "raylib.h"

/* anel: espessura do anel na cor da dupla em volta (0 = sem anel). */
void retrato_desenhar(int assento, const char *nome, Vector2 centro, float raio, float anel);

/* O mesmo com transparencia (0 a 1), para as telas que entram aos poucos. */
void retrato_desenhar_ex(int assento, const char *nome, Vector2 centro, float raio, float anel, float alfa);

/* So o icone: o disco na cor dada com as duas primeiras letras do nome,
   sem arte (a tabela do HISTORICO: freguês fora da mesa em cor neutra). */
void retrato_iniciais(const char *nome, Vector2 centro, float raio, Color cor, float alfa);

/* O AVATAR de corpo do assento (abertura/avatar_pN.png, 512x768, fundo
   transparente; os pes na borda de baixo do retangulo). Sem a imagem: uma
   silhueta com a camisa na cor do time. Usado na tela de VERSUS e no fim. */
void avatar_desenhar(int assento, Rectangle r, float alfa);

#endif
