#ifndef BOTOES_PARTIDA_H
#define BOTOES_PARTIDA_H

/*
 * botoes_partida.h - o que cada botao da partida faz e QUANDO ele acende,
 * num lugar so e sem raylib. O HUD (hud.c) so desenha e devolve o clique;
 * o main_gui pergunta aqui o que esta aceso e manda apertar. Assim o teste
 * consegue apertar cada botao aceso em cada estado e conferir que ele fez
 * alguma coisa (REGRA: todo botao que aparece aceso faz algo).
 *
 * Por que existe: o VAR acendia na vez de jogar, mas o clique so era
 * tratado no estado da resposta (onde o botao nem aparecia).
 */
#include "jogo.h"

/* Mesma ordem do HudAcao (hud.h), de proposito: o main_gui converte direto. */
typedef enum {
    BOTAO_NENHUM,
    BOTAO_PEDIR,      /* PEDIR TRUCO na vez */
    BOTAO_VAR,        /* abre o VAR na rodada mais recente */
    BOTAO_ACEITAR,    /* resposta ao pedido */
    BOTAO_AUMENTAR,   /* PEDIR MAIS na resposta */
    BOTAO_CORRER,
    BOTAO_QTD
} BotaoPartida;

/* Quais botoes estao acesos agora (aceso[BOTAO_x] = 1). Na vez: PEDIR
   (quando o modulo aceita o pedido) e VAR; na resposta: ACEITAR, AUMENTAR
   (quando o modulo aceita), CORRER e VAR. Sempre depois da trava; o VAR so
   com rodada no historico. Com o VAR ou o painel do ESC abertos, nada
   acende: a partida esta parada. */
void botoes_acesos(const Jogo *j, int aceso[BOTAO_QTD]);

/* Aperta um botao: so faz algo se ele esta aceso. Devolve 1 se fez. */
int botoes_apertar(Jogo *j, BotaoPartida b);

#endif
