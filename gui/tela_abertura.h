#ifndef TELA_ABERTURA_H
#define TELA_ABERTURA_H

/*
 * tela_abertura.h - a ABERTURA "time contra time", uma tela de VERSUS de
 * ANIMA_ABERTURA segundos (anima.h), pulavel com clique ou ESPACO:
 *
 *   - a tela dividida em DIAGONAL, metade azul a esquerda e vermelha a
 *     direita, com um raio no corte; as metades entram pelos lados;
 *   - os dois AVATARES de cada time (abertura/avatar_pN.png) no seu lado,
 *     sob um holofote, entrando de fora da tela;
 *   - o VS cai no centro e BATE: tremor e clarao;
 *   - embaixo de cada avatar, o retrato pequeno e o nome do jogador; embaixo
 *     de cada time, o nome do time;
 *   - no fim escurece e corta para a distribuicao.
 *
 * Camadas, cada uma com imagem opcional e provisorio em codigo: FUNDO
 * (abertura/fundo.png, 2112x1188), AVATARES, VS (abertura/vs.png) e FRENTE
 * (abertura/frente.png, 2112x1188). Fundo e frente tem 10% de folga e andam
 * em PARALAXE (a frente mais que o fundo), cada um no maximo 80% da sua
 * folga: a borda nunca aparece. Os nomes sao escritos pelo jogo.
 */
#include "raylib.h"
#include "jogo.h"

void abertura_desenhar(const Jogo *j);

/* Onde fica cada coisa (o gabarito e a conferencia usam). */
Rectangle abertura_area_avatar(int assento);
Vector2 abertura_centro_vs(void);

#endif
