#include <math.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>   /* abs */
#include "ui.h"
#include "recursos.h"
#include "som.h"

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
   mesmas fatias da arte: trocar pelo arquivo nao muda nada no resto. */
static Texture2D quadro_provisorio(void) {
    static Texture2D t;
    static int pronto;
    const int L = TEMA_QUADRO_LADO, F = TEMA_QUADRO_FATIA;
    const int moldura = F - 8;   /* madeira; os 8 px de dentro sao a sombra da moldura na lousa */
    const Color madeiraEscura = { 74, 42, 22, 255 }, madeiraClara = { 150, 96, 52, 255 };
    const Color lousa = { 34, 42, 38, 255 }, giz = { 120, 130, 124, 255 };
    Image img;
    if (pronto) return t;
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
    t = LoadTextureFromImage(img);
    UnloadImage(img);
    SetTextureFilter(t, TEXTURE_FILTER_BILINEAR);
    pronto = 1;
    return t;
}

/* Desenha a textura em 9 fatias: fw e fh sao a fatia NA IMAGEM, borda e a
   largura dela NA TELA. Cantos sem deformar, bordas esticando no
   comprimento, o meio nos dois sentidos. */
static void nove_fatias(Texture2D t, float fw, float fh, Rectangle r, float borda, float alfa) {
    float b = borda, metade = (r.width < r.height ? r.width : r.height) * 0.5f;
    float sx[4] = { 0, fw, t.width - fw, (float)t.width }, sy[4] = { 0, fh, t.height - fh, (float)t.height };
    float dx[4], dy[4];
    Color tinta = Fade(WHITE, alfa);
    if (b > metade) b = metade;
    dx[0] = r.x; dx[1] = r.x + b; dx[2] = r.x + r.width - b; dx[3] = r.x + r.width;
    dy[0] = r.y; dy[1] = r.y + b; dy[2] = r.y + r.height - b; dy[3] = r.y + r.height;
    for (int i = 0; i < 3; i++)
        for (int j = 0; j < 3; j++)
            DrawTexturePro(t, (Rectangle){ sx[j], sy[i], sx[j + 1] - sx[j], sy[i + 1] - sy[i] },
                           (Rectangle){ dx[j], dy[i], dx[j + 1] - dx[j], dy[i + 1] - dy[i] }, (Vector2){ 0, 0 }, 0.0f,
                           tinta);
}

void ui_quadro(Rectangle r, float borda, float alfa) {
    Texture2D t = recurso_existe(REC_UI_QUADRO) ? recurso_textura(REC_UI_QUADRO) : quadro_provisorio();
    /* sombra no que esta atras, para o quadro descolar da mesa */
    DrawRectangleRounded((Rectangle){ r.x + 6, r.y + 8, r.width, r.height }, 0.04f, 6, Fade(BLACK, 0.35f * alfa));
    /* a fatia na imagem acompanha o tamanho dela (uma arte em 768 px tem
       fatias de 128) */
    nove_fatias(t, (float)t.width * TEMA_QUADRO_FATIA / TEMA_QUADRO_LADO,
                (float)t.height * TEMA_QUADRO_FATIA / TEMA_QUADRO_LADO, r, borda, alfa);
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

void ui_leitura_anotar(UiTextoVisto *v, int max, int *qtd) {
    vistos = v;
    vistosMax = max;
    vistosQtd = qtd;
    if (qtd) *qtd = 0;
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
    /* No quadro de bar, como os paineis: a moldura de madeira e a placa na
       cor do botao por dentro; com o mouse em cima, a placa clareia e ganha
       um friso creme. */
    Rectangle placa = { e.x + UI_BOTAO_MOLDURA, e.y + UI_BOTAO_MOLDURA, e.width - 2 * UI_BOTAO_MOLDURA,
                        e.height - 2 * UI_BOTAO_MOLDURA };
    ui_quadro(e, UI_BOTAO_MOLDURA + 2.0f, 1.0f);
    DrawRectangleRounded(placa, 0.12f, 6, fundo);
    DrawRectangleGradientV((int)placa.x, (int)placa.y, (int)placa.width, (int)(placa.height * 0.45f),
                           Fade(WHITE, 0.10f), Fade(WHITE, 0.0f));   /* brilho de cima, para parecer placa */
    if (d > 0.02f) DrawRectangleRoundedLinesEx(placa, 0.12f, 6, 2.5f, Fade(TEMA_COR_TEXTO, 0.8f * d));
    textoIsento = !ativo;   /* o cinza do desligado e de proposito */
    ui_titulo(rotulo, e.x + e.width * 0.5f, e.y + (e.height - tamanhoTexto * escala) * 0.5f, tamanhoTexto * escala,
              texto);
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
    ui_escrever(FONTE_TEXTO, rotulo, (Vector2){ r.x + 4.0f, r.y - 36.0f }, 28.0f, 1.0f, TEMA_COR_TEXTO_2);
    /* o campo e um quadrinho de lousa: em foco, um friso na cor do time por
       fora da madeira */
    if (foco) DrawRectangleRoundedLinesEx((Rectangle){ r.x - 5, r.y - 5, r.width + 10, r.height + 10 }, 0.2f, 8, 4.0f, corFoco);
    ui_quadro(r, UI_BOTAO_MOLDURA, 1.0f);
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
