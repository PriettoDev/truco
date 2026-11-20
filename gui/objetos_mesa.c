#include <math.h>
#include <stddef.h>   /* NULL */

#include "objetos_mesa.h"
#include "layout_mesa.h"
#include "recursos.h"
#include "rlgl.h"     /* triangulos com cor por vertice (sombra e formas) */

typedef struct { float angulo, largura, altura; } SlotObjeto;

static const SlotObjeto slots[OBJETOS_QTD] = OBJETOS_SLOTS;
static const char *const nomes[OBJETOS_QTD] = { "copo", "petisqueira", "garrafa", "porta-guardanapos" };

/* Ponto do tampo onde o objeto encosta (mesmo sentido dos assentos). */
static Vector3 base_do_objeto(int i) {
    return layout_local_para_mundo(slots[i].angulo, (Vector3){ 0.0f, 0.0f, OBJETOS_RAIO });
}

/* Retangulo de pe e de frente para a camera, com a base no ponto do tampo.
   A altura usa a mesma escala da largura: a imagem nao e achatada pela
   inclinacao da camera (a arte ja e pintada "como vista daqui"). */
Rectangle objetos_mesa_area(int i, float giro) {
    Vector3 b = base_do_objeto(i);
    Vector2 p = layout_projetar(b, giro, NULL);
    float escala = layout_escala_em(b, giro);
    float l = slots[i].largura * escala, a = slots[i].altura * escala;
    return (Rectangle){ p.x - l * 0.5f, p.y - a, l, a };
}

const char *objetos_mesa_nome(int i) {
    return (i >= 0 && i < OBJETOS_QTD) ? nomes[i] : "?";
}

/* ------------------------------------------------------------- formas */

static void cor(Color c) { rlColor4ub(c.r, c.g, c.b, c.a); }

/* Trapezio na tela: topo de largura lt em yt, base de largura lb em yb. */
static void trapezio(float cx, float yt, float lt, float yb, float lb, Color c) {
    rlBegin(RL_TRIANGLES);
    cor(c);
    rlVertex2f(cx - lt * 0.5f, yt); rlVertex2f(cx - lb * 0.5f, yb); rlVertex2f(cx + lb * 0.5f, yb);
    rlVertex2f(cx - lt * 0.5f, yt); rlVertex2f(cx + lb * 0.5f, yb); rlVertex2f(cx + lt * 0.5f, yt);
    rlEnd();
}

/* Metade de baixo de uma elipse (o fundo de uma tigela). */
static void meia_elipse(float cx, float cy, float rx, float ry, Color c) {
    const int N = 24;
    rlBegin(RL_TRIANGLES);
    cor(c);
    for (int k = 0; k < N; k++) {
        float a0 = PI * k / N, a1 = PI * (k + 1) / N;
        rlVertex2f(cx, cy);
        rlVertex2f(cx + rx * cosf(a0), cy + ry * sinf(a0));
        rlVertex2f(cx + rx * cosf(a1), cy + ry * sinf(a1));
    }
    rlEnd();
}

/* Copo americano de cerveja: vidro afinando para baixo, cerveja ate perto
   da boca, colarinho de espuma e um reflexo. */
static void forma_copo(Rectangle r) {
    float cx = r.x + r.width * 0.5f, fundo = r.y + r.height, boca = r.y;
    float lBoca = r.width, lFundo = r.width * 0.76f;
    float espuma = boca + r.height * 0.16f, liquido = boca + r.height * 0.26f;
    float lEsp = lFundo + (lBoca - lFundo) * (fundo - espuma) / r.height;
    float lLiq = lFundo + (lBoca - lFundo) * (fundo - liquido) / r.height;
    trapezio(cx, boca, lBoca, fundo, lFundo, (Color){ 220, 228, 232, 90 });          /* vidro */
    trapezio(cx, liquido, lLiq * 0.92f, fundo - 3.0f, lFundo * 0.92f, (Color){ 222, 150, 38, 235 });
    trapezio(cx, espuma, lEsp * 0.94f, liquido, lLiq * 0.92f, (Color){ 250, 244, 226, 245 });
    DrawEllipse((int)cx, (int)espuma, lEsp * 0.47f, r.height * 0.03f, (Color){ 255, 252, 240, 255 });
    DrawLineEx((Vector2){ cx - lBoca * 0.30f, boca + r.height * 0.1f },
               (Vector2){ cx - lFundo * 0.30f, fundo - r.height * 0.08f }, 2.0f, (Color){ 255, 255, 255, 120 });
}

/* Garrafa de cerveja: corpo, ombro, gargalo, rotulo e um reflexo. */
static void forma_garrafa(Rectangle r) {
    Color vidro = { 86, 48, 22, 245 };
    float cx = r.x + r.width * 0.5f;
    float ombro = r.y + r.height * 0.42f, pescoco = r.y + r.height * 0.24f;
    DrawRectangleRounded((Rectangle){ r.x, ombro, r.width, r.y + r.height - ombro }, 0.25f, 6, vidro);
    trapezio(cx, pescoco, r.width * 0.36f, ombro + 2.0f, r.width, vidro);
    DrawRectangleRec((Rectangle){ cx - r.width * 0.18f, r.y + r.height * 0.04f, r.width * 0.36f,
                                  pescoco - r.y - r.height * 0.04f + 1.0f }, vidro);
    DrawRectangleRec((Rectangle){ cx - r.width * 0.21f, r.y, r.width * 0.42f, r.height * 0.05f },
                     (Color){ 200, 170, 60, 255 });                                   /* tampinha */
    DrawRectangleRec((Rectangle){ r.x, r.y + r.height * 0.58f, r.width, r.height * 0.22f },
                     (Color){ 236, 222, 186, 255 });                                  /* rotulo */
    DrawRectangleRec((Rectangle){ r.x, r.y + r.height * 0.645f, r.width, r.height * 0.07f },
                     (Color){ 176, 40, 36, 255 });
    DrawLineEx((Vector2){ r.x + r.width * 0.22f, ombro + r.height * 0.04f },
               (Vector2){ r.x + r.width * 0.22f, r.y + r.height * 0.95f }, 2.0f, (Color){ 255, 230, 200, 90 });
}

/* Porta-guardanapos de boteco: caixinha de metal vermelha com os
   guardanapos de papel saindo por cima, um pouco abertos em leque. */
static void forma_porta_guardanapos(Rectangle r) {
    float cx = r.x + r.width * 0.5f, caixa = r.y + r.height * 0.42f;
    const float giros[4] = { -14.0f, -5.0f, 4.0f, 13.0f };
    for (int k = 0; k < 4; k++) {   /* guardanapos: de tras para a frente */
        float l = r.width * 0.30f, a = r.height * 0.62f;
        Rectangle g = { cx + (k - 1.5f) * r.width * 0.13f, caixa + r.height * 0.06f, l, a };
        DrawRectanglePro(g, (Vector2){ l * 0.5f, a }, giros[k], (Color){ 250, 250, 246, 255 });
        DrawRectanglePro((Rectangle){ g.x, g.y, l, 2.0f }, (Vector2){ l * 0.5f, a }, giros[k],
                         (Color){ 210, 210, 204, 255 });
    }
    DrawRectangleRounded((Rectangle){ r.x, caixa, r.width, r.y + r.height - caixa }, 0.18f, 6,
                         (Color){ 178, 40, 34, 255 });
    DrawRectangleRec((Rectangle){ r.x + r.width * 0.12f, caixa + (r.y + r.height - caixa) * 0.30f,
                                  r.width * 0.76f, (r.y + r.height - caixa) * 0.34f },
                     (Color){ 236, 206, 120, 255 });                                  /* plaquinha */
    DrawLineEx((Vector2){ r.x + 3.0f, caixa + 3.0f }, (Vector2){ r.x + r.width - 3.0f, caixa + 3.0f }, 2.0f,
               (Color){ 255, 200, 190, 140 });                                        /* brilho da quina */
}

/* Petisqueira de amendoim: tigela de barro com o monte de amendoim. */
static void forma_petisqueira(Rectangle r) {
    float cx = r.x + r.width * 0.5f, ry = r.height * 0.30f, borda = r.y + ry * 1.2f;
    for (int k = 0; k < 9; k++) {   /* amendoins por cima da borda */
        float t = (float)k / 8.0f - 0.5f;
        float x = cx + t * r.width * 0.72f, y = borda - ry * (0.55f - 1.2f * t * t) ;
        DrawEllipse((int)x, (int)y, r.width * 0.07f, ry * 0.45f, (k % 2) ? (Color){ 196, 140, 80, 255 }
                                                                         : (Color){ 172, 116, 62, 255 });
    }
    meia_elipse(cx, borda, r.width * 0.5f, r.y + r.height - borda, (Color){ 150, 72, 40, 255 });
    DrawEllipse((int)cx, (int)borda, r.width * 0.5f, ry * 0.45f, (Color){ 182, 94, 54, 255 });
    DrawEllipse((int)cx, (int)borda, r.width * 0.44f, ry * 0.32f, (Color){ 188, 132, 74, 255 });
}

/* Sombra de contato: elipse macia no tampo (no mundo, achatada pela
   perspectiva), do preto no meio ao transparente na borda. */
static void sombra(int i, float giro) {
    const int N = 32;
    Vector3 b = base_do_objeto(i);
    Vector2 c = layout_projetar(b, giro, NULL);
    float raio = slots[i].largura * 0.55f;
    rlBegin(RL_TRIANGLES);
    for (int k = 0; k < N; k++) {
        float a0 = 2.0f * PI * k / N, a1 = 2.0f * PI * (k + 1) / N;
        Vector2 p0 = layout_projetar((Vector3){ b.x + raio * cosf(a0), 0.0f, b.z + raio * sinf(a0) }, giro, NULL);
        Vector2 p1 = layout_projetar((Vector3){ b.x + raio * cosf(a1), 0.0f, b.z + raio * sinf(a1) }, giro, NULL);
        rlColor4ub(0, 0, 0, 90);  rlVertex2f(c.x, c.y);
        rlColor4ub(0, 0, 0, 0);   rlVertex2f(p0.x, p0.y);
        rlColor4ub(0, 0, 0, 0);   rlVertex2f(p1.x, p1.y);
    }
    rlEnd();
}

void objetos_mesa_desenhar(float giro) {
    int ordem[OBJETOS_QTD];
    float prof[OBJETOS_QTD];

    for (int i = 0; i < OBJETOS_QTD; i++) {
        ordem[i] = i;
        layout_projetar(base_do_objeto(i), giro, &prof[i]);
    }
    /* Do mais longe para o mais perto (sao so 4: troca simples). */
    for (int a = 0; a < OBJETOS_QTD; a++)
        for (int b = a + 1; b < OBJETOS_QTD; b++)
            if (prof[ordem[b]] > prof[ordem[a]]) { int t = ordem[a]; ordem[a] = ordem[b]; ordem[b] = t; }

    /* Os triangulos saem em qualquer sentido: sem descarte enquanto isso. */
    rlDisableBackfaceCulling();
    for (int i = 0; i < OBJETOS_QTD; i++) sombra(i, giro);
    for (int k = 0; k < OBJETOS_QTD; k++) {
        int i = ordem[k];
        RecursoId id = (RecursoId)(REC_OBJ_COPO + i);
        Rectangle r = objetos_mesa_area(i, giro);
        if (recurso_existe(id)) {
            recurso_desenhar(id, r, 0, WHITE);
            continue;
        }
        switch (i) {
            case 0: forma_copo(r); break;
            case 1: forma_petisqueira(r); break;
            case 2: forma_garrafa(r); break;
            default: forma_porta_guardanapos(r); break;
        }
    }
    rlDrawRenderBatchActive();
    rlEnableBackfaceCulling();
}
