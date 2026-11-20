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
 * CONGELADO: a arte do fundo (assets/fundo/tampo_mesa.png e ambiente.png)
 * e o gabarito sao feitos sobre esta camera. Mudar CAMERA_* ou MESA_RAIO
 * obriga a refazer o fundo e o gabarito (make -C gui gabarito).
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

/* TAMANHO PADRAO das cartas da mesa (em relacao a CARTA_MUNDO_*): monte,
   leques e cartas jogadas usam o mesmo; a vira e so sutilmente maior. A
   mao de quem joga (2D) continua a maior de todas. */
#define CARTA_PADRAO        0.81f   /* 138 px de largura no centro da mesa */
#define VIRA_ESCALA         (1.08f * CARTA_PADRAO)

/* Cartas jogadas em CRUZ em volta da vira: a de quem ve embaixo, a do
   parceiro em cima, as dos adversarios a esquerda e a direita, todas a
   JOGADA_RAIO do centro (espelho perfeito entre esquerda e direita). Em pe
   e viradas para quem ve, como a vira, mas quase deitadas (5 graus): mais
   em pe, a coluna do meio (parceiro, vira, quem ve) nao cabe entre o
   leque da frente e a mao com o tamanho padrao (escolha de 20/11/2026,
   entre 3 opcoes comparadas no jogo). A conferencia testa os 4 assentos
   com o pouso de -7 a +7: nenhuma cobre outra. */
#define JOGADA_RAIO         0.31f
#define SLOT_CARTA_JOGADA   ((Vector2){ 0.00f, JOGADA_RAIO })
#define JOGADA_INCLINACAO   5.0f    /* graus a partir do tampo */
#define JOGADA_POUSO_MAX    7.0f    /* graus: angulo do pouso vai de -7 a +7 */
/* Compensacao de profundidade: cada jogada e desenhada no mundo na
   proporcao (profundidade / profundidade do centro), entao as 4 aparecem
   do mesmo tamanho na tela (o tamanho padrao medido no centro). */

/* Leque dos outros: cartas um pouco em pe, viradas para o dono (o verso
   olha para o centro e continua legivel com a camera baixa). Graus de
   inclinacao a partir do tampo, girando na borda do lado do centro. Mesmo
   tamanho no mundo das outras cartas da mesa. */
#define LEQUE_INCLINACAO   40.0f
#define LEQUE_ESCALA       CARTA_PADRAO
#define LEQUE_ESPACO       (0.075f * LEQUE_ESCALA)   /* distancia entre as cartas do leque */
#define LEQUE_ABERTURA      9.0f    /* graus entre uma carta e a seguinte */

/* Vira: presa a camera no centro, em pe e virada para quem ve, com a
   mesma inclinacao das jogadas. O destaque vem do brilho dourado, do
   rotulo e do lugar no meio, mais do que do tamanho. */
#define SLOT_VIRA          ((Vector2){ 0.00f, 0.04f })   /* um pouco para perto: equilibra a cruz */
#define VIRA_INCLINACAO    JOGADA_INCLINACAO

/* Monte: deitado e ATRAVESSADO embaixo da vira (como no truco de verdade),
   com as pontas aparecendo por igual dos dois lados. Nos eixos da cruz nao
   cabe (atras da vira fica a carta do parceiro) e numa diagonal quebraria
   a simetria. Mesmo tamanho das outras cartas. */
#define SLOT_MONTE         SLOT_VIRA
#define MONTE_GIRO         90.0f
#define MONTE_ESCALA       CARTA_PADRAO
#define MONTE_CAMADAS      4
#define MONTE_ESPESSURA    0.004f   /* altura de cada camada no mundo */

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
