#ifndef LAYOUT_MESA_H
#define LAYOUT_MESA_H

/*
 * layout_mesa.h - camera virtual e posicoes fixas ("slots") da mesa.
 *
 * O mundo da mesa: o tampo e o plano Y = 0, com o centro na origem e raio
 * MESA_RAIO. O assento s fica no angulo s * 90 graus em volta do eixo Y:
 * 0 em +Z (perto da camera de quem esta no 0), 1 em +X, 2 em -Z, 3 em -X.
 * E o sentido anti-horario do CLAUDE.md: vista do assento A, o A+1 fica a
 * direita, o A+2 na frente e o A+3 a esquerda.
 *
 * A camera fica parada em altura, distancia e inclinacao; so gira em volta
 * do centro (giro em graus = angulo do assento de quem ve). Tudo que e
 * desenhado na mesa sai de um slot e desta projecao: trocar a camera ou um
 * slot muda o jogo inteiro de uma vez.
 *
 * Dois tipos de slot:
 *  - do ASSENTO (leque, carta jogada, cracha): presos a mesa; giram junto
 *    quando a camera gira;
 *  - da CAMERA (monte e vira): presos a quem ve, sempre no mesmo lugar da
 *    tela, para a arte do fundo poder contar com eles.
 * Coordenadas locais (x, z): x para a direita de quem esta no lugar, z para
 * fora da mesa, na direcao dele.
 */
#include "raylib.h"

#define MESA_RAIO 1.0f

/* Camera, calibrada para lembrar a referencia: mesa vista de cima em angulo
   (uns 50 graus), ocupando quase a tela toda, com a beirada de perto
   escondida atras da mao de quem joga. */
#define CAMERA_DISTANCIA  1.75f    /* do centro, no chao */
#define CAMERA_ALTURA     2.10f
#define CAMERA_ALVO_Z     0.10f    /* alvo um pouco para o lado de quem ve */
#define CAMERA_FOV        44.0f    /* graus, na vertical */

/* Slots locais do assento (o dono olhando para o centro). */
#define SLOT_LEQUE         ((Vector2){ 0.00f, 0.74f })
#define SLOT_CARTA_JOGADA  ((Vector2){ 0.00f, 0.30f })
#define SLOT_CRACHA        ((Vector2){ 0.34f, 0.80f })

/* Slots presos a camera (x, z de quem ve). Na diagonal de cima a direita,
   livre entre o leque da frente e o da direita. */
#define SLOT_MONTE ((Vector2){ 0.46f, -0.44f })
#define SLOT_VIRA  ((Vector2){ 0.30f, -0.58f })

/* Tamanho da carta no mundo (proporcao 2:3, como na tela). */
#define CARTA_MUNDO_LARGURA 0.17f
#define CARTA_MUNDO_ALTURA  0.255f

/* Angulo (graus) do assento s em volta do eixo Y. */
float layout_angulo_do_assento(int assento);

/* Ponto do mundo para um slot local de um assento / da camera. */
Vector3 layout_ponto_do_assento(int assento, Vector2 local);
Vector3 layout_ponto_da_camera(float giro, Vector2 local);

/* Projeta um ponto do mundo na tela logica (1920x1080) com a camera girada
   em giro graus. *profundidade (opcional) recebe a distancia ate a camera:
   serve para ordenar e para saber quanto algo diminui ao longe. */
Vector2 layout_projetar(Vector3 ponto, float giro, float *profundidade);

/* Quantos pixels da tela mede 1 unidade do mundo naquele ponto (aprox.). */
float layout_escala_em(Vector3 ponto, float giro);

#endif
