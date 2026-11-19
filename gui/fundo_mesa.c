#include <math.h>
#include <stddef.h>   /* NULL */

#include "fundo_mesa.h"
#include "layout_mesa.h"
#include "recursos.h"
#include "tela.h"
#include "tema.h"
#include "rlgl.h"   /* triangulos com cor por vertice (degrade sem shader) */

#define SEGMENTOS 120              /* pontos do contorno da mesa */
#define BORDA_RAIO   1.06f         /* a madeira passa um pouco do feltro imaginario */
#define ESPESSURA    0.09f         /* altura da lateral do tampo */

static Color misturar(Color a, Color b, float t) {
    return (Color){ (unsigned char)(a.r + (b.r - a.r) * t), (unsigned char)(a.g + (b.g - a.g) * t),
                    (unsigned char)(a.b + (b.b - a.b) * t), (unsigned char)(a.a + (b.a - a.a) * t) };
}

static void vertice(Vector2 p, Color c) {
    rlColor4ub(c.r, c.g, c.b, c.a);
    rlVertex2f(p.x, p.y);
}

/* Anel do mundo (raio r, altura y) projetado na tela. */
static void anel(float r, float y, float giro, Vector2 saida[SEGMENTOS + 1]) {
    for (int i = 0; i <= SEGMENTOS; i++) {
        float a = (float)i / SEGMENTOS * 2.0f * PI;
        saida[i] = layout_projetar((Vector3){ r * cosf(a), y, r * sinf(a) }, giro, NULL);
    }
}

/* Faixa entre dois aneis, com uma cor em cada: e assim que sai o degrade
   radial (luz no centro, beirada escura) sem shader. */
static void faixa(const Vector2 *dentro, Color corDentro, const Vector2 *fora, Color corFora) {
    rlBegin(RL_TRIANGLES);
    for (int i = 0; i < SEGMENTOS; i++) {
        vertice(dentro[i], corDentro); vertice(fora[i], corFora); vertice(fora[i + 1], corFora);
        vertice(dentro[i], corDentro); vertice(fora[i + 1], corFora); vertice(dentro[i + 1], corDentro);
    }
    rlEnd();
}

/* Cantos escuros e chao com luz quente: elipses na tela (nao no mundo),
   centradas no meio da mesa. */
static void desenhar_ambiente(Vector2 centro) {
    Vector2 pts[3][SEGMENTOS + 1];
    const float raios[3] = { 0.0f, 620.0f, 1300.0f };
    const Color cores[3] = { TEMA_FUNDO_LUZ, misturar(TEMA_FUNDO_LUZ, TEMA_FUNDO_ESCURO, 0.55f), TEMA_FUNDO_ESCURO };

    DrawRectangle(0, 0, TELA_LARGURA, TELA_ALTURA, TEMA_FUNDO_ESCURO);
    for (int k = 0; k < 3; k++) {
        for (int i = 0; i <= SEGMENTOS; i++) {
            float a = (float)i / SEGMENTOS * 2.0f * PI;
            /* achatada como a mesa, para a luz parecer cair sobre ela */
            pts[k][i] = (Vector2){ centro.x + raios[k] * cosf(a), centro.y + raios[k] * 0.62f * sinf(a) };
        }
    }
    faixa(pts[0], cores[0], pts[1], cores[1]);
    faixa(pts[1], cores[1], pts[2], cores[2]);
}

/* Emendas das tabuas, paralelas ao eixo X do mundo: giram junto com a
   camera e mostram a troca de jogador. */
static void desenhar_tabuas(float giro) {
    for (float z = -0.75f; z <= 0.751f; z += 0.25f) {
        float meia = sqrtf(BORDA_RAIO * BORDA_RAIO * 0.92f - z * z);
        Vector2 a = layout_projetar((Vector3){ -meia, 0.0f, z }, giro, NULL);
        Vector2 b = layout_projetar((Vector3){ meia, 0.0f, z }, giro, NULL);
        DrawLineEx(a, b, 2.0f, TEMA_MADEIRA_VEIO);
    }
    /* Veios: ondas leves dentro de cada tabua. */
    for (float z = -0.875f; z <= 0.876f; z += 0.25f) {
        float meia = sqrtf(fmaxf(BORDA_RAIO * BORDA_RAIO * 0.9f - z * z, 0.0f));
        Vector2 anterior = { 0 };
        for (int i = 0; i <= 40; i++) {
            float x = -meia + 2.0f * meia * i / 40.0f;
            float onda = 0.012f * sinf(x * 9.0f + z * 13.0f);
            Vector2 p = layout_projetar((Vector3){ x, 0.0f, z + onda }, giro, NULL);
            if (i > 0) DrawLineEx(anterior, p, 1.0f, Fade(TEMA_MADEIRA_VEIO, 0.55f));
            anterior = p;
        }
    }
}

/* Centro com identidade: anel duplo marcado na madeira no limite da zona
   central, com quatro losangos incrustados nas direcoes dos assentos.
   Discreto (a arte troca depois) e preso a mesa: gira com a camera. */
static void desenhar_anel_central(float giro) {
    const float raios[2] = { ZONA_CENTRAL_RAIO, ZONA_CENTRAL_RAIO * 0.93f };
    for (int k = 0; k < 2; k++) {
        Vector2 anterior = { 0 };
        for (int i = 0; i <= SEGMENTOS; i++) {
            float a = (float)i / SEGMENTOS * 2.0f * PI;
            Vector2 p = layout_projetar((Vector3){ raios[k] * cosf(a), 0.0f, raios[k] * sinf(a) }, giro, NULL);
            if (i > 0) DrawLineEx(anterior, p, k == 0 ? 3.0f : 1.5f, Fade(TEMA_MADEIRA_LATERAL, k == 0 ? 0.55f : 0.35f));
            anterior = p;
        }
    }
    for (int s = 0; s < 4; s++) {
        /* losango achatado pela perspectiva: 4 pontos do mundo projetados */
        float r = ZONA_CENTRAL_RAIO * 0.965f, t = 0.022f;
        Vector3 c = layout_ponto_do_assento(s, (Vector2){ 0.0f, r });
        Vector3 dir = layout_ponto_do_assento(s, (Vector2){ 0.0f, 1.0f });   /* unitario para fora */
        Vector3 lado = layout_ponto_do_assento(s, (Vector2){ 1.0f, 0.0f });
        Vector2 p[4] = {
            layout_projetar((Vector3){ c.x + dir.x * t * 1.6f, 0, c.z + dir.z * t * 1.6f }, giro, NULL),
            layout_projetar((Vector3){ c.x + lado.x * t, 0, c.z + lado.z * t }, giro, NULL),
            layout_projetar((Vector3){ c.x - dir.x * t * 1.6f, 0, c.z - dir.z * t * 1.6f }, giro, NULL),
            layout_projetar((Vector3){ c.x - lado.x * t, 0, c.z - lado.z * t }, giro, NULL),
        };
        rlBegin(RL_TRIANGLES);
        vertice(p[0], TEMA_MADEIRA_FRISO); vertice(p[1], TEMA_MADEIRA_FRISO); vertice(p[2], TEMA_MADEIRA_FRISO);
        vertice(p[0], TEMA_MADEIRA_FRISO); vertice(p[2], TEMA_MADEIRA_FRISO); vertice(p[3], TEMA_MADEIRA_FRISO);
        rlEnd();
    }
}

static void desenhar_mesa_procedural(float giro) {
    static Vector2 topo[SEGMENTOS + 1], meio[SEGMENTOS + 1], base[SEGMENTOS + 1], sombra[SEGMENTOS + 1];
    Vector2 centro = layout_projetar((Vector3){ 0, 0, 0 }, giro, NULL);
    Vector2 ponto[SEGMENTOS + 1];

    for (int i = 0; i <= SEGMENTOS; i++) ponto[i] = centro;

    /* Os triangulos sao montados em qualquer sentido (a projecao inverte
       metade deles): sem descarte, todos aparecem. */
    rlDisableBackfaceCulling();
    desenhar_ambiente(centro);

    /* Sombra no chao, embaixo e um pouco maior que a mesa. */
    anel(BORDA_RAIO * 1.12f, -0.55f, giro, sombra);
    faixa(ponto, Fade(BLACK, 0.55f), sombra, Fade(BLACK, 0.0f));

    /* Lateral do tampo: faixa entre a borda de cima e a de baixo. O tampo
       vem depois e cobre a metade de tras. */
    anel(BORDA_RAIO, 0.0f, giro, topo);
    anel(BORDA_RAIO, -ESPESSURA, giro, base);
    faixa(topo, TEMA_MADEIRA_LATERAL, base, misturar(TEMA_MADEIRA_LATERAL, BLACK, 0.4f));

    /* Tampo: luz quente no centro caindo para a beirada. */
    anel(BORDA_RAIO * 0.55f, 0.0f, giro, meio);
    faixa(ponto, TEMA_MADEIRA_CENTRO, meio, misturar(TEMA_MADEIRA_CENTRO, TEMA_MADEIRA_BORDA, 0.45f));
    faixa(meio, misturar(TEMA_MADEIRA_CENTRO, TEMA_MADEIRA_BORDA, 0.45f), topo, TEMA_MADEIRA_BORDA);
    /* A rlgl junta tudo num lote e so desenha depois: sem esvaziar o lote
       aqui, o descarte religado valeria para estes triangulos tambem. */
    rlDrawRenderBatchActive();
    rlEnableBackfaceCulling();

    desenhar_tabuas(giro);
    rlDisableBackfaceCulling();
    desenhar_anel_central(giro);
    rlDrawRenderBatchActive();
    rlEnableBackfaceCulling();

    /* Friso de luz na quina do tampo. */
    for (int i = 0; i < SEGMENTOS; i++) DrawLineEx(topo[i], topo[i + 1], 3.0f, TEMA_MADEIRA_FRISO);
}

void fundo_mesa_desenhar(float giro) {
    if (recurso_existe(REC_FUNDO_MESA)) {
        /* A imagem e pintada para a camera parada: nao gira com a troca de
           jogador (as cartas e os slots giram por cima dela). */
        recurso_desenhar(REC_FUNDO_MESA, (Rectangle){ 0, 0, TELA_LARGURA, TELA_ALTURA }, 0, WHITE);
        return;
    }
    desenhar_mesa_procedural(giro);
}
