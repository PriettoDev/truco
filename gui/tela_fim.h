#ifndef TELA_FIM_H
#define TELA_FIM_H

/*
 * tela_fim.h - a tela de FIM DE PARTIDA: o time vencedor em destaque, na
 * cor dele, com os dois jogadores e o placar final; as estatisticas da
 * partida, calculadas do historico (estatisticas.c): a mao mais cara e
 * quantas vezes cada jogador correu do truco; a aba HISTORICO (a tabela
 * dos fregueses da caderneta, tabela_fregueses.c); e os botoes REVANCHE
 * (os mesmos nomes, direto para a abertura), MENU PRINCIPAL (trocar os
 * nomes) e SAIR. Feita com as pecas de ui.h;
 * nomes de 14 letras cabem (a fonte encolhe).
 */
#include "raylib.h"
#include "jogo.h"

typedef enum { FIM_NADA, FIM_REVANCHE, FIM_MENU, FIM_VAR, FIM_SAIR } AcaoFim;

/* Le o mouse e o teclado (ENTER = revanche). Os botoes so acendem
   depois da trava (o clique que acabou a partida nao atravessa). */
AcaoFim fim_atualizar(const Jogo *j, Vector2 mouse, float dt);
void fim_desenhar(const Jogo *j);

Rectangle fim_area_revanche(void);
Rectangle fim_area_menu(void);
Rectangle fim_area_var(void);   /* abre o VAR da partida que acabou */
Rectangle fim_area_sair(void);
/* As abas ESTATISTICAS (0) e HISTORICO (1); TAB tambem troca. */
Rectangle fim_area_aba(int i);
void fim_mostrar_aba(int i);
/* HISTORICO: quantos fregueses a tabela tem e rolar n linhas (a conferencia e
   as capturas usam as duas, como a roda do mouse e as setas). */
int fim_historico_quantos(void);
void fim_rolar_historico(int passo);   /* para a conferencia e as capturas */
Rectangle fim_area_avatar(int k);   /* os dois avatares do time vencedor (k = 0 e 1), parados */
Rectangle fim_area_quadro(void);

#endif
