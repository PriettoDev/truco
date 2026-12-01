#ifndef OBJETOS_MESA_H
#define OBJETOS_MESA_H

/*
 * objetos_mesa.h - os objetos soltos em cima da mesa (copo, petisqueira,
 * garrafa, pratinho de limao): dao vida ao boteco sem atrapalhar o jogo.
 *
 * Cada um esta preso ao tampo num slot de layout_mesa.h (nas diagonais,
 * entre a zona central e os leques), com o tamanho real em cm vezes
 * OBJETOS_ESCALA. Sao SOLIDOS feitos em codigo e projetados ponto a ponto
 * pela camera: cada um e visto do angulo do proprio slot, inclusive durante
 * o giro. Luz de uma lampada em cima do centro da mesa, degrade de
 * cilindro, um brilho e sombra de contato encostada na base.
 *
 * Camadas (main_gui.c): as sombras vao com o que esta deitado no tampo;
 * os corpos vem depois de todas as cartas deitadas, do mais longe para o
 * mais perto. Uma imagem em assets/objetos/ (tema.h) e OPCIONAL: se
 * existir, e desenhada num quadrilatero que segue o eixo projetado do
 * objeto (inclina com a perspectiva), mas nao gira como o solido.
 */
#include "raylib.h"

#define OBJETOS_QTD 4
#define OBJETO_GARRAFA 2   /* na ordem de OBJETOS_SLOTS (a conferencia trata a ponta dela) */

/* Camada (b), antes das cartas deitadas: as sombras no tampo. */
void objetos_mesa_desenhar_sombras(float giro);

/* Camada (c), depois de todas as cartas deitadas: os objetos em pe. */
void objetos_mesa_desenhar(float giro);

/* Silhueta do objeto i na tela: a casca convexa dos aneis que o contem
   (devolve quantos pontos). Serve para a conferencia medir quanto ele
   cobre de uma carta de leque. */
#define OBJETOS_CONTORNO_MAX 64
int objetos_mesa_contorno(int i, float giro, Vector2 saida[OBJETOS_CONTORNO_MAX]);

/* Vista de REFERENCIA (gabarito): o objeto i sozinho, sem sombra, visto
   'elevacao' graus acima do horizonte do lado do centro da mesa (luz de
   cima e da frente), sem perspectiva, com o ponto mais baixo na borda de
   baixo do destino e a altura do destino inteira; centrado na largura. A
   proporcao (largura / altura) serve para dimensionar o destino. */
#define OBJETOS_ELEVACAO_REFERENCIA 29.0f
float objetos_mesa_proporcao_referencia(int i, float elevacao);
void objetos_mesa_desenhar_referencia(int i, Rectangle destino, float elevacao);

/* Retangulo na tela do objeto i (0 a OBJETOS_QTD-1), para a conferencia. */
Rectangle objetos_mesa_area(int i, float giro);
const char *objetos_mesa_nome(int i);

/* Onde o objeto i encosta no tampo e o raio dele (unidades do mundo): o
   lugar dele no molde do gabarito. */
void objetos_mesa_pegada(int i, Vector3 *centro, float *raio);

#endif
