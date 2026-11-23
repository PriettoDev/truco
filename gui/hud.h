#ifndef HUD_H
#define HUD_H

/*
 * hud.h - camada 6, a interface por cima de tudo: placar, painel de cartas
 * mais fortes e botoes. So le os dados que recebe; quem decide o que fazer
 * com um clique e o main_gui.
 *
 * REGRA: nada aqui pode cobrir a mao, a vira/monte, o rosto dos personagens
 * nem os paineis do bar. conferir_posicoes() (conferencia.c) verifica.
 */
#include "raylib.h"
#include "carta.h"

/* O alto ao centro e do jogador da frente: placar e cartas mais fortes nos
   cantos, no quadro de bar, desenhados no tamanho da tela (os limites:
   a garrafa e a petisqueira de um lado, os crachas e leques laterais
   embaixo; conferir_posicoes confere). */
/* LINHA DO TOPO: tres paineis no quadro de bar, com a mesma altura e o
   mesmo alinhamento: ORDEM DA RODADA a esquerda, o PLACAR em faixa no meio
   (o alto ao centro) e o guia das CARTAS MAIS FORTES a direita. A garrafa,
   vista de longe nos assentos 0 e 1, fica com a ponta atras do placar (nao
   ha lugar no tampo que a ponha nos vaos sem tira-la da tela nos assentos
   de perto); a conferencia so aceita esse caso. A altura deixa pelo menos
   16 px ate o cracha do jogador da frente (conferir_crachas). */
#define HUD_TOPO_Y         8
#define HUD_TOPO_ALTURA  166
#define HUD_ORDEM          ((Rectangle){   12, HUD_TOPO_Y, 420, HUD_TOPO_ALTURA })
#define HUD_PLACAR         ((Rectangle){  570, HUD_TOPO_Y, 780, HUD_TOPO_ALTURA })
#define HUD_CARTAS_FORTES  ((Rectangle){ 1448, HUD_TOPO_Y, 460, HUD_TOPO_ALTURA })
#define HUD_BOTAO_TRUCO    ((Rectangle){ 1580, 886, 316,  86 })
#define HUD_BOTAO_VAR      ((Rectangle){ 1580, 986, 316,  70 })

/* PAINEL DE DECISAO da resposta ao truco, no quadro de bar, na coluna da
   direita (abaixo do leque da direita): o cabecalho com quem pediu e o que
   vale, e os botoes grandes um embaixo do outro, cada um com a
   consequencia e a tecla (1, 2, 3). O resto da tela escurece um pouco, menos
   HUD_DECISAO_CLARA: a mao de quem responde, a vira e as jogadas ficam a
   vista (conferir_posicoes). Os botoes ocupam as vagas de cima para baixo
   (no doze, so ACEITAR e CORRER). */
#define HUD_DECISAO        ((Rectangle){ 1468, 566, 440, 504 })
#define HUD_DECISAO_CLARA  ((Rectangle){  500, 330, 920, 750 })
#define HUD_BOTAO_ACEITAR  ((Rectangle){ 1490, 700, 396, 100 })
#define HUD_BOTAO_AUMENTAR ((Rectangle){ 1490, 814, 396, 100 })
#define HUD_BOTAO_CORRER   ((Rectangle){ 1490, 928, 396, 100 })

/* Cor neutra do empate (rodada empatada, mao empatada). Os times usam as
   cores fixas do tema (azul e vermelho): nada no placar depende de quem
   esta olhando. */
#define HUD_COR_EMPATE ((Color){ 170, 170, 170, 255 })

typedef enum { HUD_NENHUMA, HUD_PEDIR_TRUCO, HUD_VAR, HUD_ACEITAR, HUD_AUMENTAR, HUD_CORRER } HudAcao;

/* Tudo o que o HUD mostra. Duplas na numeracao interna (0 e 1), como em
   rodada/mao/aposta: 0 e o time azul (assentos 0 e 2), sempre a esquerda
   no placar; 1 e o vermelho (1 e 3), sempre a direita. */
typedef struct {
    const char *times[2];     /* nomes digitados no menu */
    const char *jogadores[4]; /* por assento */
    int daVez;                /* assento de quem joga agora (-1 = nenhum) */
    float tempo;              /* relogio para o brilho que respira e o VALE que pulsa */
    /* ORDEM DA RODADA: os assentos na ordem em que jogam (da fila da mesa),
       quem ja jogou (por posicao na ordem) e o destaque (quem esta na vez
       ou, num pedido, quem responde; -1 = ninguem). */
    int qtdOrdem;
    int ordem[4];
    int jogou[4];
    int destaque;
    int pontos[2];        /* pontos de cada dupla interna */
    int valorMao;         /* aposta.valor confirmado */
    int resultados[3];    /* Mao.resultados: 0, 1, EMPATE ou INDEFINIDO */
    Carta vira;
    float viraVersos;     /* vira e manilhas: 0 de face, 1 de costas (a vira esta no monte); no meio,
                             a virada curta (a carta estreita, troca de lado e alarga) */
    float bolinhasAlfa;   /* 1: as bolinhas das rodadas acesas; apagam suave no recolher */
    int valorPedido;      /* pedido pendente (0 = nenhum): "VALE 1 -> 3?" */

    /* Botoes. Rotulos prontos (vem de partida_nome_do_valor), para o HUD
       nao conhecer a sequencia de valores. Desativado = cinza, sem clique. */
    int resposta;         /* 1: ACEITAR / PEDIR MAIS / CORRER no lugar do PEDIR TRUCO */
    int pedirAtivo;       /* PEDIR TRUCO na vez, ou PEDIR MAIS na resposta */
    char rotuloPedir[24]; /* "PEDIR TRUCO", "PEDIR SEIS", "PEDIR 15"... */
    int respostaAtiva;    /* ACEITAR e CORRER (depois da trava) */
    int varAtivo;         /* VAR so na Etapa 4 */
    /* Painel de decisao (resposta): quem pediu, o nome do pedido ("TRUCO"),
       o proximo que da para pedir (0 = nenhum) e quantos pontos a outra
       dupla leva se correr (perguntado ao modulo). */
    int pediuAssento;
    const char *pediuNome;
    char nomePedido[16];
    int proximoPedido;
    int pontosCorrer;
} HudDados;

/* Anima o destaque dos botoes e devolve o botao clicado neste quadro.
   Botao desativado nao destaca e nunca devolve clique. */
HudAcao hud_atualizar(const HudDados *dados, Vector2 mouse, float dt);

/* O mouse esta sobre um botao ativo (para a maozinha no cursor; quem muda
   o cursor e o main_gui, que tambem olha a mao do jogador). */
int hud_mouse_sobre_botao(void);

void hud_desenhar(const HudDados *dados);

/* Para o gabarito: onde fica a arte de cada time (ui/time_azul.png e
   ui/time_vermelho.png) no placar. */
Rectangle hud_area_arte_do_time(int dupla);

#endif
