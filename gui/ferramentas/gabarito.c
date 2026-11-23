/*
 * gabarito.c - gera o gabarito da arte em assets/gabarito/ (ferramenta, nao
 * entra no jogo). Compilar e rodar: make -C gui gabarito.
 *
 * Tudo sai da mesma geometria do jogo (layout_mesa.h, cartas_mesa.c,
 * objetos_mesa.c, fundo_mesa.c): mudou a camera, um slot ou um objeto,
 * roda de novo. As imagens sao desenhadas em texturas de desenho do
 * tamanho final e exportadas direto (sem captura de tela: o Retina nao
 * interfere).
 *
 *  tampo_molde.png            o tampo visto de cima, 2048 px, com as areas
 *  ambiente_molde.png         o que do ambiente fica a vista atras da mesa
 *  mesa_assentoN.png          a mesa vista do assento N, sem nada em cima
 *  mesa_assentoN_cartas.png   a mesma com leques, monte, vira, jogadas e objetos
 *  objeto_*.png               cada objeto sozinho, 1024 px de altura, a 29 graus
 */
#include <math.h>
#include <stdio.h>

#include "raylib.h"
#include "rlgl.h"
#include "layout_mesa.h"
#include "fundo_mesa.h"
#include "cartas_mesa.h"
#include "objetos_mesa.h"
#include "recursos.h"
#include "hud.h"

#define PASTA "../assets/gabarito/"
#define BORDA_RAIO 1.06f   /* o mesmo de fundo_mesa.c: o disco ocupa o quadrado */

static char caminho[512];

static const char *em_pasta(const char *nome) {
    snprintf(caminho, sizeof caminho, "%s" PASTA "%s", GetApplicationDirectory(), nome);
    return caminho;
}

/* A textura de desenho fica de cabeca para baixo no OpenGL: desvira antes
   de salvar. Com 'despremultiplicar', a cor dos pixels meio transparentes
   (o vidro do copo) volta ao tom certo: a mistura escureceu ela contra o
   fundo transparente. */
static void salvar(RenderTexture2D rt, const char *nome, int larguraFinal, int alturaFinal,
                   int despremultiplicar) {
    Image im = LoadImageFromTexture(rt.texture);
    ImageFlipVertical(&im);
    if (despremultiplicar) {
        Color *c = LoadImageColors(im);
        for (int i = 0; i < im.width * im.height; i++) {
            if (c[i].a > 0 && c[i].a < 255) {
                c[i].r = (unsigned char)fminf(255.0f, c[i].r * 255.0f / c[i].a);
                c[i].g = (unsigned char)fminf(255.0f, c[i].g * 255.0f / c[i].a);
                c[i].b = (unsigned char)fminf(255.0f, c[i].b * 255.0f / c[i].a);
            }
        }
        {
            Image limpa = { c, im.width, im.height, 1, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8 };
            UnloadImage(im);
            im = ImageCopy(limpa);
            UnloadImageColors(c);
        }
    }
    if (im.width != larguraFinal || im.height != alturaFinal) ImageResize(&im, larguraFinal, alturaFinal);
    ExportImage(im, em_pasta(nome));
    UnloadImage(im);
    printf("GABARITO: %s (%d x %d)\n", nome, larguraFinal, alturaFinal);
}

/* Mistura que guarda o alfa certo numa textura transparente (o padrao
   mistura o alfa como cor e deixa furos). */
static void mistura_com_alfa(void) {
    rlSetBlendFactorsSeparate(RL_SRC_ALPHA, RL_ONE_MINUS_SRC_ALPHA, RL_ONE, RL_ONE_MINUS_SRC_ALPHA,
                              RL_FUNC_ADD, RL_FUNC_ADD);
    BeginBlendMode(BLEND_CUSTOM_SEPARATE);
}

/* ------------------------------------------------------------- molde */

#define MOLDE 2048

/* Ponto do tampo (x, z do mundo) no molde: o mesmo mapa da textura do
   tampo (fundo_mesa.c): assento 0 embaixo, assento 1 a direita. */
static Vector2 no_molde(float x, float z) {
    float k = MOLDE / (2.0f * BORDA_RAIO);
    return (Vector2){ (x + BORDA_RAIO) * k, (z + BORDA_RAIO) * k };
}

static float raio_no_molde(float r) { return r * MOLDE / (2.0f * BORDA_RAIO); }

static void quad_no_molde(const Vector3 q[4], Color cheio, Color linha) {
    Vector2 p[4];
    for (int i = 0; i < 4; i++) p[i] = no_molde(q[i].x, q[i].z);
    rlDisableBackfaceCulling();
    DrawTriangle(p[0], p[1], p[2], cheio);
    DrawTriangle(p[0], p[2], p[3], cheio);
    rlDrawRenderBatchActive();
    rlEnableBackfaceCulling();
    for (int i = 0; i < 4; i++) DrawLineEx(p[i], p[(i + 1) % 4], 3.0f, linha);
}

/* Circulo liso no tamanho do molde (o DrawCircleV usa poucos lados). */
static void circulo(Vector2 c, float r, Color cor) { DrawCircleSector(c, r, 0.0f, 360.0f, 180, cor); }

static void texto(const char *s, Vector2 p, float tamanho, Color cor) {
    DrawTextEx(recurso_fonte(FONTE_TEXTO), s, p, tamanho, 0.0f, cor);
}

static void texto_centrado(const char *s, Vector2 c, float tamanho, Color cor) {
    Vector2 m = MeasureTextEx(recurso_fonte(FONTE_TEXTO), s, tamanho, 0.0f);
    texto(s, (Vector2){ c.x - m.x * 0.5f, c.y - m.y * 0.5f }, tamanho, cor);
}

/* Cores do molde (as mesmas da legenda e do LEIAME do gabarito). */
#define COR_LIVRE   ((Color){  86, 178,  92, 255 })
#define COR_BORDA   ((Color){ 150, 150, 150, 255 })
#define COR_ZONA    ((Color){ 214,  72,  64, 255 })
#define COR_JOGADA  ((Color){ 250, 220, 220, 255 })
#define COR_LEQUE   ((Color){  70, 116, 222, 255 })
#define COR_OBJETO  ((Color){ 240, 156,  40, 255 })
#define COR_SOMBRA  ((Color){ 248, 206, 140, 255 })

/* Legenda num canto: quadradinho de cor e nome. Os cantos ficam fora do
   disco (transparentes na textura de verdade). */
static void legenda(Vector2 p, Color cor, const char *nome, const char *nome2) {
    DrawRectangleRounded((Rectangle){ p.x, p.y, 34, 34 }, 0.2f, 4, cor);
    DrawRectangleRoundedLinesEx((Rectangle){ p.x, p.y, 34, 34 }, 0.2f, 4, 2.0f, BLACK);
    texto(nome, (Vector2){ p.x + 46, p.y - 2 }, 30, (Color){ 30, 30, 30, 255 });
    if (nome2) texto(nome2, (Vector2){ p.x + 46, p.y + 28 }, 24, (Color){ 70, 70, 70, 255 });
}

static void gerar_molde(void) {
    RenderTexture2D rt = LoadRenderTexture(MOLDE, MOLDE);
    Vector2 c = no_molde(0, 0);
    BeginTextureMode(rt);
    ClearBackground((Color){ 245, 242, 236, 255 });   /* cantos: so a legenda */
    /* Livre para detalhes pintados: o tampo inteiro, e por cima o que nao
       e livre. */
    circulo(c, raio_no_molde(BORDA_RAIO), COR_BORDA);
    circulo(c, raio_no_molde(MESA_RAIO), COR_LIVRE);
    circulo(c, raio_no_molde(ZONA_CENTRAL_RAIO), COR_ZONA);
    for (int s = 0; s < 4; s++) {   /* lugares das cartas jogadas, dentro da zona */
        Vector3 q[4];
        cartas_mesa_jogada_no_mundo(s, 0.0f, q);
        quad_no_molde(q, COR_JOGADA, (Color){ 120, 30, 30, 255 });
    }
    for (int s = 0; s < 4; s++) {   /* leques deitados, 3 cartas */
        Vector3 q[3][4];
        int n = cartas_mesa_leque_no_mundo(s, 3, 0, q);   /* semente 0: um desalinho de exemplo */
        for (int k = 0; k < n; k++) quad_no_molde(q[k], COR_LEQUE, (Color){ 20, 40, 110, 255 });
    }
    for (int i = 0; i < OBJETOS_QTD; i++) {   /* objetos: sombra e base */
        Vector3 b;
        float r;
        Vector2 p;
        objetos_mesa_pegada(i, &b, &r);
        p = no_molde(b.x, b.z);
        circulo(p, raio_no_molde(r * 1.35f), COR_SOMBRA);
        circulo(p, raio_no_molde(r), COR_OBJETO);
        DrawCircleLinesV(p, raio_no_molde(r), (Color){ 110, 60, 0, 255 });
        texto_centrado(objetos_mesa_nome(i), (Vector2){ p.x, p.y }, 26, (Color){ 40, 20, 0, 255 });
    }
    /* Quem senta onde (na borda, na madeira). */
    texto_centrado("assento 0", (Vector2){ c.x, MOLDE - 36 }, 34, BLACK);
    texto_centrado("assento 2", (Vector2){ c.x, 36 }, 34, BLACK);
    texto_centrado("assento 1", (Vector2){ MOLDE - 95, c.y - 150 }, 30, BLACK);
    texto_centrado("assento 3", (Vector2){ 95, c.y - 150 }, 30, BLACK);
    /* Legenda nos 4 cantos. */
    legenda((Vector2){ 24, 24 }, COR_LIVRE, "livre", "detalhes pintados");
    legenda((Vector2){ 24, 110 }, COR_BORDA, "borda", "madeira, sem detalhe");
    legenda((Vector2){ MOLDE - 330, 24 }, COR_ZONA, "zona central", "lisa: só cartas");
    legenda((Vector2){ MOLDE - 330, 110 }, COR_JOGADA, "cartas jogadas", "dentro da zona");
    legenda((Vector2){ 24, MOLDE - 200 }, COR_LEQUE, "leques", "deitados, não pintar");
    legenda((Vector2){ 24, MOLDE - 114 }, COR_OBJETO, "objetos", "base, não pintar");
    legenda((Vector2){ MOLDE - 330, MOLDE - 200 }, COR_SOMBRA, "sombra do objeto", "o jogo desenha");
    texto("2048 px = 2,12 do mundo", (Vector2){ MOLDE - 330, MOLDE - 110 }, 24, (Color){ 70, 70, 70, 255 });
    texto("zona: 869 px de diâmetro", (Vector2){ MOLDE - 330, MOLDE - 82 }, 24, (Color){ 70, 70, 70, 255 });
    texto("anel na borda da zona: opcional,", (Vector2){ MOLDE - 330, MOLDE - 54 }, 22, (Color){ 70, 70, 70, 255 });
    texto("discreto (o código não desenha)", (Vector2){ MOLDE - 330, MOLDE - 30 }, 22, (Color){ 70, 70, 70, 255 });
    EndTextureMode();
    salvar(rt, "tampo_molde.png", MOLDE, MOLDE, 0);
    UnloadRenderTexture(rt);
}

/* ------------------------------------------------------- molde do ambiente */

/* O ambiente fica parado atras da mesa. A mesa e redonda e a camera so gira
   em volta do centro: a parte coberta pelo tampo (topo e lateral) e a
   sombra no chao sao IGUAIS nos 4 assentos (as mesmas contas de
   fundo_mesa.c, BORDA_RAIO, lateral de 0,09 e sombra 1,12 x a 0,55 abaixo). */
#define AMB_VISIVEL ((Color){ 120, 200, 210, 255 })
#define AMB_SOMBRA  ((Color){  70, 130, 140, 255 })
#define AMB_COBERTO ((Color){  60,  60,  60, 255 })
#define AMB_HUD     ((Color){ 230, 120,  60, 255 })

static float lado_de(Vector2 o, Vector2 a, Vector2 b) { return (a.x - o.x) * (b.y - o.y) - (a.y - o.y) * (b.x - o.x); }

/* Casca convexa dos pontos dados, desenhada cheia (leque a partir do
   primeiro ponto). */
static void casca_cheia(Vector2 *p, int n, Color cor) {
    Vector2 c[512];
    int m = 0;
    for (int a = 1; a < n; a++) {   /* ordena por x, depois y */
        Vector2 t = p[a];
        int b = a - 1;
        while (b >= 0 && (p[b].x > t.x || (p[b].x == t.x && p[b].y > t.y))) { p[b + 1] = p[b]; b--; }
        p[b + 1] = t;
    }
    for (int a = 0; a < n; a++) {
        while (m >= 2 && lado_de(c[m - 2], c[m - 1], p[a]) <= 0) m--;
        c[m++] = p[a];
    }
    for (int a = n - 2, base = m + 1; a >= 0; a--) {
        while (m >= base && lado_de(c[m - 2], c[m - 1], p[a]) <= 0) m--;
        c[m++] = p[a];
    }
    rlDisableBackfaceCulling();
    for (int k = 1; k + 1 < m - 1; k++) DrawTriangle(c[0], c[k], c[k + 1], cor);
    rlDrawRenderBatchActive();
    rlEnableBackfaceCulling();
}

static int anel_na_tela(float r, float y, Vector2 *saida) {
    for (int i = 0; i < 180; i++) {
        float a = 2.0f * PI * i / 180;
        saida[i] = layout_projetar((Vector3){ r * cosf(a), y, r * sinf(a) }, 0.0f, NULL);
    }
    return 180;
}

static void marcar(Rectangle r, const char *nome) {
    DrawRectangleRec(r, Fade(AMB_HUD, 0.55f));
    DrawRectangleLinesEx(r, 4.0f, AMB_HUD);
    texto_centrado(nome, (Vector2){ r.x + r.width * 0.5f, r.y + r.height * 0.5f }, 30, BLACK);
}

static void gerar_ambiente_molde(void) {
    RenderTexture2D rt = LoadRenderTexture(1920, 1080);
    Vector2 p[360];
    int n;
    BeginTextureMode(rt);
    ClearBackground(AMB_VISIVEL);
    /* Sombra no chao: o codigo escurece por cima do ambiente. Com esta
       camera ela fica inteira atras do tampo; a cor so aparece se a camera
       mudar. */
    n = anel_na_tela(BORDA_RAIO * 1.12f, -0.55f, p);
    casca_cheia(p, n, AMB_SOMBRA);
    /* Tampo e lateral: o ambiente nunca aparece aqui. */
    n = anel_na_tela(BORDA_RAIO, 0.0f, p);
    n += anel_na_tela(BORDA_RAIO, -0.09f, p + n);
    casca_cheia(p, n, AMB_COBERTO);
    marcar(HUD_PLACAR, "placar");
    marcar(HUD_CARTAS_FORTES, "cartas mais fortes");
    marcar(HUD_ORDEM, "ordem da rodada");
    texto_centrado("coberto pelo tampo (igual nos 4 assentos)", (Vector2){ 960, 520 }, 40, (Color){ 220, 220, 220, 255 });
    texto_centrado("visível: o ambiente vai aqui", (Vector2){ 960, 80 }, 40, BLACK);
    EndTextureMode();
    salvar(rt, "ambiente_molde.png", 1920, 1080, 0);
    UnloadRenderTexture(rt);
}

/* -------------------------------------------------------- mesa por assento */

static void gerar_mesas(void) {
    RenderTexture2D rt = LoadRenderTexture(1920, 1080);
    CartaJogadaTela jogadas[4];
    const Carta naMesa[4] = { { OUROS, SETE }, { COPAS, REI }, { ESPADAS, DOIS }, { PAUS, CINCO } };
    for (int s = 0; s < 4; s++) {
        jogadas[s].carta = naMesa[s];
        jogadas[s].assento = s;
        jogadas[s].pouso = cartas_mesa_pouso_padrao(naMesa[s], s);
        jogadas[s].realce = (RealceCarta)0;
        jogadas[s].desdePouso = -1.0f;
    }
    for (int visto = 0; visto < 4; visto++) {
        float giro = layout_angulo_do_assento(visto);
        char nome[64];
        /* So a mesa: tampo e ambiente. */
        BeginTextureMode(rt);
        ClearBackground(BLACK);
        fundo_mesa_desenhar(giro);
        EndTextureMode();
        snprintf(nome, sizeof nome, "mesa_assento%d.png", visto);
        salvar(rt, nome, 1920, 1080, 0);
        /* Com cartas e objetos, nas camadas do jogo (sem a mao de quem ve,
           sem HUD e sem paineis). */
        BeginTextureMode(rt);
        ClearBackground(BLACK);
        fundo_mesa_desenhar(giro);
        objetos_mesa_desenhar_sombras(giro);
        {
            MesaTela m = { 0 };
            for (int s = 0; s < 4; s++) m.qtdCartas[s] = 2;
            m.visto = visto;
            m.vira = (Carta){ PAUS, TRES };
            m.temVira = 1;
            m.qtdMonte = MONTE_CAMADAS;
            m.abre = 0;
            m.semente = 1;
            m.jogadas = jogadas;
            m.qtdJogadas = 4;
            m.viraEscala = 1.0f;
            m.viraBrilho = 0.6f;
            m.viraEstouro = -1.0f;
            cartas_mesa_desenhar(&m, giro);
        }
        objetos_mesa_desenhar(giro);
        EndTextureMode();
        snprintf(nome, sizeof nome, "mesa_assento%d_cartas.png", visto);
        salvar(rt, nome, 1920, 1080, 0);
    }
    UnloadRenderTexture(rt);
}

/* ------------------------------------------------------------- objetos */

#define OBJETO_ALTURA 1024
#define SUPER 2   /* desenha no dobro e reduz: bordas lisas sem MSAA */

static void gerar_objetos(void) {
    static const char *const arquivos[OBJETOS_QTD] = {
        "objeto_copo.png", "objeto_petisqueira.png", "objeto_garrafa.png", "objeto_limao.png"
    };
    for (int i = 0; i < OBJETOS_QTD; i++) {
        float prop = objetos_mesa_proporcao_referencia(i, OBJETOS_ELEVACAO_REFERENCIA);
        int largura = (int)ceilf(prop * OBJETO_ALTURA);
        RenderTexture2D rt = LoadRenderTexture(largura * SUPER, OBJETO_ALTURA * SUPER);
        BeginTextureMode(rt);
        ClearBackground(BLANK);
        mistura_com_alfa();
        objetos_mesa_desenhar_referencia(i, (Rectangle){ 0, 0, (float)(largura * SUPER),
                                                         (float)(OBJETO_ALTURA * SUPER) },
                                         OBJETOS_ELEVACAO_REFERENCIA);
        EndBlendMode();
        EndTextureMode();
        salvar(rt, arquivos[i], largura, OBJETO_ALTURA, 1);
        UnloadRenderTexture(rt);
    }
}

int main(void) {
    SetTraceLogLevel(LOG_WARNING);
    SetConfigFlags(FLAG_WINDOW_HIDDEN);
    InitWindow(320, 180, "gabarito");
    recursos_carregar();
    cartas_mesa_iniciar();
    fundo_mesa_iniciar();
    MakeDirectory(em_pasta(""));
    gerar_molde();
    gerar_ambiente_molde();
    gerar_mesas();
    gerar_objetos();
    fundo_mesa_encerrar();
    cartas_mesa_encerrar();
    recursos_descarregar();
    CloseWindow();
    return 0;
}
