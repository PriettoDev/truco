#include <math.h>
#include "tela_abertura.h"
#include "ui.h"
#include "tela.h"
#include "tema.h"
#include "recursos.h"
#include "retrato.h"
#include "anima.h"
#include "rlgl.h"

#define VS_CENTRO      ((Vector2){ 960.0f, 450.0f })
#define AVATAR_L      300.0f
#define AVATAR_A      450.0f
#define AVATAR_PE     790.0f    /* y dos pes */
#define CORTE_CIMA    1010.0f   /* a diagonal: x no alto da tela ... */
#define CORTE_BAIXO    910.0f   /* ... e x embaixo */

/* Com as ARTES DOS TIMES (ui/time_*.png), cada uma cobre a tela (escala
   ARTE_ESCALA, um pouco alem das bordas para o tremor da batida) e aparece
   recortada pela diagonal na metade do seu time. */
#define ARTE_ESCALA   1.16f
#define ARTE_X0     (-10.0f)
#define ARTE_Y0      (-6.0f)

static int com_artes(void) {
    return recurso_existe(REC_UI_TIME_AZUL) && recurso_existe(REC_UI_TIME_VERMELHO);
}

/* Os centros dos avatares: azul (assentos 0 e 2) a esquerda, vermelho (1 e
   3) a direita, o primeiro de cada time mais perto do meio. Com as artes,
   o nome fica embaixo do rosto de cada um: na azul o Seu Bigode (0) esta a
   esquerda do Tonhao (2); na vermelha o Kiko (3) a esquerda da Dona
   Marlene (1). O retrato e da cadeira, e a arte tambem. */
Rectangle abertura_area_avatar(int assento) {
    static const float cx[4] = { 640.0f, 1280.0f, 300.0f, 1620.0f };
    static const float cxArte[4] = { 262.0f, 1658.0f, 602.0f, 1262.0f };
    float x = com_artes() ? cxArte[assento] : cx[assento];
    return (Rectangle){ x - AVATAR_L * 0.5f, AVATAR_PE - AVATAR_A, AVATAR_L, AVATAR_A };
}

Vector2 abertura_centro_vs(void) {
    return VS_CENTRO;
}

static float trecho(float t, float ini, float dur) {
    return anima_suave((t - ini) / dur);
}

/* A deriva lenta de cada camada, no maximo 80% da folga dela. peso 0,5 no
   fundo (mais longe) e 1 na frente (mais perto), em sentidos opostos. */
static Vector2 paralaxe(float t, float peso) {
    const float fx = (TEMA_ABERTURA_L - TELA_LARGURA) * 0.5f, fy = (TEMA_ABERTURA_A - TELA_ALTURA) * 0.5f;
    float a = t * 2.0f * PI / ANIMA_ABERTURA_PARALAXE;
    return (Vector2){ 0.8f * fx * peso * sinf(a), 0.8f * fy * peso * sinf(a * 0.7f + 1.0f) };
}

/* -------------------------------------------------------------- fundo */

static void metade(int dupla, float entra) {
    /* a metade vem de fora da tela pelo lado dela */
    float dx = (1.0f - entra) * (dupla == 0 ? -1300.0f : 1300.0f);
    Color escura = dupla == 0 ? (Color){ 16, 44, 86, 255 } : (Color){ 86, 18, 16, 255 };
    Color clara = dupla == 0 ? (Color){ 40, 104, 178, 255 } : (Color){ 176, 44, 38, 255 };
    Vector2 a, b, c, d;
    if (dupla == 0) {
        a = (Vector2){ -200 + dx, -100 }; b = (Vector2){ -200 + dx, 1180 };
        c = (Vector2){ CORTE_BAIXO - 12 + dx, 1180 }; d = (Vector2){ CORTE_CIMA + 12 + dx, -100 };
    } else {
        a = (Vector2){ CORTE_CIMA + 12 + dx, -100 }; b = (Vector2){ CORTE_BAIXO - 12 + dx, 1180 };
        c = (Vector2){ 2120 + dx, 1180 }; d = (Vector2){ 2120 + dx, -100 };
    }
    /* degrade: claro perto do corte, escuro na ponta de fora (cor por vertice) */
    rlBegin(RL_TRIANGLES);
    if (dupla == 0) {
        rlColor4ub(escura.r, escura.g, escura.b, 255); rlVertex2f(a.x, a.y);
        rlColor4ub(escura.r, escura.g, escura.b, 255); rlVertex2f(b.x, b.y);
        rlColor4ub(clara.r, clara.g, clara.b, 255);    rlVertex2f(c.x, c.y);
        rlColor4ub(escura.r, escura.g, escura.b, 255); rlVertex2f(a.x, a.y);
        rlColor4ub(clara.r, clara.g, clara.b, 255);    rlVertex2f(c.x, c.y);
        rlColor4ub(clara.r, clara.g, clara.b, 255);    rlVertex2f(d.x, d.y);
    } else {
        rlColor4ub(clara.r, clara.g, clara.b, 255);    rlVertex2f(a.x, a.y);
        rlColor4ub(clara.r, clara.g, clara.b, 255);    rlVertex2f(b.x, b.y);
        rlColor4ub(escura.r, escura.g, escura.b, 255); rlVertex2f(c.x, c.y);
        rlColor4ub(clara.r, clara.g, clara.b, 255);    rlVertex2f(a.x, a.y);
        rlColor4ub(escura.r, escura.g, escura.b, 255); rlVertex2f(c.x, c.y);
        rlColor4ub(escura.r, escura.g, escura.b, 255); rlVertex2f(d.x, d.y);
    }
    rlEnd();
}

/* A arte do time na metade dele: o mesmo poligono da metade em degrade
   (ate o corte), com a textura mapeada pela posicao na tela. Entra pelo
   lado do time e, depois de entrar, RESPIRA (escala leve presa no canto de
   baixo de fora, cada lado num ritmo). */
static void arte_na_metade(int dupla, float t) {
    float entra = trecho(t, 0.0f, ANIMA_ABERTURA_LADOS);
    float dx = (1.0f - entra) * (dupla == 0 ? -1300.0f : 1300.0f);
    float periodo = ANIMA_ABERTURA_RESPIRA + dupla * ANIMA_ABERTURA_RESPIRA_PASSO;
    float liga = trecho(t, ANIMA_ABERTURA_LADOS, 0.3f), fase = t * 2.0f * PI / periodo + dupla * 1.3f;
    float s = 1.0f + ANIMA_ABERTURA_ARTE_RESPIRA * liga * (0.5f - 0.5f * cosf(fase));
    Vector2 canto = { dupla == 0 ? 0.0f : (float)TELA_LARGURA, (float)TELA_ALTURA };
    Rectangle r = { ARTE_X0, ARTE_Y0, TEMA_TIME_ARTE_L * ARTE_ESCALA, TEMA_TIME_ARTE_A * ARTE_ESCALA };
    Vector2 v[4];
    Texture2D tex = recurso_textura(dupla == 0 ? REC_UI_TIME_AZUL : REC_UI_TIME_VERMELHO);
    r = (Rectangle){ canto.x + (r.x - canto.x) * s + dx, canto.y + (r.y - canto.y) * s, r.width * s, r.height * s };
    if (dupla == 0) {   /* em cima a esquerda, embaixo a esquerda, embaixo no corte, em cima no corte */
        v[0] = (Vector2){ -200 + dx, -100 }; v[1] = (Vector2){ -200 + dx, 1180 };
        v[2] = (Vector2){ CORTE_BAIXO - 12 + dx, 1180 }; v[3] = (Vector2){ CORTE_CIMA + 12 + dx, -100 };
    } else {
        v[0] = (Vector2){ CORTE_CIMA + 12 + dx, -100 }; v[1] = (Vector2){ CORTE_BAIXO - 12 + dx, 1180 };
        v[2] = (Vector2){ 2120 + dx, 1180 }; v[3] = (Vector2){ 2120 + dx, -100 };
    }
    rlSetTexture(tex.id);
    rlBegin(RL_QUADS);
    rlColor4ub(255, 255, 255, 255);
    for (int k = 0; k < 4; k++) {
        /* fora da arte a textura repete a beirada (CLAMP): so fora da tela */
        rlTexCoord2f((v[k].x - r.x) / r.width, (v[k].y - r.y) / r.height);
        rlVertex2f(v[k].x, v[k].y);
    }
    rlEnd();
    rlSetTexture(0);
}

/* Listras diagonais finas, paralelas ao corte: textura de "versus". */
static void listras(float entra, Vector2 p) {
    for (int k = -14; k < 16; k++) {
        float x = 960.0f + k * 90.0f + p.x;
        DrawLineEx((Vector2){ x + 50, -100 + p.y }, (Vector2){ x - 50, 1180 + p.y }, 18.0f, Fade(WHITE, 0.035f * entra));
    }
}

static void desenhar_fundo(float t) {
    /* o fundo fica PARADO (so a frente deriva): o movimento fica com os
       avatares respirando */
    Vector2 p = { 0.0f, 0.0f };
    float entra = trecho(t, 0.0f, ANIMA_ABERTURA_LADOS);
    ClearBackground((Color){ 8, 6, 6, 255 });
    if (com_artes()) {   /* as artes dos times no lugar do fundo e dos avatares */
        arte_na_metade(0, t);
        arte_na_metade(1, t);
        return;
    }
    if (recurso_existe(REC_ABERTURA_FUNDO)) {
        const float fx = (TEMA_ABERTURA_L - TELA_LARGURA) * 0.5f, fy = (TEMA_ABERTURA_A - TELA_ALTURA) * 0.5f;
        recurso_desenhar(REC_ABERTURA_FUNDO, (Rectangle){ -fx + p.x, -fy + p.y, TEMA_ABERTURA_L, TEMA_ABERTURA_A }, 0,
                         Fade(WHITE, entra));
        return;
    }
    rlPushMatrix();
    rlTranslatef(p.x, p.y, 0);
    metade(0, entra);
    metade(1, entra);
    rlPopMatrix();
    listras(entra, p);
}

/* O raio no corte: uma linha quebrada que tremula, mais forte na batida. */
static void raio(float t, float forca) {
    Vector2 pts[14];
    for (int k = 0; k < 14; k++) {
        float u = k / 13.0f, x = CORTE_CIMA + (CORTE_BAIXO - CORTE_CIMA) * u;
        float tremido = sinf(k * 12.9898f + floorf(t * 14.0f) * 3.7f) * 18.0f;
        pts[k] = (Vector2){ x + (k % 2 ? 1 : -1) * 14.0f + tremido, -20.0f + u * 1120.0f };
    }
    for (int k = 0; k < 13; k++) {
        DrawLineEx(pts[k], pts[k + 1], 26.0f, Fade((Color){ 255, 220, 120, 255 }, 0.10f * forca));
        DrawLineEx(pts[k], pts[k + 1], 12.0f, Fade((Color){ 255, 230, 160, 255 }, 0.30f * forca));
        DrawLineEx(pts[k], pts[k + 1], 4.0f, Fade(WHITE, 0.9f * forca));
    }
}

/* ------------------------------------------------------------ avatares */

static void holofote(Rectangle a, Color cor, float forca) {
    float cx = a.x + a.width * 0.5f;
    /* o cone de luz de cima e a mancha no chao */
    DrawTriangle((Vector2){ cx - 30, -40 }, (Vector2){ cx - a.width * 0.75f, AVATAR_PE + 10 },
                 (Vector2){ cx + a.width * 0.75f, AVATAR_PE + 10 }, Fade((Color){ 255, 240, 210, 255 }, 0.07f * forca));
    DrawTriangle((Vector2){ cx - 30, -40 }, (Vector2){ cx + a.width * 0.75f, AVATAR_PE + 10 },
                 (Vector2){ cx + 30, -40 }, Fade((Color){ 255, 240, 210, 255 }, 0.07f * forca));
    DrawEllipse((int)cx, (int)AVATAR_PE, a.width * 0.62f, 34.0f, Fade(ColorBrightness(cor, 0.6f), 0.35f * forca));
    DrawEllipse((int)cx, (int)AVATAR_PE, a.width * 0.36f, 16.0f, Fade(BLACK, 0.45f * forca));
}

static float entrada_do_avatar(float t, int assento) {
    int ordem = assento / 2;   /* 0: o de perto do meio entra primeiro */
    return trecho(t, ANIMA_ABERTURA_AVATAR0 + ordem * ANIMA_ABERTURA_AVATAR_ATRASO, ANIMA_ABERTURA_AVATAR);
}

static void desenhar_avatares(float t) {
    if (com_artes()) return;   /* as duplas ja estao nas artes dos times */
    for (int s = 0; s < 4; s++) {
        Rectangle a = abertura_area_avatar(s);
        float e = entrada_do_avatar(t, s);
        /* de fora da tela: o azul pela esquerda, o vermelho pela direita */
        float fora = (s % 2 == 0) ? -(a.x + a.width + 40.0f) : (TELA_LARGURA - a.x + 40.0f);
        Rectangle r = { a.x + fora * (1.0f - e), a.y, a.width, a.height };
        holofote(a, tema_cor_da_dupla(s), e);
        {
            /* depois de entrar, RESPIRA: estica ~2% na vertical e balanca de
               leve, presos pelos pes, cada um num ritmo (nao respiram juntos) */
            float periodo = ANIMA_ABERTURA_RESPIRA + s * ANIMA_ABERTURA_RESPIRA_PASSO;
            float fim = ANIMA_ABERTURA_AVATAR0 + (s / 2) * ANIMA_ABERTURA_AVATAR_ATRASO + ANIMA_ABERTURA_AVATAR;
            float liga = trecho(t, fim, 0.3f), fase = (t - fim) * 2.0f * PI / periodo + s * 1.3f;
            float sy = 1.0f + ANIMA_ABERTURA_RESPIRA_ESCALA * liga * (0.5f - 0.5f * cosf(fase));
            float giro = ANIMA_ABERTURA_BALANCO_GRAUS * liga * sinf(fase * 0.5f);
            Vector2 pe = { r.x + r.width * 0.5f, r.y + r.height };
            rlDrawRenderBatchActive();   /* a matriz nova vale so para este avatar */
            rlPushMatrix();
            rlTranslatef(pe.x, pe.y, 0);
            rlRotatef(giro, 0, 0, 1);
            rlScalef(1.0f, sy, 1.0f);
            rlTranslatef(-pe.x, -pe.y, 0);
            avatar_desenhar(s, r, 1.0f);
            rlDrawRenderBatchActive();
            rlPopMatrix();
        }
    }
}

/* ------------------------------------------------------------------ VS */

static void desenhar_vs(float t) {
    float u = (t - ANIMA_ABERTURA_VS) / ANIMA_ABERTURA_VS_QUEDA, escala, a;
    Vector2 c = VS_CENTRO;
    if (u <= 0.0f) return;
    if (u > 1.0f) u = 1.0f;
    escala = 3.0f - 2.0f * u * u;   /* cai acelerando ate o tamanho certo */
    a = u < 0.3f ? u / 0.3f : 1.0f;
    if (recurso_existe(REC_ABERTURA_VS)) {
        /* 480 de altura parado, na proporcao da arte (o balao ja vem nela) */
        Texture2D tv = recurso_textura(REC_ABERTURA_VS);
        float h = 480.0f * escala, w = h * (float)tv.width / (float)tv.height;
        recurso_desenhar(REC_ABERTURA_VS, (Rectangle){ c.x - w * 0.5f, c.y - h * 0.5f, w, h }, 0, Fade(WHITE, a));
        return;
    }
    {
        /* provisorio: um estouro dourado atras e "VS" grande com sombra */
        float r = 170.0f * escala;
        for (int k = 0; k < 16; k++) {
            float ang = k * PI / 8.0f, ang2 = ang + PI / 16.0f;
            DrawTriangle(c, (Vector2){ c.x + cosf(ang2) * r * 0.55f, c.y + sinf(ang2) * r * 0.55f },
                         (Vector2){ c.x + cosf(ang) * r, c.y + sinf(ang) * r }, Fade((Color){ 255, 196, 60, 255 }, a));
            DrawTriangle(c, (Vector2){ c.x + cosf(ang) * r, c.y + sinf(ang) * r },
                         (Vector2){ c.x + cosf(ang - PI / 16.0f) * r * 0.55f, c.y + sinf(ang - PI / 16.0f) * r * 0.55f },
                         Fade((Color){ 255, 196, 60, 255 }, a));
        }
        DrawCircleV(c, r * 0.58f, Fade((Color){ 30, 18, 10, 255 }, a));
        {
            float tam = 190.0f * escala;
            Vector2 m = ui_medir(FONTE_TITULO, "VS", tam, 1.0f);
            DrawTextEx(recurso_fonte(FONTE_TITULO), "VS", (Vector2){ c.x - m.x * 0.5f + 8, c.y - m.y * 0.5f + 10 }, tam,
                       1.0f, Fade(BLACK, 0.6f * a));   /* sombra: nao e texto a mais */
            ui_escrever(FONTE_TITULO, "VS", (Vector2){ c.x - m.x * 0.5f, c.y - m.y * 0.5f }, tam, 1.0f,
                        Fade((Color){ 255, 232, 160, 255 }, a));
        }
    }
}

/* -------------------------------------------------------------- nomes */

#define ABERTURA_PLACA_BORDA 16.0f   /* a madeira da moldura fina, como no topo da partida */

static void desenhar_nomes(const Jogo *j, float t) {
    float e = trecho(t, ANIMA_ABERTURA_NOMES, ANIMA_ABERTURA_NOMES_DUR), sobe = 30.0f * (1.0f - e);
    if (e <= 0.0f) return;
    for (int s = 0; s < 4; s++) {
        Rectangle a = abertura_area_avatar(s);
        Rectangle chip = { a.x - 10.0f, AVATAR_PE + 22.0f + sobe, a.width + 20.0f, 56.0f };
        float cx = chip.x + chip.width * 0.5f;
        DrawRectangleRounded(chip, 0.5f, 10, Fade((Color){ 14, 10, 8, 255 }, 0.88f * e));
        /* o MESMO fio dourado da moldura fina das placas dos times (a cor
           do time fica no anel do retrato e na placa) */
        DrawRectangleRoundedLinesEx(chip, 0.5f, 10, 2.0f, Fade(TEMA_COR_MOLDURA, e));
        retrato_desenhar_ex(s, partida_nome(s), (Vector2){ chip.x + 30.0f, chip.y + chip.height * 0.5f }, 22.0f, 0.0f, e);
        ui_texto_que_cabe(partida_nome(s), cx + 18.0f, chip.y + 11.0f, 30.0f, chip.width - 74.0f, Fade(TEMA_COR_TEXTO, e));
    }
    for (int d = 0; d < 2; d++) {
        float cx = d == 0 ? 470.0f : 1450.0f;
        Rectangle placa = { cx - 330.0f, 920.0f + sobe, 660.0f, 104.0f };
        /* a moldura fina pintada com o fundo no tom vivo do time e o nome
           em creme (a mesma placa do fim da mao) */
        ui_quadro_fino_cor(placa, ABERTURA_PLACA_BORDA, d == 0 ? TEMA_MURAL_AZUL_VIVO : TEMA_MURAL_VERMELHO_VIVO, e);
        ui_titulo_que_cabe(partida_nome_do_time(d), cx, placa.y + 22.0f, 60.0f, placa.width - 60.0f,
                           Fade(TEMA_COR_TEXTO, e));
    }
    (void)j;
}

/* -------------------------------------------------------------- frente */

static void desenhar_frente(float t) {
    Vector2 p = paralaxe(t, -1.0f);
    if (recurso_existe(REC_ABERTURA_FRENTE)) {
        const float fx = (TEMA_ABERTURA_L - TELA_LARGURA) * 0.5f, fy = (TEMA_ABERTURA_A - TELA_ALTURA) * 0.5f;
        recurso_desenhar(REC_ABERTURA_FRENTE, (Rectangle){ -fx + p.x, -fy + p.y, TEMA_ABERTURA_L, TEMA_ABERTURA_A }, 0,
                         WHITE);
        return;
    }
    /* provisorio: brasas subindo na frente de tudo */
    for (int i = 0; i < 40; i++) {
        float vel = 60.0f + 50.0f * ((i * 37) % 17) / 17.0f;
        float x = fmodf(i * 211.0f, 2000.0f) - 40.0f + p.x + 20.0f * sinf(t * 1.3f + i);
        float y = fmodf(1100.0f - t * vel + i * 97.0f + 4000.0f, 1180.0f) - 50.0f + p.y;
        DrawCircleV((Vector2){ x, y }, 2.0f + (i % 3), Fade((Color){ 255, 190, 90, 255 }, 0.55f));
    }
}

void abertura_desenhar(const Jogo *j) {
    float t = j->tempo;
    float batida = ANIMA_ABERTURA_VS + ANIMA_ABERTURA_VS_QUEDA;
    float pos = t - batida;
    Vector2 tremor = { 0, 0 };
    if (pos >= 0.0f && pos < ANIMA_ABERTURA_TREMOR) {   /* tremor que se acalma */
        float k = 1.0f - pos / ANIMA_ABERTURA_TREMOR;
        tremor = (Vector2){ sinf(pos * 90.0f) * ANIMA_ABERTURA_TREMOR_PX * k, cosf(pos * 77.0f) * ANIMA_ABERTURA_TREMOR_PX * 0.6f * k };
    }
    rlPushMatrix();
    rlTranslatef(tremor.x, tremor.y, 0);
    desenhar_fundo(t);
    raio(t, t < batida ? 0.25f * trecho(t, 0.2f, 0.4f) : (pos < 0.3f ? 1.0f : 0.55f + 0.15f * sinf(t * 9.0f)));
    desenhar_avatares(t);
    desenhar_vs(t);
    desenhar_nomes(j, t);
    desenhar_frente(t);
    rlPopMatrix();
    if (pos >= 0.0f && pos < ANIMA_ABERTURA_CLARAO)   /* o clarao da batida */
        DrawRectangle(0, 0, TELA_LARGURA, TELA_ALTURA, Fade(WHITE, 0.85f * (1.0f - pos / ANIMA_ABERTURA_CLARAO)));
    if (t > ANIMA_ABERTURA - ANIMA_ABERTURA_CORTE)   /* corta para a mesa */
        DrawRectangle(0, 0, TELA_LARGURA, TELA_ALTURA,
                      Fade(BLACK, (t - (ANIMA_ABERTURA - ANIMA_ABERTURA_CORTE)) / ANIMA_ABERTURA_CORTE));
}
