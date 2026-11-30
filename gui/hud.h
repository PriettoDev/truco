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
/* Largura do placar, centrado em x 960 (a coluna do VALE no meio da
   tela): 944 usa a folga ate os paineis vizinhos (ordem da rodada termina
   em 432, cartas mais fortes comeca em 1448) sem encostar, 16 px do mais
   perto. Com a arte do time de fundo, 780 nao bastava: o nome de 14 letras
   W caia para 24 px (minimo 26). */
#ifndef HUD_PLACAR_LARGURA
#define HUD_PLACAR_LARGURA 944
#endif
#define HUD_PLACAR         ((Rectangle){ 960 - HUD_PLACAR_LARGURA / 2, HUD_TOPO_Y, HUD_PLACAR_LARGURA, HUD_TOPO_ALTURA })
#define HUD_CARTAS_FORTES  ((Rectangle){ 1448, HUD_TOPO_Y, 460, HUD_TOPO_ALTURA })
#define HUD_BOTAO_TRUCO    ((Rectangle){ 1580, 886, 316,  86 })
#define HUD_BOTAO_VAR      ((Rectangle){ 1580, 986, 316,  70 })

/* RESPOSTA AO TRUCO: tres botoes solidos empilhados na coluna da direita
   (abaixo do leque da direita), maiores que os da vez, cada um com o icone
   da tecla 1, 2 e 3, e um brilho suave que respira em volta deles; o VALE
   pulsa no placar. Nada escurece a tela. Os botoes ocupam as vagas de cima
   para baixo (no doze, so ACEITAR e CORRER). */
#define HUD_BOTAO_ACEITAR  ((Rectangle){ 1486, 690, 410, 110 })
#define HUD_BOTAO_AUMENTAR ((Rectangle){ 1486, 815, 410, 110 })
#define HUD_BOTAO_CORRER   ((Rectangle){ 1486, 940, 410, 110 })
/* Na resposta o VAR continua valendo (as rodadas ja jogadas sao de todos):
   sobe para cima do grupo, fora do brilho. */
#define HUD_BOTAO_VAR_RESPOSTA ((Rectangle){ 1580, 578, 316, 66 })

/* Cor neutra do empate (rodada empatada, mao empatada). Os times usam as
   cores fixas do tema (azul e vermelho): nada no placar depende de quem
   esta olhando. */
#define HUD_COR_EMPATE ((Color){ 170, 170, 170, 255 })

/* Mesma ordem do BotaoPartida (botoes_partida.h): o main_gui converte direto. */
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
    float valePulso;      /* 0 a 1: o VALE pulsa quando o letreiro do pedido chega nele */
    float pontosPulso[2]; /* 0 a 1: os pontos do time pulsam quando o "+N" do fim da mao chega */
    int semBotoes;        /* 1: nenhum botao da mesa (o ponto da mao e a passagem para o fim de partida) */

    /* Botoes. Rotulos prontos (vem de partida_nome_do_valor), para o HUD
       nao conhecer a sequencia de valores. Desativado = cinza, sem clique. */
    int resposta;         /* 1: ACEITAR / PEDIR MAIS / CORRER no lugar do PEDIR TRUCO */
    int pedirAtivo;       /* PEDIR TRUCO na vez, ou PEDIR MAIS na resposta */
    char rotuloPedir[24]; /* "PEDIR TRUCO", "PEDIR SEIS", "PEDIR 15"... */
    int respostaAtiva;    /* ACEITAR e CORRER (depois da trava) */
    int varAtivo;         /* VAR na vez e na resposta, depois da trava, com historico */
} HudDados;

/* Anima o destaque dos botoes e devolve o botao clicado neste quadro.
   Botao desativado nao destaca e nunca devolve clique. */
HudAcao hud_atualizar(const HudDados *dados, Vector2 mouse, float dt);

/* O mouse esta sobre um botao ativo (para a maozinha no cursor; quem muda
   o cursor e o main_gui, que tambem olha a mao do jogador). */
int hud_mouse_sobre_botao(void);

void hud_desenhar(const HudDados *dados);

/* Para o gabarito: onde fica a arte de cada time (ui/time_azul.png e
   ui/time_vermelho.png) no placar: a metade inteira do time. */
Rectangle hud_area_arte_do_time(int dupla);
/* O VALE no meio do placar (a saida do letreiro do pedido vai para ele). */
Rectangle hud_area_vale(void);
/* O meio dos pontos do time no placar (o "+N" do fim da mao voa ate ele)
   e o tamanho da letra deles. */
Vector2 hud_ponto_dos_pontos(int dupla, float *tamanho);

/* A faixa do nome na base de cada metade do placar (com a arte do time):
   os rostos ficam acima dela (conferir_placar_rostos). */
#define HUD_FAIXA_NOME 48.0f

#endif
