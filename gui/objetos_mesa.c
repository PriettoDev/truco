#include <math.h>
#include <stddef.h>   /* NULL */

#include "objetos_mesa.h"
#include "layout_mesa.h"
#include "recursos.h"
#include "tema.h"       /* cor e forca das sombras dos objetos */
#include "raymath.h"
#include "rlgl.h"     /* triangulos com cor por vertice (sombra e formas) */

/* Tamanhos em centimetros (layout_mesa.h): largura (ou diametro), fundo e
   altura. */
typedef struct { float angulo, raio, largura, fundo, altura; } SlotObjeto;

/* 1 cm do objeto em unidades do mundo (layout_mesa.h, OBJETOS_ESCALA). */
#define CM (MUNDO_CM * OBJETOS_ESCALA)

static const SlotObjeto slots[OBJETOS_QTD] = OBJETOS_SLOTS;
static const char *const nomes[OBJETOS_QTD] = { "copo", "petisqueira", "garrafa", "prato de limao" };

/* A lampada do boteco: em cima do centro da mesa. Cada objeto fica claro
   do lado que olha para o centro e escurece para fora. */
static const Vector3 LUZ = { 0.0f, 1.6f, 0.0f };

/* O que toda forma precisa saber da camera. Duas vistas: a do jogo (a
   camera da mesa, girada) e a de REFERENCIA do gabarito (um objeto sozinho,
   visto de uma elevacao fixa, sem perspectiva, esticado num retangulo).
   Toda projecao das formas passa por projetar(): o mesmo desenho serve as
   duas. */
typedef struct {
    float giro;
    Vector3 olho;          /* para a luz e para saber que face esta virada para ca */
    int ref;               /* 1 = vista de referencia */
    Vector3 base, dir, cima, frente;   /* referencia: eixos da tela e direcao do olhar */
    float k;               /* referencia: pixels por unidade do mundo */
    Vector2 origem;        /* referencia: onde a base cai na tela */
} Vista;

static Vector2 projetar(Vector3 p, const Vista *v, float *prof) {
    if (!v->ref) return layout_projetar(p, v->giro, prof);
    {
        Vector3 r = Vector3Subtract(p, v->base);
        if (prof) *prof = Vector3DotProduct(r, v->frente);
        return (Vector2){ v->origem.x + v->k * Vector3DotProduct(r, v->dir),
                          v->origem.y - v->k * Vector3DotProduct(r, v->cima) };
    }
}

/* Pixels por unidade do mundo num ponto (tamanho dos amendoins). */
static float escala_em(Vector3 p, const Vista *v) {
    return v->ref ? v->k : layout_escala_em(p, v->giro);
}

/* Ponto do tampo onde o objeto encosta (mesmo sentido dos assentos). */
static Vector3 base_do_objeto(int i) {
    return layout_local_para_mundo(slots[i].angulo, (Vector3){ 0.0f, 0.0f, slots[i].raio });
}

/* Eixos do objeto no tampo: 'lado' acompanha a borda da mesa, 'fora'
   aponta para fora do centro. */
static Vector3 eixo_lado(int i) { return layout_local_para_mundo(slots[i].angulo, (Vector3){ 1, 0, 0 }); }
static Vector3 eixo_fora(int i) { return layout_local_para_mundo(slots[i].angulo, (Vector3){ 0, 0, 1 }); }

/* Ponto do objeto i a partir de coordenadas em cm (x no lado, y na altura,
   z para fora). */
static Vector3 ponto_cm(int i, float x, float y, float z) {
    Vector3 p = base_do_objeto(i);
    p = Vector3Add(p, Vector3Scale(eixo_lado(i), x * CM));
    p = Vector3Add(p, Vector3Scale(eixo_fora(i), z * CM));
    p.y += y * CM;
    return p;
}

/* Aneis (altura e raio, em cm) que contem o objeto: a casca convexa deles
   na tela e a silhueta. Os 4 objetos sao redondos. Os perfis acompanham as
   formas abaixo (o da garrafa e o mesmo de garrafa_perfil). */
static int garrafa_perfil(int i, float y[24], float r[24]);

static int aneis_do_contorno(int i, float aneis[][2]) {
    float R = 0.5f * slots[i].largura, H = slots[i].altura;
    int n = 0;
    switch (i) {
    case 0:   /* copo: afina de 5,2 para 6,5 cm */
        aneis[n][0] = 0; aneis[n][1] = R * 0.8f; n++;
        aneis[n][0] = H; aneis[n][1] = R; n++;
        break;
    case 1:   /* petisqueira: pe, barriga e borda */
        aneis[n][0] = 0;         aneis[n][1] = R * 0.6f;   n++;
        aneis[n][0] = 0.32f * H; aneis[n][1] = R * 0.814f; n++;
        aneis[n][0] = H;         aneis[n][1] = R;          n++;
        break;
    case 2: {   /* garrafa: o proprio perfil */
        float y[24], r[24];
        int m = garrafa_perfil(i, y, r);
        for (int k = 0; k < m; k++) { aneis[n][0] = y[k]; aneis[n][1] = r[k]; n++; }
        break;
    }
    default:  /* prato de limao: o prato e os gomos, que passam um pouco da borda */
        aneis[n][0] = 0;          aneis[n][1] = R * 0.77f; n++;
        aneis[n][0] = H;          aneis[n][1] = R;         n++;
        aneis[n][0] = H * 1.3f;   aneis[n][1] = R * 0.80f; n++;
        break;
    }
    return n;
}

static float giro_de(Vector2 o, Vector2 a, Vector2 b) { return (a.x - o.x) * (b.y - o.y) - (a.y - o.y) * (b.x - o.x); }

static int contorno_na_vista(int i, const Vista *v, Vector2 saida[OBJETOS_CONTORNO_MAX]) {
    float aneis[24][2];
    Vector2 p[24 * 24];
    int qa = aneis_do_contorno(i, aneis), np = 0, n = 0;
    for (int k = 0; k < qa; k++) {
        for (int j = 0; j < 24; j++) {
            float t = 2.0f * PI * j / 24;
            p[np++] = projetar(ponto_cm(i, aneis[k][1] * cosf(t), aneis[k][0], aneis[k][1] * sinf(t)), v, NULL);
        }
    }
    /* Casca convexa (cadeia monotona): ordena por x e y (insercao: poucos
       pontos) e monta a parte de baixo e a de cima. */
    for (int a = 1; a < np; a++) {
        Vector2 t = p[a];
        int b = a - 1;
        while (b >= 0 && (p[b].x > t.x || (p[b].x == t.x && p[b].y > t.y))) { p[b + 1] = p[b]; b--; }
        p[b + 1] = t;
    }
    for (int a = 0; a < np; a++) {
        while (n >= 2 && giro_de(saida[n - 2], saida[n - 1], p[a]) <= 0) n--;
        if (n < OBJETOS_CONTORNO_MAX) saida[n++] = p[a];
    }
    for (int a = np - 2, base = n + 1; a >= 0; a--) {
        while (n >= base && giro_de(saida[n - 2], saida[n - 1], p[a]) <= 0) n--;
        if (n < OBJETOS_CONTORNO_MAX) saida[n++] = p[a];
    }
    return n > 1 ? n - 1 : n;   /* o ultimo repete o primeiro */
}

static Vista vista_de(float giro) {
    Vista v = { 0 };
    v.giro = giro;
    v.olho = layout_local_para_mundo(giro, (Vector3){ 0.0f, CAMERA_ALTURA, CAMERA_DISTANCIA });
    return v;
}

int objetos_mesa_contorno(int i, float giro, Vector2 saida[OBJETOS_CONTORNO_MAX]) {
    Vista v = vista_de(giro);
    return contorno_na_vista(i, &v, saida);
}

/* Retangulo da tela que contem o objeto (a casca): para os testes contra
   retangulos (HUD, mao, tela). */
Rectangle objetos_mesa_area(int i, float giro) {
    Vector2 c[OBJETOS_CONTORNO_MAX];
    int n = objetos_mesa_contorno(i, giro, c);
    float x0 = 1e9f, y0 = 1e9f, x1 = -1e9f, y1 = -1e9f;
    for (int k = 0; k < n; k++) {
        x0 = fminf(x0, c[k].x); y0 = fminf(y0, c[k].y);
        x1 = fmaxf(x1, c[k].x); y1 = fmaxf(y1, c[k].y);
    }
    return (Rectangle){ x0, y0, x1 - x0, y1 - y0 };
}

void objetos_mesa_pegada(int i, Vector3 *centro, float *raio) {
    *centro = base_do_objeto(i);
    *raio = 0.5f * slots[i].largura * CM;
}

const char *objetos_mesa_nome(int i) {
    return (i >= 0 && i < OBJETOS_QTD) ? nomes[i] : "?";
}

/* ---------------------------------------------------------------- luz */

static unsigned char canal(float v) { return (unsigned char)(v < 0 ? 0 : (v > 255 ? 255 : v)); }

/* Cor de um ponto com normal n: difusa da lampada (lado claro para o
   centro), um pouco mais escura na silhueta (o "degrade de cilindro") e um
   brilho especular de tamanho 'brilho' (0 = fosco). Em vidro (alfa < 255)
   o brilho tambem deixa o ponto mais opaco: o reflexo e o que se ve. */
static Color iluminar(Color c, Vector3 p, Vector3 n, const Vista *v, float brilho) {
    Vector3 l = Vector3Normalize(Vector3Subtract(LUZ, p));
    Vector3 o = Vector3Normalize(Vector3Subtract(v->olho, p));
    Vector3 m = Vector3Normalize(Vector3Add(l, o));
    float dif = fmaxf(0.0f, Vector3DotProduct(n, l));
    float borda = fmaxf(0.0f, Vector3DotProduct(n, o));
    float f = (0.55f + 0.60f * dif) * (0.74f + 0.26f * borda);
    float esp = brilho * powf(fmaxf(0.0f, Vector3DotProduct(n, m)), 36.0f);
    Color r = { canal(c.r * f + 255.0f * esp), canal(c.g * f + 255.0f * esp), canal(c.b * f + 255.0f * esp), c.a };
    if (c.a < 255) r.a = canal(c.a + 230.0f * esp);
    return r;
}

static void vertice(Vector3 p, Color c, const Vista *v) {
    Vector2 t = projetar(p, v, NULL);
    rlColor4ub(c.r, c.g, c.b, c.a);
    rlVertex2f(t.x, t.y);
}

/* ------------------------------------------------------------- solidos */

/* Perfil de um solido de revolucao: altura e raio em cm, e a cor da faixa
   ate o proximo anel. */
typedef struct { float y, r; Color c; } Anel;

/* Segmentos em volta: 40 deixam a borda da elipse lisa no tamanho do jogo;
   a vista de referencia (1024 px de altura) usa mais. */
static int VOLTAS = 40;

/* Faces do solido de revolucao do objeto i. dentro = 1 usa a normal para
   dentro (parede interna da tigela). So desenha as faces viradas para a
   camera, de baixo para cima: num perfil sem reentrancias e a ordem certa
   vista de cima. costas = 1 desenha as viradas para longe (o vidro de tras
   do copo, visto atraves do de frente). */
static void revolucao(int i, const Anel *a, int n, float brilho, int dentro, int costas, const Vista *v) {
    float sinal = dentro ? -1.0f : 1.0f;
    for (int k = 0; k + 1 < n; k++) {
        float dy = a[k + 1].y - a[k].y, dr = a[k + 1].r - a[k].r;
        rlBegin(RL_TRIANGLES);
        for (int j = 0; j < VOLTAS; j++) {
            float t0 = 2.0f * PI * j / VOLTAS, t1 = 2.0f * PI * (j + 1) / VOLTAS, tm = 0.5f * (t0 + t1);
            Vector3 p[4], nl[4], meio, nm;
            float ang[4] = { t0, t1, t1, t0 };
            int anel[4] = { k, k, k + 1, k + 1 };
            for (int q = 0; q < 4; q++) {
                float c = cosf(ang[q]), s = sinf(ang[q]);
                p[q] = ponto_cm(i, a[anel[q]].r * c, a[anel[q]].y, a[anel[q]].r * s);
                nl[q] = Vector3Normalize(Vector3Add(Vector3Add(Vector3Scale(eixo_lado(i), c * dy * sinal),
                                                               Vector3Scale(eixo_fora(i), s * dy * sinal)),
                                                    (Vector3){ 0, -dr * sinal, 0 }));
            }
            meio = ponto_cm(i, 0.5f * (a[k].r + a[k + 1].r) * cosf(tm), 0.5f * (a[k].y + a[k + 1].y),
                            0.5f * (a[k].r + a[k + 1].r) * sinf(tm));
            nm = Vector3Normalize(Vector3Add(nl[0], nl[1]));
            if ((Vector3DotProduct(nm, Vector3Subtract(v->olho, meio)) > 0.0f) == (costas != 0)) continue;
            {
                Color c[4];
                for (int q = 0; q < 4; q++) c[q] = iluminar(a[k].c, p[q], nl[q], v, brilho);
                vertice(p[0], c[0], v); vertice(p[1], c[1], v); vertice(p[2], c[2], v);
                vertice(p[0], c[0], v); vertice(p[2], c[2], v); vertice(p[3], c[3], v);
            }
        }
        rlEnd();
    }
}

/* Disco horizontal (tampa, espuma, fundo da tigela) na altura y, raio r. */
static void disco(int i, float y, float r, Color cor, float brilho, const Vista *v) {
    Vector3 cima = { 0, 1, 0 }, c = ponto_cm(i, 0, y, 0);
    Color cc = iluminar(cor, c, cima, v, brilho);
    rlBegin(RL_TRIANGLES);
    for (int j = 0; j < VOLTAS; j++) {
        float t0 = 2.0f * PI * j / VOLTAS, t1 = 2.0f * PI * (j + 1) / VOLTAS;
        Vector3 p0 = ponto_cm(i, r * cosf(t0), y, r * sinf(t0)), p1 = ponto_cm(i, r * cosf(t1), y, r * sinf(t1));
        vertice(c, cc, v);
        vertice(p0, iluminar(cor, p0, cima, v, brilho), v);
        vertice(p1, iluminar(cor, p1, cima, v, brilho), v);
    }
    rlEnd();
}

/* Anel plano (a borda de cima da tigela): de r0 a r1, na altura y.
   metade: 0 = inteiro, 1 = so a metade de longe, 2 = so a de perto (o que
   passa da borda fica entre as duas). */
static void coroa_ex(int i, float y, float r0, float r1, Color cor, int metade, const Vista *v) {
    Vector3 cima = { 0, 1, 0 };
    float profCentro;
    projetar(ponto_cm(i, 0, y, 0), v, &profCentro);
    rlBegin(RL_TRIANGLES);
    for (int j = 0; j < VOLTAS; j++) {
        float t0 = 2.0f * PI * j / VOLTAS, t1 = 2.0f * PI * (j + 1) / VOLTAS, prof;
        projetar(ponto_cm(i, r1 * cosf(0.5f * (t0 + t1)), y, r1 * sinf(0.5f * (t0 + t1))), v, &prof);
        if ((metade == 1 && prof < profCentro) || (metade == 2 && prof >= profCentro)) continue;
        Vector3 a = ponto_cm(i, r0 * cosf(t0), y, r0 * sinf(t0)), b = ponto_cm(i, r0 * cosf(t1), y, r0 * sinf(t1));
        Vector3 c = ponto_cm(i, r1 * cosf(t1), y, r1 * sinf(t1)), d = ponto_cm(i, r1 * cosf(t0), y, r1 * sinf(t0));
        Color ca = iluminar(cor, a, cima, v, 0.3f), cb = iluminar(cor, b, cima, v, 0.3f);
        Color cc = iluminar(cor, c, cima, v, 0.3f), cd = iluminar(cor, d, cima, v, 0.3f);
        vertice(a, ca, v); vertice(b, cb, v); vertice(c, cc, v);
        vertice(a, ca, v); vertice(c, cc, v); vertice(d, cd, v);
    }
    rlEnd();
}

static void coroa(int i, float y, float r0, float r1, Color cor, const Vista *v) { coroa_ex(i, y, r0, r1, cor, 0, v); }

/* Contorno da boca (elipse na altura y): a borda do vidro. */
static void aro(int i, float y, float r, float espessura, Color cor, const Vista *v) {
    for (int j = 0; j < VOLTAS; j++) {
        float t0 = 2.0f * PI * j / VOLTAS, t1 = 2.0f * PI * (j + 1) / VOLTAS;
        Vector2 a = projetar(ponto_cm(i, r * cosf(t0), y, r * sinf(t0)), v, NULL);
        Vector2 b = projetar(ponto_cm(i, r * cosf(t1), y, r * sinf(t1)), v, NULL);
        DrawLineEx(a, b, espessura, cor);
    }
}

/* Quadrilatero de um solido convexo (os gomos de limao): normal para
   fora (longe do ponto 'dentro'), so se estiver virado para a camera. */
static void face_convexa(const Vector3 p[4], Vector3 dentro, const Color c[4], float brilho, const Vista *v) {
    Vector3 n = Vector3Normalize(Vector3CrossProduct(Vector3Subtract(p[1], p[0]), Vector3Subtract(p[3], p[0])));
    Vector3 m = Vector3Scale(Vector3Add(Vector3Add(p[0], p[1]), Vector3Add(p[2], p[3])), 0.25f);
    Color k[4];
    if (Vector3Length(n) < 0.5f)   /* quadrilatero que vira triangulo: usa outra diagonal */
        n = Vector3Normalize(Vector3CrossProduct(Vector3Subtract(p[2], p[1]), Vector3Subtract(p[0], p[1])));
    if (Vector3DotProduct(n, Vector3Subtract(m, dentro)) < 0.0f) n = Vector3Negate(n);
    if (Vector3DotProduct(n, Vector3Subtract(v->olho, m)) <= 0.0f) return;
    for (int q = 0; q < 4; q++) k[q] = iluminar(c[q], p[q], n, v, brilho);
    vertice(p[0], k[0], v); vertice(p[1], k[1], v); vertice(p[2], k[2], v);
    vertice(p[0], k[0], v); vertice(p[2], k[2], v); vertice(p[3], k[3], v);
}

/* ------------------------------------------------------------- formas */

/* Copo americano: 6,5 cm de boca, 9 de altura, afinando para 5,2 no fundo.
   Cerveja ate 7,2 cm, colarinho ate 8,0 (o topo da espuma visto de cima),
   vidro por cima de tudo com o reflexo da lampada. */
static void forma_copo(int i, const Vista *v) {
    const float H = 9.0f, RB = 2.6f, RT = 3.25f;
    Color cerveja = { 232, 156, 40, 255 }, espuma = { 246, 238, 214, 255 };
    #define RAIO_COPO(y) (RB + (RT - RB) * (y) / H)
    Anel liquido[] = { { 0.4f, RAIO_COPO(0.4f) * 0.93f, cerveja }, { 7.2f, RAIO_COPO(7.2f) * 0.93f, espuma },
                       { 8.0f, RAIO_COPO(8.0f) * 0.93f, espuma } };
    Anel vidro[] = { { 0.0f, RB, (Color){ 225, 235, 240, 38 } }, { H, RT, (Color){ 225, 235, 240, 38 } } };
    Anel borda[] = { { 8.0f, RAIO_COPO(8.0f), (Color){ 225, 235, 240, 55 } }, { H, RT, (Color){ 225, 235, 240, 55 } } };
    revolucao(i, liquido, 3, 0.15f, 0, 0, v);
    revolucao(i, borda, 2, 0.0f, 0, 1, v);   /* vidro de tras, acima da espuma */
    disco(i, 8.0f, RAIO_COPO(8.0f) * 0.93f, espuma, 0.1f, v);
    revolucao(i, vidro, 2, 0.9f, 0, 0, v);
    aro(i, H, RT, 2.0f, (Color){ 255, 255, 255, 150 }, v);
    #undef RAIO_COPO
}

/* Perfil da garrafa (alturas e raios em cm), desenhado para a de 600 ml
   (7,5 x 29 cm) e esticado para o tamanho do slot: uma long neck usa o
   mesmo desenho. Fundo arredondado, corpo reto ate 17/29 da altura, ombro
   curvo ate 23/29, gargalo, boca e tampinha. */
static int garrafa_perfil(int i, float y[24], float r[24]) {
    float ky = slots[i].altura / 29.0f, kr = 0.5f * slots[i].largura / 3.75f;
    int n = 0;
    const float base[5][2] = { { 0.0f, 3.2f }, { 0.4f, 3.6f }, { 1.0f, 3.75f }, { 8.0f, 3.75f }, { 14.0f, 3.75f } };
    const float boca[4][2] = { { 27.4f, 1.25f }, { 27.5f, 1.5f }, { 28.2f, 1.5f }, { 29.0f, 1.55f } };
    for (int k = 0; k < 5; k++) { y[n] = base[k][0] * ky; r[n] = base[k][1] * kr; n++; }
    for (int k = 0; k <= 8; k++) {   /* ombro: cosseno de 3,75 a 1,35 */
        float t = (float)k / 8.0f;
        y[n] = (17.0f + 6.0f * t) * ky;
        r[n] = (1.35f + 2.4f * (0.5f + 0.5f * cosf(PI * t))) * kr;
        n++;
    }
    for (int k = 0; k < 4; k++) { y[n] = boca[k][0] * ky; r[n] = boca[k][1] * kr; n++; }
    return n;
}

/* Garrafa: vidro marrom, rotulo liso (sem marca nem texto) entre o 4o e o
   5o anel, tampinha nos dois ultimos. */
static void forma_garrafa(int i, const Vista *v) {
    Color vidro = { 92, 50, 20, 255 }, rotulo = { 226, 210, 170, 255 }, tampa = { 196, 168, 70, 255 };
    float y[24], r[24];
    Anel a[24];
    int n = garrafa_perfil(i, y, r);
    for (int k = 0; k < n; k++) a[k] = (Anel){ y[k], r[k], k == 3 ? rotulo : (k >= n - 2 ? tampa : vidro) };
    revolucao(i, a, n, 0.8f, 0, 0, v);
    disco(i, y[n - 1], r[n - 1], tampa, 0.5f, v);
}

/* Petisqueira de barro: 14 cm de diametro, 5 de altura. A abertura oval
   vista de cima, a parede de dentro (o lado de longe), o fundo e o monte
   de amendoins; por cima, a parede de fora (o lado de perto esconde os
   amendoins mais baixos) e a borda. */
static void forma_petisqueira(int i, const Vista *v) {
    Color barro = { 172, 84, 46, 255 }, dentro = { 150, 70, 38, 255 }, borda = { 196, 104, 60, 255 };
    Anel fora[] = { { 0.0f, 4.2f, barro }, { 0.4f, 4.7f, barro }, { 1.6f, 5.7f, barro },
                    { 3.2f, 6.5f, barro }, { 4.6f, 6.95f, barro }, { 5.0f, 7.0f, barro } };
    Anel parede[] = { { 1.0f, 3.6f, dentro }, { 2.6f, 5.2f, dentro }, { 4.0f, 5.9f, dentro }, { 5.0f, 6.3f, dentro } };
    revolucao(i, parede, 4, 0.0f, 1, 0, v);
    disco(i, 1.0f, 3.6f, dentro, 0.0f, v);
    {   /* amendoins num montinho, em espiral (sempre os mesmos), do fundo
           para a frente; cada um com dois gomos */
        enum { QTD = 34 };
        Vector3 c[QTD];
        Vector3 dir[QTD];
        float prof[QTD];
        int ordem[QTD];
        for (int k = 0; k < QTD; k++) {
            float d = 5.0f * sqrtf((k + 0.5f) / QTD), a = k * 2.39996f, y;
            y = 2.4f + 1.9f * (1.0f - (d / 5.6f) * (d / 5.6f));
            c[k] = ponto_cm(i, d * cosf(a), y, d * sinf(a));
            dir[k] = ponto_cm(i, d * cosf(a) + 0.45f * cosf(a * 3.7f), y, d * sinf(a) + 0.45f * sinf(a * 3.7f));
            projetar(c[k], v, &prof[k]);
            ordem[k] = k;
        }
        for (int a = 0; a < QTD; a++)
            for (int b = a + 1; b < QTD; b++)
                if (prof[ordem[b]] > prof[ordem[a]]) { int t = ordem[a]; ordem[a] = ordem[b]; ordem[b] = t; }
        for (int q = 0; q < QTD; q++) {
            int k = ordem[q];
            float r = 0.55f * CM * escala_em(c[k], v);
            Vector2 p0 = projetar(c[k], v, NULL), p1 = projetar(dir[k], v, NULL);
            Vector2 g0 = Vector2Lerp(p0, p1, -0.6f), g1 = Vector2Lerp(p0, p1, 1.0f);
            Color casca = (k % 3) ? (Color){ 204, 156, 98, 255 } : (Color){ 184, 134, 80, 255 };
            Color sombra = { 120, 78, 40, 255 };
            DrawCircleV((Vector2){ g0.x, g0.y + r * 0.25f }, r, sombra);
            DrawCircleV((Vector2){ g1.x, g1.y + r * 0.25f }, r * 0.95f, sombra);
            DrawCircleV(g0, r * 0.92f, casca);
            DrawCircleV(g1, r * 0.88f, casca);
            DrawCircleV((Vector2){ g0.x - r * 0.25f, g0.y - r * 0.3f }, r * 0.3f, (Color){ 232, 196, 140, 255 });
        }
    }
    revolucao(i, fora, 6, 0.25f, 0, 0, v);
    coroa(i, 5.0f, 6.3f, 7.0f, borda, v);
}

/* Gomo de limao deitado sobre a casca: um quarto de um limao de 4 cm,
   esticado no comprimento (5 cm). A aresta do miolo fica para cima e as
   duas faces de polpa descem ate a casca. c = centro do gomo no prato (cm,
   x e z locais), giro = direcao do comprimento (graus), y0 = altura do
   fundo do prato. */
static void gomo(int i, float cx, float cz, float graus, float y0, const Vista *v) {
    enum { NU = 8, NT = 4 };
    const float L = 5.0f, R = 2.0f, alfa = 45.0f * DEG2RAD;
    const Color casca = { 58, 122, 34, 255 }, branco = { 230, 238, 196, 255 }, polpa = { 176, 206, 76, 255 };
    float a = graus * DEG2RAD, ux = cosf(a), uz = sinf(a), lx = -uz, lz = ux;
    Vector3 dentro = ponto_cm(i, cx, y0 + R * 0.55f, cz);
    #define PG(u, lado, alt) ponto_cm(i, cx + ux * (u) + lx * (lado), y0 + (alt), cz + uz * (u) + lz * (lado))
    rlBegin(RL_TRIANGLES);
    for (int k = 0; k < NU; k++) {
        float u0 = -L / 2 + L * k / NU, u1 = -L / 2 + L * (k + 1) / NU;
        float r0 = R * sqrtf(fmaxf(0.0f, 1.0f - (2 * u0 / L) * (2 * u0 / L)));
        float r1 = R * sqrtf(fmaxf(0.0f, 1.0f - (2 * u1 / L) * (2 * u1 / L)));
        for (int j = 0; j < NT; j++) {   /* casca: de -alfa a +alfa */
            float t0 = -alfa + 2 * alfa * j / NT, t1 = -alfa + 2 * alfa * (j + 1) / NT;
            Vector3 p[4] = { PG(u0, r0 * sinf(t0), R - r0 * cosf(t0)), PG(u1, r1 * sinf(t0), R - r1 * cosf(t0)),
                             PG(u1, r1 * sinf(t1), R - r1 * cosf(t1)), PG(u0, r0 * sinf(t1), R - r0 * cosf(t1)) };
            Color c[4] = { casca, casca, casca, casca };
            face_convexa(p, dentro, c, 0.5f, v);
        }
        for (int s = -1; s <= 1; s += 2) {   /* as duas faces de polpa */
            Vector3 p[4] = { PG(u0, 0, R), PG(u1, 0, R), PG(u1, s * r1 * sinf(alfa), R - r1 * cosf(alfa)),
                             PG(u0, s * r0 * sinf(alfa), R - r0 * cosf(alfa)) };
            Color c[4] = { polpa, polpa, branco, branco };
            face_convexa(p, dentro, c, 0.25f, v);
        }
    }
    rlEnd();
    #undef PG
}

/* Pratinho de limao: prato branco de 12 cm x 2 cm, com 4 gomos de limao
   em roda. A metade de longe da borda vai antes dos gomos e a de perto
   depois: os gomos passam um pouco da altura da borda. */
static void forma_limao(int i, const Vista *v) {
    const float K = slots[i].largura / 12.0f, H = slots[i].altura;   /* desenho de 12 x 2 cm */
    Color louca = { 238, 234, 224, 255 }, dentro = { 226, 222, 210, 255 };
    Anel fora[] = { { 0.0f, 4.6f * K, louca }, { 0.12f * H, 5.0f * K, louca }, { 0.6f * H, 5.6f * K, louca },
                    { H, 6.0f * K, louca } };
    Anel parede[] = { { 0.25f * H, 4.2f * K, dentro }, { H, 5.6f * K, dentro } };
    float prof[4];
    int ordem[4];
    revolucao(i, parede, 2, 0.1f, 1, 0, v);
    disco(i, 0.25f * H, 4.2f * K, dentro, 0.15f, v);
    coroa_ex(i, H, 5.6f * K, 6.0f * K, louca, 1, v);
    for (int k = 0; k < 4; k++) {
        float a = (90.0f * k + 20.0f) * DEG2RAD;
        projetar(ponto_cm(i, 2.3f * K * cosf(a), H, 2.3f * K * sinf(a)), v, &prof[k]);
        ordem[k] = k;
    }
    for (int a = 0; a < 4; a++)
        for (int b = a + 1; b < 4; b++)
            if (prof[ordem[b]] > prof[ordem[a]]) { int t = ordem[a]; ordem[a] = ordem[b]; ordem[b] = t; }
    for (int q = 0; q < 4; q++) {
        int k = ordem[q];
        float a = 90.0f * k + 20.0f;
        gomo(i, 2.3f * K * cosf(a * DEG2RAD), 2.3f * K * sinf(a * DEG2RAD), a + 100.0f, 0.25f * H, v);
    }
    revolucao(i, fora, 4, 0.35f, 0, 0, v);
    coroa_ex(i, H, 5.6f * K, 6.0f * K, louca, 2, v);
}

/* Mancha redonda no tampo em volta de (0, e) do objeto, de alfa a0 no
   raio r0 ate a1 no raio r1 (cm); r0 = 0 e o miolo cheio. Desenhada no
   plano do tampo: na tela vira a elipse da perspectiva e gira com a mesa. */
static void mancha(int i, float e, float r0, float a0, float r1, float a1, const Vista *v) {
    const int N = 48;
    Color c0 = TEMA_SOMBRA_OBJ_COR, c1 = TEMA_SOMBRA_OBJ_COR;
    c0.a = (unsigned char)(255.0f * a0);
    c1.a = (unsigned char)(255.0f * a1);
    rlBegin(RL_TRIANGLES);
    for (int k = 0; k < N; k++) {
        float s0 = sinf(2.0f * PI * k / N), k0 = cosf(2.0f * PI * k / N);
        float s1 = sinf(2.0f * PI * (k + 1) / N), k1 = cosf(2.0f * PI * (k + 1) / N);
        Vector3 d0 = ponto_cm(i, r0 * k0, 0, e + r0 * s0), d1 = ponto_cm(i, r0 * k1, 0, e + r0 * s1);
        Vector3 f0 = ponto_cm(i, r1 * k0, 0, e + r1 * s0), f1 = ponto_cm(i, r1 * k1, 0, e + r1 * s1);
        vertice(d0, c0, v); vertice(f0, c1, v); vertice(f1, c1, v);
        vertice(d0, c0, v); vertice(f1, c1, v); vertice(d1, c0, v);
    }
    rlEnd();
}

/* Mancha de queda SUAVE em volta de (0, e): alfa a no centro caindo como
   1 - smoothstep ate zero no raio R (cm), em aneis (sem degrau visivel). */
static void mancha_suave(int i, float e, float R, float a, const Vista *v) {
    const int ANEIS = 12;
    for (int k = 0; k < ANEIS; k++) {
        float t0 = (float)k / ANEIS, t1 = (float)(k + 1) / ANEIS;
        float a0 = a * (1.0f - t0 * t0 * (3.0f - 2.0f * t0)), a1 = a * (1.0f - t1 * t1 * (3.0f - 2.0f * t1));
        mancha(i, e, t0 * R, a0, t1 * R, a1, v);
    }
}

/* As duas sombras de um objeto de base com raio rb (cm): a MACIA primeiro,
   empurrada para fora (a lampada fica sobre o centro da mesa), e a de
   CONTATO por cima, centrada no pe: e ela que apoia o objeto no tampo.
   Cada objeto tem um fator nas duas forcas (TEMA_SOMBRA_OBJ_FATOR_*). */
static void sombra(int i, float rb, const Vista *v) {
    static const float fator[OBJETOS_QTD] = { TEMA_SOMBRA_OBJ_FATOR_COPO, TEMA_SOMBRA_OBJ_FATOR_PETISQUEIRA,
                                              TEMA_SOMBRA_OBJ_FATOR_GARRAFA, TEMA_SOMBRA_OBJ_FATOR_PRATO };
    mancha_suave(i, TEMA_SOMBRA_OBJ_MACIA_DESLOCA * rb, TEMA_SOMBRA_OBJ_MACIA_RAIO * rb,
                 TEMA_SOMBRA_OBJ_MACIA_ALFA * fator[i], v);
    mancha_suave(i, 0.0f, TEMA_SOMBRA_OBJ_CONTATO_FIM * rb, TEMA_SOMBRA_OBJ_CONTATO_ALFA * fator[i], v);
}

/* Uma forma inteira (sem sombra). */
static void desenhar_forma(int i, const Vista *v) {
    switch (i) {
        case 0: forma_copo(i, v); break;
        case 1: forma_petisqueira(i, v); break;
        case 2: forma_garrafa(i, v); break;
        default: forma_limao(i, v); break;
    }
}

/* Imagem OPCIONAL de um objeto, num quadrilatero que segue o eixo
   projetado dele: a imagem inclina com a perspectiva como o solido. Ela e
   pintada como na vista de referencia (gabarito): da parte mais BAIXA da
   silhueta (a frente da base) a mais ALTA (o fundo do topo), na largura
   do objeto. Aqui e igual: a extensao vem do CONTORNO projetado medido ao
   longo do eixo (cada anel com o seu raio: o pe do copo e mais estreito
   que a boca, o topo da garrafa e a tampinha). Com o raio maximo nos dois
   lados, o copo descia a frente da propria sombra e a garrafa crescia. */
static void imagem_no_eixo(int i, RecursoId id, const Vista *v) {
    Texture2D t = recurso_textura(id);
    float R = 0.5f * slots[i].largura;
    Vector3 b = ponto_cm(i, 0, 0, 0), topo = ponto_cm(i, 0, slots[i].altura, 0);
    Vector2 c[OBJETOS_CONTORNO_MAX];
    Vector2 pb0 = projetar(b, v, NULL), pt0 = projetar(topo, v, NULL), pb, pt, u, n;
    float wb, wt, tam, s0 = 1e9f, s1 = -1e9f;
    int m;
    u = Vector2Subtract(pt0, pb0);
    tam = Vector2Length(u);
    if (tam < 1.0f) return;
    u = Vector2Scale(u, 1.0f / tam);
    m = contorno_na_vista(i, v, c);
    for (int k = 0; k < m; k++) {
        float d = Vector2DotProduct(Vector2Subtract(c[k], pb0), u);
        s0 = fminf(s0, d);
        s1 = fmaxf(s1, d);
    }
    if (m < 3 || s1 - s0 < 1.0f) return;
    pb = Vector2Add(pb0, Vector2Scale(u, s0));
    pt = Vector2Add(pb0, Vector2Scale(u, s1));
    wb = R * CM * escala_em(b, v);
    wt = R * CM * escala_em(topo, v);
    n = (Vector2){ -u.y, u.x };                     /* perpendicular ao eixo */
    if (n.x < 0.0f) n = Vector2Negate(n);           /* +n = direita da imagem */
    rlSetTexture(t.id);
    rlBegin(RL_QUADS);
    rlColor4ub(255, 255, 255, 255);
    rlTexCoord2f(0, 0); rlVertex2f(pt.x - n.x * wt, pt.y - n.y * wt);
    rlTexCoord2f(0, 1); rlVertex2f(pb.x - n.x * wb, pb.y - n.y * wb);
    rlTexCoord2f(1, 1); rlVertex2f(pb.x + n.x * wb, pb.y + n.y * wb);
    rlTexCoord2f(1, 0); rlVertex2f(pt.x + n.x * wt, pt.y + n.y * wt);
    rlEnd();
    rlSetTexture(0);
}

/* Vista de referencia do objeto i: olhando do lado do centro da mesa para
   fora (a lampada fica entre o olho e o objeto: luz de cima e da frente),
   'elevacao' graus acima do horizonte, sem perspectiva. k e a origem sao
   acertados depois, para caber no retangulo. */
static Vista vista_de_referencia(int i, float elevacao) {
    Vista v = { 0 };
    float e = elevacao * DEG2RAD;
    Vector3 paraOlho = Vector3Add(Vector3Scale(Vector3Negate(eixo_fora(i)), cosf(e)), (Vector3){ 0, sinf(e), 0 });
    v.ref = 1;
    v.base = base_do_objeto(i);
    v.frente = Vector3Negate(paraOlho);
    v.dir = Vector3Normalize(Vector3CrossProduct(v.frente, (Vector3){ 0, 1, 0 }));
    v.cima = Vector3CrossProduct(v.dir, v.frente);
    v.olho = Vector3Add(v.base, Vector3Scale(paraOlho, 100.0f));   /* longe: quase paralelo */
    v.k = 1.0f;
    return v;
}

/* Caixa do contorno na vista de referencia com k = 1 e origem 0. */
static Rectangle caixa_de_referencia(int i, const Vista *v) {
    Vector2 c[OBJETOS_CONTORNO_MAX];
    int n = contorno_na_vista(i, v, c);
    float x0 = 1e9f, y0 = 1e9f, x1 = -1e9f, y1 = -1e9f;
    for (int k = 0; k < n; k++) {
        x0 = fminf(x0, c[k].x); y0 = fminf(y0, c[k].y);
        x1 = fmaxf(x1, c[k].x); y1 = fmaxf(y1, c[k].y);
    }
    return (Rectangle){ x0, y0, x1 - x0, y1 - y0 };
}

float objetos_mesa_proporcao_referencia(int i, float elevacao) {
    Vista v = vista_de_referencia(i, elevacao);
    Rectangle c = caixa_de_referencia(i, &v);
    return c.height > 0.0f ? c.width / c.height : 1.0f;
}

void objetos_mesa_desenhar_referencia(int i, Rectangle destino, float elevacao) {
    Vista v = vista_de_referencia(i, elevacao);
    Rectangle c = caixa_de_referencia(i, &v);
    v.k = destino.height / c.height;
    /* o ponto mais baixo encosta na borda de baixo; centrado na largura */
    v.origem = (Vector2){ destino.x + destino.width * 0.5f - v.k * (c.x + c.width * 0.5f),
                          destino.y + destino.height - v.k * (c.y + c.height) };
    VOLTAS = 160;
    rlDisableBackfaceCulling();
    desenhar_forma(i, &v);
    rlDrawRenderBatchActive();
    rlEnableBackfaceCulling();
    VOLTAS = 40;
}

/* Raio do PE (cm) quando ha imagem: medido na propria arte, uma vez (a
   maior largura opaca nos ultimos 10% da altura, sobre a maior largura),
   vezes o raio do objeto. O pe pintado nao e o do solido (o copo e a
   tigela pintados afinam mais): com o raio do solido, a sombra de contato
   aparecia dos lados do pe e o objeto parecia afundar. */
static float pe_da_arte(int i, float semArte) {
    static float razao[OBJETOS_QTD] = { -1.0f, -1.0f, -1.0f, -1.0f };
    RecursoId id = (RecursoId)(REC_OBJ_COPO + i);
    if (!recurso_existe(id)) return semArte;
    if (razao[i] < 0.0f) {
        Image img = recurso_imagem(id);
        int maior = 0, pe = 0;
        razao[i] = 0.0f;
        if (img.data != NULL) {
            ImageFormat(&img, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
            for (int y = 0; y < img.height; y += 2) {
                const Color *linha = (const Color *)img.data + (size_t)y * img.width;
                int x0 = -1, x1 = -1;
                for (int x = 0; x < img.width; x++)
                    if (linha[x].a > 128) { if (x0 < 0) x0 = x; x1 = x; }
                if (x0 < 0) continue;
                if (x1 - x0 + 1 > maior) maior = x1 - x0 + 1;
                if (y >= img.height * 9 / 10 && x1 - x0 + 1 > pe) pe = x1 - x0 + 1;
            }
            if (maior > 0) razao[i] = (float)pe / (float)maior;
            UnloadImage(img);
        }
    }
    return razao[i] > 0.0f ? razao[i] * 0.5f * slots[i].largura : semArte;
}

void objetos_mesa_desenhar_sombras(float giro) {
    /* Raio da base de cada um (cm, antes da escala): o copo afina (5,2 cm),
       a petisqueira tem pe (8,4 cm), a garrafa e reta e o prato tem pe de
       9,2 cm. */
    static const float base[OBJETOS_QTD] = { 2.6f, 4.4f, 3.75f, 4.6f };
    Vista v = vista_de(giro);
    rlDisableBackfaceCulling();
    for (int i = 0; i < OBJETOS_QTD; i++) sombra(i, pe_da_arte(i, base[i]), &v);
    rlDrawRenderBatchActive();
    rlEnableBackfaceCulling();
}

void objetos_mesa_desenhar(float giro) {
    int ordem[OBJETOS_QTD];
    float prof[OBJETOS_QTD];
    Vista v = vista_de(giro);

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
    for (int k = 0; k < OBJETOS_QTD; k++) {
        int i = ordem[k];
        RecursoId id = (RecursoId)(REC_OBJ_COPO + i);
        /* Imagem OPCIONAL: os objetos sao feitos em codigo (o solido
           projetado acompanha o giro; a imagem so inclina no eixo). */
        if (recurso_existe(id)) imagem_no_eixo(i, id, &v);
        else desenhar_forma(i, &v);
    }
    rlDrawRenderBatchActive();
    rlEnableBackfaceCulling();
}
