#include "borrao.h"
#include "raylib.h"
#include "tela.h"
#include "rlgl.h"   /* rlColorMask, rlSetBlendFactorsSeparate */

#define PASSOS 4   /* 1/1, 1/2, 1/4, 1/8 */

static RenderTexture2D nivel[PASSOS];
static int pronto;

void borrao_iniciar(void) {
    for (int i = 0; i < PASSOS; i++) {
        nivel[i] = LoadRenderTexture(TELA_LARGURA >> i, TELA_ALTURA >> i);
        SetTextureFilter(nivel[i].texture, TEXTURE_FILTER_BILINEAR);
        /* As amostras deslocadas leem meio pixel alem da borda: com o padrao
           (repetir), a borda de cima puxaria a cor da de baixo. */
        SetTextureWrap(nivel[i].texture, TEXTURE_WRAP_CLAMP);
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

/* Copia 'de' para a textura de desenho atual (largura x altura) como a media
   de 4 amostras bilineares deslocadas de +-d pixels DA ORIGEM na diagonal.
   Por que 4 amostras: so reduzir pela metade tira a media de blocos 2x2
   fechados; depois de tres passos cada pixel e um bloco 8x8 sem
   sobreposicao, e a borda inclinada de uma carta vira escadinha (o brilho
   muda de bloco em bloco). Com as amostras deslocadas os blocos se
   sobrepoem e o peso cai aos poucos para as bordas (um "tenda").
   Mistura: cor somada (ONE, ONE) com pesos 64+64+64+63 = 255 (exatamente
   1, para nao clarear passo a passo); o alfa do destino fica como esta
   (1, do ClearBackground). A origem com altura negativa desvira a textura
   de desenho do OpenGL. */
static void media_de_4(Texture2D de, float largura, float altura, float d) {
    static const unsigned char peso[4] = { 64, 64, 64, 63 };
    static const float sx[4] = { -1, 1, -1, 1 }, sy[4] = { -1, -1, 1, 1 };
    rlSetBlendFactorsSeparate(RL_ONE, RL_ONE, RL_ZERO, RL_ONE, RL_FUNC_ADD, RL_FUNC_ADD);
    BeginBlendMode(BLEND_CUSTOM_SEPARATE);
    for (int k = 0; k < 4; k++) {
        Color c = { peso[k], peso[k], peso[k], 255 };
        DrawTexturePro(de, (Rectangle){ sx[k] * d, sy[k] * d, (float)de.width, -(float)de.height },
                       (Rectangle){ 0, 0, largura, altura }, (Vector2){ 0, 0 }, 0.0f, c);
    }
    EndBlendMode();
}

static void passo(int de, int para, float d) {
    BeginTextureMode(nivel[para]);
    ClearBackground(BLACK);
    media_de_4(nivel[de].texture, (float)nivel[para].texture.width, (float)nivel[para].texture.height, d);
    EndTextureMode();
}

void borrao_terminar(void) {
    if (!pronto) return;
    /* Coisas translucidas desenhadas por cima baixam o ALFA da textura (a
       mistura padrao mistura o alfa tambem). Aqui so o canal alfa e pintado
       de 1; as cores ficam como estao. */
    rlDrawRenderBatchActive();
    rlColorMask(false, false, false, true);
    DrawRectangle(0, 0, TELA_LARGURA, TELA_ALTURA, WHITE);
    rlDrawRenderBatchActive();
    rlColorMask(true, true, true, true);
    EndTextureMode();
    /* Desce ate 1/8 e SOBE EM PASSOS ate 1920: ampliar direto de 1/8 para a
       tela (8x, ou 14,4x nos pixels do Retina) mostra a grade do nivel
       pequeno, porque o bilinear so liga os pontos em linha reta. Subindo
       de 2 em 2 com as 4 amostras, cada passo alisa o anterior. Descendo, o
       deslocamento e de 1 pixel da origem; subindo, de meio. Os niveis ja
       usados servem de destino na volta. */
    for (int i = 1; i < PASSOS; i++) passo(i - 1, i, 1.0f);
    for (int i = PASSOS - 1; i > 0; i--) passo(i, i - 1, 0.5f);
}

void borrao_desenhar(float alfa) {
    Texture2D t;
    if (!pronto || alfa <= 0.0f) return;
    t = nivel[0].texture;   /* ja de volta em 1920x1080 */
    DrawTexturePro(t, (Rectangle){ 0, 0, (float)t.width, -(float)t.height },
                   (Rectangle){ 0, 0, TELA_LARGURA, TELA_ALTURA }, (Vector2){ 0, 0 }, 0.0f,
                   Fade(WHITE, alfa > 1.0f ? 1.0f : alfa));
}
