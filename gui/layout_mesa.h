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
#define SLOT_LEQUE         ((Vector2){ 0.00f, 0.78f })   /* centro da carta do meio do leque */
#define SLOT_CRACHA        ((Vector2){ 0.32f, 0.86f })

/* TAMANHO PADRAO das cartas da mesa (em relacao a CARTA_MUNDO_*): monte,
   vira, leques e cartas jogadas usam EXATAMENTE o mesmo no mundo (escolha
   de 21/11/2026); o destaque da vira e so o brilho e a pulsada. A mao de
   quem joga (2D) continua a maior de todas. */
#define CARTA_PADRAO        0.81f   /* 138 px de largura no centro da mesa */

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

/* Leque dos outros: DEITADO no tampo, de costas para cima, aberto como na
   mao (as cartas giram em volta de um pivo do lado do dono e as pontas
   apontam para o centro), na mesma geometria das cartas jogadas e dos
   objetos. Assim um objeto mais perto da camera cobre o leque de verdade,
   pela ordem das camadas. Raio do slot (0,78): de 0,72 a 0,86 nenhum leque
   toca a zona, os objetos, o HUD nem a mao nos 4 assentos (abaixo encosta
   na garrafa, acima sai da tela; busca no geometria_mesa.py). */
#define LEQUE_ABERTURA     15.0f    /* graus entre uma carta e a seguinte */
#define LEQUE_BRACO        0.075f   /* do pivo ao centro de cada carta */

/* Monte e vira: deitados no centro, presos ao tampo e orientados para quem
   ABRE a mao (cada um os ve de um angulo). Os dois na mesma direcao; a vira
   em cima, deslocada para a direita e para perto de quem abre, para o
   monte aparecer por baixo. O monte e uma pilha quase alinhada, com um
   degrau pequeno e regular por camada (mostra a espessura), desvio
   sorteado pequeno e uma so carta levemente fora do bloco, sorteados uma
   vez por mao (fixos durante a mao, nao tremem). A altura acompanha
   quantas cartas restam. */
#define SLOT_MONTE         ((Vector2){ 0.00f, 0.00f })
#define MONTE_CARTAS_POR_CAMADA 3.0f
#define MONTE_CAMADAS      9        /* o monte da mao, com as 27 cartas que sobram */
#define MONTE_CAMADAS_MAX  13       /* o baralho inteiro (40), antes de dar as cartas */
#define MONTE_MAIS_ALTO    35       /* cartas no monte com a vira em cima: 27 + duas rodadas */
#define MONTE_ESPESSURA    0.003f   /* altura de cada camada no mundo */
#define MONTE_DEGRAU       0.0012f  /* degrau regular de uma camada para a outra (mundo, por eixo) */
#define MONTE_DESVIO_CM    0.3f     /* desvio sorteado de cada camada: no maximo 0,3 cm... */
#define MONTE_DESVIO_GRAUS 1.5f     /* ...e 1,5 grau */
#define MONTE_SOLTA_CM     0.5f     /* a unica carta fora do bloco */
#define MONTE_SOLTA_GRAUS  3.0f
#define VIRA_DESLOCAMENTO  ((Vector2){ 0.030f, 0.012f })   /* em relacao ao monte, local de quem abre */

/* Objetos soltos na mesa (objetos_mesa.c), presos ao tampo perto das 4
   diagonais, entre a zona central (0,45) e os leques: angulo no tampo
   (graus, como os assentos: 45 = entre o assento 0 e o 1), raio, e tamanho
   REAL em centimetros (largura ou diametro, fundo, altura), convertido pela
   carta: a carta da mesa e uma carta de baralho de 6,3 cm (MUNDO_CM).
   Lugares da busca no geometria_mesa.py (regra: nada na zona, na mao, nos
   botoes, no placar, nas cartas mais fortes nem fora da tela; ate 30% de
   uma carta de leque, com a ponta de cada carta a vista). A petisqueira
   sai 16 graus da diagonal para nao encostar nos botoes. Os 4 sao
   redondos. Ordem = ordem das
   imagens opcionais em tema.h. */
#define MUNDO_CM (CARTA_MUNDO_LARGURA * CARTA_PADRAO / 6.3f)   /* 1 cm em unidades do mundo */
/* Escala unica dos quatro (escolha de 21/11/2026): a proporcao ENTRE eles
   continua real. A maior que passa na conferencia e 0,69 (gargalo: a
   garrafa toca a zona central; petisqueira 0,73, copo 1,05); 0,60 deixa
   folga. Os lugares abaixo sao os da busca para 0,69 (um objeto menor no
   mesmo ponto cabe dentro do maior). */
#define OBJETOS_ESCALA 0.60f
#define OBJETOS_SLOTS {                                                             \
    {  45.0f, 0.57f,  6.5f,  6.5f,  9.0f },   /* copo americano (boca x altura) */  \
    { 119.0f, 0.62f, 14.0f, 14.0f,  5.0f },   /* petisqueira de amendoim */         \
    { 225.0f, 0.55f,  7.5f,  7.5f, 29.0f },   /* garrafa de 600 ml */               \
    { 315.0f, 0.57f, 12.0f, 12.0f,  2.0f },   /* pratinho de limao */               \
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

/* Eixos da camera girada: olho, direcao do olhar, direita e cima (os
   mesmos da projecao acima). */
void layout_eixos_da_camera(float giro, Vector3 *olho, Vector3 *frente, Vector3 *direita, Vector3 *cima);

/* O contrario da projecao: o ponto do mundo a 'profundidade' do olho (na
   direcao do olhar) que cai no ponto 'tela'. E um metro de mundo por
   pixel nessa profundidade: layout_mundo_por_pixel. Servem para por em 3D
   uma carta que esta desenhada na tela (a da mao, no comeco do voo). */
Vector3 layout_desprojetar(Vector2 tela, float profundidade, float giro);
float layout_mundo_por_pixel(float profundidade);

/* Quantos pixels da tela mede 1 unidade do mundo naquele ponto (aprox.). */
float layout_escala_em(Vector3 ponto, float giro);

/* Retangulo da tela que contem o circulo da zona central. */
Rectangle layout_area_zona_central(float giro);

/* Contorno da zona central na tela (64 pontos), para testes exatos: o
   retangulo acima tem cantos vazios onde a elipse nao chega. */
#define ZONA_PONTOS 64
void layout_contorno_zona_central(float giro, Vector2 saida[ZONA_PONTOS]);

#endif
