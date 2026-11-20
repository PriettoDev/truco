#ifndef DESENHO_CARTAS_H
#define DESENHO_CARTAS_H

/*
 * desenho_cartas.h - cartas em 2D: faces, verso, a mao de quem joga e o voo
 * da mao ate a mesa.
 *
 * As faces sao desenhadas em codigo (so o verso pode ser imagem): sao 40
 * cartas que mudam so no valor e no naipe, e o texto vem de valor_texto/
 * naipe_texto do modulo carta, entao a tela nunca diverge da regra. As
 * cartas que ficam NA MESA (leques, monte, vira, jogadas) sao desenhadas em
 * perspectiva por cartas_mesa.c, a partir de um atlas feito com estas mesmas
 * funcoes. O arquivo se chama desenho_cartas para nao confundir com
 * src/carta.h.
 */
#include "raylib.h"
#include "carta.h"

#define DESENHO_CARTA_PROPORCAO 1.5f   /* altura = 1,5 x largura (baralho comum) */

/* Mao do jogador: centralizada embaixo e inteira na tela, com margem de
   20 px embaixo (o indice do canto de baixo tem que aparecer). Topo em 826:
   levantada (790) a carta ainda nao entra na zona central da mesa (acaba
   em y 785), entao nao cobre a vira nem as cartas jogadas. */
#define DESENHO_MAO_LARGURA_CARTA 156.0f   /* altura 234: 826 + 234 = 1060 */
#define DESENHO_MAO_ESPACO        180.0f   /* distancia entre os centros */
#define DESENHO_MAO_TOPO          826.0f
#define DESENHO_MAO_ELEVACAO       36.0f   /* quanto a carta sobe com o mouse */
#define DESENHO_MAO_SUAVIDADE      14.0f   /* maior = chega mais rapido */

/* Voo da carta da mao ate a mesa. Aproximacao exponencial pelo tempo, igual
   a da mao. PROVISORIO ate o commit do voo em arco. */
#define DESENHO_VOO_SUAVIDADE 12.0f

/* Lado da mesa em relacao a quem esta vendo: (assento - assentoVisto + 4) % 4. */
typedef enum { LADO_EU, LADO_DIREITA, LADO_FRENTE, LADO_ESQUERDA } LadoDaMesa;

/* Realce na apuracao: a carta que ganhou (no empate, a melhor de cada
   dupla) ganha moldura dourada e as outras escurecem. */
typedef enum { REALCE_NENHUM, REALCE_DESTAQUE, REALCE_APAGADA } RealceCarta;

/* Face de uma carta no retangulo dado (sem rotacao). sombra = 0 no atlas. */
void desenho_carta_face(Carta carta, Rectangle area);
void desenho_carta_face_ex(Carta carta, Rectangle area, int sombra);

/* Verso: assets/ui/verso_carta.png ou, sem ela, o verso desenhado. So no
   atlas (usa recorte, que nao combina com a camera 2D da tela); na tela,
   use cartas_mesa_verso_2d. */
void desenho_carta_verso(Rectangle area);

/* Face girada em torno do centro (graus no sentido horario, como na raylib). */
void desenho_carta_face_girada(Carta carta, Vector2 centro, float largura, float graus);

/* Voo: comeca no lugar exato da carta na mao (levantada ou nao) e vai ate
   o ponto da tela onde ela pousa na mesa (cartas_mesa_destino). So desenha;
   quem decide quanto dura e a partida. */
void desenho_voo_iniciar(Carta carta, int posicaoNaMao, int quantidadeNaMao,
                         Vector2 destino, float larguraDestino, float grausDestino);
void desenho_voo_atualizar(float dt);
void desenho_voo(void);

/* Mao do jogador: atualizar uma vez por quadro (anima a carta sob o mouse)
   e depois desenhar. mouse em coordenadas logicas, dt em segundos. */
void desenho_mao_atualizar(int quantidade, Vector2 mouse, float dt);
void desenho_mao(const Carta cartas[], int quantidade);

/* Uma carta saiu da mao (chamar logo depois de desenho_voo_iniciar, que
   ainda usa o lugar antigo dela). As outras guardam onde estavam. */
void desenho_mao_retirar(int posicao, int quantidadeAntes);

/* Uma vez por quadro, com a quantidade de cartas da mao que esta na tela:
   as cartas restantes deslizam ate o lugar centralizado. Se a quantidade
   mudou por outro motivo (mao nova, outro jogador), vao direto ao lugar. */
void desenho_mao_deslizar(int quantidade, float dt);

/* Mesma posicao da mao, mas so os versos: quando todos olham a tela
   (apuracao e telas de fim), ninguem pode ver as cartas de ninguem. */
void desenho_mao_versos(int quantidade);

/* Mao na troca de jogador. virada: 0 = de frente, 1 = de costas (no meio
   a carta estreita ate sumir e volta do outro lado; a face so aparece na
   primeira metade). descida: pixels para baixo (a mao sai e entra pela
   borda de baixo). cartas = NULL desenha so versos. */
void desenho_mao_ex(const Carta cartas[], int quantidade, float virada, float descida);

/* Indice da carta da mao sob o mouse (mesma area do destaque), ou -1. */
int desenho_mao_carta_sob(int quantidade, Vector2 mouse);

/* A mao inteira, incluindo a altura da carta levantada (conferencia). */
Rectangle desenho_area_mao(int quantidade);

#endif
