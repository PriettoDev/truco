#ifndef RETRATO_H
#define RETRATO_H

/*
 * retrato.h - o rosto pequeno de cada jogador (menu, crachas, ordem da
 * rodada, VEZ DE, fichas do pedido e do VAR, VAR, abertura, MURAL). O
 * retrato e da CADEIRA, nao do nome (assets/retratos/pN.png, N = assento +
 * 1, 512x512 com fundo transparente, os rostos alinhados pelos olhos e
 * pelo queixo: gui/ferramentas/retratos.py); o nome vem de quem joga e
 * pode ter sido digitado, e trocar o nome nao troca o rosto.
 *
 * A arte e um busto cortado na base e nas laterais: SEMPRE desenhada
 * recortada num circulo (com o anel na cor do time em volta quando ha
 * anel), nunca solta. Sem a imagem: circulo na cor da dupla com as duas
 * primeiras letras do nome.
 */
#include "raylib.h"

/* anel: espessura do anel na cor da dupla em volta (0 = sem anel). */
void retrato_desenhar(int assento, const char *nome, Vector2 centro, float raio, float anel);

/* O mesmo com transparencia (0 a 1), para as telas que entram aos poucos. */
void retrato_desenhar_ex(int assento, const char *nome, Vector2 centro, float raio, float anel, float alfa);

/* So o icone: o disco na cor dada com as duas primeiras letras do nome,
   sem arte (a tabela do MURAL: freguês fora da mesa em cor neutra). */
void retrato_iniciais(const char *nome, Vector2 centro, float raio, Color cor, float alfa);

/* O AVATAR de corpo do assento (abertura/avatar_pN.png, 512x768, fundo
   transparente; os pes na borda de baixo do retangulo). Sem a imagem: uma
   silhueta com a camisa na cor do time. Usado na tela de VERSUS e no fim. */
void avatar_desenhar(int assento, Rectangle r, float alfa);

#endif
