#ifndef CRACHAS_H
#define CRACHAS_H

/*
 * crachas.h - a etiqueta com o nome de cada jogador perto do leque dele, na
 * cor do time. E da tela (sempre de frente, como o rotulo VIRA), mas o
 * lugar e do leque: logo acima dele na tela, a partir do leque projetado
 * pela camera, entao o cracha acompanha o leque quando a mesa gira. O de quem esta perto da
 * camera (a mao dele e a de baixo) some aos poucos no giro.
 *
 * Os nomes tem ate 14 letras: a fonte diminui para caber em
 * CRACHA_LARGURA_MAX, e a conferencia testa esse tamanho maximo contra as
 * cartas, os objetos, o centro e o HUD.
 */
#include "raylib.h"

#define CRACHA_LARGURA_MAX 236.0f   /* ja com o retrato pequeno a esquerda do nome */
#define CRACHA_ALTURA       46.0f

/* Retangulo do cracha do assento com a camera em 'giro' (graus). nome NULL:
   o tamanho maximo (conferencia). alfa (pode ser NULL): 0 para o assento
   perto da camera, 1 para os outros tres. */
Rectangle crachas_area(int assento, float giro, const char *nome, float *alfa);

void crachas_desenhar(float giro, const char *const nomes[4]);

#endif
