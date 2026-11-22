#ifndef TELA_FIM_H
#define TELA_FIM_H

/*
 * tela_fim.h - a tela de FIM DE PARTIDA: o time vencedor em destaque, na
 * cor dele, com os dois jogadores e o placar final; as estatisticas da
 * partida, calculadas do historico (estatisticas.c): a mao mais cara e
 * quantas vezes cada jogador correu do truco; o painel MURAL DO BAR,
 * reservado (a caderneta e o mural sao dos colegas); e os botoes JOGAR DE
 * NOVO (volta ao menu com os nomes) e SAIR. Feita com as pecas de ui.h;
 * nomes de 14 letras cabem (a fonte encolhe).
 */
#include "raylib.h"
#include "jogo.h"

typedef enum { FIM_NADA, FIM_JOGAR_DE_NOVO, FIM_SAIR } AcaoFim;

/* Le o mouse e o teclado (ENTER = jogar de novo). Os botoes so acendem
   depois da trava (o clique que acabou a partida nao atravessa). */
AcaoFim fim_atualizar(const Jogo *j, Vector2 mouse, float dt);
void fim_desenhar(const Jogo *j);

Rectangle fim_area_jogar_de_novo(void);
Rectangle fim_area_sair(void);

#endif
