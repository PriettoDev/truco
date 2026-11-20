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
 * A camera e a de quem esta sentado: logo acima e atras da cabeca, olhando
 * para a frente e para baixo. So gira em volta do centro (giro em graus =
 * angulo do assento de quem ve). Tudo que e desenhado na mesa sai de um slot
 * e desta projecao.
 *
 * CONGELADO: a arte do fundo (assets/fundo/mesa_boteco.png) e pintada sobre
 * esta camera. Mudar CAMERA_* ou MESA_RAIO obriga a refazer o fundo e o
 * gabarito (make -C gui gabarito).
 *
 * Dois tipos de slot:
 *  - do ASSENTO (leque, carta jogada, cracha): presos a mesa; giram junto
 *    quando a camera gira;
 *  - da CAMERA (vira e monte, no centro): presos a quem ve, sempre no
 *    mesmo lugar da tela.
 * Coordenadas locais (x, z): x para a direita de quem esta no lugar, z para
 * fora da mesa, na direcao dele. Em 3D, y e a altura acima do tampo.
 */
#include "raylib.h"

#define MESA_RAIO 1.0f

/* Camera de quem esta sentado. Na tela 1920x1080: borda de longe em y 234,
   centro da mesa em y 505, laterais em x 27 e 1893 (cortando de leve), a
   borda de perto bem abaixo da tela, atras da mao. */
#define CAMERA_DISTANCIA   1.20f   /* do centro, no chao: atras da borda (1,06) */
#define CAMERA_ALTURA      0.65f
#define CAMERA_INCLINACAO 30.0f    /* graus abaixo do horizonte */
#define CAMERA_FOV        46.0f    /* graus, na vertical */

/* Zona central: so vira, monte, cartas jogadas, efeitos e anuncios. */
#define ZONA_CENTRAL_RAIO 0.45f

/* Slots locais do assento (o dono olhando para o centro). */
#define SLOT_LEQUE         ((Vector2){ 0.00f, 0.74f })
#define SLOT_CRACHA        ((Vector2){ 0.32f, 0.86f })

/* Cartas jogadas: em volta da vira, todas no mesmo raio, cada uma do lado
   de quem jogou. Raio compacto para a carta de perto e a de longe ficarem
   parecidas em tamanho, mas sem nenhuma cobrir a vira (a conferencia testa
   os 4 assentos com o pouso nos dois extremos). */
#define JOGADA_RAIO        0.33f
#define SLOT_CARTA_JOGADA  ((Vector2){ 0.00f, JOGADA_RAIO })
#define JOGADA_ESCALA      0.84f   /* em relacao a CARTA_MUNDO_* */
#define JOGADA_POUSO_MAX   7.0f    /* graus: angulo do pouso vai de -7 a +7 */

/* Leque dos outros: cartas um pouco em pe, viradas para o dono (o verso
   olha para o centro e continua legivel com a camera baixa). Graus de
   inclinacao a partir do tampo, girando na borda do lado do centro. Menores
   que as do centro: quem chama a atencao e a vira e as jogadas. */
#define LEQUE_INCLINACAO   40.0f
#define LEQUE_ESCALA       0.82f
#define LEQUE_ESPACO       (0.075f * LEQUE_ESCALA)   /* distancia entre as cartas do leque */
#define LEQUE_ABERTURA      9.0f    /* graus entre uma carta e a seguinte */

/* Vira: a carta mais importante da mao, presa a camera no centro da mesa
   (z local um pouco para perto, porque ela sobe para longe ao ficar em pe).
   Levemente em pe e virada para quem ve, 30% maior que as jogadas. */
#define SLOT_VIRA          ((Vector2){ 0.00f, 0.04f })
#define VIRA_ESCALA        (1.30f * JOGADA_ESCALA)
#define VIRA_INCLINACAO     8.0f

/* Monte: pequeno, ao lado da vira, na diagonal do fundo a esquerda (entre a
   carta jogada da frente e a da esquerda), sem disputar atencao. */
#define SLOT_MONTE         ((Vector2){ -0.27f, -0.28f })
#define MONTE_ESCALA       0.62f

/* Tamanho da carta no mundo (proporcao 2:3, como na tela). */
#define CARTA_MUNDO_LARGURA 0.17f
#define CARTA_MUNDO_ALTURA  0.255f

/* Angulo (graus) do assento s em volta do eixo Y. */
float layout_angulo_do_assento(int assento);

/* Ponto do mundo para um slot local de um assento / da camera. */
Vector3 layout_ponto_do_assento(int assento, Vector2 local);
Vector3 layout_ponto_da_camera(float giro, Vector2 local);

/* Mesma coisa com altura: local.x, local.y (altura), local.z. */
Vector3 layout_local_para_mundo(float angulo, Vector3 local);

/* Projeta um ponto do mundo na tela logica (1920x1080) com a camera girada
   em giro graus. *profundidade (opcional) recebe a distancia ate a camera:
   serve para ordenar do fundo para a frente. */
Vector2 layout_projetar(Vector3 ponto, float giro, float *profundidade);

/* Quantos pixels da tela mede 1 unidade do mundo naquele ponto (aprox.). */
float layout_escala_em(Vector3 ponto, float giro);

/* Retangulo da tela que contem o circulo da zona central. */
Rectangle layout_area_zona_central(float giro);

/* Contorno da zona central na tela (64 pontos), para testes exatos: o
   retangulo acima tem cantos vazios onde a elipse nao chega. */
#define ZONA_PONTOS 64
void layout_contorno_zona_central(float giro, Vector2 saida[ZONA_PONTOS]);

#endif
