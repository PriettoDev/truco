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
 * Tudo o que fica na mesa (leques, cartas jogadas, cracha, monte e vira)
 * esta preso ao tampo: gira junto quando a camera gira. So o rotulo "VIRA"
 * e os paineis do HUD sao da tela.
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

/* Cartas jogadas em CRUZ em volta do monte, todas a JOGADA_RAIO do centro.
   Ficam DEITADAS no tampo e orientadas para quem jogou (o "de cima" da
   face aponta para o centro): quem jogou le de pe, o parceiro de cabeca
   para baixo, os adversarios de lado. Presas a mesa: no giro da camera
   giram junto com o tampo. Sem compensacao de profundidade: de longe a
   carta fica menor, como qualquer objeto em cima da mesa (compensada, ela
   mudaria de tamanho durante o giro). A conferencia testa os 4 assentos
   com o pouso de -7 a +7: nenhuma cobre outra. */
#define JOGADA_RAIO         0.31f
#define SLOT_CARTA_JOGADA   ((Vector2){ 0.00f, JOGADA_RAIO })
#define JOGADA_ALTURA       0.002f  /* um fio acima do tampo (sombra embaixo) */
#define JOGADA_POUSO_MAX    7.0f    /* graus: angulo do pouso vai de -7 a +7 */
/* Alinhada com quem jogou (escolha de 20/11/2026 entre 90 e 65 graus para
   os adversarios): de pe para o dono e os dois adversarios simetricos. */

/* Leque dos outros: cartas um pouco em pe, viradas para o dono (o verso
   olha para o centro e continua legivel com a camera baixa). Graus de
   inclinacao a partir do tampo, girando na borda do lado do centro. Mesmo
   tamanho no mundo das outras cartas da mesa. */
#define LEQUE_INCLINACAO   40.0f
#define LEQUE_ESCALA       CARTA_PADRAO
#define LEQUE_ESPACO       (0.075f * LEQUE_ESCALA)   /* distancia entre as cartas do leque */
#define LEQUE_ABERTURA      9.0f    /* graus entre uma carta e a seguinte */

/* Monte e vira: deitados no centro, presos ao tampo e orientados para quem
   ABRE a mao (cada um dos 4 os ve de um angulo). Os dois na mesma direcao;
   a vira em cima, deslocada para a direita e para perto de quem abre, para
   o monte aparecer por baixo. O monte e levemente baguncado: cada camada
   com um desvio pequeno e algumas cartas saindo do bloco, sorteados uma vez
   por mao (fixos durante a mao, nao tremem). O destaque da vira vem do
   brilho dourado e do rotulo, mais do que do tamanho. */
#define SLOT_MONTE         ((Vector2){ 0.00f, 0.00f })
#define MONTE_ESCALA       CARTA_PADRAO
#define MONTE_CAMADAS      6
#define MONTE_ESPESSURA    0.004f   /* altura de cada camada no mundo */
#define MONTE_BAGUNCA      0.025f   /* quanto as cartas soltas saem do bloco */
#define VIRA_DESLOCAMENTO  ((Vector2){ 0.030f, 0.012f })   /* em relacao ao monte, local de quem abre */

/* Objetos soltos na mesa (objetos_mesa.c), presos ao tampo nas 4
   diagonais, entre a zona central (0,45) e os leques: angulo no tampo
   (graus, como os assentos: 45 = entre o assento 0 e o 1) e tamanho no
   mundo (largura, altura). Alternam alto e baixo em volta da mesa. Mais
   longe do centro, o da diagonal de perto a direita encostaria na coluna
   de botoes; maiores, cobririam os leques (busca no geometria_mesa.py,
   conferencia nos 4 assentos). Ordem = ordem das imagens em tema.h. */
#define OBJETOS_RAIO 0.57f
#define OBJETOS_SLOTS {                                          \
    {  45.0f, 0.075f, 0.115f },   /* copo de cerveja */          \
    { 135.0f, 0.150f, 0.070f },   /* petisqueira de amendoim */  \
    { 225.0f, 0.080f, 0.200f },   /* garrafa */                  \
    { 315.0f, 0.100f, 0.090f },   /* porta-guardanapos */        \
}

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
