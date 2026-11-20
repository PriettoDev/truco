#include "borrao.h"
#include "raylib.h"
#include "tela.h"
#include "rlgl.h"   /* rlColorMask */

#define PASSOS 4   /* 1/1, 1/2, 1/4, 1/8 */

static RenderTexture2D nivel[PASSOS];
static int pronto;

void borrao_iniciar(void) {
    for (int i = 0; i < PASSOS; i++) {
        nivel[i] = LoadRenderTexture(TELA_LARGURA >> i, TELA_ALTURA >> i);
        SetTextureFilter(nivel[i].texture, TEXTURE_FILTER_BILINEAR);
    }
    pronto = 1;
}

void borrao_encerrar(void) {
    if (!pronto) return;
    for (int i = 0; i < PASSOS; i++) UnloadRenderTexture(nivel[i]);
    pronto = 0;
}

void borrao_comecar(void) {
    if (!pronto) return;
    BeginTextureMode(nivel[0]);
    ClearBackground(BLACK);
}

/* Origem com altura negativa: a textura de desenho fica de cabeca para
   baixo no OpenGL, e cada copia desvira (todas ficam em pe). */
static void copiar(Texture2D de, float largura, float altura) {
    DrawTexturePro(de, (Rectangle){ 0, 0, (float)de.width, -(float)de.height },
                   (Rectangle){ 0, 0, largura, altura }, (Vector2){ 0, 0 }, 0.0f, WHITE);
}

void borrao_terminar(void) {
    if (!pronto) return;
    /* Coisas translucidas desenhadas por cima baixam o ALFA da textura (a
       mistura padrao mistura o alfa tambem): o borrao teria furos. Aqui so
       o canal alfa e pintado de 1; as cores ficam como estao. */
    rlDrawRenderBatchActive();
    rlColorMask(false, false, false, true);
    DrawRectangle(0, 0, TELA_LARGURA, TELA_ALTURA, WHITE);
    rlDrawRenderBatchActive();
    rlColorMask(true, true, true, true);
    EndTextureMode();
    for (int i = 1; i < PASSOS; i++) {
        BeginTextureMode(nivel[i]);
        ClearBackground(BLACK);
        copiar(nivel[i - 1].texture, (float)nivel[i].texture.width, (float)nivel[i].texture.height);
        EndTextureMode();
    }
}

void borrao_desenhar(float alfa) {
    Texture2D t;
    if (!pronto || alfa <= 0.0f) return;
    t = nivel[PASSOS - 1].texture;
    DrawTexturePro(t, (Rectangle){ 0, 0, (float)t.width, -(float)t.height },
                   (Rectangle){ 0, 0, TELA_LARGURA, TELA_ALTURA }, (Vector2){ 0, 0 }, 0.0f,
                   Fade(WHITE, alfa > 1.0f ? 1.0f : alfa));
}
