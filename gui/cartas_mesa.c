#include <math.h>
#include <stddef.h>   /* NULL */

#include "cartas_mesa.h"
#include "layout_mesa.h"
#include "raymath.h"   /* Vector2Length, Vector2Normalize... */
#include "tema.h"
#include "ui.h"   /* rotulo VIRA pela conferencia de leitura */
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

void cartas_mesa_carta_2d(Carta carta, int verso, Vector2 centro, float largura, float graus, float alfa) {
    Rectangle a = area_da_celula(verso ? CELULA_VERSO : celula_da_carta(carta));
    Rectangle origem = { a.x, (float)atlas.texture.height - a.y - a.height, a.width, -a.height };
    float altura = largura * (float)CARTA_PX_A / (float)CARTA_PX_L;
    if (!atlasPronto || alfa <= 0.0f) return;
    /* girada em volta do proprio centro, com alfa (as cartas que voam do
       letreiro do pedido somem caindo) */
    DrawTexturePro(atlas.texture, origem, (Rectangle){ centro.x, centro.y, largura, altura },
                   (Vector2){ largura * 0.5f, altura * 0.5f }, graus, Fade(WHITE, alfa));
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

/* Cartas do leque de um assento: deitadas no tampo, de costas para cima,
   abertas como na mao. Cada carta gira em volta de um pivo do lado do dono
   (LEQUE_BRACO alem do centro dela) e a ponta aponta para o centro da mesa;
   a da direita do dono fica por cima, como quem abre o leque. */
static float sorteio(unsigned semente, int camada, int canal);

/* Desalinho: cada carta foi largada por alguem, um pouco fora do lugar
   (sorteado pela mao: a mesma mao da sempre o mesmo leque). */
static int quads_do_leque(int assento, int quantidade, unsigned semente, Quad saida[3]) {
    float angulo = layout_angulo_do_assento(assento);
    float pivo = SLOT_LEQUE.y + LEQUE_BRACO;
    if (quantidade > 3) quantidade = 3;
    for (int i = 0; i < quantidade; i++) {
        float pos = (float)i - (quantidade - 1) * 0.5f;
        int quem = 200 + assento * 3 + i;
        float g = -pos * LEQUE_ABERTURA + ANIMA_LEQUE_DESALINHO_GIRO * sorteio(semente, quem, 2);
        float a = g * DEG2RAD, d = ANIMA_LEQUE_DESALINHO_CM * MUNDO_CM;
        /* Mesmo giro do quad_deitado: o vetor (0, -1) (para o centro) girado
           g graus vai para (-sen g, -cos g). */
        Vector2 centro = { SLOT_LEQUE.x - LEQUE_BRACO * sinf(a) + d * sorteio(semente, quem, 0),
                           pivo - LEQUE_BRACO * cosf(a) + d * sorteio(semente, quem, 1) };
        saida[i] = quad_deitado(angulo, centro, g, 0.002f * (i + 1), CARTA_PADRAO);
    }
    return quantidade;
}

static void desenhar_leque(int assento, int quantidade, int total, unsigned semente, float giro, float alfa) {
    Quad cartas[3];
    int n = quads_do_leque(assento, total > 0 ? total : quantidade, semente, cartas);
    if (n > quantidade) n = quantidade;   /* nas posicoes do total, so as que estao la */
    /* Deitadas e empilhadas pela altura: a de cima e a ultima. */
    for (int i = 0; i < n; i++) sombra_de_contato(&cartas[i], 0.22f * alfa, giro);
    for (int i = 0; i < n; i++) desenhar_quad(CELULA_VERSO, &cartas[i], giro, Fade(WHITE, alfa));
}

int cartas_mesa_contornos_leque(int assento, int quantidade, unsigned semente, float giro, Vector2 saida[3][4]) {
    Quad cartas[3];
    int n = quads_do_leque(assento, quantidade, semente, cartas);
    for (int i = 0; i < n; i++) contorno_de(&cartas[i], giro, saida[i]);
    return n;
}

Rectangle cartas_mesa_area_leque(int assento, int quantidade, unsigned semente, float giro) {
    Quad cartas[3];
    int n = quads_do_leque(assento, quantidade, semente, cartas);
    return area_de_quads(cartas, n, giro);
}

/* ------------------------------------------------------------ vira e monte */

/* Sorteio fixo da mao: o mesmo (semente, camada, canal) da sempre o mesmo
   numero entre -1 e 1. O monte fica baguncado sem tremer de um quadro para
   o outro, e muda de uma mao para a outra. */
static float sorteio(unsigned semente, int camada, int canal) {
    unsigned h = semente * 2654435761u + (unsigned)camada * 40503u + (unsigned)canal * 2246822519u;
    h ^= h >> 15; h *= 2246822519u; h ^= h >> 13; h *= 3266489917u; h ^= h >> 16;
    return (float)(h % 2001u) / 1000.0f - 1.0f;
}

/* Camadas do monte, de baixo para cima: uma pilha "de desenho animado",
   quase alinhada. Cada camada sobe MONTE_ESPESSURA e anda um degrau
   pequeno e regular (MONTE_DEGRAU, para o lado de quem abre: na direcao
   das jogadas do lado sobra espaco, na da jogada de quem abre nao), o que mostra
   a espessura de qualquer lado da mesa; em cima disso, um desvio sorteado
   de no maximo MONTE_DESVIO_CM e MONTE_DESVIO_GRAUS. Uma unica camada (do
   meio, nunca a de cima, que fica sob a vira) sai um pouco do bloco, ate
   MONTE_SOLTA_GRAUS. Sorteado uma vez por mao: nao treme. */
static void quads_do_monte(int abre, unsigned semente, Quad monte[MONTE_CAMADAS_MAX]) {
    float angulo = layout_angulo_do_assento(abre);
    const float desvio = MONTE_DESVIO_CM * MUNDO_CM * 0.70710678f;   /* por eixo: a diagonal fica no limite */
    int solta = 1 + (int)((sorteio(semente, 99, 0) + 1.0f) * 0.5f * (MONTE_CAMADAS - 3) + 0.5f);
    for (int i = 0; i < MONTE_CAMADAS_MAX; i++) {
        Vector2 c = { SLOT_MONTE.x - MONTE_DEGRAU * i + desvio * sorteio(semente, i, 0),
                      SLOT_MONTE.y + desvio * sorteio(semente, i, 1) };
        float graus = MONTE_DESVIO_GRAUS * sorteio(semente, i, 2);
        if (i == solta) {
            float dir = sorteio(semente, i, 3) * PI;
            c.x += MONTE_SOLTA_CM * MUNDO_CM * cosf(dir);
            c.y += MONTE_SOLTA_CM * MUNDO_CM * sinf(dir);
            graus = MONTE_SOLTA_GRAUS * (sorteio(semente, i, 4) < 0.0f ? -1.0f : 1.0f);
        }
        monte[i] = quad_deitado(angulo, c, graus, MONTE_ESPESSURA * i, CARTA_PADRAO);
    }
}

/* A vira em cima do monte (de 'camadas' camadas: ele cresce durante a
   mao com as cartas das rodadas que voltam), na mesma direcao e do MESMO
   tamanho das outras cartas da mesa (o destaque e o brilho e a pulsada):
   'escala' so cresce a partir do proprio centro no estouro e na pulsada. */
static Quad quad_da_vira(int abre, int camadas, float escala) {
    Vector2 lugar;
    if (camadas < 1) camadas = 1;
    if (camadas > MONTE_CAMADAS_MAX) camadas = MONTE_CAMADAS_MAX;
    /* CENTRALIZADA no monte (escolha de 21/11/2026): em cima da camada de
       cima, na mesma direcao, so girada VIRA_GIRO para se destacar */
    lugar = (Vector2){ SLOT_MONTE.x - MONTE_DEGRAU * (camadas - 1), SLOT_MONTE.y };
    return quad_deitado(layout_angulo_do_assento(abre), lugar, VIRA_GIRO, camadas * MONTE_ESPESSURA,
                        CARTA_PADRAO * escala);
}

#define ROTULO_VIRA_L 110.0f
#define ROTULO_VIRA_A 30.0f

/* Rotulo "VIRA": plaquinha da tela (sempre de frente para quem ve) logo
   abaixo do ponto mais baixo da vira e do monte na tela, seja qual for o
   angulo deles: com a vira de lado, o monte aparece embaixo dela e o
   rotulo nao pode tapa-lo. Conta o monte desta mao (as cartas que saem do
   bloco mudam com a semente). */
static void quads_do_monte(int abre, unsigned semente, Quad monte[MONTE_CAMADAS_MAX]);

Rectangle cartas_mesa_area_rotulo_vira(float giro, int abre, unsigned semente, int camadas) {
    Quad v = quad_da_vira(abre, camadas, 1.0f), monte[MONTE_CAMADAS_MAX];
    float baixo = -1e9f, meio = 0.0f;
    quads_do_monte(abre, semente, monte);
    for (int k = 0; k < 4; k++) {
        Vector2 p = layout_projetar(v.c[k], giro, NULL);
        baixo = fmaxf(baixo, p.y);
        meio += p.x * 0.25f;
        for (int i = 0; i < camadas && i < MONTE_CAMADAS_MAX; i++)
            baixo = fmaxf(baixo, layout_projetar(monte[i].c[k], giro, NULL).y);
    }
    return (Rectangle){ meio - ROTULO_VIRA_L * 0.5f, baixo + 4.0f, ROTULO_VIRA_L, ROTULO_VIRA_A };
}

void cartas_mesa_desenhar_rotulo_vira(float giro, int abre, unsigned semente, int camadas) {
    Rectangle r = cartas_mesa_area_rotulo_vira(giro, abre, semente, camadas);
    float tam = 26.0f, esp = 3.0f;   /* o minimo de leitura (tema.h) */
    Vector2 med = ui_medir(FONTE_TITULO, "VIRA", tam, esp);
    ui_sombra_peca(r, 1.0f);
    DrawRectangleRounded(r, 0.5f, 8, TEMA_COR_PAINEL);
    DrawRectangleRoundedLinesEx(r, 0.5f, 8, 2.0f, TEMA_COR_MOLDURA);
    ui_escrever(FONTE_TITULO, "VIRA", (Vector2){ r.x + (r.width - med.x) * 0.5f, r.y + (r.height - med.y) * 0.5f }, tam,
                esp, TEMA_COR_MOLDURA);
}

static void desenhar_solta(const CartaSolta *s, float giro);

/* Uma camada de uma metade do monte no embaralhar, no local de quem abre.
   As metades se separam ao longo de um eixo da carta (largura, ou o
   comprimento se 'peloComprimento'): o que aparece de lado na tela de quem
   ve, para o corte ler bem de qualquer assento. c = centro ao longo desse
   eixo, y = altura; inclinada 'incl' graus pelo eixo que passa em (p, 0)
   (a borda de dentro): as duas metades inclinam uma para a outra, a borda
   de fora sobe. */
static Quad quad_inclinado(float angulo, int peloComprimento, float c, float y, float incl, float p) {
    const float hl = CARTA_MUNDO_LARGURA * 0.5f * CARTA_PADRAO, ha = CARTA_MUNDO_ALTURA * 0.5f * CARTA_PADRAO;
    const float dx[4] = { -hl, hl, hl, -hl }, dz[4] = { -ha, -ha, ha, ha };
    float a = incl * DEG2RAD, co = cosf(a), si = sinf(a);
    Quad q;
    for (int i = 0; i < 4; i++) {
        float s = c + (peloComprimento ? dz[i] : dx[i]), outro = peloComprimento ? dx[i] : dz[i];
        float s2 = p + (s - p) * co - y * si, y2 = (s - p) * si + y * co;
        Vector3 local = peloComprimento ? (Vector3){ outro, y2, s2 } : (Vector3){ s2, y2, outro };
        q.c[i] = layout_local_para_mundo(angulo, local);
    }
    return q;
}

static Quad misturar_quads(const Quad *a, const Quad *b, float t) {
    Quad q;
    for (int i = 0; i < 4; i++) q.c[i] = Vector3Lerp(a->c[i], b->c[i], t);
    return q;
}

/* O monte e desenhado (ou, para a conferencia de continuidade, so
   COLETADO: cada camada com uma chave que a segue de um quadro para o
   outro, cartas_mesa_objetos). */
static ObjetoMesa *coleta;
static int coletaQtd, coletaMax;

static void coletar(int chave, const Quad *q) {
    if (coletaQtd >= coletaMax) return;
    coleta[coletaQtd].chave = chave;
    for (int i = 0; i < 4; i++) coleta[coletaQtd].c[i] = q->c[i];
    coletaQtd++;
}

static void monte_quad(int chave, const Quad *q, float giro) {
    if (coleta) { coletar(chave, q); return; }
    desenhar_quad(CELULA_VERSO, q, giro, WHITE);
}

static void monte_sombra(const Quad *q, float alfa, float giro) {
    if (!coleta) sombra_de_contato(q, alfa, giro);
}

/* EMBARALHAR em tres batidas (ANIMA_EMBARALHAR_*), com as camadas do monte
   inteiro (40 cartas):
   CORTAR: as de baixo vao para um lado e as de cima, num arco, para o
   outro: duas metades lado a lado no tampo;
   CASCATA: as metades inclinam uma para a outra e as camadas caem
   intercaladas no meio, alternando os lados, uma de cada vez; a pilha do
   meio cresce ja com o sorteio da mao seguinte;
   BATER: a pilha da um pulinho e assenta;
   GIRAR: a pilha gira em volta do centro ate ficar virada para quem abre
   a mao nova, como quem passa o baralho. No fim, o monte e EXATAMENTE o
   de onde a distribuicao parte (mesma direcao, sorteio e altura). */
static void desenhar_embaralhar(const MesaTela *m, float giro) {
    float angulo = layout_angulo_do_assento(m->abre), t = m->embaralhar;
    /* separa pelo eixo da carta que fica de lado na tela de quem ve */
    int peloComprimento = fabsf(cosf((giro - angulo) * DEG2RAD)) < 0.7f;
    const float hl = (peloComprimento ? CARTA_MUNDO_ALTURA : CARTA_MUNDO_LARGURA) * 0.5f * CARTA_PADRAO;
    const float L = hl + ANIMA_EMBARALHAR_FOLGA;
    int camadas = m->qtdMonte > MONTE_CAMADAS_MAX ? MONTE_CAMADAS_MAX : m->qtdMonte;
    int metadeA = (camadas + 1) / 2, metadeB = camadas - metadeA;   /* A: as de baixo, a esquerda */
    Quad antes[MONTE_CAMADAS_MAX], pilha[MONTE_CAMADAS_MAX];
    if (camadas <= 0) return;
    quads_do_monte(m->abre, m->semente, antes);
    quads_do_monte(m->abre, m->sementeNova, pilha);

    if (t < ANIMA_EMBARALHAR_CORTAR) {
        float v = anima_entra_e_sai(t / ANIMA_EMBARALHAR_CORTAR);
        for (int i = 0; i < camadas; i++) {
            int deCima = i >= metadeA;
            float lado = deCima ? L : -L, y = MONTE_ESPESSURA * (deCima ? i - metadeA : i);
            Quad fim = quad_inclinado(angulo, peloComprimento, lado, y, 0.0f, 0.0f), q = misturar_quads(&antes[i], &fim, v);
            /* a metade de cima passa por cima da de baixo */
            if (deCima)
                for (int k = 0; k < 4; k++) q.c[k].y += 0.035f * sinf(PI * v);
            if (i == 0 || i == metadeA) monte_sombra(&q, 0.30f, giro);
            monte_quad(deCima ? CHAVE_METADE_B + i - metadeA : CHAVE_METADE_A + i, &q, giro);
        }
        return;
    }
    if (t < ANIMA_EMBARALHAR_CORTAR + ANIMA_EMBARALHAR_CASCATA) {
        float tc = t - ANIMA_EMBARALHAR_CORTAR;
        float inclina = ANIMA_EMBARALHAR_INCLINA * anima_suave(tc / 0.12f) *
                        (1.0f - anima_suave((tc - (ANIMA_EMBARALHAR_CASCATA - 0.12f)) / 0.12f));
        int quedas = camadas;   /* uma camada cai de cada vez, alternando os lados */
        float passo = quedas > 1 ? (ANIMA_EMBARALHAR_CASCATA - ANIMA_EMBARALHAR_QUEDA) / (float)(quedas - 1) : 0.0f;
        int saiuA = 0, saiuB = 0, chegou = 0;
        for (int j = 0; j < quedas; j++) {
            float inicio = passo * (float)j;
            if (tc < inicio) continue;
            if (j % 2 == 0) saiuA++; else saiuB++;
            if (tc >= inicio + ANIMA_EMBARALHAR_QUEDA) chegou++;
        }
        /* as duas metades, cada uma inclinada pela borda de dentro */
        for (int lado = 0; lado < 2; lado++) {
            int resta = lado == 0 ? metadeA - saiuA : metadeB - saiuB;
            float cx = lado == 0 ? -L : L, px = lado == 0 ? -L + hl : L - hl, incl = lado == 0 ? -inclina : inclina;
            if (resta > 0) {
                Quad chao = quad_inclinado(angulo, peloComprimento, cx, 0.0f, 0.0f, 0.0f);
                monte_sombra(&chao, 0.30f, giro);
            }
            for (int i = 0; i < resta; i++) {
                Quad q = quad_inclinado(angulo, peloComprimento, cx, MONTE_ESPESSURA * (float)i, incl, px);
                monte_quad((lado == 0 ? CHAVE_METADE_A : CHAVE_METADE_B) + i, &q, giro);
            }
        }
        /* a pilha do meio */
        if (chegou > 0) monte_sombra(&pilha[0], 0.32f, giro);
        for (int i = 0; i < chegou && i < camadas; i++) monte_quad(CHAVE_MONTE + i, &pilha[i], giro);
        /* as que estao caindo: saem da borda de dentro do topo da metade e
           pousam no topo da pilha, desinclinando */
        for (int j = chegou; j < quedas; j++) {
            float inicio = passo * (float)j, e = (tc - inicio) / ANIMA_EMBARALHAR_QUEDA;
            int doA = (j % 2 == 0);
            int resta = doA ? metadeA - (j / 2) - 1 : metadeB - (j / 2) - 1;   /* camadas da metade embaixo dela */
            float lado = doA ? -1.0f : 1.0f, incl = doA ? -inclina : inclina;
            Quad de, q;
            if (e <= 0.0f || e >= 1.0f || j >= camadas) continue;
            e = anima_suave(e);
            de = quad_inclinado(angulo, peloComprimento, lado * L, MONTE_ESPESSURA * (float)(resta > 0 ? resta : 0),
                                incl, lado * (L - hl));
            q = misturar_quads(&de, &pilha[j], e);
            for (int k = 0; k < 4; k++) q.c[k].y += 0.02f * sinf(PI * e);
            monte_quad(CHAVE_CAINDO + j, &q, giro);
        }
        return;
    }
    if (t < ANIMA_EMBARALHAR_CORTAR + ANIMA_EMBARALHAR_CASCATA + ANIMA_EMBARALHAR_BATER) {
        /* BATER: a pilha sobe um pouquinho e assenta (as de cima pulam um
           fio mais, como quem bate o maco na mesa) */
        float tb = t - ANIMA_EMBARALHAR_CORTAR - ANIMA_EMBARALHAR_CASCATA;
        float pulo = ANIMA_EMBARALHAR_PULO * sinf(PI * anima_prender(tb / 0.22f));
        monte_sombra(&pilha[0], 0.32f, giro);
        for (int i = 0; i < camadas; i++) {
            Quad q = pilha[i];
            for (int k = 0; k < 4; k++) q.c[k].y += pulo * (0.6f + 0.4f * (float)i / (float)camadas);
            monte_quad(CHAVE_MONTE + i, &q, giro);
        }
        return;
    }
    {
        /* GIRAR: a pilha inteira gira em volta do centro da mesa (o monte
           fica nele), pelo menor caminho, ate a direcao de quem abre a mao
           nova; no fim e o proprio monte dele */
        float tg = t - ANIMA_EMBARALHAR_CORTAR - ANIMA_EMBARALHAR_CASCATA - ANIMA_EMBARALHAR_BATER;
        float e = anima_entra_e_sai(tg / ANIMA_EMBARALHAR_GIRAR);
        float para = layout_angulo_do_assento(m->abreNovo);
        float giroPilha = anima_mistura_angulo(angulo, para, e) - angulo;
        Quad final[MONTE_CAMADAS_MAX];
        quads_do_monte(m->abreNovo, m->sementeNova, final);
        for (int i = 0; i < camadas; i++) {
            Quad q = pilha[i];
            if (e >= 1.0f) q = final[i];
            else
                for (int k = 0; k < 4; k++) q.c[k] = layout_local_para_mundo(giroPilha, q.c[k]);
            if (i == 0) monte_sombra(&q, 0.32f, giro);   /* a sombra gira junto */
            monte_quad(CHAVE_MONTE + i, &q, giro);
        }
    }
}

static void desenhar_monte(const MesaTela *m, float giro) {
    Quad monte[MONTE_CAMADAS_MAX];
    int camadas = m->qtdMonte > MONTE_CAMADAS_MAX ? MONTE_CAMADAS_MAX : m->qtdMonte;
    int meio = CARTAS_MESA_MEIO_DO_MONTE(camadas);
    if (camadas <= 0) return;
    if (m->embaralhar >= 0.0f) { desenhar_embaralhar(m, giro); return; }
    quads_do_monte(m->abre, m->semente, monte);
    monte_sombra(&monte[0], 0.32f, giro);
    for (int i = 0; i < camadas; i++) {
        /* a vira entrando no meio do monte fica entre as metades */
        if (i == meio && m->soltaNoMonte > 0 && !coleta) desenhar_solta(&m->soltas[m->soltaNoMonte - 1], giro);
        monte_quad(CHAVE_MONTE + i, &monte[i], giro);
    }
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

void cartas_mesa_contorno_vira(float giro, int abre, int camadas, float escala, Vector2 saida[4]) {
    Quad v = quad_da_vira(abre, camadas, escala);
    contorno_de(&v, giro, saida);
}

void cartas_mesa_contorno_monte(float giro, int abre, unsigned semente, int camadas, Vector2 saida[4]) {
    Quad monte[MONTE_CAMADAS_MAX];
    Rectangle r;
    if (camadas > MONTE_CAMADAS_MAX) camadas = MONTE_CAMADAS_MAX;
    quads_do_monte(abre, semente, monte);
    /* retangulo de todas as camadas, inclusive as que saem do bloco */
    r = area_de_quads(monte, camadas, giro);
    saida[0] = (Vector2){ r.x, r.y };
    saida[1] = (Vector2){ r.x + r.width, r.y };
    saida[2] = (Vector2){ r.x + r.width, r.y + r.height };
    saida[3] = (Vector2){ r.x, r.y + r.height };
}

/* ------------------------------------------------------------ poses */

/* Centro e giro (em volta de Y) de um quadrilatero deitado: o giro sai da
   direcao da largura (c0 -> c1), no sentido de layout_local_para_mundo. */
static void pose_de(const Quad *q, Vector3 *centro, float *graus) {
    Vector3 c = { 0 };
    for (int i = 0; i < 4; i++) {
        c.x += q->c[i].x * 0.25f; c.y += q->c[i].y * 0.25f; c.z += q->c[i].z * 0.25f;
    }
    *centro = c;
    *graus = atan2f(-(q->c[1].z - q->c[0].z), q->c[1].x - q->c[0].x) * RAD2DEG;
}

void cartas_mesa_pose_leque(int assento, int indice, int qtd, unsigned semente, Vector3 *centro, float *graus) {
    Quad cartas[3];
    int n = quads_do_leque(assento, qtd, semente, cartas);
    if (indice < 0) indice = 0;
    if (indice >= n) indice = n - 1;
    pose_de(&cartas[indice], centro, graus);
}

void cartas_mesa_pose_monte(int abre, unsigned semente, int camadas, Vector3 *centro, float *graus) {
    Quad monte[MONTE_CAMADAS_MAX];
    if (camadas < 1) camadas = 1;
    if (camadas > MONTE_CAMADAS_MAX) camadas = MONTE_CAMADAS_MAX;
    quads_do_monte(abre, semente, monte);
    pose_de(&monte[camadas - 1], centro, graus);
}

static Quad quad_jogada(int assento, float pouso);

void cartas_mesa_pose_jogada(int assento, float pouso, Vector3 *centro, float *graus) {
    Quad q = quad_jogada(assento, pouso);
    pose_de(&q, centro, graus);
}

void cartas_mesa_pose_vira(int abre, int camadas, Vector3 *centro, float *graus) {
    Quad v = quad_da_vira(abre, camadas, 1.0f);
    pose_de(&v, centro, graus);
}

int cartas_mesa_camadas_do_monte(int cartas) {
    /* A altura acompanha as cartas: uma camada a cada MONTE_CARTAS_POR_CAMADA
       (27 cartas = MONTE_CAMADAS, o monte da mao; 40 = 13). */
    int c = (int)((float)cartas / MONTE_CARTAS_POR_CAMADA + 0.5f);
    if (cartas <= 0) return 0;
    return c < 1 ? 1 : (c > MONTE_CAMADAS_MAX ? MONTE_CAMADAS_MAX : c);
}

/* Quadrilatero de uma carta solta: largura girada 'virada' graus em volta
   do comprimento (levanta um lado), depois o giro em Y e o centro. Com a
   face para cima (virada > 90) os cantos trocam de lado: a face sai
   desespelhada. */
static Quad quad_solto(const CartaSolta *s, int *face) {
    const float hl = CARTA_MUNDO_LARGURA * 0.5f * s->escala, ha = CARTA_MUNDO_ALTURA * 0.5f * s->escala;
    const float cx[4] = { -hl, hl, hl, -hl }, cz[4] = { -ha, -ha, ha, ha };
    float v = s->virada * DEG2RAD;
    /* Virada de verdade (em volta do comprimento): no meio a carta fica em
       pe. Virada BAIXA (voltando ao monte): a largura estreita e troca de
       lado e a carta so inclina um pouco, rente ao tampo. */
    float alto = s->viradaBaixa ? ANIMA_VIRADA_BAIXA : 1.0f;
    float sobe = hl * fabsf(sinf(v)) * alto;   /* a borda de baixo nao entra na mesa */
    Quad q;
    for (int i = 0; i < 4; i++) {
        Vector3 l = layout_local_para_mundo(s->graus, (Vector3){ cx[i] * cosf(v), 0.0f, cz[i] });
        q.c[i] = (Vector3){ s->centro.x + l.x, s->centro.y + sobe + cx[i] * sinf(v) * alto, s->centro.z + l.z };
    }
    *face = s->virada > 90.0f;
    if (*face) {
        Vector3 t = q.c[0]; q.c[0] = q.c[1]; q.c[1] = t;
        t = q.c[2]; q.c[2] = q.c[3]; q.c[3] = t;
    }
    return q;
}

/* Uma solta com a sombra no tampo (mais clara quanto mais alta). */
static void desenhar_solta(const CartaSolta *s, float giro) {
    CartaSolta chao = *s;
    int face, f2;
    Quad q = quad_solto(s, &face), sombra;
    float alto = s->centro.y;
    chao.centro.y = 0.0f;
    chao.virada = 0.0f;
    sombra = quad_solto(&chao, &f2);
    sombra_de_contato(&sombra, 0.24f * fmaxf(0.0f, 1.0f - alto / 0.12f), giro);
    desenhar_quad(face ? celula_da_carta(s->carta) : CELULA_VERSO, &q, giro, WHITE);
}

void cartas_mesa_cantos_da_solta(const CartaSolta *s, Vector3 saida[4]) {
    int face;
    Quad q = quad_solto(s, &face);
    for (int i = 0; i < 4; i++) saida[i] = q.c[i];
}

/* As soltas por cima de tudo o que esta deitado, da mais longe para a mais
   perto, cada uma com a sombra no tampo (mais clara quanto mais alta). A
   que entra no meio do monte ja foi desenhada la. */
/* As soltas de um grupo (por baixo da vira ou nao), do fundo para a frente. */
static void desenhar_soltas(const MesaTela *m, float giro, int porBaixoDaVira) {
    int n = m->qtdSoltas > 32 ? 32 : m->qtdSoltas, ordem[32];
    float prof[32];
    for (int i = 0; i < n; i++) {
        ordem[i] = i;
        layout_projetar(m->soltas[i].centro, giro, &prof[i]);
    }
    for (int a = 0; a < n; a++)
        for (int b = a + 1; b < n; b++)
            if (prof[ordem[b]] > prof[ordem[a]]) { int t = ordem[a]; ordem[a] = ordem[b]; ordem[b] = t; }
    for (int k = 0; k < n; k++)
        if (ordem[k] != m->soltaNoMonte - 1 && (m->soltas[ordem[k]].porBaixoDaVira != 0) == (porBaixoDaVira != 0))
            desenhar_solta(&m->soltas[ordem[k]], giro);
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

/* Deitada no lugar do assento, orientada para quem jogou, com o angulo do
   pouso. Na batidinha a carta encolhe de leve e volta (a mola), como se
   assentasse no tampo. */
static Quad quad_jogada_ex(int assento, float pouso, float desdePouso) {
    float k = mola_do_pouso(desdePouso);
    return quad_deitado(layout_angulo_do_assento(assento), SLOT_CARTA_JOGADA, pouso,
                        JOGADA_ALTURA, CARTA_PADRAO * (1.0f - 0.06f * k));
}

static Quad quad_jogada(int assento, float pouso) {
    return quad_jogada_ex(assento, pouso, -1.0f);
}

/* ---------------------------------------------------------- voo da carta */

/* A carta no espaco: centro, eixos da largura (X) e do topo da face (T,
   do pe para a cabeca da carta) e meias medidas. A face fica do lado de
   X x T. */
static struct {
    Carta carta;
    Vector3 c0, c1, x0, x1, t0, t1;
    float l0, l1, a0, a1;   /* meia largura e meia altura, no comeco e no fim */
} voo;

/* Profundidade em que a carta da mao e posta em 3D: perto do olho, acima
   do tampo em todo o caminho. Qualquer valor da a mesma imagem no comeco
   (a carta de frente para a camera projeta um retangulo). */
#define VOO_PROFUNDIDADE 0.55f

void cartas_mesa_voo_iniciar(Carta carta, Rectangle naMao, float giro, int assento, float pouso) {
    Vector3 olho, frente, direita, cima;
    float k = layout_mundo_por_pixel(VOO_PROFUNDIDADE);
    Quad fim = quad_jogada(assento, pouso);

    layout_eixos_da_camera(giro, &olho, &frente, &direita, &cima);
    voo.carta = carta;
    /* comeco: em pe, de frente para a camera, no retangulo da mao */
    voo.c0 = layout_desprojetar((Vector2){ naMao.x + naMao.width * 0.5f, naMao.y + naMao.height * 0.5f },
                                VOO_PROFUNDIDADE, giro);
    voo.x0 = direita;
    voo.t0 = cima;
    voo.l0 = naMao.width * 0.5f * k;
    voo.a0 = naMao.height * 0.5f * k;
    /* fim: a carta pousada, tirada dos cantos (c0 e c1 = borda do topo) */
    voo.c1 = Vector3Scale(Vector3Add(Vector3Add(fim.c[0], fim.c[1]), Vector3Add(fim.c[2], fim.c[3])), 0.25f);
    voo.x1 = Vector3Normalize(Vector3Subtract(fim.c[1], fim.c[0]));
    voo.t1 = Vector3Normalize(Vector3Subtract(fim.c[0], fim.c[3]));
    voo.l1 = Vector3Distance(fim.c[0], fim.c[1]) * 0.5f;
    voo.a1 = Vector3Distance(fim.c[0], fim.c[3]) * 0.5f;
}

void cartas_mesa_voo_cantos(float u, Vector3 saida[4]) {
    float anda = anima_freia(u);   /* sai rapido, chega freando */
    float deita = anima_suave(anima_trecho(u, ANIMA_VOO_DEITA_INICIO, 1.0f - ANIMA_VOO_DEITA_INICIO));
    Vector3 x = Vector3Normalize(Vector3Lerp(voo.x0, voo.x1, deita));
    Vector3 t = Vector3Normalize(Vector3Lerp(voo.t0, voo.t1, deita));
    Vector3 c = Vector3Lerp(voo.c0, voo.c1, anda);
    float l = anima_mistura(voo.l0, voo.l1, anda), a = anima_mistura(voo.a0, voo.a1, anda);
    /* Os dois eixos de novo em angulo reto (a mistura entorta um pouco). */
    t = Vector3Normalize(Vector3Subtract(t, Vector3Scale(x, Vector3DotProduct(x, t))));
    c.y += ANIMA_VOO_ARCO * sinf(PI * anima_prender(u));
    /* Enquanto ainda esta inclinada, o pe da carta nao entra no tampo: o
       centro fica pelo menos na altura do pe (no fim, t e horizontal e isto
       nao muda nada: a pose final e a exata). */
    c.y = fmaxf(c.y, fabsf(t.y) * a + JOGADA_ALTURA);
    if (u >= 1.0f) c = voo.c1;
    {
        Vector3 lx = Vector3Scale(x, l), at = Vector3Scale(t, a);
        saida[0] = Vector3Add(Vector3Subtract(c, lx), at);
        saida[1] = Vector3Add(Vector3Add(c, lx), at);
        saida[2] = Vector3Subtract(Vector3Add(c, lx), at);
        saida[3] = Vector3Subtract(Vector3Subtract(c, lx), at);
    }
}

void cartas_mesa_voo_desenhar(float u, float giro) {
    Quad q, chao;
    cartas_mesa_voo_cantos(u, q.c);
    chao = q;
    for (int i = 0; i < 4; i++) chao.c[i].y = 0.0f;
    rlDisableBackfaceCulling();
    /* a sombra aparece conforme a carta chega perto do tampo */
    sombra_de_contato(&chao, 0.26f * anima_suave(anima_trecho(u, 0.4f, 0.6f)), giro);
    desenhar_quad(celula_da_carta(voo.carta), &q, giro, WHITE);
    rlDrawRenderBatchActive();
    rlEnableBackfaceCulling();
}

/* ------------------------------------------------------ mao de quem joga */

void cartas_mesa_pose_mesa(int assento, int indice, int qtd, unsigned semente, PoseCarta *p) {
    Quad cartas[3], q;
    int n = quads_do_leque(assento, qtd, semente, cartas);
    if (indice < 0) indice = 0;
    if (indice >= n) indice = n - 1;
    q = cartas[indice];
    p->centro = Vector3Scale(Vector3Add(Vector3Add(q.c[0], q.c[1]), Vector3Add(q.c[2], q.c[3])), 0.25f);
    /* De costas: a face olha para o tampo. O topo da face fica do lado do
       dono (c0-c1 e a borda de longe, a ponta do leque): ao virar a carta
       por cima da borda de perto, a face chega em pe e de cabeca para
       cima. A largura sai de x = t * (-Y). */
    p->t = Vector3Normalize(Vector3Subtract(q.c[3], q.c[0]));
    p->x = Vector3CrossProduct(p->t, (Vector3){ 0.0f, -1.0f, 0.0f });
    p->l = Vector3Distance(q.c[0], q.c[1]) * 0.5f;
    p->a = Vector3Distance(q.c[0], q.c[3]) * 0.5f;
}

void cartas_mesa_pose_mao(Rectangle naMao, float giro, PoseCarta *p) {
    Vector3 olho, frente, direita, cima;
    float k = layout_mundo_por_pixel(VOO_PROFUNDIDADE);
    layout_eixos_da_camera(giro, &olho, &frente, &direita, &cima);
    p->centro = layout_desprojetar((Vector2){ naMao.x + naMao.width * 0.5f, naMao.y + naMao.height * 0.5f },
                                   VOO_PROFUNDIDADE, giro);
    p->x = direita;
    p->t = cima;
    p->l = naMao.width * 0.5f * k;
    p->a = naMao.height * 0.5f * k;
}

void cartas_mesa_cantos_da_pose(const PoseCarta *p, Vector3 saida[4]) {
    Vector3 lx = Vector3Scale(p->x, p->l), at = Vector3Scale(p->t, p->a);
    saida[0] = Vector3Add(Vector3Subtract(p->centro, lx), at);
    saida[1] = Vector3Add(Vector3Add(p->centro, lx), at);
    saida[2] = Vector3Subtract(Vector3Add(p->centro, lx), at);
    saida[3] = Vector3Subtract(Vector3Subtract(p->centro, lx), at);
}

/* Giro de v em volta do eixo unitario k (regra da mao direita). */
static Vector3 girar_em_volta(Vector3 v, Vector3 k, float graus) {
    float a = graus * DEG2RAD, c = cosf(a), s = sinf(a);
    return Vector3Add(Vector3Add(Vector3Scale(v, c), Vector3Scale(Vector3CrossProduct(k, v), s)),
                      Vector3Scale(k, Vector3DotProduct(k, v) * (1.0f - c)));
}

/* Chega passando um pouco do ponto e volta (assentamento leve): acelera e
   freia ate 103% em 80% do tempo e assenta no resto. Sem quique: so uma
   volta, e devagar. */
static float assentando(float v) {
    const float A = ANIMA_MAO_ASSENTA;
    v = anima_prender(v);
    if (v < 0.8f) return (1.0f + A) * anima_entra_e_sai(v / 0.8f);
    return (1.0f + A) - A * anima_suave((v - 0.8f) / 0.2f);
}

/* Retangulo na tela que envolve os 4 cantos projetados. */
static Rectangle caixa_na_tela(const Vector3 c[4], float giro) {
    float x0 = 1e9f, x1 = -1e9f, y0 = 1e9f, y1 = -1e9f;
    for (int i = 0; i < 4; i++) {
        Vector2 p = layout_projetar(c[i], giro, NULL);
        x0 = fminf(x0, p.x); x1 = fmaxf(x1, p.x);
        y0 = fminf(y0, p.y); y1 = fmaxf(y1, p.y);
    }
    return (Rectangle){ x0, y0, x1 - x0, y1 - y0 };
}

Rectangle cartas_mesa_caixa_na_tela(const Vector3 cantos[4], float giro) { return caixa_na_tela(cantos, giro); }

/* Ponto do tampo (altura y) que aparece no ponto 'tela': o raio do olho
   por esse pixel, cortado no plano. */
static Vector3 tampo_na_tela(Vector2 tela, float y, float giro) {
    Vector3 a = layout_desprojetar(tela, 0.5f, giro), b = layout_desprojetar(tela, 1.0f, giro);
    float k = (y - a.y) / (b.y - a.y);
    return Vector3Lerp(a, b, k);
}

void cartas_mesa_pose_fileira(Rectangle naMao, float giro, PoseCarta *p) {
    Vector3 olho, frente, direita, cima, c[4];
    Vector2 alvo = { naMao.x + naMao.width * 0.5f, naMao.y + naMao.height * 0.6f };
    float escala = CARTA_PADRAO;
    layout_eixos_da_camera(giro, &olho, &frente, &direita, &cima);
    /* De costas, como no leque: o topo da face para o lado do dono (na
       direcao da camera, no chao) e a largura na horizontal da tela. Assim
       o giro ate a mao e so em volta da largura, pelo caminho curto. */
    p->t = Vector3Normalize((Vector3){ -frente.x, 0.0f, -frente.z });
    p->x = Vector3CrossProduct(p->t, (Vector3){ 0.0f, -1.0f, 0.0f });
    /* Acha o tamanho e o lugar juntos (poucas voltas bastam): a largura na
       tela igual a da carta na mao, centrada embaixo dela, com a borda de
       baixo na borda de baixo da mao. */
    for (int volta = 0; volta < 8; volta++) {
        Rectangle caixa;
        p->centro = tampo_na_tela(alvo, JOGADA_ALTURA, giro);
        p->l = CARTA_MUNDO_LARGURA * 0.5f * escala;
        p->a = CARTA_MUNDO_ALTURA * 0.5f * escala;
        cartas_mesa_cantos_da_pose(p, c);
        caixa = caixa_na_tela(c, giro);
        escala *= naMao.width / caixa.width;
        alvo.x += (naMao.x + naMao.width * 0.5f) - (caixa.x + caixa.width * 0.5f);
        alvo.y += (naMao.y + naMao.height) - (caixa.y + caixa.height);
    }
    /* A ultima volta mudou a escala depois de medir: mede de novo com ela
       e encolhe um fio se a largura passou (a regra e "nunca maior"). */
    for (int volta = 0; volta < 3; volta++) {
        Rectangle caixa;
        p->l = CARTA_MUNDO_LARGURA * 0.5f * escala;
        p->a = CARTA_MUNDO_ALTURA * 0.5f * escala;
        cartas_mesa_cantos_da_pose(p, c);
        caixa = caixa_na_tela(c, giro);
        if (caixa.width <= naMao.width) break;
        escala *= naMao.width / caixa.width;
    }
}

/* Encolhe os cantos em volta do meio ate a carta caber (largura e altura)
   no retangulo final dela na mao. Quem esta dentro nao muda. */
static void caber_na_mao(Vector3 c[4], Rectangle naMao, float giro) {
    for (int volta = 0; volta < 4; volta++) {
        Rectangle caixa = caixa_na_tela(c, giro);
        float f = fminf(naMao.width / caixa.width, naMao.height / caixa.height);
        Vector3 meio = Vector3Scale(Vector3Add(Vector3Add(c[0], c[1]), Vector3Add(c[2], c[3])), 0.25f);
        if (f >= 1.0f) return;
        f *= 0.999f;   /* a perspectiva nao e linear: mira um fio abaixo */
        for (int i = 0; i < 4; i++) c[i] = Vector3Add(meio, Vector3Scale(Vector3Subtract(c[i], meio), f));
    }
}

void cartas_mesa_levantar_mao(const PoseCarta *mesa, const PoseCarta *fileira, const PoseCarta *mao,
                              float arrasta, float vira, Rectangle naMao, float giro, Vector3 saida[4]) {
    PoseCarta p;
    arrasta = anima_prender(arrasta);
    vira = anima_prender(vira);
    /* Pontas exatas: o leque, a fileira e a mao. */
    if (arrasta <= 0.0f) { cartas_mesa_cantos_da_pose(mesa, saida); return; }
    if (vira >= 1.0f) { cartas_mesa_cantos_da_pose(mao, saida); return; }
    if (vira <= 0.0f) {
        /* ARRASTAR: deitada e de costas, desliza no tampo do leque ate a
           fileira, girando no proprio plano (o desalinho se desfaz) e
           encolhendo ate o tamanho da carta na mao. Parte do encolher e a
           perspectiva (a fileira fica mais longe do olho que o leque). */
        float k = anima_entra_e_sai(arrasta);
        float g0 = atan2f(mesa->t.x, mesa->t.z) * RAD2DEG, g1 = atan2f(fileira->t.x, fileira->t.z) * RAD2DEG;
        float g = anima_mistura_angulo(g0, g1, k) * DEG2RAD;
        if (arrasta >= 1.0f) { cartas_mesa_cantos_da_pose(fileira, saida); return; }
        p.centro = Vector3Lerp(mesa->centro, fileira->centro, k);
        p.t = (Vector3){ sinf(g), 0.0f, cosf(g) };
        p.x = Vector3CrossProduct(p.t, (Vector3){ 0.0f, -1.0f, 0.0f });
        p.l = anima_mistura(mesa->l, fileira->l, k);
        p.a = anima_mistura(mesa->a, fileira->a, k);
        cartas_mesa_cantos_da_pose(&p, saida);
        return;
    }
    {
        /* VIRAR: gira em volta da propria largura (horizontal na tela) pelo
           caminho curto, ~120 graus: a borda de perto (o topo da face)
           levanta, o verso encurta, a carta fica de perfil e a face abre.
           A borda de longe (o pe da face) e o apoio: sai do tampo e sobe ate
           o pe da carta na mao. Sai e chega devagar, passando um pouco do
           ponto e assentando. */
        float giroFeito = assentando(vira), anda = assentando(vira), cresce = anima_entra_e_sai(vira);
        float total = atan2f(Vector3DotProduct(Vector3CrossProduct(fileira->t, mao->t), mao->x),
                             Vector3DotProduct(fileira->t, mao->t)) * RAD2DEG;
        Vector3 pe0 = Vector3Subtract(fileira->centro, Vector3Scale(fileira->t, fileira->a));
        Vector3 pe1 = Vector3Subtract(mao->centro, Vector3Scale(mao->t, mao->a));
        p.x = mao->x;
        p.t = girar_em_volta(fileira->t, mao->x, total * giroFeito);
        p.l = anima_mistura(fileira->l, mao->l, cresce);
        p.a = anima_mistura(fileira->a, mao->a, cresce);
        p.centro = Vector3Add(Vector3Lerp(pe0, pe1, anda), Vector3Scale(p.t, p.a));
        cartas_mesa_cantos_da_pose(&p, saida);
        {   /* nenhum canto entra no tampo */
            float baixo = 1e9f;
            for (int i = 0; i < 4; i++) baixo = fminf(baixo, saida[i].y);
            if (baixo < JOGADA_ALTURA)
                for (int i = 0; i < 4; i++) saida[i].y += JOGADA_ALTURA - baixo;
        }
        /* A regra: em nenhum quadro maior que o retangulo final na mao. */
        caber_na_mao(saida, naMao, giro);
    }
}

void cartas_mesa_baixar_mao(const PoseCarta *mesa, const PoseCarta *mao, float u, float inclina,
                            Vector3 desvioFechado, Vector3 saida[4]) {
    PoseCarta p;
    Vector3 xa, ta, xb, tb, tmao, s0, e0, k, n;
    float total, r, q, abre;
    u = anima_prender(u);
    /* Pontas exatas: a pose de onde sai (a mao) e a pose aonde chega. */
    if (u >= 1.0f) { cartas_mesa_cantos_da_pose(mesa, saida); return; }
    if (u <= 0.0f) { cartas_mesa_cantos_da_pose(mao, saida); return; }

    /* Quanto a carta gira em volta da propria largura: de frente na mao ate
       de costas no tampo, pelo caminho longo, por cima da borda de perto
       (~240 graus): a carta inclina para a frente e deita. */
    tmao = Vector3Subtract(mao->t, Vector3Scale(mesa->x, Vector3DotProduct(mao->t, mesa->x)));
    total = atan2f(Vector3DotProduct(Vector3CrossProduct(mesa->t, tmao), mesa->x),
                   Vector3DotProduct(mesa->t, tmao)) * RAD2DEG;
    if (total < 0.0f) total += 360.0f;

    /* r = fracao do giro, q = fracao do caminho (0 na MESA, 1 na MAO),
       abre = quanto as cartas ainda estao abertas nos lugares da mao.
       Inclina para a frente, desce em curva e, ja deitada, desliza os
       ultimos centimetros no tampo ate parar. */
    {
        float deita = 1.0f - ANIMA_MAO_DESLIZA;
        float v = anima_entra_e_sai(u / deita);
        r = 1.0f - v;
        q = (u < deita) ? 1.0f - 0.96f * v : 0.04f * (1.0f - anima_freia((u - deita) / ANIMA_MAO_DESLIZA));
        abre = 1.0f - anima_suave(anima_trecho(u, 0.0f, ANIMA_MAO_ABRE));
    }

    /* Duas aproximacoes que se encontram: a pose da mesa girada ate r e a
       pose da mao "desgirada" do que falta. Elas so diferem pelo giro em pe
       (leque aberto e desalinhado), que se faz aos poucos. */
    xa = mesa->x;
    ta = girar_em_volta(mesa->t, mesa->x, total * r);
    xb = mao->x;
    tb = girar_em_volta(mao->t, mao->x, total * (r - 1.0f));
    p.x = Vector3Normalize(Vector3Lerp(xa, xb, r));
    p.t = Vector3Normalize(Vector3Lerp(ta, tb, r));
    p.t = Vector3Normalize(Vector3Subtract(p.t, Vector3Scale(p.x, Vector3DotProduct(p.x, p.t))));
    /* Inclinacao lateral da carta (sorteada), que zera nas duas pontas. */
    n = Vector3CrossProduct(p.x, p.t);
    p.x = girar_em_volta(p.x, n, inclina * sinf(PI * u));
    p.t = girar_em_volta(p.t, n, inclina * sinf(PI * u));
    p.l = anima_mistura(mesa->l, mao->l, q);
    p.a = anima_mistura(mesa->a, mao->a, q);

    /* O caminho da borda de perto (o topo da face): uma curva que desce e
       chega rente ao tampo (desliza). Ate se fecharem, as cartas vao
       juntas. */
    s0 = Vector3Add(mesa->centro, Vector3Scale(mesa->t, mesa->a));
    e0 = Vector3Add(Vector3Add(mao->centro, Vector3Scale(mao->t, mao->a)), Vector3Scale(desvioFechado, 1.0f - abre));
    k = (Vector3){ (s0.x + e0.x) * 0.5f, s0.y, (s0.z + e0.z) * 0.5f };
    {
        float a = (1.0f - q) * (1.0f - q), b = 2.0f * q * (1.0f - q), c = q * q;
        Vector3 ancora = Vector3Add(Vector3Add(Vector3Scale(s0, a), Vector3Scale(k, b)), Vector3Scale(e0, c));
        p.centro = Vector3Subtract(ancora, Vector3Scale(p.t, p.a));
    }
    cartas_mesa_cantos_da_pose(&p, saida);
    {   /* no caminho, nenhum canto entra no tampo */
        float baixo = 1e9f;
        for (int i = 0; i < 4; i++) baixo = fminf(baixo, saida[i].y);
        if (baixo < JOGADA_ALTURA)
            for (int i = 0; i < 4; i++) saida[i].y += JOGADA_ALTURA - baixo;
    }
}

void cartas_mesa_desenhar_carta(Carta carta, int mostrar, const Vector3 cantos[4], float giro, float sombra) {
    Quad q;
    Vector3 olho, frente, direita, cima, n, meio = { 0 };
    int face;
    for (int i = 0; i < 4; i++) {
        q.c[i] = cantos[i];
        meio = Vector3Add(meio, Vector3Scale(cantos[i], 0.25f));
    }
    layout_eixos_da_camera(giro, &olho, &frente, &direita, &cima);
    n = Vector3CrossProduct(Vector3Subtract(cantos[1], cantos[0]), Vector3Subtract(cantos[0], cantos[3]));
    face = Vector3DotProduct(n, Vector3Subtract(olho, meio)) > 0.0f;
    rlDisableBackfaceCulling();
    if (sombra > 0.0f) {
        /* a mesma sombra deslocada da carta 2D (desenho_carta_face_ex) */
        Vector2 p[4];
        float larg;
        for (int i = 0; i < 4; i++) p[i] = layout_projetar(cantos[i], giro, NULL);
        larg = Vector2Distance(p[0], p[1]);
        for (int i = 0; i < 4; i++) { p[i].x += larg * 0.03f; p[i].y += larg * 0.04f; }
        DrawTriangle(p[0], p[3], p[2], Fade(BLACK, 0.35f * sombra));
        DrawTriangle(p[0], p[2], p[1], Fade(BLACK, 0.35f * sombra));
    }
    desenhar_quad(face && mostrar ? celula_da_carta(carta) : CELULA_VERSO, &q, giro, WHITE);
    rlDrawRenderBatchActive();
    rlEnableBackfaceCulling();
}

float cartas_mesa_pouso_padrao(Carta carta, int assento) {
    /* -7 a +7 graus, sempre o mesmo para a mesma carta no mesmo lugar */
    int h = (int)carta.naipe * 7 + (int)carta.valor * 13 + assento * 29;
    return (float)(h % 15) - JOGADA_POUSO_MAX;
}

void cartas_mesa_contorno_jogada(int assento, float pouso, float giro, Vector2 saida[4]) {
    Quad q = quad_jogada(assento, pouso);
    contorno_de(&q, giro, saida);
}

/* Os mesmos quadrilateros no mundo (o gabarito desenha o tampo visto de
   cima com eles). */
void cartas_mesa_jogada_no_mundo(int assento, float pouso, Vector3 saida[4]) {
    Quad q = quad_jogada(assento, pouso);
    for (int i = 0; i < 4; i++) saida[i] = q.c[i];
}

int cartas_mesa_leque_no_mundo(int assento, int quantidade, unsigned semente, Vector3 saida[3][4]) {
    Quad cartas[3];
    int n = quads_do_leque(assento, quantidade, semente, cartas);
    for (int k = 0; k < n; k++)
        for (int i = 0; i < 4; i++) saida[k][i] = cartas[k].c[i];
    return n;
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

static void desenhar_jogada(const MesaTela *m, int i, float giro, float k) {
    const CartaJogadaTela *j = &m->jogadas[i];
    Quad q = quad_jogada_ex(j->assento, j->pouso, j->desdePouso);
    Color tinta = WHITE;

    if (j->realce == REALCE_APAGADA) {
        /* Escurece pela cor dos vertices: a carta continua legivel. */
        unsigned char v = (unsigned char)(255 - 120 * k);
        tinta = (Color){ v, v, v, 255 };
    }
    desenhar_quad(celula_da_carta(j->carta), &q, giro, tinta);
    if (j->realce == REALCE_DESTAQUE) {
        /* Moldura dourada com a MESMA folga em pixels dos 4 lados. Medida no
           mundo (uma porcentagem da carta), a perspectiva aumentava a folga
           do lado de perto e a moldura parecia torta. Aqui cada lado da
           carta projetada e empurrado para fora pela folga, e os cantos sao
           o encontro dos lados vizinhos: mesma orientacao da carta. */
        const float folga = 9.0f;
        Vector2 c[4], m[4], centro = { 0.0f, 0.0f };
        contorno_de(&q, giro, c);
        for (int i = 0; i < 4; i++) { centro.x += c[i].x * 0.25f; centro.y += c[i].y * 0.25f; }
        for (int i = 0; i < 4; i++) {
            /* canto i = encontro do lado (i-1, i) com o lado (i, i+1), ambos deslocados */
            Vector2 a0 = c[(i + 3) % 4], a1 = c[i], b0 = c[i], b1 = c[(i + 1) % 4];
            Vector2 da = Vector2Normalize(Vector2Subtract(a1, a0)), db = Vector2Normalize(Vector2Subtract(b1, b0));
            Vector2 na = { -da.y, da.x }, nb = { -db.y, db.x };
            Vector2 meioA = Vector2Scale(Vector2Add(a0, a1), 0.5f), meioB = Vector2Scale(Vector2Add(b0, b1), 0.5f);
            float cruz;
            /* normal apontando para fora (para longe do centro) */
            if (Vector2DotProduct(na, Vector2Subtract(meioA, centro)) < 0.0f) na = Vector2Negate(na);
            if (Vector2DotProduct(nb, Vector2Subtract(meioB, centro)) < 0.0f) nb = Vector2Negate(nb);
            a0 = Vector2Add(a0, Vector2Scale(na, folga));
            b0 = Vector2Add(b0, Vector2Scale(nb, folga));
            /* interseccao das retas a0 + t*da e b0 + u*db */
            cruz = da.x * db.y - da.y * db.x;
            if (fabsf(cruz) < 1e-5f) { m[i] = Vector2Add(c[i], Vector2Scale(na, folga)); continue; }
            {
                Vector2 d = Vector2Subtract(b0, a0);
                float t = (d.x * db.y - d.y * db.x) / cruz;
                m[i] = Vector2Add(a0, Vector2Scale(da, t));
            }
        }
        for (int i = 0; i < 4; i++) DrawLineEx(m[i], m[(i + 1) % 4], 4.0f, Fade(TEMA_COR_MOLDURA, k));
        for (int i = 0; i < 4; i++) DrawCircleV(m[i], 2.0f, Fade(TEMA_COR_MOLDURA, k));   /* cantos sem falha */
    }
}

/* ------------------------------------------------------------------- mesa */

void cartas_mesa_desenhar(const MesaTela *m, float giro) {
    /* CAMADA (b) da mesa: tudo o que esta deitado no tampo (leques, monte,
       vira, sombras, aneis de pouso, brilho e jogadas). Os objetos em pe
       vem DEPOIS (objetos_mesa_desenhar): um objeto pode cobrir uma carta
       deitada atras dele, nunca o contrario. Deitadas e sem se cobrir
       (conferencia), a ordem entre as cartas nao importa. */
    int n = m->qtdJogadas > 16 ? 16 : m->qtdJogadas;
    float k = m->intensidadeRealce < 0.0f ? 0.0f : (m->intensidadeRealce > 1.0f ? 1.0f : m->intensidadeRealce);
    Quad vira = quad_da_vira(m->abre, m->qtdMonte, m->viraEscala > 0.0f ? m->viraEscala : 1.0f);

    /* Metade dos quadrilateros sai "ao contrario" na projecao: sem descarte,
       todos aparecem (o lote e esvaziado antes de religar). */
    rlDisableBackfaceCulling();
    /* Leques de todos menos quem ve (a mao dele e 2D); visto -1 (camera
       girando) = os 4 na mesa. Deitados e longe uns dos outros, nao se
       cobrem: a ordem entre eles nao importa. */
    for (int s = 0; s < 4; s++) {
        if (s != m->visto) desenhar_leque(s, m->qtdCartas[s], m->lequeTotal[s], m->semente, giro, 1.0f);
    }

    desenhar_monte(m, giro);
    /* as que entram no monte por baixo da vira (fim de rodada) */
    if (m->qtdSoltas > 0) desenhar_soltas(m, giro, 1);
    for (int i = 0; i < n; i++) {
        Quad q = quad_jogada(m->jogadas[i].assento, m->jogadas[i].pouso);
        sombra_de_contato(&q, 0.26f, giro);
    }
    for (int i = 0; i < n; i++) desenhar_anel_pouso(m->jogadas[i].assento, m->jogadas[i].desdePouso, giro);
    if (m->temVira) {
        /* sombra curta da vira sobre o monte: ela parece solta em cima */
        mancha_suave(&vira, 0.02f, 0.98f, 0.04f, 1.0f, 0.05f, Fade(BLACK, 0.28f), giro);
        desenhar_brilho_vira(m, &vira, giro);
        desenhar_quad(celula_da_carta(m->vira), &vira, giro, WHITE);
    }
    for (int i = 0; i < n; i++) desenhar_jogada(m, i, giro, k);
    if (m->qtdSoltas > 0) desenhar_soltas(m, giro, 0);
    rlDrawRenderBatchActive();
    rlEnableBackfaceCulling();
    if (m->temVira) cartas_mesa_desenhar_rotulo_vira(giro, m->abre, m->semente, m->qtdMonte);
}

/* ---------------------------------------------------------- continuidade */

static void trocar_lados(Quad *q) {
    Vector3 t = q->c[0]; q->c[0] = q->c[1]; q->c[1] = t;
    t = q->c[2]; q->c[2] = q->c[3]; q->c[3] = t;
}


int cartas_mesa_objetos(const MesaTela *m, float giro, ObjetoMesa *saida, int maximo) {
    coleta = saida;
    coletaQtd = 0;
    coletaMax = maximo;
    for (int s = 0; s < 4; s++) {
        Quad cartas[3];
        int n;
        if (s == m->visto) continue;
        n = quads_do_leque(s, m->lequeTotal[s] > 0 ? m->lequeTotal[s] : m->qtdCartas[s], m->semente, cartas);
        if (n > m->qtdCartas[s]) n = m->qtdCartas[s];
        for (int i = 0; i < n; i++) coletar(CHAVE_LEQUE + s * 10 + i, &cartas[i]);
    }
    desenhar_monte(m, giro);
    /* Os cantos sempre na mesma ordem geometrica de uma carta solta SEM a
       troca de quando a face aparece (quad_solto troca a ordem depois de
       90 graus, para o desenho da face): as de face para cima (jogadas e
       vira) entram com a ordem trocada, como uma solta virada 180. */
    for (int i = 0; i < m->qtdJogadas && i < 16; i++) {
        Quad q = quad_jogada(m->jogadas[i].assento, m->jogadas[i].pouso);
        trocar_lados(&q);
        coletar(m->jogadas[i].carta.naipe * 10 + m->jogadas[i].carta.valor, &q);
    }
    if (m->temVira) {
        Quad v = quad_da_vira(m->abre, m->qtdMonte, 1.0f);
        trocar_lados(&v);
        coletar(m->vira.naipe * 10 + m->vira.valor, &v);
    }
    for (int i = 0; i < m->qtdSoltas; i++) {
        int face;
        Quad q = quad_solto(&m->soltas[i], &face);
        if (face) trocar_lados(&q);
        coletar(m->soltas[i].carta.naipe * 10 + m->soltas[i].carta.valor, &q);
    }
    coleta = NULL;
    return coletaQtd;
}
