#include <math.h>
#include <stddef.h>   /* NULL */
#include <stdlib.h>   /* qsort */

#include "cartas_mesa.h"
#include "layout_mesa.h"
#include "raymath.h"   /* Vector2Length */
#include "tema.h"
#include "rlgl.h"     /* triangulos texturizados e mistura do alfa no atlas */

/* Atlas: celula = carta de 200x300 com 4 px de margem transparente em
   volta. A margem deixa o filtro suavizar a borda (a RenderTexture nao tem
   MSAA) e impede que os mipmaps misturem a cor de uma carta com a vizinha. */
#define CARTA_PX_L   200
#define CARTA_PX_A   300
#define MARGEM_PX      4
#define CELULA_L     (CARTA_PX_L + 2 * MARGEM_PX)
#define CELULA_A     (CARTA_PX_A + 2 * MARGEM_PX)
#define COLUNAS        8
#define LINHAS         6                       /* 8 x 6 = 48 >= 41 celulas */
#define CELULA_VERSO  40

/* Grade de cada carta: 3 x 4 pedacos (largura x altura). */
#define GRADE_L 3
#define GRADE_A 4

#define CAMADAS_MONTE 4

static RenderTexture2D atlas;
static int atlasPronto;

/* ------------------------------------------------------------------ atlas */

static int celula_da_carta(Carta c) {
    return (int)c.naipe * NUM_VALORES + (int)c.valor;
}

static Rectangle area_da_celula(int celula) {
    int col = celula % COLUNAS, lin = celula / COLUNAS;
    return (Rectangle){ (float)(col * CELULA_L + MARGEM_PX), (float)(lin * CELULA_A + MARGEM_PX),
                        (float)CARTA_PX_L, (float)CARTA_PX_A };
}

void cartas_mesa_iniciar(void) {
    atlas = LoadRenderTexture(COLUNAS * CELULA_L, LINHAS * CELULA_A);
    BeginTextureMode(atlas);
    /* Fundo com a cor do papel e alfa 0: o filtro, ao misturar a borda com
       a margem, nao puxa preto (nao aparece contorno escuro). */
    ClearBackground((Color){ 250, 246, 236, 0 });
    /* Alfa somado em separado: sem isso a borda suave das letras deixaria a
       carta meio transparente onde ha texto. */
    rlSetBlendFactorsSeparate(RL_SRC_ALPHA, RL_ONE_MINUS_SRC_ALPHA, RL_ONE, RL_ONE_MINUS_SRC_ALPHA,
                              RL_FUNC_ADD, RL_FUNC_ADD);
    BeginBlendMode(BLEND_CUSTOM_SEPARATE);
    for (int n = 0; n < NUM_NAIPES; n++) {
        for (int v = 0; v < NUM_VALORES; v++) {
            Carta c = { (Naipe)n, (Valor)v };
            desenho_carta_face_ex(c, area_da_celula(celula_da_carta(c)), 0);
        }
    }
    desenho_carta_verso(area_da_celula(CELULA_VERSO));
    EndBlendMode();
    EndTextureMode();

    /* Mipmaps + trilinear: as cartas do fundo aparecem bem menores que a
       celula, e sem mipmaps o desenho "chia" quando a camera gira. */
    GenTextureMipmaps(&atlas.texture);
    SetTextureFilter(atlas.texture, TEXTURE_FILTER_TRILINEAR);
    atlasPronto = 1;
}

void cartas_mesa_encerrar(void) {
    if (atlasPronto) UnloadRenderTexture(atlas);
    atlasPronto = 0;
}

void cartas_mesa_verso_2d(Rectangle destino) {
    Rectangle a = area_da_celula(CELULA_VERSO);
    /* A RenderTexture fica de cabeca para baixo: a origem e invertida. */
    Rectangle origem = { a.x, (float)atlas.texture.height - a.y - a.height, a.width, -a.height };
    if (!atlasPronto) { desenho_carta_verso(destino); return; }
    DrawTexturePro(atlas.texture, origem, destino, (Vector2){ 0, 0 }, 0.0f, WHITE);
}

Texture2D cartas_mesa_atlas(void) {
    return atlas.texture;
}

/* ----------------------------------------------------- carta no mundo */

/* Os 4 cantos da carta no mundo: 0 sup-esq, 1 sup-dir, 2 inf-dir, 3 inf-esq
   (o "de cima" da face aponta para o centro da mesa, como para o dono). */
typedef struct { Vector3 c[4]; } Quad;

static Vector3 bilinear(const Quad *q, float s, float t) {
    Vector3 a = { q->c[0].x + (q->c[1].x - q->c[0].x) * s, q->c[0].y + (q->c[1].y - q->c[0].y) * s,
                  q->c[0].z + (q->c[1].z - q->c[0].z) * s };
    Vector3 b = { q->c[3].x + (q->c[2].x - q->c[3].x) * s, q->c[3].y + (q->c[2].y - q->c[3].y) * s,
                  q->c[3].z + (q->c[2].z - q->c[3].z) * s };
    return (Vector3){ a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t, a.z + (b.z - a.z) * t };
}

/* Carta deitada no lugar local (x, z) de um angulo (assento ou camera),
   girada "graus" no proprio plano, a altura y. */
static Quad quad_deitado(float angulo, Vector2 centro, float graus, float y) {
    float a = graus * DEG2RAD, c = cosf(a), s = sinf(a);
    const float hl = CARTA_MUNDO_LARGURA * 0.5f, ha = CARTA_MUNDO_ALTURA * 0.5f;
    const float cx[4] = { -hl, hl, hl, -hl }, cz[4] = { -ha, -ha, ha, ha };
    Quad q;
    for (int i = 0; i < 4; i++) {
        Vector3 local = { centro.x + cx[i] * c + cz[i] * s, y, centro.y - cx[i] * s + cz[i] * c };
        q.c[i] = layout_local_para_mundo(angulo, local);
    }
    return q;
}

static void vertice_tex(Vector2 p, float u, float v, Color cor) {
    rlColor4ub(cor.r, cor.g, cor.b, cor.a);
    rlTexCoord2f(u, v);
    rlVertex2f(p.x, p.y);
}

/* Desenha a celula do atlas no quadrilatero, em grade. A grade vai alem da
   carta pela margem da celula: a borda transparente cai dentro da textura
   e e suavizada pelo filtro. */
static void desenhar_quad(int celula, const Quad *q, float giro, Color tinta) {
    Rectangle a = area_da_celula(celula);
    float W = (float)atlas.texture.width, H = (float)atlas.texture.height;
    float mS = (float)MARGEM_PX / CARTA_PX_L, mT = (float)MARGEM_PX / CARTA_PX_A;
    Vector2 p[GRADE_A + 1][GRADE_L + 1];
    float u[GRADE_L + 1], v[GRADE_A + 1];

    for (int j = 0; j <= GRADE_A; j++) {
        float t = -mT + (1.0f + 2.0f * mT) * j / GRADE_A;
        /* A RenderTexture fica de cabeca para baixo: v cresce para cima. */
        v[j] = 1.0f - (a.y - MARGEM_PX + (CARTA_PX_A + 2 * MARGEM_PX) * (float)j / GRADE_A) / H;
        for (int i = 0; i <= GRADE_L; i++) {
            float s = -mS + (1.0f + 2.0f * mS) * i / GRADE_L;
            p[j][i] = layout_projetar(bilinear(q, s, t), giro, NULL);
            if (j == 0) u[i] = (a.x - MARGEM_PX + (CARTA_PX_L + 2 * MARGEM_PX) * (float)i / GRADE_L) / W;
        }
    }
    rlSetTexture(atlas.texture.id);
    rlBegin(RL_QUADS);
    for (int j = 0; j < GRADE_A; j++) {
        for (int i = 0; i < GRADE_L; i++) {
            vertice_tex(p[j][i], u[i], v[j], tinta);
            vertice_tex(p[j + 1][i], u[i], v[j + 1], tinta);
            vertice_tex(p[j + 1][i + 1], u[i + 1], v[j + 1], tinta);
            vertice_tex(p[j][i + 1], u[i + 1], v[j], tinta);
        }
    }
    rlEnd();
    rlSetTexture(0);
}

/* Sombra no tampo: o contorno da carta achatado na mesa, um pouco maior e
   deslocado para longe da luz (que vem de cima do centro). */
static void desenhar_sombra(const Quad *q, float giro, float alfa) {
    Vector2 p[4];
    for (int i = 0; i < 4; i++) {
        Vector3 w = q->c[i];
        p[i] = layout_projetar((Vector3){ w.x * 1.02f, 0.0f, w.z * 1.02f + 0.008f }, giro, NULL);
    }
    DrawTriangle(p[0], p[1], p[2], Fade(BLACK, alfa));
    DrawTriangle(p[0], p[2], p[3], Fade(BLACK, alfa));
}

static Rectangle area_de_quads(const Quad *qs, int n, float giro) {
    float x0 = 1e9f, y0 = 1e9f, x1 = -1e9f, y1 = -1e9f;
    for (int k = 0; k < n; k++) {
        for (int i = 0; i < 4; i++) {
            Vector2 p = layout_projetar(qs[k].c[i], giro, NULL);
            x0 = fminf(x0, p.x); y0 = fminf(y0, p.y); x1 = fmaxf(x1, p.x); y1 = fmaxf(y1, p.y);
        }
    }
    if (n == 0) return (Rectangle){ 0, 0, 0, 0 };
    return (Rectangle){ x0, y0, x1 - x0, y1 - y0 };
}

/* ------------------------------------------------------------------ leques */

/* Cartas do leque de um assento: espalhadas, abertas em leque e um pouco
   em pe, viradas para o dono (giro na borda do lado do centro). */
static int quads_do_leque(int assento, int quantidade, Quad saida[3], Quad chao[3]) {
    float angulo = layout_angulo_do_assento(assento);
    float inc = LEQUE_INCLINACAO * DEG2RAD;
    float pivo = SLOT_LEQUE.y - CARTA_MUNDO_ALTURA * 0.5f;   /* borda do lado do centro */
    if (quantidade > 3) quantidade = 3;
    for (int i = 0; i < quantidade; i++) {
        float pos = (float)i - (quantidade - 1) * 0.5f;
        Vector2 centro = { SLOT_LEQUE.x + pos * LEQUE_ESPACO, SLOT_LEQUE.y };
        Quad plano = quad_deitado(0.0f, centro, -pos * LEQUE_ABERTURA, 0.0f);   /* local, ainda deitado */
        for (int k = 0; k < 4; k++) {
            Vector3 l = plano.c[k];
            float dz = l.z - pivo;
            /* levanta o lado do dono: o verso fica virado para o centro */
            Vector3 em_pe = { l.x, dz * sinf(inc) + 0.004f * i, pivo + dz * cosf(inc) };
            saida[i].c[k] = layout_local_para_mundo(angulo, em_pe);
            chao[i].c[k] = layout_local_para_mundo(angulo, l);
        }
    }
    return quantidade;
}

static void desenhar_leque(int assento, int quantidade, float giro) {
    Quad cartas[3], chao[3];
    int n = quads_do_leque(assento, quantidade, cartas, chao);
    float prof[3];
    int ordem[3] = { 0, 1, 2 };

    for (int i = 0; i < n; i++) desenhar_sombra(&chao[i], giro, 0.22f);
    /* Do mais longe para o mais perto: a carta de tras nunca por cima. */
    for (int i = 0; i < n; i++) {
        Vector3 c = bilinear(&cartas[i], 0.5f, 0.5f);
        layout_projetar(c, giro, &prof[i]);
    }
    for (int a = 0; a < n; a++)
        for (int b = a + 1; b < n; b++)
            if (prof[ordem[b]] > prof[ordem[a]]) { int t = ordem[a]; ordem[a] = ordem[b]; ordem[b] = t; }
    for (int i = 0; i < n; i++) desenhar_quad(CELULA_VERSO, &cartas[ordem[i]], giro, WHITE);
}

Rectangle cartas_mesa_area_leque(int assento, int quantidade, float giro) {
    Quad cartas[3], chao[3];
    int n = quads_do_leque(assento, quantidade, cartas, chao);
    return area_de_quads(cartas, n, giro);
}

/* ------------------------------------------------------------ monte e vira */

static void quads_monte_e_vira(float giro, Quad monte[CAMADAS_MONTE], Quad *vira) {
    for (int i = 0; i < CAMADAS_MONTE; i++) {
        /* cada camada um pouco mais alta e torta: parece um monte de verdade */
        monte[i] = quad_deitado(giro, SLOT_MONTE, 8.0f + 3.0f * (float)((i * 7) % 3 - 1), 0.005f * i);
    }
    *vira = quad_deitado(giro, SLOT_VIRA, -12.0f, 0.0f);
}

static void desenhar_monte_e_vira(const MesaTela *m, float giro) {
    Quad monte[CAMADAS_MONTE], vira;
    int camadas = m->qtdMonte > CAMADAS_MONTE ? CAMADAS_MONTE : m->qtdMonte;

    quads_monte_e_vira(giro, monte, &vira);
    if (m->temVira) {
        desenhar_sombra(&vira, giro, 0.3f);
        desenhar_quad(celula_da_carta(m->vira), &vira, giro, WHITE);
    }
    if (camadas > 0) desenhar_sombra(&monte[0], giro, 0.35f);
    for (int i = 0; i < camadas; i++) desenhar_quad(CELULA_VERSO, &monte[i], giro, WHITE);
}

Rectangle cartas_mesa_area_monte_e_vira(float giro) {
    Quad q[CAMADAS_MONTE + 1];
    quads_monte_e_vira(giro, q, &q[CAMADAS_MONTE]);
    return area_de_quads(q, CAMADAS_MONTE + 1, giro);
}

/* --------------------------------------------------------- cartas jogadas */

static Quad quad_jogada(int assento, float pouso) {
    return quad_deitado(layout_angulo_do_assento(assento), SLOT_CARTA_JOGADA, pouso, 0.0f);
}

float cartas_mesa_pouso_padrao(Carta carta, int assento) {
    /* -7 a +7 graus, sempre o mesmo para a mesma carta no mesmo lugar */
    int h = (int)carta.naipe * 7 + (int)carta.valor * 13 + assento * 29;
    return (float)(h % 15) - 7.0f;
}

void cartas_mesa_destino(int assento, float pouso, float giro, Vector2 *centro, float *largura, float *graus) {
    Quad q = quad_jogada(assento, pouso);
    Vector2 p[4];
    for (int i = 0; i < 4; i++) p[i] = layout_projetar(q.c[i], giro, NULL);
    *centro = layout_projetar(bilinear(&q, 0.5f, 0.5f), giro, NULL);
    /* Largura aparente: media dos lados de cima e de baixo; angulo do lado
       de cima, para o voo chegar ja alinhado. */
    *largura = (Vector2Length((Vector2){ p[1].x - p[0].x, p[1].y - p[0].y }) +
                Vector2Length((Vector2){ p[2].x - p[3].x, p[2].y - p[3].y })) * 0.5f;
    *graus = atan2f(p[1].y - p[0].y, p[1].x - p[0].x) * RAD2DEG;
}

typedef struct { int indice; float profundidade; } Ordem;

static int mais_longe_primeiro(const void *a, const void *b) {
    float pa = ((const Ordem *)a)->profundidade, pb = ((const Ordem *)b)->profundidade;
    return (pa < pb) - (pa > pb);
}

static void desenhar_jogadas(const MesaTela *m, float giro) {
    Ordem ordem[16];
    int n = m->qtdJogadas > 16 ? 16 : m->qtdJogadas;
    float k = m->intensidadeRealce < 0.0f ? 0.0f : (m->intensidadeRealce > 1.0f ? 1.0f : m->intensidadeRealce);

    for (int i = 0; i < n; i++) {
        Quad q = quad_jogada(m->jogadas[i].assento, m->jogadas[i].pouso);
        ordem[i].indice = i;
        layout_projetar(bilinear(&q, 0.5f, 0.5f), giro, &ordem[i].profundidade);
    }
    qsort(ordem, (size_t)n, sizeof ordem[0], mais_longe_primeiro);

    for (int o = 0; o < n; o++) {
        const CartaJogadaTela *j = &m->jogadas[ordem[o].indice];
        Quad q = quad_jogada(j->assento, j->pouso);
        Color tinta = WHITE;

        if (j->realce == REALCE_APAGADA) {
            /* Escurece pela cor dos vertices: a carta continua legivel. */
            unsigned char v = (unsigned char)(255 - 120 * k);
            tinta = (Color){ v, v, v, 255 };
        }
        desenhar_sombra(&q, giro, 0.32f);
        desenhar_quad(celula_da_carta(j->carta), &q, giro, tinta);
        if (j->realce == REALCE_DESTAQUE) {
            /* Moldura dourada por fora da carta, no plano da mesa. */
            Vector2 p[4];
            for (int i = 0; i < 4; i++) {
                Vector3 c = bilinear(&q, i == 1 || i == 2 ? 1.06f : -0.06f, i >= 2 ? 1.045f : -0.045f);
                p[i] = layout_projetar(c, giro, NULL);
            }
            for (int i = 0; i < 4; i++) DrawLineEx(p[i], p[(i + 1) % 4], 5.0f, Fade(TEMA_COR_MOLDURA, k));
        }
    }
}

/* ------------------------------------------------------------------- mesa */

void cartas_mesa_desenhar(const MesaTela *m, float giro) {
    /* Do fundo para a frente: leque da frente, monte e vira (no alto a
       esquerda), leques laterais e, por fim, o centro. */
    int frente = (m->visto + 2) % 4, esquerda = (m->visto + 3) % 4, direita = (m->visto + 1) % 4;

    /* Metade dos quadrilateros sai "ao contrario" na projecao: sem descarte,
       todos aparecem (o lote e esvaziado antes de religar). */
    rlDisableBackfaceCulling();
    desenhar_leque(frente, m->qtdCartas[frente], giro);
    desenhar_monte_e_vira(m, giro);
    desenhar_leque(esquerda, m->qtdCartas[esquerda], giro);
    desenhar_leque(direita, m->qtdCartas[direita], giro);
    desenhar_jogadas(m, giro);
    rlDrawRenderBatchActive();
    rlEnableBackfaceCulling();
}
