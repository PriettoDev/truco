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
#define TELA_LARGURA_HUD TELA_LARGURA
#define TELA_ALTURA_HUD TELA_ALTURA

#define HUD_SUAVIDADE 16.0f   /* rapidez do destaque dos botoes */

/* Destaque atual de cada botao (0 = normal, 1 = mouse em cima), na ordem
   de HudAcao: o indice e a propria acao. */
#define QTD_BOTOES 6
static float destaque[QTD_BOTOES];
static int sobreBotao;



/* ------------------------------------------------------ linha do topo */

#define TOPO_BORDA 16.0f   /* moldura dos tres paineis */
#define PLACAR_MEIO 140.0f /* a coluna do VALE */
#define PLACAR_TRILHA 12   /* marcas da trilha: os pontos para vencer */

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
    ui_quadro(r, TOPO_BORDA, 1.0f);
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
        DrawCircleV((Vector2){ c.x + 2, c.y + 3 }, raio, Fade(BLACK, 0.4f));
        DrawCircleGradient(c, raio, ColorBrightness(cor, 0.25f), ColorBrightness(cor, -0.35f));
        DrawRing(c, raio - 5.0f, raio, 0, 360, 48, TEMA_COR_MOLDURA);
        for (int k = 0; k < 10; k++) {   /* estrela de 5 pontas */
            float ang = -PI / 2 + k * PI / 5, rr = (k % 2 ? 0.42f : 1.0f) * raio * 0.62f;
            p[k] = (Vector2){ c.x + cosf(ang) * rr, c.y + sinf(ang) * rr };
        }
        for (int k = 0; k < 10; k++) DrawTriangle(c, p[(k + 1) % 10], p[k], TEMA_COR_TEXTO);
    }
}

/* A trilha de 12 marcas, cheia ate os pontos do time, comecando do lado
   da arte. */
static void trilha(int pontos, Rectangle r, int daDireita, Color cor) {
    float passo = r.width / PLACAR_TRILHA, w = passo - 4.0f;
    for (int k = 0; k < PLACAR_TRILHA; k++) {
        int i = daDireita ? PLACAR_TRILHA - 1 - k : k;
        Rectangle m = { r.x + i * passo + 2.0f, r.y, w, r.height };
        if (k < pontos) {   /* cheia: clara, com borda creme */
            DrawRectangleRounded(m, 0.35f, 4, ColorBrightness(cor, 0.65f));
            DrawRectangleRoundedLinesEx(m, 0.35f, 4, 2.0f, TEMA_COR_TEXTO);
        } else {            /* vazia: um buraco escuro */
            DrawRectangleRounded(m, 0.35f, 4, Fade((Color){ 10, 8, 6, 255 }, 0.6f));
            DrawRectangleRoundedLinesEx(m, 0.35f, 4, 1.5f, Fade(TEMA_COR_TEXTO_2, 0.3f));
        }
    }
}

/* Uma metade: o nome atravessando em cima; embaixo a arte na ponta de
   fora, os pontos grandes e a trilha. */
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
    return arte_rect(dupla, metade_rect(dupla));
}

static void metade_do_time(const HudDados *d, int dupla, Rectangle h) {
    int direita = (dupla == 1);   /* o vermelho e espelhado: arte na ponta direita */
    Color cor = cor_cheia(dupla);
    Color escura = ColorBrightness(cor, -0.55f), media = ColorBrightness(cor, -0.3f);
    float s = h.height - 50.0f;
    Rectangle arte = arte_rect(dupla, h);
    Rectangle col = { direita ? h.x + 10.0f : h.x + s + 18.0f, h.y + 44.0f, h.width - s - 30.0f, h.height - 44.0f };
    if (direita) DrawRectangleGradientH((int)h.x, (int)h.y, (int)h.width, (int)h.height, escura, media);
    else DrawRectangleGradientH((int)h.x, (int)h.y, (int)h.width, (int)h.height, media, escura);
    ui_giz_que_cabe(FONTE_TITULO, d->times[dupla] ? d->times[dupla] : "", h.x + h.width * 0.5f, h.y + 2.0f, 40.0f,
                    h.width - 16.0f, TEMA_COR_TEXTO);
    arte_do_time(dupla, arte, d->tempo);
    ui_giz(FONTE_TITULO, TextFormat("%d", d->pontos[dupla]), col.x + col.width * 0.5f, col.y - 6.0f, 60.0f,
           TEMA_COR_TEXTO);
    trilha(d->pontos[dupla], (Rectangle){ col.x - 4.0f, col.y + col.height - 26.0f, col.width + 8.0f, 20.0f }, direita, cor);
}

/* "VALE 1 -> 3?" enquanto o pedido nao foi respondido, pulsando. A seta
   vem da fonte de naipes: as de titulo e de texto nao tem U+2192
   (conferir_fontes.py), entao o trecho e desenhado em tres pedacos. */
#define SETA "\xE2\x86\x92"   /* U+2192 em UTF-8, igual em qualquer compilador */
#define CHIP_ESCURO ((Color){ 30, 20, 12, 255 })   /* texto escuro no dourado */

static void meio_do_placar(const HudDados *d, Rectangle m) {
    float cx = m.x + m.width * 0.5f;
    Rectangle chip = { m.x + 8.0f, m.y + 6.0f, m.width - 16.0f, m.height - 50.0f };
    DrawRectangleRec(m, (Color){ 26, 22, 20, 255 });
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

static void desenhar_placar(const HudDados *d) {
    Rectangle r = HUD_PLACAR, in = por_dentro(r);
    float metade = (in.width - PLACAR_MEIO) * 0.5f;
    /* Sombra macia e larga: o placar fica na frente da ponta da garrafa
       (assentos 0 e 1) e tem de parecer uma placa por cima do cenario. */
    for (int k = 0; k < 6; k++) {
        float e = 4.0f + 5.0f * k;
        DrawRectangleRounded((Rectangle){ r.x - e * 0.5f, r.y + 6.0f, r.width + e, r.height + e * 0.8f }, 0.12f, 8,
                             Fade(BLACK, 0.07f));
    }
    ui_quadro(r, TOPO_BORDA, 1.0f);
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
   esquerda com a plaquinha VIRA por cima do pe dela, e as 4 manilhas com o
   numero (1a a 4a) num selo no alto de cada uma. */
static void desenhar_cartas_fortes(const HudDados *d) {
    Rectangle r = HUD_CARTAS_FORTES, in = por_dentro(r);
    const float lv = 66.0f, av = lv * DESENHO_CARTA_PROPORCAO;    /* vira */
    const float lm = 56.0f, am = lm * DESENHO_CARTA_PROPORCAO;    /* manilhas */
    const float passo = lm + 12.0f;
    float base = in.y + in.height - 2.0f, yv = base - av, ym = base - am;
    float xv = in.x + 14.0f, xm = xv + lv + 34.0f;
    Rectangle placa = { xv - 4.0f, base - 32.0f, lv + 8.0f, 32.0f };
    Carta manilhas[4];

    ui_quadro(r, TOPO_BORDA, 1.0f);
    ui_giz(FONTE_TITULO, "CARTAS MAIS FORTES", in.x + in.width * 0.5f, in.y - 2.0f, 28.0f, TEMA_COR_MOLDURA);
    /* O painel acompanha a vira da mesa: vira de costas quando ela entra no
       monte (fim da mao) e de face quando ela pousa na distribuicao. */
    carta_virando(d->vira, (Rectangle){ xv, yv, lv, av }, d->viraVersos);
    DrawRectangleRounded(placa, 0.4f, 6, (Color){ 26, 20, 16, 255 });
    DrawRectangleRoundedLinesEx(placa, 0.4f, 6, 2.0f, TEMA_COR_MOLDURA);
    ui_titulo("VIRA", placa.x + placa.width * 0.5f, placa.y + 2.0f, 28.0f, TEMA_COR_MOLDURA);
    /* Separador entre a vira e as manilhas: a vira nao e uma delas. */
    DrawLineEx((Vector2){ xm - 17.0f, yv + 4.0f }, (Vector2){ xm - 17.0f, base }, 2.0f, Fade(TEMA_COR_TEXTO_2, 0.5f));

    manilhas_em_ordem(d->vira, manilhas);
    for (int i = 0; i < 4; i++) {
        float x = xm + i * passo;
        Vector2 selo = { x + lm * 0.5f, ym - 2.0f };
        carta_virando(manilhas[i], (Rectangle){ x, ym, lm, am }, d->viraVersos);
        DrawCircleV(selo, 17.0f, (Color){ 26, 20, 16, 255 });
        DrawCircleLinesV(selo, 17.0f, TEMA_COR_MOLDURA);
        ui_titulo(TextFormat("%dª", i + 1), selo.x + 1.0f, selo.y - 14.0f, 26.0f, TEMA_COR_TEXTO);
    }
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

#define COR_PEDIR ((Color){ 172, 50, 24, 255 })   /* escuro o bastante para o creme (com o brilho da placa) */

/* As vagas dos botoes do painel de decisao, de cima para baixo. */
static Rectangle vaga(int i) {
    return i == 0 ? HUD_BOTAO_ACEITAR : (i == 1 ? HUD_BOTAO_AUMENTAR : HUD_BOTAO_CORRER);
}

static int montar_botoes(const HudDados *d, Botao b[QTD_BOTOES]) {
    int n = 0;
    if (d->resposta) {   /* o painel de decisao: ACEITAR, PEDIR MAIS (se der) e CORRER, nas vagas em ordem */
        b[n] = (Botao){ HUD_ACEITAR, vaga(n), "ACEITAR", UI_COR_BOTAO_JOGAR, 44.0f, d->respostaAtiva };
        n++;
        if (d->pedirAtivo) {
            b[n] = (Botao){ HUD_AUMENTAR, vaga(n), d->rotuloPedir, COR_PEDIR, 40.0f, d->respostaAtiva };
            n++;
        }
        b[n] = (Botao){ HUD_CORRER, vaga(n), "CORRER", UI_COR_BOTAO_SAIR, 44.0f, d->respostaAtiva };
        n++;
        return n;   /* sem VAR: o painel ocupa a coluna */
    }
    b[n++] = (Botao){ HUD_PEDIR_TRUCO, HUD_BOTAO_TRUCO, d->rotuloPedir, COR_PEDIR, 40.0f, d->pedirAtivo };
    b[n++] = (Botao){ HUD_VAR, HUD_BOTAO_VAR, "VAR", { 40, 70, 120, 255 }, 38.0f, d->varAtivo };
    return n;
}

/* A consequencia de cada botao, em uma linha. */
static const char *consequencia(const HudDados *d, HudAcao acao) {
    if (acao == HUD_ACEITAR) return TextFormat("a mão passa a valer %d", d->valorPedido);
    if (acao == HUD_AUMENTAR) return TextFormat("devolve o pedido · vale %d", d->proximoPedido);
    if (acao == HUD_CORRER)
        return TextFormat("eles levam %d %s", d->pontosCorrer, d->pontosCorrer == 1 ? "ponto" : "pontos");
    return "";
}

/* Botao do painel: quadro, placa na cor, a tecla num selo a esquerda, o
   rotulo e a consequencia embaixo dele. */
static void botao_de_decisao(const Botao *b, int tecla, const char *linha, float dest) {
    Rectangle r = b->area, placa;
    float escala = 1.0f + 0.03f * dest, cx;
    Rectangle e = { r.x + r.width * (1.0f - escala) * 0.5f, r.y + r.height * (1.0f - escala) * 0.5f, r.width * escala,
                    r.height * escala };
    Vector2 selo;
    placa = (Rectangle){ e.x + UI_BOTAO_MOLDURA, e.y + UI_BOTAO_MOLDURA, e.width - 2 * UI_BOTAO_MOLDURA,
                         e.height - 2 * UI_BOTAO_MOLDURA };
    ui_quadro(e, UI_BOTAO_MOLDURA + 2.0f, 1.0f);
    DrawRectangleRounded(placa, 0.12f, 6, b->ativo ? ColorBrightness(b->cor, 0.25f * dest) : UI_COR_DESLIGADO);
    DrawRectangleGradientV((int)placa.x, (int)placa.y, (int)placa.width, (int)(placa.height * 0.45f), Fade(WHITE, 0.10f),
                           Fade(WHITE, 0.0f));
    if (dest > 0.02f) DrawRectangleRoundedLinesEx(placa, 0.12f, 6, 2.5f, Fade(TEMA_COR_TEXTO, 0.8f * dest));
    selo = (Vector2){ placa.x + 34.0f, placa.y + placa.height * 0.5f };
    DrawCircleV(selo, 22.0f, (Color){ 26, 20, 16, 255 });
    DrawCircleLinesV(selo, 22.0f, TEMA_COR_MOLDURA);
    ui_titulo(TextFormat("%d", tecla), selo.x, selo.y - 15.0f, 30.0f, TEMA_COR_MOLDURA);
    cx = placa.x + 66.0f + (placa.width - 70.0f) * 0.5f;
    ui_titulo_que_cabe(b->rotulo, cx, placa.y + 6.0f, 40.0f, placa.width - 80.0f, TEMA_COR_TEXTO);
    ui_texto_que_cabe(linha, cx, placa.y + 48.0f, 26.0f, placa.width - 80.0f, TEMA_COR_TEXTO);
}

static void desenhar_decisao(const HudDados *d, const Botao *b, int n) {
    Rectangle r = HUD_DECISAO, c = HUD_DECISAO_CLARA;
    float pulso = respira(d->tempo, 0.0f);
    /* com dois botoes (no doze) o painel encolhe: sem vaga vazia embaixo */
    r.height = (vaga(n - 1).y + vaga(n - 1).height + UI_QUADRO_BORDA + 2.0f) - r.y;
    Vector2 rc = { r.x + 22.0f + 40.0f, r.y + 22.0f + 46.0f };
    float xt = rc.x + 50.0f, wt = r.x + r.width - 24.0f - xt;
    /* o resto da tela escurece um pouco; a area clara (mao, vira, jogadas)
       fica inteira a vista */
    {
        /* o veu cheio fora de uma margem e um degrade de VEU_BORDA px ate a
           area clara (sem borda dura; nada do degrade entra na area clara) */
        const int m = 60, x0 = (int)c.x, x1 = (int)(c.x + c.width), y0 = (int)c.y;
        const Color veu = Fade(BLACK, 0.35f), nada = Fade(BLACK, 0.0f);
        DrawRectangle(0, 0, TELA_LARGURA_HUD, y0 - m, veu);
        DrawRectangle(0, y0 - m, x0 - m, TELA_ALTURA_HUD - (y0 - m), veu);
        DrawRectangle(x1 + m, y0 - m, TELA_LARGURA_HUD - (x1 + m), TELA_ALTURA_HUD - (y0 - m), veu);
        DrawRectangleGradientV(x0 - m, y0 - m, (x1 - x0) + 2 * m, m, veu, nada);
        DrawRectangleGradientH(x0 - m, y0, m, TELA_ALTURA_HUD - y0, veu, nada);
        DrawRectangleGradientH(x1, y0, m, TELA_ALTURA_HUD - y0, nada, veu);
    }
    /* o painel respira: um brilho dourado em volta */
    DrawRectangleRounded((Rectangle){ r.x - 6 - 6 * pulso, r.y - 6 - 6 * pulso, r.width + 12 + 12 * pulso,
                                      r.height + 12 + 12 * pulso }, 0.06f, 8,
                         Fade(TEMA_COR_MOLDURA, 0.18f + 0.22f * pulso));
    ui_quadro(r, UI_QUADRO_BORDA, 1.0f);
    retrato_desenhar_ex(d->pediuAssento, d->pediuNome ? d->pediuNome : "", rc, 38.0f, 4.0f, 1.0f);
    ui_titulo_que_cabe(d->pediuNome ? d->pediuNome : "", xt + wt * 0.5f, rc.y - 44.0f, 40.0f, wt,
                       tema_cor_texto_da_dupla(d->pediuAssento % 2));
    ui_texto_que_cabe(TextFormat("pediu %s · vale %d", d->nomePedido, d->valorPedido), xt + wt * 0.5f, rc.y + 4.0f,
                      30.0f, wt, TEMA_COR_TEXTO);
    for (int i = 0; i < n; i++) botao_de_decisao(&b[i], i + 1, consequencia(d, b[i].acao), destaque[b[i].acao]);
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
    /* teclas 1, 2, 3 no painel de decisao: a ordem em que os botoes aparecem */
    if (dados->resposta && dados->respostaAtiva) {
        const int teclas[3][2] = { { KEY_ONE, KEY_KP_1 }, { KEY_TWO, KEY_KP_2 }, { KEY_THREE, KEY_KP_3 } };
        for (int i = 0; i < n && i < 3; i++)
            if (IsKeyPressed(teclas[i][0]) || IsKeyPressed(teclas[i][1])) clicado = b[i].acao;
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

    if (dados->resposta) desenhar_decisao(dados, b, n);   /* o veu fica atras da linha do topo */
    desenhar_ordem(dados);
    desenhar_placar(dados);
    desenhar_cartas_fortes(dados);
    if (dados->resposta) return;
    for (int i = 0; i < n; i++) {
        UiBotao estado = { destaque[b[i].acao] };   /* o mesmo botao de todas as telas (ui.c) */
        /* PEDIR TRUCO pulsa de leve quando o pedido e possivel */
        if (b[i].acao == HUD_PEDIR_TRUCO && b[i].ativo) {
            float p = respira(dados->tempo, 0.0f);
            Rectangle g = { b[i].area.x - 4 - 5 * p, b[i].area.y - 4 - 5 * p, b[i].area.width + 8 + 10 * p,
                            b[i].area.height + 8 + 10 * p };
            DrawRectangleRounded(g, 0.2f, 8, Fade((Color){ 255, 140, 60, 255 }, 0.15f + 0.25f * p));
        }
        ui_botao_desenhar(&estado, b[i].area, b[i].rotulo, b[i].cor, b[i].tamanhoTexto, b[i].ativo);
    }
}
