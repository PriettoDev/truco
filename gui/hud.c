#include <math.h>   /* expf */
#include <stdio.h>  /* snprintf */

#include "hud.h"
#include "rodada.h"          /* EMPATE e INDEFINIDO */
#include "desenho_cartas.h"
#include "recursos.h"
#include "ui.h"     /* painel e botao: as pecas de todas as telas */
#include "tema.h"
#include "retrato.h"   /* retratos pequenos na ordem da rodada */
#include "anima.h"     /* tempos do destaque e do brilho */
#include "som.h"
#include "tela.h"      /* TELA_LARGURA e TELA_ALTURA */

#define HUD_SUAVIDADE 16.0f   /* rapidez do destaque dos botoes */

/* Destaque atual de cada botao (0 = normal, 1 = mouse em cima), na ordem
   de HudAcao: o indice e a propria acao. */
#define QTD_BOTOES 6
static float destaque[QTD_BOTOES];
static int sobreBotao;



/* ------------------------------------------------------ linha do topo */

#define TOPO_BORDA 16.0f   /* moldura dos tres paineis */
#define PLACAR_MEIO 140.0f /* a coluna do VALE */
#define PLACAR_PONTOS 88.0f /* os pontos de cada time, o maior numero da linha do topo */

static Rectangle por_dentro(Rectangle r) {
    return (Rectangle){ r.x + TOPO_BORDA, r.y + TOPO_BORDA, r.width - 2 * TOPO_BORDA, r.height - 2 * TOPO_BORDA };
}

static Color cor_cheia(int dupla) {
    return dupla == 0 ? TEMA_COR_DUPLA_A : TEMA_COR_DUPLA_B;
}

static float respira(float tempo, float fase) {
    return 0.5f + 0.5f * sinf(tempo * 2.0f * PI / ANIMA_HUD_RESPIRA + fase);
}

/* ------------------------------------------------- ordem da rodada */

/* Os 4 retratos numa fileira, na ordem em que jogam: o centro de cada um. */
#define ORDEM_RAIO 38.0f
static Vector2 lugar_na_ordem(int k) {
    Rectangle in = por_dentro(HUD_ORDEM);
    float passo = in.width / 4.0f;
    return (Vector2){ in.x + passo * (k + 0.5f), in.y + 30.0f + (in.height - 30.0f) * 0.5f };
}

/* O destaque desliza do lugar de antes para o novo em ANIMA_HUD_ORDEM
   quando a vez passa (o HUD guarda quem era e quando mudou). */
static Vector2 destaque_animado(const HudDados *d, float *alfa) {
    static int atual = -1, anterior = -1;
    static float quando;
    int pos = -1, posAnt = -1;
    float u;
    if (d->destaque != atual) {
        anterior = atual;
        atual = d->destaque;
        quando = d->tempo;
    }
    for (int k = 0; k < d->qtdOrdem; k++) {
        if (d->ordem[k] == atual) pos = k;
        if (d->ordem[k] == anterior) posAnt = k;
    }
    u = anima_suave((d->tempo - quando) / ANIMA_HUD_ORDEM);
    *alfa = pos < 0 ? 0.0f : (posAnt < 0 ? u : 1.0f);   /* sem destaque antes: acende no lugar */
    if (pos < 0) return (Vector2){ 0 };
    if (posAnt < 0) return lugar_na_ordem(pos);
    {
        Vector2 a = lugar_na_ordem(posAnt), b = lugar_na_ordem(pos);
        return (Vector2){ a.x + (b.x - a.x) * u, a.y + (b.y - a.y) * u };
    }
}

/* Um visto desenhado (as fontes nao tem o simbolo): quem ja jogou. */
static void visto(Vector2 c) {
    DrawCircleV(c, 13.0f, (Color){ 46, 120, 64, 255 });
    DrawCircleLinesV(c, 13.0f, TEMA_COR_TEXTO);
    DrawLineEx((Vector2){ c.x - 6, c.y }, (Vector2){ c.x - 1, c.y + 5 }, 3.5f, TEMA_COR_TEXTO);
    DrawLineEx((Vector2){ c.x - 1, c.y + 5 }, (Vector2){ c.x + 7, c.y - 5 }, 3.5f, TEMA_COR_TEXTO);
}

/* ORDEM DA RODADA: so os retratos (o nome esta no cracha de cada um na
   mesa, com o mesmo retrato). Quem ja jogou fica apagado com o visto; o
   destaque (quem joga, ou quem responde num pedido) tem um anel na cor do
   time e um brilho que respira, e desliza quando a vez passa. */
static void desenhar_ordem(const HudDados *d) {
    Rectangle r = HUD_ORDEM, in = por_dentro(r);
    float alfaDest;
    Vector2 dest = destaque_animado(d, &alfaDest);
    ui_quadro_fino(r, TOPO_BORDA, 1.0f);
    ui_giz(FONTE_TITULO, "ORDEM DA RODADA", in.x + in.width * 0.5f, in.y - 2.0f, 28.0f, TEMA_COR_MOLDURA);
    /* setinhas discretas entre um retrato e o seguinte: le como sequencia */
    for (int k = 0; k + 1 < d->qtdOrdem; k++) {
        Vector2 a = lugar_na_ordem(k), b = lugar_na_ordem(k + 1);
        float x = (a.x + b.x) * 0.5f, y = a.y;
        DrawTriangle((Vector2){ x - 4.0f, y - 7.0f }, (Vector2){ x - 4.0f, y + 7.0f }, (Vector2){ x + 5.0f, y },
                     Fade(TEMA_COR_TEXTO_2, 0.75f));
    }
    if (alfaDest > 0.0f && d->destaque >= 0) {
        Color cor = cor_cheia(d->destaque % 2);
        if (d->valorPedido > 0) {
            /* pedido pendente: quem RESPONDE tem anel dourado pulsando, outro
               jeito de destaque (nao e a vez dele de jogar) */
            float p = 0.5f + 0.5f * sinf(d->tempo * 2.0f * PI / ANIMA_HUD_PULSO);
            DrawCircleGradient(dest, ORDEM_RAIO + 14.0f + 6.0f * p, Fade(TEMA_COR_MOLDURA, (0.35f + 0.35f * p) * alfaDest),
                               Fade(TEMA_COR_MOLDURA, 0.0f));
            DrawRing(dest, ORDEM_RAIO + 3.0f, ORDEM_RAIO + 7.0f + 4.0f * p, 0, 360, 48,
                     Fade(ColorBrightness(TEMA_COR_MOLDURA, 0.3f), alfaDest));
        } else {
            float b = respira(d->tempo, 0.0f);
            DrawCircleGradient(dest, ORDEM_RAIO + 16.0f + 5.0f * b,
                               Fade(ColorBrightness(cor, 0.5f), (0.45f + 0.3f * b) * alfaDest), Fade(cor, 0.0f));
            DrawRing(dest, ORDEM_RAIO + 3.0f, ORDEM_RAIO + 9.0f, 0, 360, 48, Fade(ColorBrightness(cor, 0.35f), alfaDest));
        }
    }
    for (int k = 0; k < d->qtdOrdem; k++) {
        int s = d->ordem[k], ehDest = (s == d->destaque), apagado = d->jogou[k] && !ehDest;
        Vector2 c = lugar_na_ordem(k);
        retrato_desenhar_ex(s, d->jogadores[s] ? d->jogadores[s] : "", c, ORDEM_RAIO, 3.0f, apagado ? 0.40f : 1.0f);
        if (apagado) visto((Vector2){ c.x + ORDEM_RAIO * 0.72f, c.y + ORDEM_RAIO * 0.72f });
    }
}

/* ---------------------------------------------------------------- placar */

/* FAIXA DO PLACAR: [arte azul | nome e pontos do azul | VALE e rodadas |
   pontos e nome do vermelho | arte vermelha], cada metade no fundo da cor
   do time (escuro, para o creme ler). Arte ui/time_azul.png e
   ui/time_vermelho.png, com provisorio em codigo. Os jogadores ficam nos
   crachas e na ordem da rodada. */

/* Bolinha da rodada: a cor do time que fez a rodada, neutra no empate; a
   mesma para quem quer que esteja olhando. */
/* Vazia: um buraco escuro com contorno apagado. Cheia: a cor clara do time
   com borda creme. A diferenca tem de ler de longe. */
#define BOLINHA_RAIO 15.0f
static void bolinha_vazia(Vector2 c, float alfa) {
    DrawCircleV(c, BOLINHA_RAIO, Fade((Color){ 10, 8, 6, 255 }, 0.8f * alfa));
    DrawCircleLinesV(c, BOLINHA_RAIO, Fade(TEMA_COR_TEXTO_2, 0.35f * alfa));
}

static void bolinha_rodada(Vector2 c, int resultado, float alfa) {
    Color cor;
    if (resultado == INDEFINIDO) {
        bolinha_vazia(c, 1.0f);   /* ainda nao jogada */
        return;
    }
    if (alfa < 1.0f) bolinha_vazia(c, 1.0f - alfa);   /* apagando no recolher */
    cor = resultado == EMPATE ? (Color){ 214, 214, 214, 255 } : ColorBrightness(cor_cheia(resultado), 0.45f);
    DrawCircleV(c, BOLINHA_RAIO, Fade(cor, alfa));
    DrawRing(c, BOLINHA_RAIO - 2.5f, BOLINHA_RAIO, 0, 360, 32, Fade(TEMA_COR_TEXTO, alfa));
}

/* A arte do time, com um brilho que respira atras. Sem o arquivo: um
   escudo redondo na cor do time com uma estrela. */
static void arte_do_time(int dupla, Rectangle r, float tempo) {
    Vector2 c = { r.x + r.width * 0.5f, r.y + r.height * 0.5f };
    float b = respira(tempo, dupla * PI);
    Color cor = cor_cheia(dupla);
    DrawCircleGradient(c, r.width * (0.60f + 0.06f * b), Fade(ColorBrightness(cor, 0.4f), 0.35f + 0.3f * b),
                       Fade(cor, 0.0f));
    if (recurso_existe(dupla == 0 ? REC_UI_TIME_AZUL : REC_UI_TIME_VERMELHO)) {
        recurso_desenhar(dupla == 0 ? REC_UI_TIME_AZUL : REC_UI_TIME_VERMELHO, r, 0, WHITE);
        return;
    }
    {
        float raio = r.width * 0.46f;
        Vector2 p[10];
        ui_sombra_circulo(c, raio, TEMA_SOMBRA_PECA_DY, TEMA_SOMBRA_PECA_ESPALHA * 0.7f, TEMA_SOMBRA_PECA_OPAC);
        DrawCircleGradient(c, raio, ColorBrightness(cor, 0.25f), ColorBrightness(cor, -0.35f));
        DrawRing(c, raio - 5.0f, raio, 0, 360, 48, TEMA_COR_MOLDURA);
        for (int k = 0; k < 10; k++) {   /* estrela de 5 pontas */
            float ang = -PI / 2 + k * PI / 5, rr = (k % 2 ? 0.42f : 1.0f) * raio * 0.62f;
            p[k] = (Vector2){ c.x + cosf(ang) * rr, c.y + sinf(ang) * rr };
        }
        for (int k = 0; k < 10; k++) DrawTriangle(c, p[(k + 1) % 10], p[k], TEMA_COR_TEXTO);
    }
}

/* A metade de cada time dentro do placar. */
static Rectangle metade_rect(int dupla) {
    Rectangle in = por_dentro(HUD_PLACAR);
    float metade = (in.width - PLACAR_MEIO) * 0.5f;
    return (Rectangle){ dupla == 0 ? in.x : in.x + metade + PLACAR_MEIO, in.y, metade, in.height };
}

static Rectangle arte_rect(int dupla, Rectangle h) {
    float s = h.height - 50.0f;
    return (Rectangle){ dupla == 1 ? h.x + h.width - s - 6.0f : h.x + 6.0f, h.y + 46.0f, s, s };
}

Rectangle hud_area_arte_do_time(int dupla) {
    return metade_rect(dupla);
}

/* COM A ARTE DO TIME: ela e o FUNDO da metade. A faixa das duas cabecas
   com os ombros (TEMA_TIME_FAIXA_*) ocupa a altura toda, presa na ponta de
   fora (a dupla fica la; o resto da arte e so a cor do time, que chega ao
   centro). Por cima, dois degrades do tom escuro do time garantem a
   leitura: um da ponta de DENTRO (sob os pontos) e um de BAIXO, a FAIXA DO
   NOME (METADE_FAIXA px na base, mais forte embaixo e sumindo para cima).
   Os rostos ficam acima dela (TEMA_TIME_FAIXA_*, TEMA_TIME_ROSTO_Y; a
   conferencia mede): o nome nunca passa por cima de um rosto. Sem
   estrela: quem identifica o time e a dupla. */
#define METADE_DEGRADE_DENTRO 0.46f   /* fracao da largura coberta pelo degrade dos pontos */
#define METADE_FAIXA          HUD_FAIXA_NOME   /* a faixa do nome, na base da metade */
#define METADE_FAIXA_SOBE     1.45f   /* o degrade passa a faixa e some para cima */
#define METADE_NOME           34.0f   /* tamanho maximo do nome (encolhe para caber) */
#define METADE_PONTOS         74.0f

/* Os pontos do time; com PULSO (o "+N" do fim da mao chegou), o numero
   cresce e volta, com um clarao dourado atras. cx e o centro, y o alto do
   numero parado. */
static void pontos_do_time(const HudDados *d, int dupla, float cx, float y, float tam) {
    float p = d->pontosPulso[dupla], k = 1.0f + 0.30f * p;
    if (p > 0.0f) {
        Vector2 c = { cx, y + tam * 0.55f };
        DrawCircleGradient(c, tam * (0.6f + 0.5f * (1.0f - p)),
                           Fade(ColorBrightness(TEMA_COR_MOLDURA, 0.4f), 0.75f * p), Fade(TEMA_COR_MOLDURA, 0.0f));
    }
    ui_giz(FONTE_TITULO, TextFormat("%d", d->pontos[dupla]), cx, y - tam * (k - 1.0f) * 0.5f, tam * k, TEMA_COR_TEXTO);
}

static void metade_com_arte(const HudDados *d, int dupla, Rectangle h) {
    int direita = (dupla == 1);   /* o vermelho e espelhado: dupla na ponta direita */
    Texture2D t = recurso_textura(direita ? REC_UI_TIME_VERMELHO : REC_UI_TIME_AZUL);
    float faixa = TEMA_TIME_FAIXA_Y1 - TEMA_TIME_FAIXA_Y0, k = h.height / faixa, sw = h.width / k;
    Color escura = ColorBrightness(cor_cheia(dupla), -0.62f), nada = Fade(escura, 0.0f);
    Rectangle fonte;
    float wd = h.width * METADE_DEGRADE_DENTRO, hb = METADE_FAIXA * METADE_FAIXA_SOBE;
    float px = direita ? h.x + wd * 0.5f : h.x + h.width - wd * 0.5f;
    if (sw > TEMA_TIME_ARTE_L) sw = TEMA_TIME_ARTE_L;
    fonte = (Rectangle){ direita ? TEMA_TIME_ARTE_L - sw : 0.0f, TEMA_TIME_FAIXA_Y0, sw, faixa };
    DrawTexturePro(t, fonte, h, (Vector2){ 0, 0 }, 0.0f, WHITE);
    /* degrade sob os pontos: da ponta de dentro para fora */
    if (direita) DrawRectangleGradientH((int)h.x, (int)h.y, (int)wd, (int)h.height, Fade(escura, 0.88f), nada);
    else DrawRectangleGradientH((int)(h.x + h.width - wd), (int)h.y, (int)wd, (int)h.height, nada, Fade(escura, 0.88f));
    /* a faixa do nome: forte na base, sumindo para cima (dois trechos: a
       faixa quase cheia e o resto apagando, sem degrau visivel) */
    {   /* os dois trechos partem dos MESMOS inteiros: sem linha repetida na emenda */
        int base = (int)(h.y + h.height), emenda = base - (int)METADE_FAIXA, topo = base - (int)hb;
        DrawRectangleGradientV((int)h.x, topo, (int)h.width, emenda - topo, nada, Fade(escura, 0.70f));
        DrawRectangleGradientV((int)h.x, emenda, (int)h.width, base - emenda, Fade(escura, 0.70f), Fade(escura, 0.95f));
    }
    pontos_do_time(d, dupla, px, h.y - 6.0f, METADE_PONTOS);
    ui_giz_que_cabe(FONTE_TITULO, d->times[dupla] ? d->times[dupla] : "", h.x + h.width * 0.5f,
                    h.y + h.height - METADE_FAIXA + (METADE_FAIXA - METADE_NOME) * 0.5f - 2.0f, METADE_NOME,
                    h.width - 16.0f, TEMA_COR_TEXTO);
}

/* Uma metade sem a arte: o nome atravessando em cima; embaixo o escudo na
   ponta de fora e os pontos grandes (sem trilha: o numero sozinho le de
   longe). */
static void metade_do_time(const HudDados *d, int dupla, Rectangle h) {
    int direita = (dupla == 1);   /* o vermelho e espelhado: arte na ponta direita */
    Color cor = cor_cheia(dupla);
    if (recurso_existe(direita ? REC_UI_TIME_VERMELHO : REC_UI_TIME_AZUL)) {
        metade_com_arte(d, dupla, h);
        return;
    }
    Color escura = ColorBrightness(cor, -0.55f), media = ColorBrightness(cor, -0.3f);
    float s = h.height - 50.0f;
    Rectangle arte = arte_rect(dupla, h);
    Rectangle col = { direita ? h.x + 10.0f : h.x + s + 18.0f, h.y + 44.0f, h.width - s - 30.0f, h.height - 44.0f };
    if (direita) DrawRectangleGradientH((int)h.x, (int)h.y, (int)h.width, (int)h.height, escura, media);
    else DrawRectangleGradientH((int)h.x, (int)h.y, (int)h.width, (int)h.height, media, escura);
    ui_giz_que_cabe(FONTE_TITULO, d->times[dupla] ? d->times[dupla] : "", h.x + h.width * 0.5f, h.y + 2.0f, 40.0f,
                    h.width - 16.0f, TEMA_COR_TEXTO);
    arte_do_time(dupla, arte, d->tempo);
    pontos_do_time(d, dupla, col.x + col.width * 0.5f, col.y - 4.0f, PLACAR_PONTOS);
}

/* "VALE 1 -> 3?" enquanto o pedido nao foi respondido, pulsando. A seta
   vem da fonte de naipes: as de titulo e de texto nao tem U+2192
   (conferir_fontes.py), entao o trecho e desenhado em tres pedacos. */
#define SETA "\xE2\x86\x92"   /* U+2192 em UTF-8, igual em qualquer compilador */
#define CHIP_ESCURO ((Color){ 30, 20, 12, 255 })   /* texto escuro no dourado */

static Rectangle chip_do_vale(Rectangle m) {
    return (Rectangle){ m.x + 8.0f, m.y + 6.0f, m.width - 16.0f, m.height - 50.0f };
}

static void meio_do_placar(const HudDados *d, Rectangle m) {
    float cx = m.x + m.width * 0.5f;
    Rectangle chip = chip_do_vale(m);
    DrawRectangleRec(m, (Color){ 26, 22, 20, 255 });
    /* o PULSO do letreiro chegando: um clarao dourado que abre em volta do
       VALE e some (por baixo do chip, que fica legivel) */
    if (d->valePulso > 0.0f) {
        float u = d->valePulso, abre = 14.0f * (1.0f - u) + 4.0f;
        Rectangle g = { chip.x - abre, chip.y - abre, chip.width + 2.0f * abre, chip.height + 2.0f * abre };
        DrawRectangleRounded(g, 0.4f, 8, Fade(ColorBrightness(TEMA_COR_MOLDURA, 0.5f), 0.85f * u));
    }
    if (d->valorPedido > 0) {
        float pulso = 0.5f + 0.5f * sinf(d->tempo * 2.0f * PI / ANIMA_HUD_PULSO);
        const float tam = 40.0f, tamSeta = 32.0f, folga = 4.0f;
        const char *antes = TextFormat("%d", d->valorMao);
        char depois[16];
        Vector2 mA, mS, mD;
        float x, y = chip.y + 32.0f;
        Rectangle g = { chip.x - 4.0f * pulso, chip.y - 4.0f * pulso, chip.width + 8.0f * pulso, chip.height + 8.0f * pulso };
        snprintf(depois, sizeof depois, "%d?", d->valorPedido);
        mA = ui_medir(FONTE_TITULO, antes, tam, 1.0f);
        mS = ui_medir(FONTE_NAIPES, SETA, tamSeta, 1.0f);
        mD = ui_medir(FONTE_TITULO, depois, tam, 1.0f);
        DrawRectangleRounded(g, 0.3f, 8, Fade(TEMA_COR_MOLDURA, 0.4f * pulso));   /* o brilho que pulsa */
        DrawRectangleRounded(chip, 0.3f, 8, ColorBrightness(TEMA_COR_MOLDURA, 0.25f));
        ui_escrever(FONTE_TEXTO, "VALE", (Vector2){ cx - ui_medir(FONTE_TEXTO, "VALE", 26.0f, 2.0f).x * 0.5f, chip.y + 4.0f },
                    26.0f, 2.0f, CHIP_ESCURO);
        x = cx - (mA.x + folga + mS.x + folga + mD.x) * 0.5f;
        ui_escrever(FONTE_TITULO, antes, (Vector2){ x, y }, tam, 1.0f, CHIP_ESCURO);
        x += mA.x + folga;
        ui_escrever(FONTE_NAIPES, SETA, (Vector2){ x, y + (tam - mS.y) * 0.5f }, tamSeta, 1.0f, CHIP_ESCURO);
        x += mS.x + folga;
        ui_escrever(FONTE_TITULO, depois, (Vector2){ x, y }, tam, 1.0f, CHIP_ESCURO);
    } else {
        DrawRectangleRounded(chip, 0.3f, 8, TEMA_COR_MOLDURA);
        ui_escrever(FONTE_TEXTO, "VALE", (Vector2){ cx - ui_medir(FONTE_TEXTO, "VALE", 26.0f, 2.0f).x * 0.5f, chip.y + 4.0f },
                    26.0f, 2.0f, CHIP_ESCURO);
        ui_titulo(TextFormat("%d", d->valorMao), cx, chip.y + 28.0f, 50.0f, CHIP_ESCURO);
    }
    for (int i = 0; i < 3; i++)
        bolinha_rodada((Vector2){ cx + (i - 1) * 40.0f, m.y + m.height - 22.0f }, d->resultados[i], d->bolinhasAlfa);
}

Vector2 hud_ponto_dos_pontos(int dupla, float *tamanho) {
    Rectangle in = por_dentro(HUD_PLACAR);
    float metade = (in.width - PLACAR_MEIO) * 0.5f;
    Rectangle h = { dupla == 0 ? in.x : in.x + metade + PLACAR_MEIO, in.y, metade, in.height };
    if (recurso_existe(dupla == 1 ? REC_UI_TIME_VERMELHO : REC_UI_TIME_AZUL)) {
        float wd = h.width * METADE_DEGRADE_DENTRO;
        if (tamanho) *tamanho = METADE_PONTOS;
        return (Vector2){ dupla == 1 ? h.x + wd * 0.5f : h.x + h.width - wd * 0.5f, h.y - 6.0f + METADE_PONTOS * 0.55f };
    }
    {   /* sem a arte: a coluna dos pontos (metade_do_time) */
        float s = h.height - 50.0f;
        Rectangle col = { dupla == 1 ? h.x + 10.0f : h.x + s + 18.0f, h.y + 44.0f, h.width - s - 30.0f, h.height - 44.0f };
        if (tamanho) *tamanho = PLACAR_PONTOS;
        return (Vector2){ col.x + col.width * 0.5f, col.y - 4.0f + PLACAR_PONTOS * 0.55f };
    }
}

Rectangle hud_area_vale(void) {
    Rectangle in = por_dentro(HUD_PLACAR);
    float metade = (in.width - PLACAR_MEIO) * 0.5f;
    return chip_do_vale((Rectangle){ in.x + metade, in.y, PLACAR_MEIO, in.height });
}

static void desenhar_placar(const HudDados *d) {
    Rectangle r = HUD_PLACAR, in = por_dentro(r);
    float metade = (in.width - PLACAR_MEIO) * 0.5f;
    /* Sombra de painel grande (alem da do quadro): o placar fica na frente
       da ponta da garrafa (assentos 0 e 1) e tem de parecer uma placa por
       cima do cenario. */
    ui_sombra_painel(r, 1.0f);
    ui_quadro_fino(r, TOPO_BORDA, 1.0f);
    /* time azul SEMPRE a esquerda, vermelho a direita */
    metade_do_time(d, 0, (Rectangle){ in.x, in.y, metade, in.height });
    metade_do_time(d, 1, (Rectangle){ in.x + metade + PLACAR_MEIO, in.y, metade, in.height });
    meio_do_placar(d, (Rectangle){ in.x + metade, in.y, PLACAR_MEIO, in.height });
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

/* Guia das cartas mais fortes, na altura da linha do topo: a vira a
   esquerda com a plaquinha VIRA por cima do pe dela e as 4 manilhas, quase
   do tamanho dela, da mais forte para a mais fraca (a ordem e a leitura:
   sem selos nem rotulos). */
#define GUIA_VIRA_L    66.0f
#define GUIA_MANILHA_L 60.0f
#define GUIA_PASSO     68.0f
#define GUIA_SEPARA    30.0f   /* entre a vira e a primeira manilha, com o risco no meio */
static void desenhar_cartas_fortes(const HudDados *d) {
    Rectangle r = HUD_CARTAS_FORTES, in = por_dentro(r);
    const float lv = GUIA_VIRA_L, av = lv * DESENHO_CARTA_PROPORCAO;
    const float lm = GUIA_MANILHA_L, am = lm * DESENHO_CARTA_PROPORCAO;
    const float total = lv + GUIA_SEPARA + 3.0f * GUIA_PASSO + lm;
    float base = in.y + in.height - 2.0f, yv = base - av, ym = base - am;
    float xv = in.x + (in.width - total) * 0.5f, xm = xv + lv + GUIA_SEPARA;
    Rectangle placa = { xv - 4.0f, base - 32.0f, lv + 8.0f, 32.0f };
    Carta manilhas[4];

    ui_quadro_fino(r, TOPO_BORDA, 1.0f);
    ui_giz(FONTE_TITULO, "CARTAS MAIS FORTES", in.x + in.width * 0.5f, in.y - 2.0f, 28.0f, TEMA_COR_MOLDURA);
    /* O painel acompanha a vira da mesa: vira de costas quando ela entra no
       monte (fim da mao) e de face quando ela pousa na distribuicao. */
    carta_virando(d->vira, (Rectangle){ xv, yv, lv, av }, d->viraVersos);
    ui_sombra_peca(placa, 1.0f);
    DrawRectangleRounded(placa, 0.4f, 6, (Color){ 26, 20, 16, 255 });
    DrawRectangleRoundedLinesEx(placa, 0.4f, 6, 2.0f, TEMA_COR_MOLDURA);
    ui_titulo("VIRA", placa.x + placa.width * 0.5f, placa.y + 2.0f, 28.0f, TEMA_COR_MOLDURA);
    /* Separador entre a vira e as manilhas: a vira nao e uma delas. */
    DrawLineEx((Vector2){ xm - GUIA_SEPARA * 0.5f, yv + 4.0f }, (Vector2){ xm - GUIA_SEPARA * 0.5f, base }, 2.0f,
               Fade(TEMA_COR_TEXTO_2, 0.5f));

    manilhas_em_ordem(d->vira, manilhas);
    for (int i = 0; i < 4; i++) carta_virando(manilhas[i], (Rectangle){ xm + i * GUIA_PASSO, ym, lm, am }, d->viraVersos);
}

/* ---------------------------------------------------------------- botoes */

/* Os botoes de cada momento: na vez, PEDIR TRUCO e VAR; na resposta,
   ACEITAR, PEDIR MAIS (so se o modulo aceitar), CORRER e VAR. Quem acende
   cada um e o que ele faz: botoes_partida.c. */
typedef struct {
    HudAcao acao;
    Rectangle area;
    const char *rotulo;
    Color cor;
    float tamanhoTexto;
    int ativo;
} Botao;

#define COR_PEDIR ((Color){ 172, 50, 24, 255 })   /* escuro o bastante para o creme */

/* As vagas dos botoes da resposta, de cima para baixo. */
static Rectangle vaga(int i) {
    return i == 0 ? HUD_BOTAO_ACEITAR : (i == 1 ? HUD_BOTAO_AUMENTAR : HUD_BOTAO_CORRER);
}

static int montar_botoes(const HudDados *d, Botao b[QTD_BOTOES]) {
    int n = 0;
    if (d->resposta) {   /* ACEITAR, PEDIR MAIS (se der) e CORRER, nas vagas em ordem */
        b[n] = (Botao){ HUD_ACEITAR, vaga(n), "ACEITAR", UI_COR_BOTAO_JOGAR, 48.0f, d->respostaAtiva };
        n++;
        if (d->pedirAtivo) {
            b[n] = (Botao){ HUD_AUMENTAR, vaga(n), d->rotuloPedir, COR_PEDIR, 44.0f, d->respostaAtiva };
            n++;
        }
        b[n] = (Botao){ HUD_CORRER, vaga(n), "CORRER", UI_COR_BOTAO_SAIR, 48.0f, d->respostaAtiva };
        n++;
        /* o VAR fica por ultimo (fora das teclas 1, 2, 3), acima do grupo */
        b[n++] = (Botao){ HUD_VAR, HUD_BOTAO_VAR_RESPOSTA, "VAR", { 40, 70, 120, 255 }, 38.0f, d->varAtivo };
        return n;
    }
    b[n++] = (Botao){ HUD_PEDIR_TRUCO, HUD_BOTAO_TRUCO, d->rotuloPedir, COR_PEDIR, 40.0f, d->pedirAtivo };
    b[n++] = (Botao){ HUD_VAR, HUD_BOTAO_VAR, "VAR", { 40, 70, 120, 255 }, 38.0f, d->varAtivo };
    return n;
}

/* Botao da resposta: o botao solido com atalho (ui.c), a tecla 1, 2 ou 3
   na ponta esquerda. */
static void botao_de_resposta(const Botao *b, int tecla, float dest) {
    UiBotao estado = { dest };
    ui_botao_com_dica(&estado, b->area, b->rotulo, TextFormat("%d", tecla), b->cor, b->tamanhoTexto, b->ativo);
}

/* Os botoes da resposta com um brilho suave que respira em volta do grupo:
   o olho vai para la sem escurecer o resto da tela. */
static void desenhar_resposta(const HudDados *d, const Botao *b, int total) {
    int n = total - 1;   /* o ultimo e o VAR: fora do grupo e sem tecla */
    Rectangle g = { b[0].area.x, b[0].area.y, b[0].area.width, b[n - 1].area.y + b[n - 1].area.height - b[0].area.y };
    float p = respira(d->tempo, 0.0f);
    /* um halo macio dourado claro, aditivo (clareia a madeira, nao a
       cobre), respirando: ve-se de longe sem virar mais uma caixa */
    ui_brilho(g, TEMA_HALO_ESPALHA, TEMA_HALO_COR, TEMA_HALO_MIN + (TEMA_HALO_MAX - TEMA_HALO_MIN) * p);
    for (int i = 0; i < n; i++) botao_de_resposta(&b[i], i + 1, destaque[b[i].acao]);
    {
        UiBotao estado = { destaque[b[n].acao] };
        ui_botao_desenhar(&estado, b[n].area, b[n].rotulo, b[n].cor, b[n].tamanhoTexto, b[n].ativo);
    }
}

HudAcao hud_atualizar(const HudDados *dados, Vector2 mouse, float dt) {
    float passo = 1.0f - expf(-HUD_SUAVIDADE * dt);   /* igual em qualquer FPS */
    Botao b[QTD_BOTOES];
    int n = montar_botoes(dados, b);
    HudAcao clicado = HUD_NENHUMA;
    float alvo[QTD_BOTOES] = { 0 };

    sobreBotao = 0;
    if (dados->semBotoes) n = 0;   /* escondidos: nenhum clique */
    for (int i = 0; i < n; i++) {
        /* Desativado nao destaca nem recebe clique: ninguem acha que travou. */
        if (!b[i].ativo || !CheckCollisionPointRec(mouse, b[i].area)) continue;
        alvo[b[i].acao] = 1.0f;
        sobreBotao = 1;
        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) clicado = b[i].acao;
    }
    /* teclas 1, 2, 3 na resposta: a ordem em que os botoes aparecem */
    if (dados->resposta && dados->respostaAtiva) {
        const int teclas[3][2] = { { KEY_ONE, KEY_KP_1 }, { KEY_TWO, KEY_KP_2 }, { KEY_THREE, KEY_KP_3 } };
        for (int i = 0, k = 0; i < n && k < 3; i++) {
            if (b[i].acao == HUD_VAR) continue;   /* o VAR nao tem tecla */
            if (IsKeyPressed(teclas[k][0]) || IsKeyPressed(teclas[k][1])) clicado = b[i].acao;
            k++;
        }
    }
    if (clicado != HUD_NENHUMA) som_tocar(SOM_CLIQUE);
    for (int i = 0; i < QTD_BOTOES; i++) destaque[i] += (alvo[i] - destaque[i]) * passo;
    return clicado;
}

int hud_mouse_sobre_botao(void) {
    return sobreBotao;
}

void hud_desenhar(const HudDados *dados) {
    Botao b[QTD_BOTOES];
    int n = montar_botoes(dados, b);

    desenhar_ordem(dados);
    desenhar_placar(dados);
    desenhar_cartas_fortes(dados);
    /* no ponto da mao e na passagem para o fim de partida, os botoes da
       mesa saem antes dos do fim entrarem (nunca os dois juntos) */
    if (dados->semBotoes) return;
    if (dados->resposta) {
        desenhar_resposta(dados, b, n);
        return;
    }
    for (int i = 0; i < n; i++) {
        UiBotao estado = { destaque[b[i].acao] };   /* o mesmo botao de todas as telas (ui.c) */
        /* PEDIR TRUCO disponivel: o halo da resposta, mais fraco */
        if (b[i].acao == HUD_PEDIR_TRUCO && b[i].ativo) {
            float p = respira(dados->tempo, 0.0f);
            ui_brilho(b[i].area, TEMA_HALO_ESPALHA * 0.8f, TEMA_HALO_COR,
                      TEMA_HALO_PEDIR_MIN + (TEMA_HALO_PEDIR_MAX - TEMA_HALO_PEDIR_MIN) * p);
        }
        ui_botao_desenhar(&estado, b[i].area, b[i].rotulo, b[i].cor, b[i].tamanhoTexto, b[i].ativo);
    }
}
