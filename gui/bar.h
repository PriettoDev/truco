#ifndef BAR_H
#define BAR_H

/*
 * bar.h - o BAR atras das telas cheias (menu e fim de partida): o fundo
 * menu/fundo.png (2112x1188, com 10% de folga) andando devagar, ate 80% da
 * folga, e por cima, em codigo, a luz da lampada oscilando, a poeira no ar
 * e (no menu) o neon de copo de chope que falha de vez em quando. Sem o
 * arquivo, uma parede de tabuas com prateleiras de garrafas desenhada uma
 * vez numa textura. alfa para entrar por cima da mesa (fim). NADA DE
 * CIGARRO.
 */
#include "raylib.h"

/* Gera o fundo provisorio (uma textura de desenho) ANTES de qualquer tela:
   gerado no meio de um desenho, ele encerraria a textura em que a tela
   estava sendo desenhada. Chamar depois do recursos_carregar. */
void bar_iniciar(void);
void bar_desenhar(float t, float alfa, int comNeon);

#endif
