#ifndef RETRATO_ASSENTO_H
#define RETRATO_ASSENTO_H

/*
 * retrato_assento.h - QUAL retrato cada cadeira mostra, sem raylib (o teste
 * confere a mesma conta que o jogo usa em recurso_retrato).
 *
 * O retrato e da CADEIRA (o campo do menu), nunca do nome nem da ordem em
 * que os nomes foram digitados: assets/retratos/pN.png com N = assento + 1.
 *   TIME AZUL, Jogador 1     = assento 0 = p1 (Seu Bigode)
 *   TIME VERMELHO, Jogador 1 = assento 1 = p2 (Dona Marlene)
 *   TIME AZUL, Jogador 2     = assento 2 = p3 (Tonhao)
 *   TIME VERMELHO, Jogador 2 = assento 3 = p4 (Kiko)
 */

/* O numero N do arquivo pN.png do assento (0 a 3; fora disso, o 1). */
static inline int retrato_do_assento(int assento) {
    return (assento >= 0 && assento <= 3) ? assento + 1 : 1;
}

#endif
