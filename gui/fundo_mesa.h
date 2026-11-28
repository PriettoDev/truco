#ifndef FUNDO_MESA_H
#define FUNDO_MESA_H

/*
 * fundo_mesa.h - o fundo do jogo: a mesa do boteco vista pela camera
 * virtual (layout_mesa.h).
 *
 * Duas camadas, porque so uma delas gira com a troca de jogador:
 *  - o TAMPO, uma textura vista de cima (assets/fundo/tampo_mesa.png,
 *    quadrada, de 2048 a 4096 px, o disco ocupando o quadrado), projetada pela
 *    camera: gira junto com ela. Sem o arquivo, o tampo de madeira e
 *    desenhado em codigo numa textura igual, uma vez so;
 *  - o AMBIENTE em volta (assets/fundo/ambiente.png, 1920x1080, ou um
 *    degrade escuro), parado e simetrico. A lateral da mesa e a sombra no
 *    chao sao simetricas em volta do centro e ficam em codigo.
 * O nome fundo_mesa evita confusao com src/mesa.h.
 */

#define FUNDO_TAMPO_LADO 2048   /* px; 2048 px = 2,12 unidades do mundo */

/* Depois do recursos_carregar (usa o tampo_mesa.png, se houver) e antes do
   primeiro quadro. */
void fundo_mesa_iniciar(void);
void fundo_mesa_encerrar(void);

/* O ambiente de cada assento (fundo/ambiente_N.png, opcional; sem ele,
   ambiente.png). de e para sao assentos e mistura (0 a 1) quanto do
   "para" ja aparece por cima do "de". Quem nunca chama (gabarito,
   capturas) ve o ambiente do assento mais perto do giro. */
void fundo_mesa_definir_ambiente(int de, int para, float mistura);

/* giro: angulo da camera em graus (o do assento de quem ve). */
void fundo_mesa_desenhar(float giro);

#endif
