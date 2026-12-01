#include <math.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>   /* abs */
#include "ui.h"
#include "recursos.h"
#include "som.h"
#include "anima.h"   /* ritmo do icone de tecla */
#include "rlgl.h"    /* triangulos com cor por vertice (sombra redonda) */

#define UI_SUAVIDADE 16.0f   /* rapidez do destaque dos botoes, como no HUD */

void ui_fundo(float alfa) {
    DrawRectangleGradientV(0, 0, 1920, 1080, Fade(TEMA_FUNDO_ESCURO, alfa), Fade((Color){ 46, 28, 18, 255 }, alfa));
    DrawCircleGradient((Vector2){ 960.0f, 560.0f }, 900.0f, Fade(TEMA_FUNDO_LUZ, 0.40f * alfa), Fade(TEMA_FUNDO_LUZ, 0.0f));
}

/* ------------------------------------------------------- quadro de bar */

/* Ruido fixo por pixel (sem rand: o quadro sai igual em toda abertura). */
static float ruido(int x, int y) {
    unsigned h = (unsigned)x * 374761393u + (unsigned)y * 668265263u;
    h = (h ^ (h >> 13)) * 1274126177u;
    return (float)((h ^ (h >> 16)) & 0xFFFF) / 65535.0f;
}

static Color misturar(Color a, Color b, float t) {
    if (t < 0.0f) t = 0.0f;
    if (t > 1.0f) t = 1.0f;
    return (Color){ (unsigned char)(a.r + (b.r - a.r) * t), (unsigned char)(a.g + (b.g - a.g) * t),
                    (unsigned char)(a.b + (b.b - a.b) * t), 255 };
}

/* O provisorio do ui/quadro.png, gerado uma vez com o mesmo tamanho e as
   mesmas fatias da arte: trocar pelo arquivo nao muda nada no resto. Duas
   madeiras: a escura de sempre (na mesa, perto das cartas) e a CARAMELO
   (perto de #B8743E) dos paineis sobre cenario, que precisam se separar
   de uma parede pintada, quente e escura. */
static Texture2D quadro_provisorio(int cenario) {
    static Texture2D t[2];
    static int pronto[2];
    const int L = TEMA_QUADRO_LADO, F = TEMA_QUADRO_FATIA;
    const int moldura = F - 8;   /* madeira; os 8 px de dentro sao a sombra da moldura na lousa */
    const Color madeiraEscura = cenario ? (Color){ 140, 84, 44, 255 } : (Color){ 74, 42, 22, 255 };
    const Color madeiraClara = cenario ? (Color){ 214, 146, 84, 255 } : (Color){ 150, 96, 52, 255 };
    const Color lousa = { 34, 42, 38, 255 }, giz = { 120, 130, 124, 255 };
    Image img;
    cenario = cenario ? 1 : 0;
    if (pronto[cenario]) return t[cenario];
    img = GenImageColor(L, L, BLANK);
    for (int y = 0; y < L; y++) {
        for (int x = 0; x < L; x++) {
            int dx = x < L - 1 - x ? x : L - 1 - x, dy = y < L - 1 - y ? y : L - 1 - y;
            int d = dx < dy ? dx : dy;
            Color c;
            if (d < moldura) {
                /* Tabua: o veio corre ao longo do lado (horizontal em cima e
                   embaixo, vertical dos lados), com meia-esquadria nos cantos. */
                int vertical = dx < dy;
                float ao_longo = vertical ? (float)y : (float)x, atraves = vertical ? (float)dx : (float)dy;
                float veio = 0.5f + 0.5f * sinf(atraves * 0.55f + sinf(ao_longo * 0.045f + atraves * 0.2f) * 2.4f);
                float luz = 0.25f + 0.55f * veio + 0.12f * (ruido(x, y) - 0.5f);
                if (d < 4) luz += 0.25f;                          /* quina de fora pega luz */
                if (d >= moldura - 5) luz -= 0.30f;               /* quina de dentro, em sombra */
                if (abs(dx - dy) < 2 && d < moldura) luz -= 0.25f;   /* a emenda da esquadria */
                c = misturar(madeiraEscura, madeiraClara, luz);
            } else {
                /* Lousa: ruido fino, manchas de giz apagado e a sombra da
                   moldura perto da borda. */
                float mancha = 0.5f + 0.5f * sinf(x * 0.021f + 1.3f) * sinf(y * 0.017f + 0.4f);
                float t2 = 0.05f * mancha * mancha + 0.05f * (ruido(x, y) - 0.5f);
                c = misturar(lousa, giz, t2 + 0.02f);
                if (d < F) c = misturar(c, BLACK, (float)(F - d) / 8.0f * 0.55f);
            }
            ImageDrawPixel(&img, x, y, c);
        }
    }
    /* os pregos dos cantos */
    for (int k = 0; k < 4; k++) {
        int px = (k % 2) ? L - moldura / 2 : moldura / 2, py = (k / 2) ? L - moldura / 2 : moldura / 2;
        ImageDrawCircle(&img, px + 1, py + 2, 6, (Color){ 30, 18, 10, 200 });
        ImageDrawCircle(&img, px, py, 6, (Color){ 120, 116, 108, 255 });
        ImageDrawCircle(&img, px - 2, py - 2, 2, (Color){ 210, 206, 196, 255 });
    }
    t[cenario] = LoadTextureFromImage(img);
    UnloadImage(img);
    SetTextureFilter(t[cenario], TEXTURE_FILTER_BILINEAR);
    pronto[cenario] = 1;
    return t[cenario];
}

/* Desenha a textura em 9 fatias: fw e fh sao a fatia NA IMAGEM, borda e a
   largura dela NA TELA. Cantos sem deformar, bordas esticando no
   comprimento, o meio nos dois sentidos. */
static void nove_fatias_tinta(Texture2D t, float fw, float fh, Rectangle r, float borda, Color tinta) {
    float b = borda, metade = (r.width < r.height ? r.width : r.height) * 0.5f;
    float sx[4] = { 0, fw, t.width - fw, (float)t.width }, sy[4] = { 0, fh, t.height - fh, (float)t.height };
    float dx[4], dy[4];
    if (b > metade) b = metade;
    dx[0] = r.x; dx[1] = r.x + b; dx[2] = r.x + r.width - b; dx[3] = r.x + r.width;
    dy[0] = r.y; dy[1] = r.y + b; dy[2] = r.y + r.height - b; dy[3] = r.y + r.height;
    for (int i = 0; i < 3; i++)
        for (int j = 0; j < 3; j++)
            DrawTexturePro(t, (Rectangle){ sx[j], sy[i], sx[j + 1] - sx[j], sy[i + 1] - sy[i] },
                           (Rectangle){ dx[j], dy[i], dx[j + 1] - dx[j], dy[i + 1] - dy[i] }, (Vector2){ 0, 0 }, 0.0f,
                           tinta);
}

static void nove_fatias(Texture2D t, float fw, float fh, Rectangle r, float borda, float alfa) {
    nove_fatias_tinta(t, fw, fh, r, borda, Fade(WHITE, alfa));
}

/* ------------------------------------------------------ sombra e brilho */

/* A textura da sombra: um quadrado branco cuja opacidade e a de um
   retangulo arredondado borrado. SOMBRA_FATIA px de cada lado sao a
   fatia: metade fora da borda da forma (onde esmaece ate zero) e metade
   dentro (onde chega ao cheio); o canto e um quarto de circulo do raio de
   meia fatia. Branca para servir as duas coisas: tingida de preto e a
   sombra, de dourado (aditiva) e o halo. Gerada uma vez, como o quadro
   provisorio. */
#define SOMBRA_FATIA 32
static Texture2D textura_sombra(void) {
    static Texture2D t;
    static int pronto = 0;
    const int n = 2 * SOMBRA_FATIA + 2;
    const float meia = SOMBRA_FATIA * 0.5f;
    Image img;
    if (pronto) return t;
    img = GenImageColor(n, n, BLANK);
    for (int y = 0; y < n; y++)
        for (int x = 0; x < n; x++) {
            /* distancia ate o "esqueleto" (o miolo menos o raio do canto) */
            float px = x + 0.5f, py = y + 0.5f;
            float qx = fmaxf(0.0f, SOMBRA_FATIA - fminf(px, n - px)), qy = fmaxf(0.0f, SOMBRA_FATIA - fminf(py, n - py));
            float s = (sqrtf(qx * qx + qy * qy) - meia) / meia;   /* -1 no cheio, 0 na borda, +1 no fim */
            float u = fminf(1.0f, fmaxf(0.0f, (s + 1.0f) * 0.5f));
            /* esmaece sem degrau: suave nas duas pontas (smoothstep) */
            float a = 1.0f - u * u * (3.0f - 2.0f * u);
            ImageDrawPixel(&img, x, y, (Color){ 255, 255, 255, (unsigned char)(255.0f * a + 0.5f) });
        }
    t = LoadTextureFromImage(img);
    UnloadImage(img);
    SetTextureFilter(t, TEXTURE_FILTER_BILINEAR);
    pronto = 1;
    return t;
}

/* A forma r, espalhando e (metade fora, metade dentro da borda: a fatia na
   tela e 2e). Forma pequena: o espalhamento encolhe para caber. */
static void sombra_tingida(Rectangle r, float e, Color tinta) {
    float limite = fminf(r.width, r.height) * 0.5f;
    if (e > limite) e = limite;
    if (e < 1.0f || tinta.a == 0) return;
    nove_fatias_tinta(textura_sombra(), (float)SOMBRA_FATIA, (float)SOMBRA_FATIA,
                      (Rectangle){ r.x - e, r.y - e, r.width + 2.0f * e, r.height + 2.0f * e }, 2.0f * e, tinta);
}

void ui_sombra(Rectangle r, float deslocamento, float espalhamento, float opacidade) {
    if (opacidade <= 0.0f) return;
    sombra_tingida((Rectangle){ r.x, r.y + deslocamento, r.width, r.height }, espalhamento, Fade(BLACK, opacidade));
}

void ui_sombra_tecla(Rectangle r, float alfa) {
    ui_sombra(r, TEMA_SOMBRA_TECLA_DY, TEMA_SOMBRA_TECLA_ESPALHA, TEMA_SOMBRA_TECLA_OPAC * alfa);
}

void ui_sombra_peca(Rectangle r, float alfa) {
    ui_sombra(r, TEMA_SOMBRA_PECA_DY, TEMA_SOMBRA_PECA_ESPALHA, TEMA_SOMBRA_PECA_OPAC * alfa);
}

void ui_sombra_painel(Rectangle r, float alfa) {
    ui_sombra(r, TEMA_SOMBRA_PAINEL_DY, TEMA_SOMBRA_PAINEL_ESPALHA, TEMA_SOMBRA_PAINEL_OPAC * alfa);
}

void ui_sombra_circulo(Vector2 c, float raio, float deslocamento, float espalhamento, float opacidade) {
    /* aneis com a opacidade por vertice, na mesma curva da textura: cheia
       ate raio - e, metade na borda, zero em raio + e */
    const int passos = 8, lados = 48;
    float e = fminf(espalhamento, raio);
    if (opacidade <= 0.0f) return;
    c.y += deslocamento;
    DrawCircleV(c, raio - e, Fade(BLACK, opacidade));
    rlBegin(RL_TRIANGLES);
    for (int k = 0; k < passos; k++) {
        float r0 = raio - e + 2.0f * e * k / passos, r1 = raio - e + 2.0f * e * (k + 1) / passos;
        float u0 = (float)k / passos, u1 = (float)(k + 1) / passos;
        unsigned char a0 = (unsigned char)(255.0f * opacidade * (1.0f - u0 * u0 * (3.0f - 2.0f * u0)));
        unsigned char a1 = (unsigned char)(255.0f * opacidade * (1.0f - u1 * u1 * (3.0f - 2.0f * u1)));
        for (int i = 0; i < lados; i++) {
            float g0 = 2.0f * PI * i / lados, g1 = 2.0f * PI * (i + 1) / lados;
            Vector2 f0 = { c.x + cosf(g0) * r1, c.y + sinf(g0) * r1 }, d0 = { c.x + cosf(g0) * r0, c.y + sinf(g0) * r0 };
            Vector2 f1 = { c.x + cosf(g1) * r1, c.y + sinf(g1) * r1 }, d1 = { c.x + cosf(g1) * r0, c.y + sinf(g1) * r0 };
            /* mesma ordem dos vertices do DrawRing da raylib (frente para a tela) */
            rlColor4ub(0, 0, 0, a1); rlVertex2f(f0.x, f0.y);
            rlColor4ub(0, 0, 0, a0); rlVertex2f(d0.x, d0.y);
            rlColor4ub(0, 0, 0, a0); rlVertex2f(d1.x, d1.y);
            rlColor4ub(0, 0, 0, a0); rlVertex2f(d1.x, d1.y);
            rlColor4ub(0, 0, 0, a1); rlVertex2f(f1.x, f1.y);
            rlColor4ub(0, 0, 0, a1); rlVertex2f(f0.x, f0.y);
        }
    }
    rlEnd();
}

void ui_brilho(Rectangle r, float espalhamento, Color cor, float intensidade) {
    if (intensidade <= 0.0f) return;
    /* aditivo: a luz soma a madeira (clareia), nunca a cobre de dourado */
    BeginBlendMode(BLEND_ADDITIVE);
    sombra_tingida(r, espalhamento, Fade(cor, intensidade));
    EndBlendMode();
}

static void anotar_quadro(Rectangle r, float margem);
static void anotar_cenario(Rectangle r);

/* sombra macia no que esta atras, para o quadro descolar da mesa (os
   grandes mais forte; sobre o cenario, a mais forte de todas) */
static void sombra_do_quadro(Rectangle r, float alfa, int cenario) {
    if (cenario) ui_sombra(r, TEMA_SOMBRA_CENARIO_DY, TEMA_SOMBRA_CENARIO_ESPALHA, TEMA_SOMBRA_CENARIO_OPAC * alfa);
    else if (r.height >= TEMA_SOMBRA_PAINEL_ALTURA) ui_sombra_painel(r, alfa);
    else ui_sombra_peca(r, alfa);
}

/* O quadro EM CODIGO (o provisorio): todas as pecas pequenas, o topo da
   partida e, sem a arte, os paineis grandes. O conteudo pode chegar ate a
   metade da moldura. */
static void desenhar_quadro(Rectangle r, float borda, float alfa, int cenario) {
    Texture2D t = quadro_provisorio(cenario);
    anotar_quadro(r, borda * 0.5f);
    sombra_do_quadro(r, alfa, cenario);
    nove_fatias(t, TEMA_QUADRO_FATIA, TEMA_QUADRO_FATIA, r, borda, alfa);
    /* O FIO DOURADO na beirada de toda moldura em codigo (campos,
       plaquinhas, ESC, abertura, o topo da partida e o provisorio dos
       paineis grandes): combina com o filete da arte dos paineis grandes.
       2 px nas molduras largas, 1,5 nas finas (a dos campos tem 9). */
    DrawRectangleLinesEx(r, borda >= 16.0f ? 2.0f : 1.5f, Fade(TEMA_COR_MOLDURA, alfa));
    if (cenario) {
        /* e, so no provisorio de cenario, um fio escuro por dentro, na
           quina da madeira com a lousa (onde a madeira acaba na fatia:
           F - 8 de F) */
        float dentro = borda * (TEMA_QUADRO_FATIA - 8) / TEMA_QUADRO_FATIA;
        DrawRectangleLinesEx((Rectangle){ r.x + dentro - 1.0f, r.y + dentro - 1.0f, r.width - 2.0f * dentro + 2.0f,
                                          r.height - 2.0f * dentro + 2.0f },
                             2.0f, Fade(TEMA_COR_CONTORNO, alfa));
    }
    if (cenario) anotar_cenario(r);
}

/* A ARTE ui/quadro.png nos paineis grandes, com 44 px de borda; devolve 0
   sem o arquivo (quem chama usa o quadro em codigo). O conteudo fica
   dentro da lousa dela (UI_PAINEL_ARTE_MARGEM), nao so da metade da
   moldura: a madeira e o filete sao largos. */
static int desenhar_arte(Rectangle r, float alfa, int cenario) {
    Texture2D t;
    if (!recurso_existe(REC_UI_QUADRO)) return 0;
    t = recurso_textura(REC_UI_QUADRO);
    anotar_quadro(r, UI_PAINEL_ARTE_MARGEM);
    sombra_do_quadro(r, alfa, cenario);
    /* a fatia na imagem acompanha o tamanho dela (uma arte com o dobro
       tem fatias com o dobro) */
    nove_fatias(t, (float)t.width * TEMA_QUADRO_ARTE_FATIA / TEMA_QUADRO_ARTE_LADO,
                (float)t.height * TEMA_QUADRO_ARTE_FATIA / TEMA_QUADRO_ARTE_LADO, r, UI_PAINEL_ARTE_BORDA, alfa);
    if (cenario) anotar_cenario(r);
    return 1;
}

void ui_quadro(Rectangle r, float borda, float alfa) {
    desenhar_quadro(r, borda, alfa, 0);
}

void ui_quadro_fino(Rectangle r, float borda, float alfa) {
    Texture2D m;
    float k;
    if (!recurso_existe(REC_UI_MOLDURA_FINA)) {
        desenhar_quadro(r, borda, alfa, 0);
        return;
    }
    m = recurso_textura(REC_UI_MOLDURA_FINA);
    k = (float)m.width / TEMA_MOLDURA_FINA_LADO;   /* uma arte maior tem fatias maiores */
    anotar_quadro(r, borda * 0.5f);
    sombra_do_quadro(r, alfa, 0);
    /* a lousa por baixo: so a fatia do meio do quadro em codigo, ate a
       metade da madeira (a curva de dentro dos cantos mostra a lousa) */
    nove_fatias(quadro_provisorio(0), TEMA_QUADRO_FATIA, TEMA_QUADRO_FATIA,
                (Rectangle){ r.x + borda * 0.5f, r.y + borda * 0.5f, r.width - borda, r.height - borda }, 0.0f, alfa);
    /* a moldura: a faixa da imagem vira 'borda' px na tela, e o canto, a
       fatia na mesma escala */
    nove_fatias(m, TEMA_MOLDURA_FINA_FATIA * k, TEMA_MOLDURA_FINA_FATIA * k, r,
                borda * TEMA_MOLDURA_FINA_FATIA / TEMA_MOLDURA_FINA_FAIXA, alfa);
}

void ui_quadro_fino_cor(Rectangle r, float borda, Color fundo, float alfa) {
    Texture2D m;
    float k;
    /* o fundo de cor solida, ate a metade da madeira (a curva de dentro
       dos cantos mostra a cor, como mostra a lousa no ui_quadro_fino) */
    Rectangle dentro = { r.x + borda * 0.5f, r.y + borda * 0.5f, r.width - borda, r.height - borda };
    if (!recurso_existe(REC_UI_MOLDURA_FINA)) {
        desenhar_quadro(r, borda, alfa, 0);
        DrawRectangleRec((Rectangle){ r.x + borda, r.y + borda, r.width - 2.0f * borda, r.height - 2.0f * borda },
                         Fade(fundo, alfa));
        return;
    }
    m = recurso_textura(REC_UI_MOLDURA_FINA);
    k = (float)m.width / TEMA_MOLDURA_FINA_LADO;
    anotar_quadro(r, borda * 0.5f);
    sombra_do_quadro(r, alfa, 0);
    DrawRectangleRec(dentro, Fade(fundo, alfa));
    nove_fatias(m, TEMA_MOLDURA_FINA_FATIA * k, TEMA_MOLDURA_FINA_FATIA * k, r,
                borda * TEMA_MOLDURA_FINA_FATIA / TEMA_MOLDURA_FINA_FAIXA, alfa);
}

void ui_painel_cenario(Rectangle r, float alfa) {
    if (!desenhar_arte(r, alfa, 1)) desenhar_quadro(r, UI_QUADRO_BORDA, alfa, 1);
}

float ui_painel_margem(void) {
    return recurso_existe(REC_UI_QUADRO) ? UI_PAINEL_ARTE_MARGEM : UI_QUADRO_BORDA;
}

void ui_painel_arte(Rectangle r, float alfa) {
    if (!desenhar_arte(r, alfa, 0)) desenhar_quadro(r, UI_QUADRO_BORDA, alfa, 0);
}

void ui_cenario_escurecer(Rectangle area, float alfa) {
    /* A mesma textura macia da sombra, bem maior que a area: cheia no
       miolo (atras dos quadros), esmaecendo sem degrau ate zero longe
       deles. Metade do degrade fica fora da area, metade dentro. */
    const float e = TEMA_CENARIO_MANCHA_ESPALHA, folga = e * 0.5f;
    sombra_tingida((Rectangle){ area.x - folga, area.y - folga, area.width + 2.0f * folga, area.height + 2.0f * folga }, e,
                   Fade(BLACK, TEMA_CENARIO_MANCHA_OPAC * alfa));
}

void ui_painel_ex(Rectangle r, float alfa) {
    ui_quadro(r, UI_QUADRO_BORDA, alfa);
}

void ui_painel(Rectangle r) {
    ui_painel_ex(r, 1.0f);
}

/* ---------------------------------------------------------------- texto */

static UiTextoVisto *vistos;
static int vistosMax, *vistosQtd, ocultarTexto, textoIsento;

/* Os quadros e elementos da tela que esta sendo anotada. */
#define UI_MAX_QUADROS   48
#define UI_MAX_ELEMENTOS 256
static struct { Rectangle r; float margem; } quadros[UI_MAX_QUADROS];
static struct { Rectangle r; char nome[40]; } elementos[UI_MAX_ELEMENTOS];
static int qtdQuadros, qtdElementos;
/* Os paineis sobre cenario da tela anotada (contraste da borda, leitura.c). */
#define UI_MAX_CENARIO 8
static Rectangle cenarios[UI_MAX_CENARIO];
static int qtdCenarios;

static void anotar_cenario(Rectangle r) {
    if (!vistos || qtdCenarios >= UI_MAX_CENARIO) return;
    cenarios[qtdCenarios++] = r;
}

int ui_leitura_cenarios(Rectangle *saida, int max) {
    int n = qtdCenarios < max ? qtdCenarios : max;
    for (int i = 0; i < n; i++) saida[i] = cenarios[i];
    return n;
}

void ui_leitura_anotar(UiTextoVisto *v, int max, int *qtd) {
    vistos = v;
    vistosMax = max;
    vistosQtd = qtd;
    if (qtd) *qtd = 0;
    if (v) qtdQuadros = qtdElementos = qtdCenarios = 0;   /* tela nova */
}

void ui_leitura_elemento(Rectangle r, const char *nome) {
    if (!vistos || qtdElementos >= UI_MAX_ELEMENTOS) return;
    elementos[qtdElementos].r = r;
    snprintf(elementos[qtdElementos].nome, sizeof elementos[qtdElementos].nome, "%s", nome);
    qtdElementos++;
}

static void anotar_quadro(Rectangle r, float margem) {
    if (!vistos || qtdQuadros >= UI_MAX_QUADROS) return;
    quadros[qtdQuadros].r = r;
    quadros[qtdQuadros].margem = margem;
    qtdQuadros++;
}

/* Cabe dentro do quadro: a 'margem' a partir da beirada (no quadro em
   codigo, a metade da moldura: o texto pode chegar perto da madeira, nunca
   passar por cima dela; na arte, a lousa inteira), 1 px de folga no
   arredondamento. */
static int cabe_no_quadro(Rectangle c, Rectangle q, float margem) {
    float m = margem - 1.0f;
    return c.x >= q.x + m && c.y >= q.y + m && c.x + c.width <= q.x + q.width - m && c.y + c.height <= q.y + q.height - m;
}

static int vazou(Rectangle c, const char *nome, const char *tela) {
    int encosta = 0;
    for (int k = 0; k < qtdQuadros; k++) {
        if (!CheckCollisionRecs(c, quadros[k].r)) continue;
        encosta = 1;
        if (cabe_no_quadro(c, quadros[k].r, quadros[k].margem)) return 0;
    }
    if (encosta)
        TraceLog(LOG_WARNING, "CONFERENCIA: quadros: \"%s\" sai do quadro em %s (%.0f,%.0f %.0fx%.0f)", nome, tela, c.x, c.y,
                 c.width, c.height);
    return encosta;
}

int ui_conferir_quadros(const UiTextoVisto *v, int qtd, const char *tela, int *conferidos) {
    int achou = 0;
    for (int i = 0; i < qtd; i++) achou += vazou(v[i].caixa, v[i].texto, tela);
    for (int i = 0; i < qtdElementos; i++) achou += vazou(elementos[i].r, elementos[i].nome, tela);
    if (conferidos) *conferidos += qtd + qtdElementos;
    return achou;
}

void ui_leitura_ocultar(int ocultar) {
    ocultarTexto = ocultar;
}

Vector2 ui_medir(FonteId fonte, const char *texto, float tamanho, float espaco) {
    return MeasureTextEx(recurso_fonte(fonte), texto, tamanho, espaco);
}

void ui_escrever(FonteId fonte, const char *texto, Vector2 pos, float tamanho, float espaco, Color cor) {
    if (vistos && vistosQtd && *vistosQtd < vistosMax && texto[0] != '\0') {
        UiTextoVisto *v = &vistos[(*vistosQtd)++];
        Vector2 m = ui_medir(fonte, texto, tamanho, espaco);
        v->caixa = (Rectangle){ pos.x, pos.y, m.x, m.y };
        v->tamanho = tamanho;
        v->cor = cor;
        v->isento = textoIsento;
        snprintf(v->texto, sizeof v->texto, "%s", texto);
    }
    if (!ocultarTexto) DrawTextEx(recurso_fonte(fonte), texto, pos, tamanho, espaco, cor);
}

static void centro(FonteId f, const char *texto, float cx, float y, float tamanho, Color cor) {
    Vector2 m = ui_medir(f, texto, tamanho, 1.0f);
    ui_escrever(f, texto, (Vector2){ cx - m.x * 0.5f, y }, tamanho, 1.0f, cor);
}

void ui_titulo(const char *texto, float cx, float y, float tamanho, Color cor) {
    centro(FONTE_TITULO, texto, cx, y, tamanho, cor);
}

void ui_texto(const char *texto, float cx, float y, float tamanho, Color cor) {
    centro(FONTE_TEXTO, texto, cx, y, tamanho, cor);
}

static float que_cabe(FonteId f, const char *texto, float tamanho, float largura) {
    Vector2 m = ui_medir(f, texto, tamanho, 1.0f);
    return (m.x > largura && m.x > 0.0f) ? tamanho * largura / m.x : tamanho;
}

void ui_titulo_que_cabe(const char *texto, float cx, float y, float tamanho, float largura, Color cor) {
    centro(FONTE_TITULO, texto, cx, y, que_cabe(FONTE_TITULO, texto, tamanho, largura), cor);
}

void ui_texto_que_cabe(const char *texto, float cx, float y, float tamanho, float largura, Color cor) {
    centro(FONTE_TEXTO, texto, cx, y, que_cabe(FONTE_TEXTO, texto, tamanho, largura), cor);
}

void ui_titulo_contornado(const char *texto, float cx, float y, float tamanho, float largura, Color cor) {
    const float c = TEMA_TITULO_CONTORNO, a = cor.a / 255.0f;
    float tam = que_cabe(FONTE_TITULO, texto, tamanho, largura - 2.0f * c);
    Vector2 m = ui_medir(FONTE_TITULO, texto, tam, 1.0f), p = { cx - m.x * 0.5f, y };
    Font f = recurso_fonte(FONTE_TITULO);
    /* Sombra macia sem shader: o texto escuro repetido em aneis em volta de
       um ponto abaixo, cada copia bem fraca; as copias somam no miolo e
       esmaecem para fora (a mesma ideia da ui_sombra, so que na forma das
       letras). So para baixo, como todas as sombras da interface. */
    for (int r = 1; r <= 3; r++)
        for (int k = 0; k < 12; k++) {
            float ang = k * 2.0f * PI / 12.0f, d = r * 4.0f;
            DrawTextEx(f, texto, (Vector2){ p.x + d * cosf(ang), p.y + 8.0f + d * sinf(ang) }, tam, 1.0f,
                       Fade(BLACK, 0.05f * a));
        }
    /* Contorno: o texto escuro deslocado em volta, em 24 direcoes e 4
       raios ate c (um raio so deixaria buracos nas curvas das letras). Fora
       do ui_escrever: e o fundo das letras, nao outro texto (a conferencia
       de leitura mede o creme contra ele). */
    {   /* num FADE (a < 1), cada copia leva so o alfa que, somado ao das
           outras que caem no mesmo ponto (umas 48), da o alfa pedido: sem
           isso o contorno saturava e o texto meio apagado aparecia como
           uma mancha escura. Aceso (a = 1), igual a antes. */
        float ac = a >= 1.0f ? 1.0f : 1.0f - powf(1.0f - a, 1.0f / 48.0f);
        for (int r = 1; r <= 4; r++)
            for (int k = 0; k < 24; k++) {
                float ang = k * 2.0f * PI / 24.0f, d = c * r / 4.0f;
                DrawTextEx(f, texto, (Vector2){ p.x + d * cosf(ang), p.y + d * sinf(ang) }, tam, 1.0f,
                           Fade(TEMA_COR_CONTORNO, ac));
            }
    }
    ui_escrever(FONTE_TITULO, texto, p, tam, 1.0f, cor);
}

void ui_giz(FonteId fonte, const char *texto, float cx, float y, float tamanho, Color cor) {
    Vector2 m = ui_medir(fonte, texto, tamanho, 1.0f);
    Vector2 p = { cx - m.x * 0.5f, y };
    /* o po do giz: o mesmo texto, fraco e um pouco deslocado (direto na
       raylib: nao e um texto a mais para a conferencia) */
    if (!ocultarTexto) {
        Font f = recurso_fonte(fonte);
        Color po = Fade(cor, 0.16f * cor.a / 255.0f);
        DrawTextEx(f, texto, (Vector2){ p.x + 1.5f, p.y + 1.0f }, tamanho, 1.0f, po);
        DrawTextEx(f, texto, (Vector2){ p.x - 1.0f, p.y + 1.5f }, tamanho, 1.0f, po);
    }
    ui_escrever(fonte, texto, p, tamanho, 1.0f, cor);
}

void ui_giz_que_cabe(FonteId fonte, const char *texto, float cx, float y, float tamanho, float largura, Color cor) {
    ui_giz(fonte, texto, cx, y, que_cabe(fonte, texto, tamanho, largura), cor);
}

int ui_sobre(Rectangle r, Vector2 mouse) {
    return CheckCollisionPointRec(mouse, r);
}

int ui_botao_atualizar(UiBotao *b, Rectangle r, int ativo, Vector2 mouse, int clique, float dt) {
    int sobre = ativo && ui_sobre(r, mouse);
    float passo = 1.0f - expf(-UI_SUAVIDADE * dt);   /* igual em qualquer FPS */
    b->destaque += ((sobre ? 1.0f : 0.0f) - b->destaque) * passo;
    if (sobre && clique) som_tocar(SOM_CLIQUE);
    return sobre && clique;
}

void ui_botao_desenhar(const UiBotao *b, Rectangle r, const char *rotulo, Color cor, float tamanhoTexto, int ativo) {
    float d = b ? b->destaque : 0.0f, escala = 1.0f + 0.05f * d;
    Rectangle e = { r.x + r.width * (1.0f - escala) * 0.5f, r.y + r.height * (1.0f - escala) * 0.5f,
                    r.width * escala, r.height * escala };
    Color fundo = ativo ? ColorBrightness(cor, 0.25f * d) : UI_COR_DESLIGADO;
    /* desligado: cinza e texto apagado, para ninguem achar que travou */
    Color texto = ativo ? TEMA_COR_TEXTO : Fade(TEMA_COR_TEXTO, 0.45f);
    int isentoAntes = textoIsento;
    /* COR SOLIDA (a moldura de madeira fica so nos paineis): sombra, a placa
       na cor do botao e um contorno creme que acende com o mouse em cima. */
    ui_sombra_peca(e, 1.0f);
    DrawRectangleRounded(e, 0.35f, 10, fundo);
    DrawRectangleRoundedLinesEx(e, 0.35f, 10, 3.0f, Fade(texto, 0.5f + 0.5f * d));
    ui_leitura_elemento(e, rotulo[0] ? rotulo : "botao");
    textoIsento = !ativo;   /* o cinza do desligado e de proposito */
    ui_titulo(rotulo, e.x + e.width * 0.5f, e.y + (e.height - tamanhoTexto * escala) * 0.5f, tamanhoTexto * escala,
              texto);
    textoIsento = isentoAntes;
}

/* ---------------------------------------------------------------- tecla */

#define TECLA_LETRA_ESCURA ((Color){ 30, 20, 12, 255 })
#define TECLA_LATERAL      ((Color){ 150, 132, 104, 255 })

static float tecla_tamanho_letra(float altura) {
    float t = altura * 0.42f;
    return t < TEMA_TEXTO_MIN ? TEMA_TEXTO_MIN : t;
}

static int tecla_eh_seta(const char *rotulo) {
    return (rotulo[0] == '<' || rotulo[0] == '>') && rotulo[1] == '\0';
}

float ui_tecla_largura(const char *rotulo, float altura) {
    float w = altura * 1.05f;
    if (!tecla_eh_seta(rotulo)) {
        float txt = ui_medir(FONTE_TITULO, rotulo, tecla_tamanho_letra(altura), 1.0f).x + altura * 0.62f;
        if (txt > w) w = txt;
    }
    return w;
}

float ui_tecla_respiro(float tempo) {
    return 0.5f + 0.5f * sinf(tempo * 2.0f * PI / ANIMA_TECLA_RESPIRA);
}

float ui_tecla(const char *rotulo, Vector2 c, float altura, float respiro, float alfa) {
    float escala = 1.0f + 0.05f * respiro, h = altura * escala, w = ui_tecla_largura(rotulo, altura) * escala;
    float lado = h * 0.14f;   /* a lateral que aparece embaixo: da a ideia de tecla de verdade */
    Rectangle corpo = { c.x - w * 0.5f, c.y - (h - lado) * 0.5f, w, h };
    Rectangle tampo = { corpo.x + 3.0f, corpo.y + 2.0f, corpo.width - 6.0f, corpo.height - lado - 2.0f };
    if (alfa <= 0.0f) return w;
    ui_leitura_elemento(corpo, "tecla");
    /* respirando: o halo macio em volta (a mesma peca do brilho do truco) */
    if (respiro > 0.0f) ui_brilho(corpo, 10.0f + 8.0f * respiro, TEMA_HALO_COR, (0.15f + 0.30f * respiro) * alfa);
    ui_sombra_tecla(corpo, alfa);
    DrawRectangleRounded(corpo, 0.3f, 8, Fade(TECLA_LATERAL, alfa));
    /* sem contorno escuro: a tecla clara com a sombra embaixo ja se le sozinha */
    DrawRectangleRounded(tampo, 0.3f, 8, Fade(TEMA_COR_TEXTO, alfa));
    if (tecla_eh_seta(rotulo)) {
        /* seta desenhada: as fontes de titulo e de texto nao tem U+2190/2192 */
        float s = tampo.height * 0.26f, x = tampo.x + tampo.width * 0.5f, y = tampo.y + tampo.height * 0.5f;
        float dir = rotulo[0] == '>' ? 1.0f : -1.0f;
        Color cor = Fade(TECLA_LETRA_ESCURA, alfa);
        DrawLineEx((Vector2){ x - dir * s * 1.1f, y }, (Vector2){ x + dir * s * 0.2f, y }, s * 0.55f, cor);
        if (dir > 0) DrawTriangle((Vector2){ x + s * 1.1f, y }, (Vector2){ x, y - s * 0.8f }, (Vector2){ x, y + s * 0.8f }, cor);
        else DrawTriangle((Vector2){ x - s * 1.1f, y }, (Vector2){ x, y + s * 0.8f }, (Vector2){ x, y - s * 0.8f }, cor);
    } else {
        float t = tecla_tamanho_letra(altura) * escala;
        ui_titulo(rotulo, tampo.x + tampo.width * 0.5f, tampo.y + (tampo.height - t) * 0.5f, t,
                  Fade(TECLA_LETRA_ESCURA, alfa));
    }
    return w;
}

/* ICONE DE CLIQUE: o corpo de um mouse arredondado, da MESMA altura da
   tecla e da mesma familia (lateral embaixo, tampo creme, a sombra macia da
   tecla), com a linha divisoria no meio e o botao esquerdo preenchido em
   dourado. Respira como a tecla (escala e halo). */
#define CLIQUE_LARGURA 0.62f   /* largura / altura */
static void triangulo_dos_dois_lados(Vector2 a, Vector2 b, Vector2 c, Color cor) {
    /* a raylib descarta o triangulo na ordem "errada"; desenhar nas duas
       ordens garante um (e so um) deles, sem depender do sentido */
    DrawTriangle(a, b, c, cor);
    DrawTriangle(a, c, b, cor);
}
float ui_icone_clique(Vector2 c, float altura, float respiro, float alfa) {
    float escala = 1.0f + 0.05f * respiro, h = altura * escala, w = h * CLIQUE_LARGURA, lado = h * 0.14f;
    Rectangle corpo = { c.x - w * 0.5f, c.y - (h - lado) * 0.5f, w, h };
    Rectangle tampo = { corpo.x + 3.0f, corpo.y + 2.0f, corpo.width - 6.0f, corpo.height - lado - 2.0f };
    float r = tampo.width * 0.5f, cx = tampo.x + r, meio = tampo.y + tampo.height * 0.46f;
    Color ouro = Fade(TEMA_COR_MOLDURA, alfa), linha = Fade(TECLA_LETRA_ESCURA, 0.75f * alfa);
    if (alfa <= 0.0f) return w;
    ui_leitura_elemento(corpo, "clique");
    if (respiro > 0.0f) ui_brilho(corpo, 10.0f + 8.0f * respiro, TEMA_HALO_COR, (0.15f + 0.30f * respiro) * alfa);
    ui_sombra_tecla(corpo, alfa);
    /* roundness 1: as pontas sao meias-voltas, o desenho de um mouse */
    DrawRectangleRounded(corpo, 1.0f, 16, Fade(TECLA_LATERAL, alfa));
    DrawRectangleRounded(tampo, 1.0f, 16, Fade(TEMA_COR_TEXTO, alfa));
    {   /* o botao esquerdo: o quarto de circulo do tampo e o retangulo ate a
           divisa, como um leque de triangulos (sem recorte de tela, que nao
           acompanha a escala da textura no Retina) */
        const int passos = 10;
        float in = 1.5f;   /* a borda creme em volta do dourado */
        Vector2 centro = { tampo.x + r * 0.55f, (tampo.y + r * 0.5f + meio) * 0.5f };
        Vector2 pts[16];
        int n = 0;
        for (int k = 0; k <= passos; k++) {   /* de cima (90 graus) ate a esquerda (180 graus) */
            float ang = PI * 0.5f + PI * 0.5f * k / passos;
            pts[n++] = (Vector2){ cx + (r - in) * cosf(ang), tampo.y + r - (r - in) * sinf(ang) };
        }
        pts[n++] = (Vector2){ tampo.x + in, meio - in };
        pts[n++] = (Vector2){ cx - in, meio - in };
        pts[n++] = (Vector2){ cx - in, tampo.y + in };
        for (int k = 0; k < n; k++) triangulo_dos_dois_lados(centro, pts[k], pts[(k + 1) % n], ouro);
    }
    /* a divisoria no meio, ate onde os botoes acabam, e a base deles */
    DrawLineEx((Vector2){ cx, tampo.y + 1.0f }, (Vector2){ cx, meio }, 2.5f, linha);
    DrawLineEx((Vector2){ tampo.x + 2.0f, meio }, (Vector2){ tampo.x + tampo.width - 2.0f, meio }, 2.0f, linha);
    return w;
}

/* ESPACO e o clique lado a lado (24 px entre os dois), centrados em c,
   respirando juntos: "toque para continuar" sem frase (o fim da mao e a
   VEZ DE). */
#define DICA_CONTINUAR_FOLGA 24.0f
void ui_dica_continuar(Vector2 c, float respiro, float alfa) {
    float wt = ui_dica_largura("ESPAÇO"), wc = UI_DICA_TECLA * CLIQUE_LARGURA;
    float x0 = c.x - (wt + DICA_CONTINUAR_FOLGA + wc) * 0.5f;
    ui_dica("ESPAÇO", (Vector2){ x0 + wt * 0.5f, c.y }, respiro, alfa);
    /* o mesmo deslocamento do ui_dica: corpo inteiro centrado em c */
    ui_icone_clique((Vector2){ x0 + wt + DICA_CONTINUAR_FOLGA + wc * 0.5f, c.y - UI_DICA_TECLA * 0.07f }, UI_DICA_TECLA,
                    respiro, alfa);
}

/* ----------------------------------------------------------------- dica */

float ui_dica_largura(const char *tecla) {
    return ui_tecla_largura(tecla, UI_DICA_TECLA);
}

float ui_dica(const char *tecla, Vector2 c, float respiro, float alfa) {
    /* a tecla desce a lateral (14% da altura) abaixo do centro do tampo:
       sobe metade disso para o corpo inteiro ficar centrado em c */
    return ui_tecla(tecla, (Vector2){ c.x, c.y - UI_DICA_TECLA * 0.07f }, UI_DICA_TECLA, respiro, alfa);
}

void ui_botao_com_dica(const UiBotao *b, Rectangle r, const char *rotulo, const char *tecla, Color cor,
                       float tamanhoTexto, int ativo) {
    float escala = 1.0f + 0.05f * b->destaque, wd = ui_dica_largura(tecla);
    float xd = r.x + 14.0f + wd * 0.5f, xTexto = xd + wd * 0.5f + 8.0f, wTexto = r.x + r.width - 14.0f - xTexto;
    float tam = tamanhoTexto * escala;
    int isentoAntes = textoIsento;
    ui_botao_desenhar(b, r, "", cor, tamanhoTexto, ativo);
    textoIsento = !ativo;   /* desligado: o cinza e de proposito (tecla e rotulo) */
    /* a dica acompanha o crescimento do botao (a mola do destaque) */
    ui_dica(tecla, (Vector2){ r.x + r.width * 0.5f + (xd - r.x - r.width * 0.5f) * escala, r.y + r.height * 0.5f },
            0.0f, ativo ? 1.0f : 0.45f);
    ui_titulo_que_cabe(rotulo, xTexto + wTexto * 0.5f, r.y + (r.height - tam) * 0.5f, tam, wTexto,
                       ativo ? TEMA_COR_TEXTO : Fade(TEMA_COR_TEXTO, 0.45f));
    textoIsento = isentoAntes;
}

/* Onde o texto do campo comeca e o tamanho da letra: o desenho e o clique
   do mouse usam as mesmas contas. */
#define UI_CAMPO_MARGEM 22.0f
static float tamanho_do_campo(Rectangle r) {
    return r.height * 0.52f;
}

/* Largura dos primeiros 'bytes' bytes do texto, na fonte do campo. */
static float largura_ate(const char *texto, int bytes, float tam) {
    char pedaco[64];
    if (bytes <= 0) return 0.0f;
    if (bytes > (int)sizeof pedaco - 1) bytes = (int)sizeof pedaco - 1;
    memcpy(pedaco, texto, (size_t)bytes);
    pedaco[bytes] = '\0';
    return MeasureTextEx(recurso_fonte(FONTE_TEXTO), pedaco, tam, 1.0f).x;
}

void ui_campo(Rectangle r, const char *rotulo, const char *texto, int foco, int cursor, float tempo, Color corFoco) {
    const float tam = tamanho_do_campo(r);
    float y = r.y + (r.height - tam) * 0.5f;
    /* em foco, o rotulo tambem vai para a cor do time (clareada: passa no
       contraste da lousa) */
    ui_escrever(FONTE_TEXTO, rotulo, (Vector2){ r.x + 4.0f, r.y - 36.0f }, 28.0f, 1.0f,
                foco ? ColorBrightness(corFoco, 0.45f) : TEMA_COR_TEXTO_2);
    /* o campo e um quadrinho de lousa: em foco, a lousa ganha um tom da cor
       do time por dentro (sem contorno colorido em volta da madeira) */
    ui_quadro(r, UI_BOTAO_MOLDURA, 1.0f);
    if (foco)
        DrawRectangleRec((Rectangle){ r.x + UI_BOTAO_MOLDURA, r.y + UI_BOTAO_MOLDURA, r.width - 2 * UI_BOTAO_MOLDURA,
                                      r.height - 2 * UI_BOTAO_MOLDURA },
                         Fade(corFoco, 0.16f));
    ui_escrever(FONTE_TEXTO, texto, (Vector2){ r.x + UI_CAMPO_MARGEM, y }, tam, 1.0f, TEMA_COR_TEXTO);
    /* cursor entre as letras, piscando (meio segundo aceso, meio apagado) */
    if (foco && fmodf(tempo, 1.0f) < 0.5f) {
        float x = r.x + UI_CAMPO_MARGEM + largura_ate(texto, cursor, tam) + (cursor > 0 ? 1.0f : -1.0f);
        DrawRectangle((int)x, (int)(y + 2.0f), 3, (int)(tam - 4.0f), corFoco);
    }
}

int ui_campo_letra_no_x(Rectangle r, const char *texto, float x) {
    const float tam = tamanho_do_campo(r);
    float alvo = x - (r.x + UI_CAMPO_MARGEM), antes = 0.0f;
    int letra = 0, n = (int)strlen(texto);
    /* anda letra por letra; o clique cai antes da letra cujo meio ele nao
       passou (UTF-8: os bytes 10xxxxxx continuam a mesma letra) */
    for (int b = 1; b <= n; b++) {
        if (b < n && ((unsigned char)texto[b] & 0xC0) == 0x80) continue;
        float depois = largura_ate(texto, b, tam);
        if (alvo < (antes + depois) * 0.5f) return letra;
        antes = depois;
        letra++;
    }
    return letra;
}
