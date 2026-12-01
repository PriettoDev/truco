#ifndef CARTAS_MESA_H
#define CARTAS_MESA_H

/*
 * cartas_mesa.h - cartas desenhadas NO PLANO DA MESA, em perspectiva pela
 * camera virtual (layout_mesa.h): leques dos outros 3 nas bordas e, no
 * centro, o monte, a vira (em destaque) em cima dele e as cartas jogadas
 * em volta. Todas deitadas e presas ao tampo: as jogadas orientadas para
 * quem jogou, monte e vira para quem abre a mao. A mao de quem joga
 * continua 2D (desenho_cartas.h).
 *
 * Como, sem shader: no inicio um atlas recebe as 40 faces e o verso (com as
 * mesmas funcoes de desenho_cartas.c). Cada carta na mesa e um quadrilatero
 * do mundo projetado na tela e desenhado como uma grade de 3x4 pedacos com
 * a textura do atlas. A grade e o que evita a "dobra" na diagonal: sem
 * correcao de perspectiva, um quadrilatero inteiro entortaria a textura.
 */
#include "raylib.h"
#include "carta.h"
#include "desenho_cartas.h"   /* RealceCarta */
#include "anima.h"

/* Uma carta jogada, como a tela precisa: de quem e e como pousou. */
typedef struct {
    Carta carta;
    int assento;
    float pouso;           /* graus: angulo pequeno do pouso, em volta do centro dela */
    RealceCarta realce;
    float desdePouso;      /* segundos desde que pousou (batidinha e anel de luz); < 0 = parada */
    int indice;            /* posicao em naMesa (realce da apuracao); -1 = da rodada que acabou */
} CartaJogadaTela;

/* Carta solta no ar ou deitada, fora dos lugares fixos (distribuicao e
   recolhimento): a pose e do mundo. graus = giro em volta do eixo Y, no
   mesmo sentido de layout_local_para_mundo (as poses de
   cartas_mesa_pose_* ja vem assim); virada = giro em volta do comprimento
   da carta: 0 de costas, 180 de face para cima. */
typedef struct {
    Vector3 centro;
    float graus;
    float virada;
    float escala;          /* tamanho, como CARTA_PADRAO */
    Carta carta;           /* a face, quando aparece */
    int porBaixoDaVira;    /* entrando no monte por baixo da vira: desenhada antes dela */
    int viradaBaixa;       /* vira de costas rente ao tampo: a largura estreita e troca de lado,
                              inclinando so ANIMA_VIRADA_BAIXA (nunca fica em pe) */
} CartaSolta;

/* Tudo o que a mesa mostra num quadro. */
typedef struct {
    int qtdCartas[4];      /* cartas na mao de cada assento */
    int visto;             /* dono da mao no ar: o leque dele nao aparece (sao as mesmas
                              cartas, desenhadas pela mao); -1 = os 4 leques na mesa */
    int lequeTotal[4];     /* > 0: o leque fica nas posicoes de tantas cartas, mesmo
                              com menos (na distribuicao ele cresce e no
                              recolhimento ele esvazia sem as outras pularem) */
    const CartaSolta *soltas;   /* por cima das cartas deitadas, do fundo para a frente */
    int qtdSoltas;
    /* Recolhimento: uma solta (a vira) entrando no MEIO do monte e
       desenhada entre as metades (soltaNoMonte = indice + 1; 0 = nenhuma),
       e o embaralhar (segundos desde o comeco; < 0 = parado): cortar,
       cascata e bater. sementeNova: o sorteio do monte da mao seguinte, de
       onde a distribuicao parte (a pilha assenta nele). */
    int soltaNoMonte;
    float embaralhar;
    unsigned sementeNova;
    int abreNovo;          /* quem abre a mao seguinte: o embaralhar termina virado para ele */
    Carta vira;
    int temVira;           /* 0 antes da distribuicao */
    int qtdMonte;          /* camadas de verso no monte (0 = sem monte; ate MONTE_CAMADAS_MAX) */
    int cartasMonte;       /* cartas no monte (do inventario): qtdMonte sai daqui */
    int abre;              /* assento de quem abre a mao: monte e vira viram para ele */
    unsigned semente;      /* sorteio da bagunca do monte, um por mao */
    const CartaJogadaTela *jogadas;
    int qtdJogadas;
    float intensidadeRealce;
    /* Vira em destaque: escala (1 = normal; cresce a partir da base),
       brilho dourado (0 a 1) e estouro (0 a 1 = halo crescendo; < 0 sem). */
    float viraEscala, viraBrilho, viraEstouro;
} MesaTela;

/* Monta o atlas (chamar depois de recursos_carregar e antes do laco). */
void cartas_mesa_iniciar(void);
void cartas_mesa_encerrar(void);

/* Desenha a mesa inteira do fundo para a frente: os 3 leques, depois o
   centro (monte, vira, sombras, aneis de pouso, brilho, jogadas e o
   rotulo "VIRA").
   giro = angulo da camera. */
void cartas_mesa_desenhar(const MesaTela *m, float giro);

/* Areas e contornos na tela (conferencia de sobreposicao). Os contornos
   sao os 4 cantos projetados: quadrilateros convexos, mais justos que um
   retangulo para cartas giradas. */
Rectangle cartas_mesa_area_leque(int assento, int quantidade, unsigned semente, float giro);
/* Contorno de cada carta do leque (devolve quantas): mais justo que o
   retangulo, que tem cantos vazios onde as cartas abertas nao chegam. */
int cartas_mesa_contornos_leque(int assento, int quantidade, unsigned semente, float giro, Vector2 saida[3][4]);
void cartas_mesa_contorno_jogada(int assento, float pouso, float giro, Vector2 saida[4]);
/* Poses no mundo (centro e giro, como CartaSolta) dos lugares fixos: a
   carta indice de um leque de qtd (com lequeTotal, use o total), a camada de
   cima de um monte com 'camadas' camadas e a vira. */
void cartas_mesa_pose_leque(int assento, int indice, int qtd, unsigned semente, Vector3 *centro, float *graus);
void cartas_mesa_pose_monte(int abre, unsigned semente, int camadas, Vector3 *centro, float *graus);
/* A vira em cima de um monte de tantas camadas. */
void cartas_mesa_pose_vira(int abre, int camadas, Vector3 *centro, float *graus);

/* Os 4 cantos no mundo de uma carta solta (a mesma conta do desenho). */
void cartas_mesa_cantos_da_solta(const CartaSolta *s, Vector3 saida[4]);
/* Pose de uma carta jogada (deitada, de face para cima: virada 180). */
void cartas_mesa_pose_jogada(int assento, float pouso, Vector3 *centro, float *graus);
/* Camadas do monte dividido: as de baixo (ate a metade) e as de cima. */
#define CARTAS_MESA_MEIO_DO_MONTE(camadas) ((camadas) / 2)

/* Camadas do monte com tantas cartas (MONTE_CAMADAS com as 27 que sobram
   depois de dar as cartas e a vira; ate MONTE_CAMADAS_MAX com 40). */
int cartas_mesa_camadas_do_monte(int cartas);

/* VOO DA CARTA JOGADA: um objeto so, da mao ate a mesa. Comeca em pe, de
   frente para a camera, exatamente onde a carta estava desenhada na mao
   (naMao, na tela); termina EXATAMENTE na pose da carta pousada (deitada
   no lugar do assento, com o giro do pouso). No caminho, posicao,
   inclinacao, giro e tamanho mudam juntos e cada quadro e projetado pela
   camera: sai rapido e chega freando, em arco baixo, comeca a deitar em
   ANIMA_VOO_DEITA_INICIO do caminho e acaba de deitar ao tocar a mesa. */
void cartas_mesa_voo_iniciar(Carta carta, Rectangle naMao, float giro, int assento, float pouso);
/* u = fracao do voo (0 a 1). Os 4 cantos no mundo, na ordem dos da mesa. */
void cartas_mesa_voo_cantos(float u, Vector3 saida[4]);
void cartas_mesa_voo_desenhar(float u, float giro);

/* MAO DE QUEM JOGA: cada carta e UM objeto, projetado pela camera em todo
   quadro, com tres poses:
   - MESA: deitada no tampo, de costas, no lugar dela no leque de quem ve
     (com o desalinho da mao); o leque fica quase todo abaixo da tela;
   - FILEIRA: deitada de costas no pe da tela, embaixo do lugar dela na
     mao, com a largura na tela igual a da mao (lado a lado, sem encostar);
   - MAO: em pe, de frente para a camera, no retangulo da carta na mao.
   LEVANTAR: arrasta = fracao do ARRASTAR (MESA ate FILEIRA, deslizando
   deitada e encolhendo), vira = fracao do VIRAR (FILEIRA ate MAO, girando
   pela largura e subindo). No VIRAR nenhum quadro passa do retangulo
   final (naMao), em largura e em altura.
   BAIXAR: u de 0 (MAO) a 1 (MESA): inclina para a frente, desce em curva e
   desliza no tampo. inclina: graus de inclinacao lateral no meio (zera
   nas pontas). desvioFechado: quanto a carta fica fora do lugar da mao
   enquanto as cartas se fecham (ANIMA_MAO_ABRE). */
typedef struct {
    Vector3 centro, x, t;   /* largura e topo da FACE (a face fica do lado x * t) */
    float l, a;             /* meia largura e meia altura */
} PoseCarta;
void cartas_mesa_pose_mesa(int assento, int indice, int qtd, unsigned semente, PoseCarta *p);
void cartas_mesa_pose_fileira(Rectangle naMao, float giro, PoseCarta *p);
void cartas_mesa_pose_mao(Rectangle naMao, float giro, PoseCarta *p);
void cartas_mesa_cantos_da_pose(const PoseCarta *p, Vector3 saida[4]);
void cartas_mesa_levantar_mao(const PoseCarta *mesa, const PoseCarta *fileira, const PoseCarta *mao,
                              float arrasta, float vira, Rectangle naMao, float giro, Vector3 saida[4]);
void cartas_mesa_baixar_mao(const PoseCarta *mesa, const PoseCarta *mao, float u, float inclina,
                            Vector3 desvioFechado, Vector3 saida[4]);
/* Retangulo na tela que envolve os 4 cantos (para a conferencia). */
Rectangle cartas_mesa_caixa_na_tela(const Vector3 cantos[4], float giro);
/* A carta nos cantos dados: a face se estiver virada para a camera e
   'mostrar' (privacidade), senao o verso. 'sombra' (0 a 1): a sombra
   deslocada da carta 2D, para a carta em pe nao mudar quando vira 2D. */
void cartas_mesa_desenhar_carta(Carta carta, int mostrar, const Vector3 cantos[4], float giro, float sombra);

/* CONTINUIDADE (conferencia): cada objeto desenhado na mesa com uma
   chave que o segue de um quadro para o outro e os 4 cantos no mundo.
   Chaves: a carta (naipe * 10 + valor, de 0 a 39) para jogadas, cartas no
   ar e vira; CHAVE_LEQUE + assento * 10 + posicao para as do leque (a
   conferencia troca pela carta); camadas do monte e das metades do
   embaralhar, e as camadas caindo na cascata. A mao de quem joga e a carta
   em voo nao entram (tem conferencia propria). */
typedef struct {
    int chave;
    Vector3 c[4];
} ObjetoMesa;
#define CHAVE_LEQUE    100
#define CHAVE_MONTE    200
#define CHAVE_METADE_A 300
#define CHAVE_METADE_B 400
#define CHAVE_CAINDO   500
int cartas_mesa_objetos(const MesaTela *m, float giro, ObjetoMesa *saida, int maximo);

/* Os cantos no mundo (tampo visto de cima, para o gabarito). */
void cartas_mesa_jogada_no_mundo(int assento, float pouso, Vector3 saida[4]);
int cartas_mesa_leque_no_mundo(int assento, int quantidade, unsigned semente, Vector3 saida[3][4]);
void cartas_mesa_contorno_vira(float giro, int abre, int camadas, float escala, Vector2 saida[4]);
void cartas_mesa_contorno_monte(float giro, int abre, unsigned semente, int camadas, Vector2 saida[4]);
Rectangle cartas_mesa_area_rotulo_vira(float giro, int abre, unsigned semente, int camadas);
/* So o rotulo "VIRA" (a conferencia de leitura desenha ele sozinho). */
void cartas_mesa_desenhar_rotulo_vira(float giro, int abre, unsigned semente, int camadas);

/* Maior escala da vira fora do estouro do inicio da mao (a pulsada de cada
   vez): a conferencia testa a vira assim, com as jogadas em volta. */
#define CARTAS_MESA_VIRA_PULSO 1.06f

/* Angulo de pouso estavel para uma carta (pseudo-acaso pela carta e pelo
   assento): ate o voo novo sortear um de verdade ao pousar. */
float cartas_mesa_pouso_padrao(Carta carta, int assento);

/* Verso em 2D (mao em versos, distribuicao), tirado do atlas. O verso
   procedural usa recorte (scissor), que so vale sem a camera 2D da tela:
   por isso ele e desenhado uma vez no atlas e reaproveitado daqui. */
void cartas_mesa_verso_2d(Rectangle destino);

/* Uma carta em 2D, de face ou de verso, girada (graus) em volta do
   centro e com alfa, tirada do atlas: as cartas que voam de tras do
   letreiro do pedido. */
void cartas_mesa_carta_2d(Carta carta, int verso, Vector2 centro, float largura, float graus, float alfa);

/* Para o zoom das capturas: o atlas inteiro (ja com mipmaps). */
Texture2D cartas_mesa_atlas(void);

#endif
