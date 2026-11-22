#include <math.h>
#include "ui.h"
#include "recursos.h"

#define UI_SUAVIDADE 16.0f   /* rapidez do destaque dos botoes, como no HUD */

void ui_fundo(float alfa) {
    DrawRectangleGradientV(0, 0, 1920, 1080, Fade(TEMA_FUNDO_ESCURO, alfa), Fade((Color){ 46, 28, 18, 255 }, alfa));
    DrawCircleGradient((Vector2){ 960.0f, 560.0f }, 900.0f, Fade(TEMA_FUNDO_LUZ, 0.55f * alfa), Fade(TEMA_FUNDO_LUZ, 0.0f));
}

void ui_painel_ex(Rectangle r, float alfa) {
    Color fundo = TEMA_COR_PAINEL;
    fundo.a = (unsigned char)(fundo.a * alfa);   /* o fundo ja e meio transparente: multiplica */
    DrawRectangleRounded(r, 0.08f, 12, fundo);
    DrawRectangleRoundedLinesEx(r, 0.08f, 12, 3.0f, Fade(TEMA_COR_MOLDURA, alfa));
}

void ui_painel(Rectangle r) {
    ui_painel_ex(r, 1.0f);
}

static void centro(Font f, const char *texto, float cx, float y, float tamanho, Color cor) {
    Vector2 m = MeasureTextEx(f, texto, tamanho, 1.0f);
    DrawTextEx(f, texto, (Vector2){ cx - m.x * 0.5f, y }, tamanho, 1.0f, cor);
}

void ui_titulo(const char *texto, float cx, float y, float tamanho, Color cor) {
    centro(recurso_fonte(FONTE_TITULO), texto, cx, y, tamanho, cor);
}

void ui_texto(const char *texto, float cx, float y, float tamanho, Color cor) {
    centro(recurso_fonte(FONTE_TEXTO), texto, cx, y, tamanho, cor);
}

static void centro_que_cabe(Font f, const char *texto, float cx, float y, float tamanho, float largura, Color cor) {
    Vector2 m = MeasureTextEx(f, texto, tamanho, 1.0f);
    if (m.x > largura && m.x > 0.0f) tamanho *= largura / m.x;
    centro(f, texto, cx, y, tamanho, cor);
}

void ui_titulo_que_cabe(const char *texto, float cx, float y, float tamanho, float largura, Color cor) {
    centro_que_cabe(recurso_fonte(FONTE_TITULO), texto, cx, y, tamanho, largura, cor);
}

void ui_texto_que_cabe(const char *texto, float cx, float y, float tamanho, float largura, Color cor) {
    centro_que_cabe(recurso_fonte(FONTE_TEXTO), texto, cx, y, tamanho, largura, cor);
}

int ui_sobre(Rectangle r, Vector2 mouse) {
    return CheckCollisionPointRec(mouse, r);
}

int ui_botao_atualizar(UiBotao *b, Rectangle r, int ativo, Vector2 mouse, int clique, float dt) {
    int sobre = ativo && ui_sobre(r, mouse);
    float passo = 1.0f - expf(-UI_SUAVIDADE * dt);   /* igual em qualquer FPS */
    b->destaque += ((sobre ? 1.0f : 0.0f) - b->destaque) * passo;
    return sobre && clique;
}

void ui_botao_desenhar(const UiBotao *b, Rectangle r, const char *rotulo, Color cor, float tamanhoTexto, int ativo) {
    float d = b ? b->destaque : 0.0f, escala = 1.0f + 0.05f * d;
    Rectangle e = { r.x + r.width * (1.0f - escala) * 0.5f, r.y + r.height * (1.0f - escala) * 0.5f,
                    r.width * escala, r.height * escala };
    Color fundo = ativo ? ColorBrightness(cor, 0.25f * d) : UI_COR_DESLIGADO;
    /* desligado: cinza e texto apagado, para ninguem achar que travou */
    Color texto = ativo ? TEMA_COR_TEXTO : Fade(TEMA_COR_TEXTO, 0.45f);
    DrawRectangleRounded((Rectangle){ e.x + 4, e.y + 6, e.width, e.height }, 0.35f, 10, Fade(BLACK, 0.4f));
    DrawRectangleRounded(e, 0.35f, 10, fundo);
    DrawRectangleRoundedLinesEx(e, 0.35f, 10, 3.0f, Fade(texto, 0.5f + 0.5f * d));
    ui_titulo(rotulo, e.x + e.width * 0.5f, e.y + (e.height - tamanhoTexto * escala) * 0.5f, tamanhoTexto * escala,
              texto);
}

void ui_campo(Rectangle r, const char *rotulo, const char *texto, int foco, float tempo, Color corFoco) {
    Font f = recurso_fonte(FONTE_TEXTO);
    const float tam = r.height * 0.52f;
    Vector2 m = MeasureTextEx(f, texto, tam, 1.0f);
    float y = r.y + (r.height - tam) * 0.5f;
    DrawTextEx(f, rotulo, (Vector2){ r.x + 4.0f, r.y - 34.0f }, 26.0f, 1.0f, Fade(TEMA_COR_TEXTO, 0.75f));
    DrawRectangleRounded(r, 0.25f, 10, foco ? (Color){ 44, 34, 28, 255 } : (Color){ 30, 24, 20, 255 });
    DrawRectangleRoundedLinesEx(r, 0.25f, 10, foco ? 4.0f : 2.0f, foco ? corFoco : Fade(TEMA_COR_MOLDURA, 0.6f));
    DrawTextEx(f, texto, (Vector2){ r.x + 22.0f, y }, tam, 1.0f, TEMA_COR_TEXTO);
    /* cursor no fim do texto, piscando (meio segundo aceso, meio apagado) */
    if (foco && fmodf(tempo, 1.0f) < 0.5f)
        DrawRectangle((int)(r.x + 24.0f + m.x), (int)(y + 2.0f), 3, (int)(tam - 4.0f), corFoco);
}
