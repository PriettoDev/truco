#include "ficha.h"
#include "ui.h"
#include "retrato.h"

#define FICHA_RAIO  20.0f
#define FICHA_FOLGA 12.0f

float ficha_largura(const char *palavra) {
    return FICHA_FOLGA + 2 * FICHA_RAIO + 10.0f + ui_medir(FONTE_TITULO, palavra, FICHA_LETRA, 1.0f).x + FICHA_FOLGA + 4.0f;
}

void ficha_desenhar(int assento, const char *nome, const char *palavra, TipoFicha tipo, float x, float cy, float alfa) {
    Rectangle f = { x, cy - FICHA_ALTURA * 0.5f, ficha_largura(palavra), FICHA_ALTURA };
    /* o fundo diz o tipo de lance: pedido vermelho, aceite verde, corrida marrom */
    Color fundo = tipo == FICHA_PEDIDO ? (Color){ 112, 34, 18, 255 }
                                       : (tipo == FICHA_ACEITOU ? (Color){ 26, 84, 44, 255 } : (Color){ 84, 64, 54, 255 });
    if (alfa <= 0.0f) return;
    ui_sombra_peca(f, alfa);
    DrawRectangleRounded(f, 0.5f, 10, Fade(fundo, alfa));
    DrawRectangleRoundedLinesEx(f, 0.5f, 10, 2.5f, Fade(tema_cor_da_dupla(assento), alfa));
    ui_leitura_elemento(f, palavra);
    retrato_desenhar_ex(assento, nome, (Vector2){ f.x + FICHA_FOLGA + FICHA_RAIO, cy }, FICHA_RAIO, 0.0f, alfa);
    ui_escrever(FONTE_TITULO, palavra, (Vector2){ f.x + FICHA_FOLGA + 2 * FICHA_RAIO + 10.0f, cy - FICHA_LETRA * 0.5f },
                FICHA_LETRA, 1.0f, Fade(TEMA_COR_TEXTO, alfa));
}
