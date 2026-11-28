#include <math.h>
#include <stddef.h>   /* NULL */
#include "bar.h"
#include "tema.h"
#include "tela.h"
#include "recursos.h"
#include "anima.h"
#include "raymath.h"   /* Vector2Distance */


/* Ruido fixo (sem rand: a poeira e o fundo saem iguais em toda abertura). */
static float ruido(int i, int k) {
    unsigned h = (unsigned)i * 374761393u + (unsigned)k * 668265263u;
    h = (h ^ (h >> 13)) * 1274126177u;
    return (float)((h ^ (h >> 16)) & 0xFFFF) / 65535.0f;
}

/* O provisorio do menu/fundo.png, no mesmo tamanho (com a folga): parede
   de tabuas no escuro, duas prateleiras com garrafas e o lambri embaixo.
   Desenhado uma vez numa textura. NADA DE CIGARRO. */
static Texture2D fundo_provisorio(void) {
    static RenderTexture2D rt;
    static int pronto;
    const int L = TEMA_MENU_FUNDO_L, A = TEMA_MENU_FUNDO_A;
    if (pronto) return rt.texture;
    rt = LoadRenderTexture(L, A);
    BeginTextureMode(rt);
    DrawRectangleGradientV(0, 0, L, A, (Color){ 42, 26, 18, 255 }, (Color){ 22, 14, 10, 255 });
    for (int x = 0; x < L; x += 96)   /* tabuas da parede */
        DrawRectangle(x, 0, 3, (int)(A * 0.64f), (Color){ 18, 11, 8, 255 });
    for (int p = 0; p < 2; p++) {     /* prateleiras com garrafas */
        int y = 330 + p * 230;
        for (int k = 0; k < 40; k++) {
            float x = 40.0f + k * 52.0f + ruido(k, p) * 20.0f, h = 90.0f + ruido(k, p + 7) * 60.0f;
            Color c = ruido(k, p + 3) < 0.5f ? (Color){ 48, 70, 46, 255 } : (Color){ 82, 50, 26, 255 };
            if (ruido(k, p + 11) < 0.25f) continue;   /* um vao aqui e ali */
            DrawRectangleRounded((Rectangle){ x, y - h, 30.0f, h }, 0.3f, 4, c);
            DrawRectangle((int)x + 10, (int)(y - h - 34.0f), 10, 36, c);
            DrawRectangle((int)x + 4, (int)(y - h * 0.6f), 22, (int)(h * 0.3f), Fade((Color){ 200, 180, 140, 255 }, 0.25f));
        }
        DrawRectangle(0, y, L, 18, (Color){ 74, 44, 24, 255 });
        DrawRectangle(0, y + 18, L, 8, (Color){ 20, 12, 8, 255 });
    }
    DrawRectangle(0, (int)(A * 0.64f), L, (int)(A * 0.36f), (Color){ 30, 18, 12, 255 });   /* lambri */
    for (int x = 0; x < L; x += 140) DrawRectangle(x, (int)(A * 0.64f), 4, (int)(A * 0.36f), (Color){ 16, 10, 7, 255 });
    DrawRectangle(0, (int)(A * 0.64f), L, 10, (Color){ 70, 42, 22, 255 });
    EndTextureMode();
    SetTextureFilter(rt.texture, TEXTURE_FILTER_BILINEAR);
    pronto = 1;
    return rt.texture;
}

/* O fundo pintado TRATADO para ficar atras (TEMA_FUNDO_*): desfocado,
   menos saturado e mais escuro, gerado uma vez em bar_iniciar a partir do
   arquivo (que nao muda). Sem tratamento nenhum, usa a textura do arquivo. */
static Texture2D fundoTratado;
static int temTratado;

static void tratar_fundo(void) {
    Image img = recurso_imagem(REC_MENU_FUNDO);
    Color *px;
    const float sat = TEMA_FUNDO_SATURACAO, brilho = 1.0f - TEMA_FUNDO_ESCURECE;
    if (img.data == NULL) return;
    ImageFormat(&img, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
    /* o desfoque da raylib (caixas em passos, aproxima a gaussiana): uma
       vez so, no carregamento; nada por quadro. Ela so aceita raio inteiro:
       com meio pixel (1.5), a imagem e ampliada 2x, desfocada com o dobro
       do raio (3) e reduzida de volta, o que da metade do raio na tela. */
    if (TEMA_FUNDO_DESFOQUE > 0.0f) {
        float d = TEMA_FUNDO_DESFOQUE;
        if (fabsf(d - roundf(d)) < 0.01f) {
            ImageBlurGaussian(&img, (int)roundf(d));
        } else {
            int w = img.width, h = img.height;
            ImageResize(&img, 2 * w, 2 * h);
            ImageBlurGaussian(&img, (int)roundf(2.0f * d));
            ImageResize(&img, w, h);
        }
    }
    px = (Color *)img.data;
    for (int i = 0; i < img.width * img.height; i++) {
        /* a saturacao puxa cada canal para o cinza de mesma luminancia */
        float r = px[i].r, g = px[i].g, b = px[i].b, cinza = 0.299f * r + 0.587f * g + 0.114f * b;
        r = (cinza + (r - cinza) * sat) * brilho;
        g = (cinza + (g - cinza) * sat) * brilho;
        b = (cinza + (b - cinza) * sat) * brilho;
        px[i].r = (unsigned char)fminf(255.0f, fmaxf(0.0f, r + 0.5f));
        px[i].g = (unsigned char)fminf(255.0f, fmaxf(0.0f, g + 0.5f));
        px[i].b = (unsigned char)fminf(255.0f, fmaxf(0.0f, b + 0.5f));
    }
    fundoTratado = LoadTextureFromImage(img);
    UnloadImage(img);
    SetTextureFilter(fundoTratado, TEXTURE_FILTER_BILINEAR);
    temTratado = IsTextureValid(fundoTratado);
}

/* O fundo anda devagar dentro da folga (no maximo 80% dela: a borda nunca
   aparece). */
static void desenhar_fundo(float t, float alfa) {
    const float folgaX = (TEMA_MENU_FUNDO_L - TELA_LARGURA) * 0.5f, folgaY = (TEMA_MENU_FUNDO_A - TELA_ALTURA) * 0.5f;
    float ox = 0.8f * folgaX * sinf(t * 2.0f * PI / MENU_FUNDO_PERIODO_X);
    float oy = 0.8f * folgaY * sinf(t * 2.0f * PI / MENU_FUNDO_PERIODO_Y + 1.0f);
    Rectangle destino = { -folgaX + ox, -folgaY + oy, (float)TEMA_MENU_FUNDO_L, (float)TEMA_MENU_FUNDO_A };
    if (temTratado) {
        DrawTexturePro(fundoTratado, (Rectangle){ 0, 0, (float)fundoTratado.width, (float)fundoTratado.height }, destino,
                       (Vector2){ 0, 0 }, 0.0f, Fade(WHITE, alfa));
    } else if (recurso_existe(REC_MENU_FUNDO)) {
        recurso_desenhar(REC_MENU_FUNDO, destino, 0, Fade(WHITE, alfa));
    } else {
        Texture2D tx = fundo_provisorio();
        /* textura de desenho: guardada de cabeca para baixo */
        DrawTexturePro(tx, (Rectangle){ 0, 0, (float)tx.width, -(float)tx.height }, destino, (Vector2){ 0, 0 }, 0.0f,
                       Fade(WHITE, alfa));
    }
}

/* A luz da lampada sobre o meio: oscila devagar, com um tremido leve. Com
   o fundo pintado (que ja tem lampadas e feixes), a metade do que era:
   so o bastante para a luz parecer viva sem esquentar e achatar o meio. */
static float luz(float t) {
    return 0.17f + 0.025f * sinf(t * 1.7f) + 0.0125f * sinf(t * 5.3f + 1.0f);
}

/* Poeira no ar: graos subindo devagar e balancando, mais visiveis na luz.
   Na metade do brilho de antes: a pintura ja tem poeira nos feixes. */
#define MENU_POEIRA 70
static void desenhar_poeira(float t) {
    for (int i = 0; i < MENU_POEIRA; i++) {
        float vel = 8.0f + 14.0f * ruido(i, 1);
        float y = fmodf(ruido(i, 2) * TELA_ALTURA - t * vel + 10.0f * TELA_ALTURA, (float)TELA_ALTURA);
        float x = ruido(i, 3) * TELA_LARGURA + 14.0f * sinf(t * (0.3f + 0.4f * ruido(i, 4)) + i);
        float perto = 1.0f - fminf(1.0f, Vector2Distance((Vector2){ x, y }, (Vector2){ 960, 260 }) / 900.0f);
        float brilho = (0.5f + 0.5f * sinf(t * (1.0f + ruido(i, 5)) + i * 1.7f)) * (0.15f + 0.6f * perto);
        DrawCircleV((Vector2){ x, y }, 1.2f + 1.6f * ruido(i, 6), Fade((Color){ 255, 230, 180, 255 }, 0.275f * brilho));
    }
}

void bar_iniciar(void) {
    if (!recurso_existe(REC_MENU_FUNDO)) fundo_provisorio();
    else if (TEMA_FUNDO_DESFOQUE > 0.0f || TEMA_FUNDO_SATURACAO != 1.0f || TEMA_FUNDO_ESCURECE > 0.0f) tratar_fundo();
}

void bar_desenhar(float t, float alfa) {
    desenhar_fundo(t, alfa);
    DrawCircleGradient((Vector2){ 960.0f, 240.0f }, 1050.0f, Fade(TEMA_FUNDO_LUZ, luz(t) * alfa), Fade(TEMA_FUNDO_LUZ, 0.0f));
    desenhar_poeira(t);
}
