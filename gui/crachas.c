#include <math.h>
#include <stddef.h>   /* NULL */
#include "crachas.h"
#include "layout_mesa.h"
#include "tema.h"
#include "recursos.h"
#include "anima.h"
#include "cartas_mesa.h"   /* area do leque na tela */
#include "tela.h"          /* TELA_LARGURA */
#include "ui.h"            /* o texto passa pela conferencia de leitura */
#include "retrato.h"

#define CRACHA_ACIMA  8.0f    /* do topo do leque ate o cracha */
#define CRACHA_MARGEM 12.0f   /* da borda da tela */

#define CRACHA_FONTE 32.0f   /* legivel no projetor */
#define CRACHA_FOLGA 14.0f   /* de cada lado do nome */
/* O retrato pequeno a esquerda do nome: liga o cracha ao retrato do painel
   ORDEM DA RODADA. */
#define CRACHA_RETRATO_RAIO 17.0f
#define CRACHA_RETRATO (2.0f * CRACHA_RETRATO_RAIO + 8.0f)   /* largura que ele ocupa */

static float largura_do_nome(const char *nome, float *tamanho) {
    Font f = recurso_fonte(FONTE_TEXTO);
    float t = CRACHA_FONTE, w = MeasureTextEx(f, nome, t, 1.0f).x;
    float maximo = CRACHA_LARGURA_MAX - 2.0f * CRACHA_FOLGA - CRACHA_RETRATO;
    if (w > maximo) {   /* encolhe a fonte, nunca corta o nome */
        t *= maximo / w;
        w = maximo;
    }
    if (tamanho) *tamanho = t;
    return w + 2.0f * CRACHA_FOLGA + CRACHA_RETRATO;
}

Rectangle crachas_area(int assento, float giro, const char *nome, float *alfa) {
    /* Logo acima do leque do assento na tela, centrado nele: o leque e o
       do tamanho cheio (3 cartas, sem desalinho), para o cracha nao pular
       quando uma carta sai. Como o leque e projetado pela camera, o cracha
       anda com ele no giro. */
    Rectangle leque = cartas_mesa_area_leque(assento, 3, 0u, giro);
    Vector2 p = { leque.x + leque.width * 0.5f, leque.y - CRACHA_ACIMA - CRACHA_ALTURA * 0.5f };
    float w = nome ? largura_do_nome(nome, NULL) : CRACHA_LARGURA_MAX;
    /* perto da borda da tela, encosta na margem em vez de sair */
    if (p.x - w * 0.5f < CRACHA_MARGEM) p.x = CRACHA_MARGEM + w * 0.5f;
    if (p.x + w * 0.5f > TELA_LARGURA - CRACHA_MARGEM) p.x = TELA_LARGURA - CRACHA_MARGEM - w * 0.5f;
    if (alfa) {
        /* distancia em graus entre o assento e a camera: o de perto (0) some,
           os dos lados (90) e o da frente (180) aparecem */
        float d = fabsf(fmodf(layout_angulo_do_assento(assento) - giro + 540.0f, 360.0f) - 180.0f);
        *alfa = anima_suave((d - 40.0f) / 30.0f);
    }
    return (Rectangle){ p.x - w * 0.5f, p.y - CRACHA_ALTURA * 0.5f, w, CRACHA_ALTURA };
}

void crachas_desenhar(float giro, const char *const nomes[4]) {
    Font f = recurso_fonte(FONTE_TEXTO);
    for (int s = 0; s < 4; s++) {
        float alfa, tamanho;
        Rectangle r = crachas_area(s, giro, nomes[s], &alfa);
        Color cor = tema_cor_da_dupla(s), fundo = TEMA_COR_PAINEL;
        Vector2 m;
        if (alfa <= 0.0f) continue;
        largura_do_nome(nomes[s], &tamanho);
        m = MeasureTextEx(f, nomes[s], tamanho, 1.0f);
        fundo.a = (unsigned char)(fundo.a * alfa);
        ui_sombra_peca(r, alfa);
        DrawRectangleRounded(r, 0.5f, 8, fundo);
        DrawRectangleRoundedLinesEx(r, 0.5f, 8, 2.5f, Fade(cor, alfa));
        retrato_desenhar_ex(s, nomes[s], (Vector2){ r.x + 6.0f + CRACHA_RETRATO_RAIO, r.y + r.height * 0.5f },
                            CRACHA_RETRATO_RAIO, 0.0f, alfa);
        ui_escrever(FONTE_TEXTO, nomes[s],
                    (Vector2){ r.x + CRACHA_RETRATO + (r.width - CRACHA_RETRATO - m.x) * 0.5f, r.y + (r.height - m.y) * 0.5f },
                    tamanho, 1.0f, Fade(tema_cor_texto_da_dupla(s), alfa));
    }
}
