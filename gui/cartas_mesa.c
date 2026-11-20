#include <math.h>
#include <stddef.h>   /* NULL */
#include <stdlib.h>   /* qsort */

#include "cartas_mesa.h"
#include "layout_mesa.h"
#include "raymath.h"   /* Vector2Length */
#include "tema.h"
#include "recursos.h"   /* fonte do rotulo VIRA */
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

#define CAMADAS_MONTE MONTE_CAMADAS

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
   girada "graus" no proprio plano, a altura y, com o tamanho multiplicado
   por escala (leques, jogadas, vira e monte tem tamanhos diferentes). */
static Quad quad_deitado(float angulo, Vector2 centro, float graus, float y, float escala) {
    float a = graus * DEG2RAD, c = cosf(a), s = sinf(a);
    const float hl = CARTA_MUNDO_LARGURA * 0.5f * escala, ha = CARTA_MUNDO_ALTURA * 0.5f * escala;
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

/* Mancha suave no plano de um quadrilatero: miolo (s0..s1 na largura,
   t0..t1 na altura) com a cor cheia e uma borda de "pena" que vai a alfa 0.
   Serve para a sombra de contato (preta, so onde a carta encosta na mesa)
   e para o brilho da vira (dourado). Sem shader: 3x3 quadrilateros com cor
   por vertice, e o OpenGL faz o degrade. */
static void mancha_suave(const Quad *q, float s0, float s1, float t0, float t1, float pena,
                         Color cor, float giro) {
    /* pena medida na largura; na altura, a mesma distancia do mundo */
    float pt = pena * CARTA_MUNDO_LARGURA / CARTA_MUNDO_ALTURA;
    float ss[4] = { s0 - pena, s0, s1, s1 + pena }, ts[4] = { t0 - pt, t0, t1, t1 + pt };
    Vector2 p[4][4];
    unsigned char a[4][4];

    for (int j = 0; j < 4; j++) {
        for (int i = 0; i < 4; i++) {
            p[j][i] = layout_projetar(bilinear(q, ss[i], ts[j]), giro, NULL);
            a[j][i] = (i == 1 || i == 2) && (j == 1 || j == 2) ? cor.a : 0;
        }
    }
    rlBegin(RL_QUADS);
    for (int j = 0; j < 3; j++) {
        for (int i = 0; i < 3; i++) {
            rlColor4ub(cor.r, cor.g, cor.b, a[j][i]);         rlVertex2f(p[j][i].x, p[j][i].y);
            rlColor4ub(cor.r, cor.g, cor.b, a[j + 1][i]);     rlVertex2f(p[j + 1][i].x, p[j + 1][i].y);
            rlColor4ub(cor.r, cor.g, cor.b, a[j + 1][i + 1]); rlVertex2f(p[j + 1][i + 1].x, p[j + 1][i + 1].y);
            rlColor4ub(cor.r, cor.g, cor.b, a[j][i + 1]);     rlVertex2f(p[j][i + 1].x, p[j][i + 1].y);
        }
    }
    rlEnd();
}

/* Sombra de uma carta deitada: pequena e macia, so na borda de contato
   (uma sombra cheia e dura parecia um objeto em cima da mesa). */
static void sombra_de_contato(const Quad *chao, float alfa, float giro) {
    mancha_suave(chao, 0.04f, 0.96f, 0.03f, 0.97f, 0.07f, Fade(BLACK, alfa), giro);
}

static void contorno_de(const Quad *q, float giro, Vector2 saida[4]) {
    for (int i = 0; i < 4; i++) saida[i] = layout_projetar(q->c[i], giro, NULL);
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
    float pivo = SLOT_LEQUE.y - CARTA_MUNDO_ALTURA * LEQUE_ESCALA * 0.5f;   /* borda do lado do centro */
    if (quantidade > 3) quantidade = 3;
    for (int i = 0; i < quantidade; i++) {
        float pos = (float)i - (quantidade - 1) * 0.5f;
        Vector2 centro = { SLOT_LEQUE.x + pos * LEQUE_ESPACO, SLOT_LEQUE.y };
        Quad plano = quad_deitado(0.0f, centro, -pos * LEQUE_ABERTURA, 0.0f, LEQUE_ESCALA);   /* local, deitado */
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

    /* Carta em pe so encosta na mesa pela borda do lado do centro (t = 0
       no quadrilatero deitado): a sombra e uma faixa fina ali. */
    for (int i = 0; i < n; i++)
        mancha_suave(&chao[i], 0.06f, 0.94f, 0.0f, 0.06f, 0.07f, Fade(BLACK, 0.30f), giro);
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

/* ------------------------------------------------ cartas em pe (centro) */

/* Carta em pe virada para quem ve: a base (borda de baixo) apoiada no
   tampo (ou a altura y0, se estiver sobre o monte), na linha z = base.y
   local da camera, levantada "inc" graus para
   longe e girada "graus" no proprio plano em volta do centro (o pouso).
   Presa a camera na orientacao: de qualquer assento se le de frente. */
static Quad quad_em_pe(float giro, Vector2 base, float y0, float largura, float altura, float inc, float graus) {
    float a = graus * DEG2RAD, c = cosf(a), s = sinf(a), t = inc * DEG2RAD;
    const float us[4] = { -largura * 0.5f, largura * 0.5f, largura * 0.5f, -largura * 0.5f };
    const float vs[4] = { altura, altura, 0.0f, 0.0f };   /* 0,1 em cima; 2,3 na base */
    float uu[4], vv[4], menor = 0.0f;
    Quad q;

    for (int k = 0; k < 4; k++) {
        float v = vs[k] - altura * 0.5f;
        uu[k] = us[k] * c - v * s;
        vv[k] = altura * 0.5f + us[k] * s + v * c;
        if (vv[k] < menor) menor = vv[k];
    }
    for (int k = 0; k < 4; k++) {
        /* girada, uma ponta da base desceria abaixo do tampo: sobe tudo */
        float v = vv[k] - menor;
        q.c[k] = layout_local_para_mundo(giro, (Vector3){ base.x + uu[k], y0 + v * sinf(t), base.y - v * cosf(t) });
    }
    return q;
}

/* A mesma carta "derrubada" no tampo (y = 0): onde fica a sombra. */
static Quad no_chao(const Quad *q) {
    Quad c = *q;
    for (int k = 0; k < 4; k++) c.c[k].y = 0.0f;
    return c;
}

/* ------------------------------------------------------------ vira e monte */

/* A vira cresce a partir da base (estouro, pulsada): a base nao se mexe.
   Ela fica apoiada em cima do monte, que esta atravessado embaixo dela. */
static Quad quad_da_vira(float giro, float escala) {
    float e = VIRA_ESCALA * escala;
    Vector2 base = { SLOT_VIRA.x, SLOT_VIRA.y + CARTA_MUNDO_ALTURA * VIRA_ESCALA * 0.5f };
    return quad_em_pe(giro, base, MONTE_CAMADAS * MONTE_ESPESSURA, CARTA_MUNDO_LARGURA * e, CARTA_MUNDO_ALTURA * e,
                      VIRA_INCLINACAO, 0.0f);
}

static void quads_do_monte(float giro, Quad monte[CAMADAS_MONTE]) {
    for (int i = 0; i < CAMADAS_MONTE; i++) {
        /* cada camada um pouco mais alta e com um desvio pequeno, simetrico
           em volta do atravessado: parece um monte de verdade */
        float desvio = 2.0f * (float)((i * 7) % 3 - 1);
        monte[i] = quad_deitado(giro, SLOT_MONTE, MONTE_GIRO + desvio, MONTE_ESPESSURA * i, MONTE_ESCALA);
    }
}

#define ROTULO_VIRA_L 96.0f
#define ROTULO_VIRA_A 28.0f

/* Rotulo "VIRA": plaquinha logo abaixo da base da vira, no tampo. Em cima
   da borda ela tapava o indice do canto de baixo (a vira e pequena). */
Rectangle cartas_mesa_area_rotulo_vira(float giro) {
    Quad v = quad_da_vira(giro, 1.0f);
    Vector2 base = layout_projetar(bilinear(&v, 0.5f, 1.0f), giro, NULL);
    return (Rectangle){ base.x - ROTULO_VIRA_L * 0.5f, base.y + 4.0f, ROTULO_VIRA_L, ROTULO_VIRA_A };
}

static void desenhar_rotulo_vira(float giro) {
    Rectangle r = cartas_mesa_area_rotulo_vira(giro);
    Font f = recurso_fonte(FONTE_TITULO);
    float tam = 22.0f, esp = 3.0f;
    Vector2 med = MeasureTextEx(f, "VIRA", tam, esp);
    DrawRectangleRounded(r, 0.5f, 8, TEMA_COR_PAINEL);
    DrawRectangleRoundedLinesEx(r, 0.5f, 8, 2.0f, TEMA_COR_MOLDURA);
    DrawTextEx(f, "VIRA", (Vector2){ r.x + (r.width - med.x) * 0.5f, r.y + (r.height - med.y) * 0.5f }, tam, esp,
               TEMA_COR_MOLDURA);
}

static void desenhar_monte(const MesaTela *m, float giro) {
    Quad monte[CAMADAS_MONTE];
    int camadas = m->qtdMonte > CAMADAS_MONTE ? CAMADAS_MONTE : m->qtdMonte;
    if (camadas <= 0) return;
    quads_do_monte(giro, monte);
    sombra_de_contato(&monte[0], 0.32f, giro);
    for (int i = 0; i < camadas; i++) desenhar_quad(CELULA_VERSO, &monte[i], giro, WHITE);
}

/* Brilho dourado em volta da vira, no plano dela, com mistura aditiva (soma
   luz em vez de pintar por cima). No estouro, um segundo halo cresce e some. */
static void desenhar_brilho_vira(const MesaTela *m, const Quad *v, float giro) {
    float brilho = m->viraBrilho < 0.0f ? 0.0f : (m->viraBrilho > 1.0f ? 1.0f : m->viraBrilho);
    Color ouro = TEMA_COR_MOLDURA;

    rlDrawRenderBatchActive();
    BeginBlendMode(BLEND_ADDITIVE);
    ouro.a = (unsigned char)(150.0f * brilho);
    mancha_suave(v, 0.0f, 1.0f, 0.0f, 1.0f, 0.10f + 0.06f * brilho, ouro, giro);
    if (m->viraEstouro >= 0.0f && m->viraEstouro < 1.0f) {
        float t = m->viraEstouro;
        ouro.a = (unsigned char)(200.0f * (1.0f - t) * (1.0f - t));
        mancha_suave(v, -0.1f * t, 1.0f + 0.1f * t, -0.07f * t, 1.0f + 0.07f * t, 0.08f + 0.55f * t, ouro, giro);
    }
    EndBlendMode();
}

void cartas_mesa_contorno_vira(float giro, float escala, Vector2 saida[4]) {
    Quad v = quad_da_vira(giro, escala);
    contorno_de(&v, giro, saida);
}

void cartas_mesa_contorno_monte(float giro, Vector2 saida[4]) {
    Quad monte[CAMADAS_MONTE];
    Rectangle r;
    quads_do_monte(giro, monte);
    /* as camadas quase coincidem: o retangulo de todas basta */
    r = area_de_quads(monte, CAMADAS_MONTE, giro);
    saida[0] = (Vector2){ r.x, r.y };
    saida[1] = (Vector2){ r.x + r.width, r.y };
    saida[2] = (Vector2){ r.x + r.width, r.y + r.height };
    saida[3] = (Vector2){ r.x, r.y + r.height };
}

/* --------------------------------------------------------- cartas jogadas */

/* Batidinha do pouso: a carta achata (fica mais baixa e um pouco mais
   larga), volta passando de leve e assenta. Mola amortecida pelo tempo:
   comeca e termina em 1. */
#define POUSO_BATIDA_TEMPO 0.45f
#define POUSO_ANEL_TEMPO   0.55f

static float mola_do_pouso(float t) {
    if (t < 0.0f || t >= POUSO_BATIDA_TEMPO) return 0.0f;
    return expf(-9.0f * t) * sinf(28.0f * t);   /* sobe a 0,7 e some */
}

/* Ponto do tampo onde a carta do assento pousa (centro do "pe" dela). */
static Vector3 ponto_da_jogada(int assento) {
    return layout_ponto_do_assento(assento, SLOT_CARTA_JOGADA);
}

static Quad quad_jogada_ex(int assento, float pouso, float giro, float desdePouso) {
    Vector3 p = ponto_da_jogada(assento);
    Vector3 local = layout_local_para_mundo(-giro, p);   /* no referencial de quem ve */
    float profCentro, prof, e, h, l;
    float k = mola_do_pouso(desdePouso);

    /* Compensacao de profundidade: o tamanho na tela cai com a
       profundidade (nao com a distancia: a carta do lado esta tao funda
       quanto o centro, so mais longe na diagonal). Assim as 4 jogadas
       aparecem do tamanho padrao. */
    layout_projetar((Vector3){ 0.0f, 0.0f, 0.0f }, giro, &profCentro);
    layout_projetar(p, giro, &prof);
    e = CARTA_PADRAO * prof / profCentro;
    h = CARTA_MUNDO_ALTURA * e;
    l = CARTA_MUNDO_LARGURA * e;
    /* a base fica a meia altura do centro do pe, do lado de quem ve */
    Vector2 base = { local.x, local.z + h * 0.5f };
    return quad_em_pe(giro, base, 0.0f, l * (1.0f + 0.05f * k), h * (1.0f - 0.12f * k), JOGADA_INCLINACAO, pouso);
}

static Quad quad_jogada(int assento, float pouso, float giro) {
    return quad_jogada_ex(assento, pouso, giro, -1.0f);
}

float cartas_mesa_pouso_padrao(Carta carta, int assento) {
    /* -7 a +7 graus, sempre o mesmo para a mesma carta no mesmo lugar */
    int h = (int)carta.naipe * 7 + (int)carta.valor * 13 + assento * 29;
    return (float)(h % 15) - JOGADA_POUSO_MAX;
}

void cartas_mesa_contorno_jogada(int assento, float pouso, float giro, Vector2 saida[4]) {
    Quad q = quad_jogada(assento, pouso, giro);
    contorno_de(&q, giro, saida);
}

void cartas_mesa_destino(int assento, float pouso, float giro, Vector2 *centro, float *largura, float *graus) {
    Quad q = quad_jogada(assento, pouso, giro);
    Vector2 p[4];
    contorno_de(&q, giro, p);
    *centro = layout_projetar(bilinear(&q, 0.5f, 0.5f), giro, NULL);
    /* Largura aparente: media dos lados de cima e de baixo; angulo do lado
       de cima, para o voo chegar ja alinhado. */
    *largura = (Vector2Length((Vector2){ p[1].x - p[0].x, p[1].y - p[0].y }) +
                Vector2Length((Vector2){ p[2].x - p[3].x, p[2].y - p[3].y })) * 0.5f;
    *graus = atan2f(p[1].y - p[0].y, p[1].x - p[0].x) * RAD2DEG;
}

/* Anel de luz que se abre no tampo a partir do ponto de pouso e some:
   faixa macia (alfa 0 dentro e fora, cheio no meio), com mistura aditiva. */
static void desenhar_anel_pouso(int assento, float t, float giro) {
    const int N = 40;
    float u = t / POUSO_ANEL_TEMPO;
    float raio, larg;
    unsigned char alfa;
    Vector3 c = ponto_da_jogada(assento);
    Color cor = { 255, 226, 160, 255 };

    if (u < 0.0f || u >= 1.0f) return;
    u = 1.0f - (1.0f - u) * (1.0f - u) * (1.0f - u);   /* abre rapido e desacelera */
    raio = 0.05f + 0.17f * u;
    larg = 0.012f + 0.03f * u;
    alfa = (unsigned char)(140.0f * (1.0f - u) * (1.0f - u));

    rlDrawRenderBatchActive();
    BeginBlendMode(BLEND_ADDITIVE);
    rlBegin(RL_QUADS);
    for (int i = 0; i < N; i++) {
        float a0 = 2.0f * PI * i / N, a1 = 2.0f * PI * (i + 1) / N;
        const float r[3] = { raio - larg, raio, raio + larg };
        Vector2 p[3][2];
        for (int j = 0; j < 3; j++) {
            p[j][0] = layout_projetar((Vector3){ c.x + r[j] * cosf(a0), 0.0f, c.z + r[j] * sinf(a0) }, giro, NULL);
            p[j][1] = layout_projetar((Vector3){ c.x + r[j] * cosf(a1), 0.0f, c.z + r[j] * sinf(a1) }, giro, NULL);
        }
        for (int j = 0; j < 2; j++) {
            unsigned char ai = (j == 0) ? 0 : alfa, ae = (j == 0) ? alfa : 0;
            rlColor4ub(cor.r, cor.g, cor.b, ai); rlVertex2f(p[j][0].x, p[j][0].y);
            rlColor4ub(cor.r, cor.g, cor.b, ae); rlVertex2f(p[j + 1][0].x, p[j + 1][0].y);
            rlColor4ub(cor.r, cor.g, cor.b, ae); rlVertex2f(p[j + 1][1].x, p[j + 1][1].y);
            rlColor4ub(cor.r, cor.g, cor.b, ai); rlVertex2f(p[j][1].x, p[j][1].y);
        }
    }
    rlEnd();
    EndBlendMode();
}

/* Uma carta do centro (jogada ou a vira) na fila de desenho. */
typedef struct { int indice; float profundidade; } Ordem;   /* indice -1 = vira */

static int mais_longe_primeiro(const void *a, const void *b) {
    float pa = ((const Ordem *)a)->profundidade, pb = ((const Ordem *)b)->profundidade;
    return (pa < pb) - (pa > pb);
}

static void desenhar_jogada(const MesaTela *m, int i, float giro, float k) {
    const CartaJogadaTela *j = &m->jogadas[i];
    Quad q = quad_jogada_ex(j->assento, j->pouso, giro, j->desdePouso);
    Color tinta = WHITE;

    if (j->realce == REALCE_APAGADA) {
        /* Escurece pela cor dos vertices: a carta continua legivel. */
        unsigned char v = (unsigned char)(255 - 120 * k);
        tinta = (Color){ v, v, v, 255 };
    }
    desenhar_quad(celula_da_carta(j->carta), &q, giro, tinta);
    if (j->realce == REALCE_DESTAQUE) {
        /* Moldura dourada por fora da carta, no plano dela. */
        Vector2 p[4];
        for (int c = 0; c < 4; c++) {
            Vector3 w = bilinear(&q, c == 1 || c == 2 ? 1.06f : -0.06f, c >= 2 ? 1.045f : -0.045f);
            p[c] = layout_projetar(w, giro, NULL);
        }
        for (int c = 0; c < 4; c++) DrawLineEx(p[c], p[(c + 1) % 4], 5.0f, Fade(TEMA_COR_MOLDURA, k));
    }
}

/* ------------------------------------------------------------------- mesa */

void cartas_mesa_desenhar(const MesaTela *m, float giro) {
    /* Do fundo para a frente: os 3 leques (nas bordas, nao se encostam) e
       depois o centro. No centro, primeiro o que fica no tampo (monte,
       sombras, aneis, brilho), depois as cartas em pe da mais longe para a
       mais perto. Nenhuma cobre outra (conferencia), mas a ordem garante
       que a batidinha do pouso nunca passe por tras de uma vizinha. */
    int frente = (m->visto + 2) % 4, esquerda = (m->visto + 3) % 4, direita = (m->visto + 1) % 4;
    int n = m->qtdJogadas > 16 ? 16 : m->qtdJogadas;
    float k = m->intensidadeRealce < 0.0f ? 0.0f : (m->intensidadeRealce > 1.0f ? 1.0f : m->intensidadeRealce);
    Quad vira = quad_da_vira(giro, m->viraEscala > 0.0f ? m->viraEscala : 1.0f);
    Ordem ordem[17];
    int qtd = 0;

    /* Metade dos quadrilateros sai "ao contrario" na projecao: sem descarte,
       todos aparecem (o lote e esvaziado antes de religar). */
    rlDisableBackfaceCulling();
    desenhar_leque(frente, m->qtdCartas[frente], giro);
    desenhar_leque(esquerda, m->qtdCartas[esquerda], giro);
    desenhar_leque(direita, m->qtdCartas[direita], giro);

    desenhar_monte(m, giro);
    /* Sombra so na base, onde a carta em pe encosta no tampo. */
    if (m->temVira) {
        Quad c = no_chao(&vira);
        mancha_suave(&c, 0.05f, 0.95f, 0.78f, 1.0f, 0.06f, Fade(BLACK, 0.30f), giro);
    }
    for (int i = 0; i < n; i++) {
        Quad q = quad_jogada(m->jogadas[i].assento, m->jogadas[i].pouso, giro);
        Quad c = no_chao(&q);
        mancha_suave(&c, 0.05f, 0.95f, 0.78f, 1.0f, 0.06f, Fade(BLACK, 0.30f), giro);
    }
    for (int i = 0; i < n; i++) desenhar_anel_pouso(m->jogadas[i].assento, m->jogadas[i].desdePouso, giro);
    if (m->temVira) desenhar_brilho_vira(m, &vira, giro);

    for (int i = 0; i < n; i++) {
        Quad q = quad_jogada(m->jogadas[i].assento, m->jogadas[i].pouso, giro);
        ordem[qtd].indice = i;
        layout_projetar(bilinear(&q, 0.5f, 0.5f), giro, &ordem[qtd].profundidade);
        qtd++;
    }
    if (m->temVira) {
        ordem[qtd].indice = -1;
        layout_projetar(bilinear(&vira, 0.5f, 0.5f), giro, &ordem[qtd].profundidade);
        qtd++;
    }
    qsort(ordem, (size_t)qtd, sizeof ordem[0], mais_longe_primeiro);
    for (int o = 0; o < qtd; o++) {
        if (ordem[o].indice < 0) desenhar_quad(celula_da_carta(m->vira), &vira, giro, WHITE);
        else desenhar_jogada(m, ordem[o].indice, giro, k);
    }
    rlDrawRenderBatchActive();
    rlEnableBackfaceCulling();
    if (m->temVira) desenhar_rotulo_vira(giro);
}
