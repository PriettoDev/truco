#ifndef FUNDO_MESA_H
#define FUNDO_MESA_H

/*
 * fundo_mesa.h - o fundo do jogo: a mesa do boteco vista pela camera
 * virtual (layout_mesa.h).
 *
 * Com assets/fundo/mesa_boteco.png (1920x1080), desenha a imagem parada.
 * Sem ela, desenha em codigo: mesa redonda de madeira (a elipse e a
 * projecao do circulo do tampo pela mesma camera das cartas), luz quente no
 * centro e cantos escuros. O nome fundo_mesa evita confusao com src/mesa.h.
 */

/* giro: angulo da camera em graus (o do assento de quem ve). */
void fundo_mesa_desenhar(float giro);

#endif
