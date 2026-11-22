#include <math.h>   /* expf */
#include <stdio.h>  /* snprintf */

#include "hud.h"
#include "rodada.h"          /* EMPATE e INDEFINIDO */
#include "desenho_cartas.h"
#include "recursos.h"
#include "ui.h"     /* painel e botao: as pecas de todas as telas */
#include "tema.h"

#define HUD_SUAVIDADE 16.0f   /* rapidez do destaque dos botoes */

/* Destaque atual de cada botao (0 = normal, 1 = mouse em cima), na ordem
   de HudAcao: o indice e a propria acao. */
#define QTD_BOTOES 6
static float destaque[QTD_BOTOES];
static int sobreBotao;



/* ---------------------------------------------------------------- placar */

/* Placar no quadro de bar (ui_quadro), desenhado direto no tamanho da tela
   (sem escala: a conferencia de leitura mede o tamanho real das letras). */
#define PLACAR_BORDA   20.0f
#define PLACAR_COLUNA 196.0f   /* um nome de 14 letras cabe sem passar do minimo */

/* Cor da bolinha: a do time que fez a rodada (azul ou vermelho), neutra
   no empate. A mesma para quem quer que esteja olhando. */
static void bolinha_rodada(Vector2 c, int resultado, float alfa) {
    const float raio = 14.0f;
    if (resultado == INDEFINIDO) {
        DrawCircleLinesV(c, raio, Fade(TEMA_COR_TEXTO_2, 0.8f));   /* ainda nao jogada: um circulo de giz */
        return;
    }
    /* apagando (fim da mao): a cor some e fica o contorno de "nao jogada" */
    if (alfa < 1.0f) DrawCircleLinesV(c, raio, Fade(TEMA_COR_TEXTO_2, 0.8f * (1.0f - alfa)));
    if (resultado == EMPATE) DrawCircleV(c, raio, Fade(HUD_COR_EMPATE, alfa));
    else DrawCircleV(c, raio, Fade(resultado == 0 ? TEMA_COR_DUPLA_A : TEMA_COR_DUPLA_B, alfa));
    DrawCircleLinesV(c, raio, Fade(TEMA_COR_TEXTO, 0.5f * alfa));
}

/* "VALE 1 -> 3?" enquanto o pedido nao foi respondido. A seta vem da fonte
   de naipes: as de titulo e de texto nao tem U+2192 (conferir_fontes.py),
   entao o trecho e desenhado em tres pedacos. O chip fica mais largo e
   claro, para todo mundo ver que a mao esta em negociacao. */
#define SETA "\xE2\x86\x92"   /* U+2192 em UTF-8, igual em qualquer compilador */
#define CHIP_ESCURO ((Color){ 30, 20, 12, 255 })   /* texto escuro no chip dourado */

static void desenhar_chip_vale(const HudDados *d, float meio, float y0) {
    Rectangle chip = { meio - 64.0f, y0, 128.0f, 112.0f };
    if (d->valorPedido > 0) {
        /* cabe entre as colunas dos times (140 px): o nome do time nunca
           fica em cima do dourado */
        const float tam = 40.0f, tamSeta = 32.0f, folga = 5.0f;
        const char *antes = TextFormat("%d", d->valorMao);
        char depois[16];
        Vector2 mAntes, mSeta, mDepois;
        float x, y = chip.y + 44.0f;
        chip.width = 136.0f;
        chip.x = meio - chip.width * 0.5f;
        snprintf(depois, sizeof depois, "%d?", d->valorPedido);
        mAntes = ui_medir(FONTE_TITULO, antes, tam, 1.0f);
        mSeta = ui_medir(FONTE_NAIPES, SETA, tamSeta, 1.0f);
        mDepois = ui_medir(FONTE_TITULO, depois, tam, 1.0f);
        DrawRectangleRounded(chip, 0.3f, 8, ColorBrightness(TEMA_COR_MOLDURA, 0.25f));
        DrawRectangleRoundedLinesEx(chip, 0.3f, 8, 3.0f, TEMA_COR_TEXTO);
        ui_escrever(FONTE_TEXTO, "VALE", (Vector2){ meio - ui_medir(FONTE_TEXTO, "VALE", 28.0f, 2.0f).x * 0.5f, chip.y + 6.0f },
                    28.0f, 2.0f, CHIP_ESCURO);
        x = meio - (mAntes.x + folga + mSeta.x + folga + mDepois.x) * 0.5f;
        ui_escrever(FONTE_TITULO, antes, (Vector2){ x, y }, tam, 1.0f, CHIP_ESCURO);
        x += mAntes.x + folga;
        ui_escrever(FONTE_NAIPES, SETA, (Vector2){ x, y + (tam - mSeta.y) * 0.5f }, tamSeta, 1.0f, CHIP_ESCURO);
        x += mSeta.x + folga;
        ui_escrever(FONTE_TITULO, depois, (Vector2){ x, y }, tam, 1.0f, CHIP_ESCURO);
        return;
    }
    DrawRectangleRounded(chip, 0.3f, 8, TEMA_COR_MOLDURA);
    DrawRectangleRoundedLinesEx(chip, 0.3f, 8, 3.0f, ColorBrightness(TEMA_COR_MOLDURA, 0.4f));
    ui_escrever(FONTE_TEXTO, "VALE", (Vector2){ meio - ui_medir(FONTE_TEXTO, "VALE", 28.0f, 2.0f).x * 0.5f, chip.y + 6.0f },
                28.0f, 2.0f, CHIP_ESCURO);
    ui_titulo(TextFormat("%d", d->valorMao), meio, chip.y + 36.0f, 70.0f, CHIP_ESCURO);
}

/* Uma coluna do placar, escrita a giz: nome do time na cor dele com um
   traco embaixo, os pontos grandes e os dois jogadores, o da vez numa faixa
   da cor do time. */
static void coluna_do_time(const HudDados *d, int dupla, float cx, float y0) {
    const float largura = PLACAR_COLUNA;
    Color cor = dupla == 0 ? TEMA_COR_DUPLA_A : TEMA_COR_DUPLA_B;
    Color corTexto = tema_cor_texto_da_dupla(dupla);
    ui_giz_que_cabe(FONTE_TITULO, d->times[dupla] ? d->times[dupla] : "", cx, y0, 36.0f, largura, corTexto);
    DrawRectangleRounded((Rectangle){ cx - largura * 0.42f, y0 + 42.0f, largura * 0.84f, 5.0f }, 1.0f, 4, cor);
    ui_giz(FONTE_TITULO, TextFormat("%d", d->pontos[dupla]), cx, y0 + 48.0f, 88.0f, TEMA_COR_TEXTO);
    for (int k = 0; k < 2; k++) {
        int assento = dupla + 2 * k;
        float y = y0 + 136.0f + 40.0f * k;
        const char *nome = d->jogadores[assento] ? d->jogadores[assento] : "";
        if (assento == d->daVez) {
            /* a faixa escura do time: o texto creme continua legivel nela */
            DrawRectangleRounded((Rectangle){ cx - largura * 0.5f, y - 3.0f, largura, 38.0f }, 0.5f, 8,
                                 ColorBrightness(cor, -0.45f));
            DrawRectangleRoundedLinesEx((Rectangle){ cx - largura * 0.5f, y - 3.0f, largura, 38.0f }, 0.5f, 8, 2.0f, cor);
            ui_texto_que_cabe(nome, cx, y, 30.0f, largura - 12.0f, TEMA_COR_TEXTO);
        } else {
            ui_texto_que_cabe(nome, cx, y, 30.0f, largura - 12.0f, TEMA_COR_TEXTO_2);
        }
    }
}

static void desenhar_placar(const HudDados *d) {
    Rectangle r = HUD_PLACAR;
    float meio = r.x + r.width * 0.5f, y0 = r.y + PLACAR_BORDA + 4.0f;
    ui_quadro(r, PLACAR_BORDA, 1.0f);
    /* time azul SEMPRE a esquerda, vermelho a direita */
    coluna_do_time(d, 0, r.x + PLACAR_BORDA + 6.0f + PLACAR_COLUNA * 0.5f, y0);
    coluna_do_time(d, 1, r.x + r.width - PLACAR_BORDA - 6.0f - PLACAR_COLUNA * 0.5f, y0);
    /* valor da mao no meio, em destaque: e o que muda com o truco */
    desenhar_chip_vale(d, meio, y0 + 4.0f);
    for (int i = 0; i < 3; i++)
        bolinha_rodada((Vector2){ meio + (i - 1) * 38.0f, y0 + 140.0f }, d->resultados[i], d->bolinhasAlfa);
    ui_giz(FONTE_TEXTO, "rodadas", meio, y0 + 162.0f, 26.0f, TEMA_COR_TEXTO_2);
}

/* ------------------------------------------------- cartas mais fortes */

/* Uma carta do painel virando: 0 de face, 1 de costas. A carta estreita
   ate virar um risco, troca de lado e alarga de novo (centrada). */
static void carta_virando(Carta c, Rectangle r, float versos) {
    float k = versos < 0.5f ? 1.0f - 2.0f * versos : 2.0f * versos - 1.0f;
    Rectangle e = { r.x + r.width * (1.0f - k) * 0.5f, r.y, r.width * k, r.height };
    if (e.width < 1.0f) return;
    if (versos < 0.5f) desenho_carta_face(c, e);
    else desenho_carta_verso(e);
}

/* A ordem vem de carta_forca do modulo carta, e nao de uma tabela aqui: se
   a regra de desempate entre naipes mudar, o painel acompanha sozinho. */
static void manilhas_em_ordem(Carta vira, Carta saida[4]) {
    Valor manilha = manilha_da_vira(vira);

    for (int n = 0; n < NUM_NAIPES; n++) {
        saida[n].naipe = (Naipe)n;
        saida[n].valor = manilha;
    }
    /* Ordenacao por insercao, da mais forte para a mais fraca (sao so 4). */
    for (int i = 1; i < 4; i++) {
        Carta atual = saida[i];
        int j = i - 1;
        while (j >= 0 && carta_forca(saida[j], manilha) < carta_forca(atual, manilha)) {
            saida[j + 1] = saida[j];
            j--;
        }
        saida[j + 1] = atual;
    }
}

/* Guia das cartas mais fortes no quadro: a vira grande a esquerda e as 4
   manilhas numeradas da mais forte (1a) a mais fraca (4a). Numeros em vez
   da frase "da mais forte a mais fraca": cabem em letra grande. */
#define GUIA_BORDA 20.0f
static void desenhar_cartas_fortes(const HudDados *d) {
    Rectangle r = HUD_CARTAS_FORTES;
    const float lv = 80.0f, av = lv * DESENHO_CARTA_PROPORCAO;    /* vira */
    const float lm = 64.0f, am = lm * DESENHO_CARTA_PROPORCAO;    /* manilhas */
    const float passo = lm + 8.0f;
    float y = r.y + GUIA_BORDA + 50.0f, xv = r.x + GUIA_BORDA + 14.0f, xm = xv + lv + 26.0f;
    float ym = y + av - am;   /* manilhas alinhadas pela base com a vira */
    Carta manilhas[4];

    ui_quadro(r, GUIA_BORDA, 1.0f);
    ui_giz(FONTE_TITULO, "CARTAS MAIS FORTES", r.x + r.width * 0.5f, r.y + GUIA_BORDA + 2.0f, 34.0f, TEMA_COR_MOLDURA);

    /* O painel acompanha a vira da mesa: vira de costas quando ela entra no
       monte (fim da mao) e de face quando ela pousa na distribuicao, para
       nao estragar a revelacao. */
    DrawRectangleRounded((Rectangle){ xv - 6.0f, y - 6.0f, lv + 12.0f, av + 12.0f }, 0.12f, 6, Fade(TEMA_COR_MOLDURA, 0.35f));
    carta_virando(d->vira, (Rectangle){ xv, y, lv, av }, d->viraVersos);
    ui_giz(FONTE_TITULO, "VIRA", xv + lv * 0.5f, y + av + 6.0f, 30.0f, TEMA_COR_MOLDURA);

    /* Separador entre a vira e as manilhas: a vira nao e uma delas. */
    DrawLineEx((Vector2){ xm - 13.0f, y + 4.0f }, (Vector2){ xm - 13.0f, y + av + 40.0f }, 2.0f,
               Fade(TEMA_COR_TEXTO_2, 0.5f));

    manilhas_em_ordem(d->vira, manilhas);
    for (int i = 0; i < 4; i++) {
        float x = xm + i * passo;
        ui_giz(FONTE_TITULO, TextFormat("%dª", i + 1), x + lm * 0.5f, ym - 36.0f, 30.0f, TEMA_COR_TEXTO);
        carta_virando(manilhas[i], (Rectangle){ x, ym, lm, am }, d->viraVersos);
    }
    ui_giz(FONTE_TEXTO, "manilhas", xm + (3 * passo + lm) * 0.5f, y + av + 6.0f, 30.0f, TEMA_COR_TEXTO_2);
}

/* ---------------------------------------------------------------- botoes */

/* Os botoes de cada momento: na vez, PEDIR TRUCO e VAR; na resposta,
   ACEITAR, PEDIR MAIS (so se o modulo aceitar), CORRER e VAR. */
typedef struct {
    HudAcao acao;
    Rectangle area;
    const char *rotulo;
    Color cor;
    float tamanhoTexto;
    int ativo;
} Botao;

static int montar_botoes(const HudDados *d, Botao b[QTD_BOTOES]) {
    int n = 0;
    if (d->resposta) {
        b[n++] = (Botao){ HUD_ACEITAR, HUD_BOTAO_ACEITAR, "ACEITAR", UI_COR_BOTAO_JOGAR, 44.0f, d->respostaAtiva };
        if (d->pedirAtivo)
            b[n++] = (Botao){ HUD_AUMENTAR, HUD_BOTAO_AUMENTAR, d->rotuloPedir, { 190, 60, 30, 255 }, 40.0f,
                              d->respostaAtiva };
        b[n++] = (Botao){ HUD_CORRER, HUD_BOTAO_CORRER, "CORRER", { 110, 84, 70, 255 }, 44.0f, d->respostaAtiva };
    } else {
        b[n++] = (Botao){ HUD_PEDIR_TRUCO, HUD_BOTAO_TRUCO, d->rotuloPedir, { 190, 60, 30, 255 }, 40.0f,
                          d->pedirAtivo };
    }
    b[n++] = (Botao){ HUD_VAR, HUD_BOTAO_VAR, "VAR", { 40, 70, 120, 255 }, 38.0f, d->varAtivo };
    return n;
}

HudAcao hud_atualizar(const HudDados *dados, Vector2 mouse, float dt) {
    float passo = 1.0f - expf(-HUD_SUAVIDADE * dt);   /* igual em qualquer FPS */
    Botao b[QTD_BOTOES];
    int n = montar_botoes(dados, b);
    HudAcao clicado = HUD_NENHUMA;
    float alvo[QTD_BOTOES] = { 0 };

    sobreBotao = 0;
    for (int i = 0; i < n; i++) {
        /* Desativado nao destaca nem recebe clique: ninguem acha que travou. */
        if (!b[i].ativo || !CheckCollisionPointRec(mouse, b[i].area)) continue;
        alvo[b[i].acao] = 1.0f;
        sobreBotao = 1;
        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) clicado = b[i].acao;
    }
    for (int i = 0; i < QTD_BOTOES; i++) destaque[i] += (alvo[i] - destaque[i]) * passo;
    return clicado;
}

int hud_mouse_sobre_botao(void) {
    return sobreBotao;
}

void hud_desenhar(const HudDados *dados) {
    Botao b[QTD_BOTOES];
    int n = montar_botoes(dados, b);

    desenhar_placar(dados);
    desenhar_cartas_fortes(dados);
    for (int i = 0; i < n; i++) {
        UiBotao estado = { destaque[b[i].acao] };   /* o mesmo botao de todas as telas (ui.c) */
        ui_botao_desenhar(&estado, b[i].area, b[i].rotulo, b[i].cor, b[i].tamanhoTexto, b[i].ativo);
    }
}
