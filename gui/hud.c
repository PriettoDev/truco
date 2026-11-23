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
#define COR_JOGOU ((Color){ 178, 168, 148, 255 })   /* quem ja jogou: apagado, mas opaco (regra de leitura) */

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

/* Celula de cada posicao na ordem: 2 x 2, na ordem de leitura. */
static Rectangle celula_da_ordem(int k) {
    Rectangle in = por_dentro(HUD_ORDEM);
    float w = (in.width - 10.0f) * 0.5f, h = 54.0f;
    return (Rectangle){ in.x + (k % 2) * (w + 10.0f), in.y + 34.0f + (k / 2) * (h + 4.0f), w, h };
}

/* O destaque desliza da celula de antes para a nova em ANIMA_HUD_ORDEM
   quando a vez passa (o HUD guarda quem era e quando mudou). */
static Rectangle destaque_animado(const HudDados *d, float *alfa) {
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
    if (pos < 0) return (Rectangle){ 0 };
    if (posAnt < 0) return celula_da_ordem(pos);
    {
        Rectangle a = celula_da_ordem(posAnt), b = celula_da_ordem(pos);
        return (Rectangle){ a.x + (b.x - a.x) * u, a.y + (b.y - a.y) * u, b.width, b.height };
    }
}

/* Um visto desenhado (as fontes nao tem o simbolo): quem ja jogou. */
static void visto(Vector2 c) {
    DrawCircleV(c, 11.0f, (Color){ 46, 120, 64, 255 });
    DrawLineEx((Vector2){ c.x - 5, c.y }, (Vector2){ c.x - 1, c.y + 4 }, 3.0f, TEMA_COR_TEXTO);
    DrawLineEx((Vector2){ c.x - 1, c.y + 4 }, (Vector2){ c.x + 6, c.y - 4 }, 3.0f, TEMA_COR_TEXTO);
}

static void desenhar_ordem(const HudDados *d) {
    Rectangle r = HUD_ORDEM, in = por_dentro(r);
    float alfaDest;
    Rectangle dest = destaque_animado(d, &alfaDest);
    ui_quadro(r, TOPO_BORDA, 1.0f);
    ui_giz(FONTE_TITULO, "ORDEM DA RODADA", in.x + in.width * 0.5f, in.y - 2.0f, 28.0f, TEMA_COR_MOLDURA);
    if (alfaDest > 0.0f && d->destaque >= 0) {
        /* quem joga (ou responde): a faixa do time e um brilho que respira */
        Color cor = cor_cheia(d->destaque % 2);
        float b = respira(d->tempo, 0.0f);
        Rectangle g = { dest.x - 3.0f - 3.0f * b, dest.y - 3.0f - 3.0f * b, dest.width + 6.0f + 6.0f * b,
                        dest.height + 6.0f + 6.0f * b };
        DrawRectangleRounded(g, 0.35f, 8, Fade(ColorBrightness(cor, 0.3f), (0.25f + 0.25f * b) * alfaDest));
        DrawRectangleRounded(dest, 0.35f, 8, Fade(ColorBrightness(cor, -0.5f), alfaDest));
        DrawRectangleRoundedLinesEx(dest, 0.35f, 8, 2.5f, Fade(cor, alfaDest));
    }
    for (int k = 0; k < d->qtdOrdem; k++) {
        int s = d->ordem[k], jogou = d->jogou[k], ehDest = (s == d->destaque);
        Rectangle c = celula_da_ordem(k);
        Vector2 rc = { c.x + 25.0f, c.y + c.height * 0.5f };
        float xn = c.x + 48.0f, wn = c.width - 52.0f, cx = xn + wn * 0.5f;
        const char *nome = d->jogadores[s] ? d->jogadores[s] : "";
        const char *etiqueta = ehDest && d->responde ? "responde" : (s == d->proximo ? "próximo" : NULL);
        Color corNome = jogou && !ehDest ? COR_JOGOU : tema_cor_texto_da_dupla(s % 2);
        if (ehDest) corNome = TEMA_COR_TEXTO;
        retrato_desenhar_ex(s, nome, rc, 20.0f, 3.0f, jogou && !ehDest ? 0.45f : 1.0f);
        if (jogou && !ehDest) visto((Vector2){ rc.x + 15.0f, rc.y + 14.0f });
        if (etiqueta) {
            ui_texto_que_cabe(nome, cx, c.y - 1.0f, 28.0f, wn, corNome);
            ui_texto(etiqueta, cx, c.y + 27.0f, 26.0f, ehDest ? TEMA_COR_MOLDURA : TEMA_COR_TEXTO_2);
        } else {
            ui_texto_que_cabe(nome, cx, c.y + 12.0f, 28.0f, wn, corNome);
        }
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
static void bolinha_rodada(Vector2 c, int resultado, float alfa) {
    const float raio = 11.0f;
    if (resultado == INDEFINIDO) {
        DrawCircleLinesV(c, raio, TEMA_COR_TEXTO_2);   /* ainda nao jogada */
        return;
    }
    if (alfa < 1.0f) DrawCircleLinesV(c, raio, Fade(TEMA_COR_TEXTO_2, 1.0f - alfa));   /* apagando no recolher */
    DrawCircleV(c, raio, Fade(resultado == EMPATE ? HUD_COR_EMPATE : cor_cheia(resultado), alfa));
    DrawCircleLinesV(c, raio, Fade(TEMA_COR_TEXTO, 0.7f * alfa));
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
        if (k < pontos) DrawRectangleRounded(m, 0.4f, 4, ColorBrightness(cor, 0.55f));
        else DrawRectangleRoundedLinesEx(m, 0.4f, 4, 1.5f, Fade(TEMA_COR_TEXTO_2, 0.7f));
    }
}

/* Uma metade: o nome atravessando em cima; embaixo a arte na ponta de
   fora, os pontos grandes e a trilha. */
static void metade_do_time(const HudDados *d, int dupla, Rectangle h) {
    int direita = (dupla == 1);   /* o vermelho e espelhado: arte na ponta direita */
    Color cor = cor_cheia(dupla);
    Color escura = ColorBrightness(cor, -0.55f), media = ColorBrightness(cor, -0.3f);
    float s = h.height - 50.0f;
    Rectangle arte = { direita ? h.x + h.width - s - 6.0f : h.x + 6.0f, h.y + 46.0f, s, s };
    Rectangle col = { direita ? h.x + 10.0f : h.x + s + 18.0f, h.y + 44.0f, h.width - s - 30.0f, h.height - 44.0f };
    if (direita) DrawRectangleGradientH((int)h.x, (int)h.y, (int)h.width, (int)h.height, escura, media);
    else DrawRectangleGradientH((int)h.x, (int)h.y, (int)h.width, (int)h.height, media, escura);
    ui_giz_que_cabe(FONTE_TITULO, d->times[dupla] ? d->times[dupla] : "", h.x + h.width * 0.5f, h.y + 2.0f, 40.0f,
                    h.width - 16.0f, TEMA_COR_TEXTO);
    arte_do_time(dupla, arte, d->tempo);
    ui_giz(FONTE_TITULO, TextFormat("%d", d->pontos[dupla]), col.x + col.width * 0.5f, col.y - 4.0f, 66.0f,
           TEMA_COR_TEXTO);
    trilha(d->pontos[dupla], (Rectangle){ col.x, col.y + col.height - 18.0f, col.width, 12.0f }, direita, cor);
}

/* "VALE 1 -> 3?" enquanto o pedido nao foi respondido, pulsando. A seta
   vem da fonte de naipes: as de titulo e de texto nao tem U+2192
   (conferir_fontes.py), entao o trecho e desenhado em tres pedacos. */
#define SETA "\xE2\x86\x92"   /* U+2192 em UTF-8, igual em qualquer compilador */
#define CHIP_ESCURO ((Color){ 30, 20, 12, 255 })   /* texto escuro no dourado */

static void meio_do_placar(const HudDados *d, Rectangle m) {
    float cx = m.x + m.width * 0.5f;
    Rectangle chip = { m.x + 8.0f, m.y + 6.0f, m.width - 16.0f, m.height - 44.0f };
    DrawRectangleRec(m, (Color){ 26, 22, 20, 255 });
    if (d->valorPedido > 0) {
        float pulso = 0.5f + 0.5f * sinf(d->tempo * 2.0f * PI / ANIMA_HUD_PULSO);
        const float tam = 42.0f, tamSeta = 34.0f, folga = 4.0f;
        const char *antes = TextFormat("%d", d->valorMao);
        char depois[16];
        Vector2 mA, mS, mD;
        float x, y = chip.y + 40.0f;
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
        ui_titulo(TextFormat("%d", d->valorMao), cx, chip.y + 30.0f, 62.0f, CHIP_ESCURO);
    }
    for (int i = 0; i < 3; i++)
        bolinha_rodada((Vector2){ cx + (i - 1) * 32.0f, m.y + m.height - 18.0f }, d->resultados[i], d->bolinhasAlfa);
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
    const float lv = 70.0f, av = lv * DESENHO_CARTA_PROPORCAO;    /* vira */
    const float lm = 62.0f, am = lm * DESENHO_CARTA_PROPORCAO;    /* manilhas */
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

    desenhar_ordem(dados);
    desenhar_placar(dados);
    desenhar_cartas_fortes(dados);
    for (int i = 0; i < n; i++) {
        UiBotao estado = { destaque[b[i].acao] };   /* o mesmo botao de todas as telas (ui.c) */
        ui_botao_desenhar(&estado, b[i].area, b[i].rotulo, b[i].cor, b[i].tamanhoTexto, b[i].ativo);
    }
}
