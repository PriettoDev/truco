#ifndef TELA_VAR_H
#define TELA_VAR_H

/*
 * tela_var.h - o VAR: o historico da partida rodada por rodada (src/
 * historico.h), navegado pelo jogo.c. Mostra a mao e a rodada, a vira, as
 * cartas na ordem em que foram jogadas com o retrato e o nome de quem
 * jogou cada uma, a vencedora em destaque, o resultado e toda a negociacao
 * de aposta. Setas ou ANTERIOR / PROXIMA andam (de uma mao para a outra);
 * ESC ou FECHAR saem. Tela opaca: so cartas ja jogadas aparecem.
 */
#include "raylib.h"
#include "jogo.h"

void var_atualizar(Jogo *j, Vector2 mouse, float dt);
void var_desenhar(const Jogo *j);

Rectangle var_area_anterior(void);
Rectangle var_area_proxima(void);
Rectangle var_area_fechar(void);
Rectangle var_area_quadro(void);

#endif
