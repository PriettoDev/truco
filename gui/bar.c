#include <math.h>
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

/* O fundo anda devagar dentro da folga (no maximo 80% dela: a borda nunca
   aparece). */
static void desenhar_fundo(float t, float alfa) {
    const float folgaX = (TEMA_MENU_FUNDO_L - TELA_LARGURA) * 0.5f, folgaY = (TEMA_MENU_FUNDO_A - TELA_ALTURA) * 0.5f;
    float ox = 0.8f * folgaX * sinf(t * 2.0f * PI / MENU_FUNDO_PERIODO_X);
    float oy = 0.8f * folgaY * sinf(t * 2.0f * PI / MENU_FUNDO_PERIODO_Y + 1.0f);
    Rectangle destino = { -folgaX + ox, -folgaY + oy, (float)TEMA_MENU_FUNDO_L, (float)TEMA_MENU_FUNDO_A };
    if (recurso_existe(REC_MENU_FUNDO)) {
        recurso_desenhar(REC_MENU_FUNDO, destino, 0, Fade(WHITE, alfa));
    } else {
        Texture2D tx = fundo_provisorio();
        /* textura de desenho: guardada de cabeca para baixo */
        DrawTexturePro(tx, (Rectangle){ 0, 0, (float)tx.width, -(float)tx.height }, destino, (Vector2){ 0, 0 }, 0.0f,
                       Fade(WHITE, alfa));
    }
}

/* A luz da lampada sobre o meio: oscila devagar, com um tremido leve. */
static float luz(float t) {
    return 0.34f + 0.05f * sinf(t * 1.7f) + 0.025f * sinf(t * 5.3f + 1.0f);
}

/* Poeira no ar: graos subindo devagar e balancando, mais visiveis na luz. */
#define MENU_POEIRA 70
static void desenhar_poeira(float t) {
    for (int i = 0; i < MENU_POEIRA; i++) {
        float vel = 8.0f + 14.0f * ruido(i, 1);
        float y = fmodf(ruido(i, 2) * TELA_ALTURA - t * vel + 10.0f * TELA_ALTURA, (float)TELA_ALTURA);
        float x = ruido(i, 3) * TELA_LARGURA + 14.0f * sinf(t * (0.3f + 0.4f * ruido(i, 4)) + i);
        float perto = 1.0f - fminf(1.0f, Vector2Distance((Vector2){ x, y }, (Vector2){ 960, 260 }) / 900.0f);
        float brilho = (0.5f + 0.5f * sinf(t * (1.0f + ruido(i, 5)) + i * 1.7f)) * (0.15f + 0.6f * perto);
        DrawCircleV((Vector2){ x, y }, 1.2f + 1.6f * ruido(i, 6), Fade((Color){ 255, 230, 180, 255 }, 0.55f * brilho));
    }
}

/* Letreiro de neon na parede: um copo de chope com espuma, que pisca de vez
   em quando (falha curta, como neon velho). */
static void tubo(Vector2 a, Vector2 b, Color cor, float aceso) {
    DrawLineEx(a, b, 16.0f, Fade(cor, 0.10f * aceso));
    DrawLineEx(a, b, 9.0f, Fade(cor, 0.22f * aceso));
    DrawLineEx(a, b, 3.5f, Fade(ColorBrightness(cor, 0.6f), 0.25f + 0.75f * aceso));
}

static void desenhar_neon(float t) {
    float fase = fmodf(t, MENU_NEON_PERIODO);
    int falha = (fase < 0.08f) || (fase > 0.16f && fase < 0.22f) || (fase > 0.30f && fase < 0.36f);
    float aceso = falha ? 0.0f : 1.0f;
    Color rosa = { 255, 80, 160, 255 }, ciano = { 80, 220, 255, 255 };
    const float x = 120.0f, y = 70.0f;   /* canto de cima a esquerda, longe do logo e das colunas */
    /* o copo */
    tubo((Vector2){ x + 40, y + 40 }, (Vector2){ x + 56, y + 190 }, ciano, aceso);
    tubo((Vector2){ x + 56, y + 190 }, (Vector2){ x + 150, y + 190 }, ciano, aceso);
    tubo((Vector2){ x + 150, y + 190 }, (Vector2){ x + 166, y + 40 }, ciano, aceso);
    tubo((Vector2){ x + 166, y + 70 }, (Vector2){ x + 206, y + 80 }, ciano, aceso);   /* a asa */
    tubo((Vector2){ x + 206, y + 80 }, (Vector2){ x + 200, y + 150 }, ciano, aceso);
    tubo((Vector2){ x + 200, y + 150 }, (Vector2){ x + 156, y + 160 }, ciano, aceso);
    /* a espuma transbordando */
    for (int k = 0; k < 4; k++)
        DrawRing((Vector2){ x + 50 + k * 36, y + 36 }, 14.0f, 18.0f, 180, 360, 16, Fade(rosa, 0.25f + 0.75f * aceso));
    DrawCircleGradient((Vector2){ x + 103, y + 110 }, 170.0f, Fade(rosa, 0.10f * aceso), Fade(rosa, 0.0f));
}

void bar_iniciar(void) {
    if (!recurso_existe(REC_MENU_FUNDO)) fundo_provisorio();
}

void bar_desenhar(float t, float alfa, int comNeon) {
    desenhar_fundo(t, alfa);
    DrawCircleGradient((Vector2){ 960.0f, 240.0f }, 1050.0f, Fade(TEMA_FUNDO_LUZ, luz(t) * alfa), Fade(TEMA_FUNDO_LUZ, 0.0f));
    if (comNeon) desenhar_neon(t);
    desenhar_poeira(t);
}
