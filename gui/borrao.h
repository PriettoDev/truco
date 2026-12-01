#ifndef BORRAO_H
#define BORRAO_H

/*
 * borrao.h - a cena borrada da troca de jogador, sem shader.
 *
 * A cena e desenhada numa textura de 1920x1080, reduzida em tres passos
 * (1/2, 1/4, 1/8) com filtro bilinear e ampliada de volta: cada reducao
 * tira a media de 4 pixels, e o resultado e um borrao macio. Os passos
 * existem porque reduzir direto para 1/8 pularia pixels e cintilaria.
 *
 * A raylib nao aninha texturas de desenho: borrao_comecar/terminar vem
 * ANTES do tela_comecar_desenho, e o borrao_desenhar dentro dele.
 */

void borrao_iniciar(void);    /* depois do InitWindow */
void borrao_encerrar(void);

/* Tudo desenhado entre as duas vai para a cena a borrar (coordenadas
   logicas 1920x1080). */
void borrao_comecar(void);
void borrao_terminar(void);

/* A cena borrada na tela inteira, com o alfa dado (0 a 1). */
void borrao_desenhar(float alfa);

#endif
