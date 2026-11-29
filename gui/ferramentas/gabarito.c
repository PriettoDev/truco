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
 *  telas/tela_*.png           cada tela do jogo, limpa, so com os provisorios
 *  telas/molde_*.png          a mesma tela apagada, com a area e o tamanho de
 *                             cada imagem em cores e a legenda
 */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>   /* srand: a partida das telas de fim e do VAR, sempre a mesma */

#define GABARITO_SEMENTE 20261128u

#include "raylib.h"
#include "rlgl.h"
#include "layout_mesa.h"
#include "fundo_mesa.h"
#include "cartas_mesa.h"
#include "objetos_mesa.h"
#include "recursos.h"
#include "hud.h"
#include "ui.h"
#include "jogo.h"
#include "tela_menu.h"
#include "tela_abertura.h"
#include "tela_fim.h"
#include "tela_var.h"
#include "telas_partida.h"
#include "bar.h"
#include "crachas.h"
#include "rodada.h"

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

/* ------------------------------------------------------ moldes das telas */

static PartidaGui partidaTelas;
static Jogo jogoTelas;
static const char *NOMES_TELAS[4] = { "Maximiliano Jr", "Bernadete Lima", "Cristóvão Paes", "Washington Sol" };

/* Cada imagem de uma tela: a area em que aparece, a cor do molde e o que
   escrever (arquivo, tamanho do arquivo e tamanho na tela). */
typedef struct {
    Rectangle area;
    Color cor;
    const char *arquivo;
    const char *detalhe;
} AreaDeImagem;

#define MAX_AREAS 16
static AreaDeImagem areas[MAX_AREAS];
static int qtdAreas;
static const Color CORES[8] = {
    { 240, 80, 80, 255 }, { 80, 200, 110, 255 }, { 70, 140, 240, 255 }, { 245, 190, 40, 255 },
    { 200, 90, 220, 255 }, { 60, 210, 210, 255 }, { 250, 140, 60, 255 }, { 220, 220, 220, 255 },
};

static void area(Rectangle r, int cor, const char *arquivo, const char *detalhe) {
    if (qtdAreas < MAX_AREAS) areas[qtdAreas++] = (AreaDeImagem){ r, CORES[cor % 8], arquivo, detalhe };
}

/* A tela limpa (como no jogo, so com os provisorios) e o molde: a mesma
   apagada, com cada area de imagem e a legenda. */
static void salvar_tela(void (*desenhar)(void), const char *nome) {
    RenderTexture2D limpa = LoadRenderTexture(1920, 1080), molde = LoadRenderTexture(1920, 1080);
    char arquivo[96];
    qtdAreas = 0;
    BeginTextureMode(limpa);
    ClearBackground(BLACK);
    desenhar();
    EndTextureMode();
    snprintf(arquivo, sizeof arquivo, "telas/tela_%s.png", nome);
    salvar(limpa, arquivo, 1920, 1080, 0);

    BeginTextureMode(molde);
    ClearBackground(BLACK);
    DrawTexturePro(limpa.texture, (Rectangle){ 0, 0, 1920, -1080 }, (Rectangle){ 0, 0, 1920, 1080 }, (Vector2){ 0, 0 }, 0,
                   Fade(WHITE, 0.35f));
    for (int i = 0; i < qtdAreas; i++) {
        AreaDeImagem *a = &areas[i];
        Rectangle r = a->area;
        DrawRectangleRec(r, Fade(a->cor, 0.18f));
        DrawRectangleLinesEx(r, 4.0f, a->cor);
        DrawRectangle((int)r.x + 4, (int)r.y + 4, 40, 34, a->cor);
        texto_centrado(TextFormat("%d", i + 1), (Vector2){ r.x + 24, r.y + 21 }, 28, BLACK);
    }
    /* legenda no canto de baixo a direita: numero, arquivo e tamanhos */
    {
        float h = 18.0f + qtdAreas * 62.0f, y = 1080.0f - h - 16.0f;
        Rectangle leg = { 1920.0f - 900.0f - 16.0f, y, 900.0f, h };
        DrawRectangleRec(leg, Fade(BLACK, 0.85f));
        DrawRectangleLinesEx(leg, 2.0f, WHITE);
        for (int i = 0; i < qtdAreas; i++) {
            float yy = y + 12.0f + i * 62.0f;
            DrawRectangle((int)leg.x + 12, (int)yy + 4, 40, 34, areas[i].cor);
            texto_centrado(TextFormat("%d", i + 1), (Vector2){ leg.x + 32, yy + 21 }, 26, BLACK);
            texto(areas[i].arquivo, (Vector2){ leg.x + 64, yy }, 28, WHITE);
            texto(areas[i].detalhe, (Vector2){ leg.x + 64, yy + 30 }, 22, (Color){ 200, 200, 200, 255 });
        }
    }
    EndTextureMode();
    snprintf(arquivo, sizeof arquivo, "telas/molde_%s.png", nome);
    salvar(molde, arquivo, 1920, 1080, 0);
    UnloadRenderTexture(limpa);
    UnloadRenderTexture(molde);
}

static const Rectangle TELA_INTEIRA = { 0, 0, 1920, 1080 };

static void tela_menu(void) {
    menu_desenhar(&jogoTelas);
    area(TELA_INTEIRA, 7, "menu/fundo.png", "2112 x 1188, opaco; a tela inteira mais 10% de folga (anda devagar)");
    area(menu_area_logo(), 3, "ui/logo.png", "1500 x 600 (5:2, com o pato), transparente; aparece com 710 x 284");
    area(menu_area_coluna(0), 1, "ui/quadro.png", "480 x 480 em 9 fatias de 88, borda de 44 na tela; so os paineis grandes");
    area(menu_area_coluna(1), 1, "ui/quadro.png", "(o mesmo quadro)");
    area(menu_area_retrato(CAMPO_ASSENTO_0), 0, "retratos/p1.png ... p4.png", "512 x 512, transparente; recortado em circulo (fundo vinho), 88 x 88 no menu");
    area(menu_area_retrato(CAMPO_ASSENTO_2), 0, "retratos/p3.png", "(o retrato fixo do assento)");
    area(menu_area_retrato(CAMPO_ASSENTO_1), 0, "retratos/p2.png", "(o retrato fixo do assento)");
    area(menu_area_retrato(CAMPO_ASSENTO_3), 0, "retratos/p4.png", "(o retrato fixo do assento)");
}

static void tela_abertura(void) {
    Vector2 vs = abertura_centro_vs();
    jogoTelas.tela = JOGO_ABERTURA;
    jogoTelas.tempo = 2.6f;
    abertura_desenhar(&jogoTelas);
    area(TELA_INTEIRA, 7, "abertura/fundo.png e frente.png", "2112 x 1188 (fundo opaco, frente transparente), com paralaxe");
    area((Rectangle){ vs.x - 320, vs.y - 240, 640, 480 }, 3, "abertura/vs.png", "640 x 480, transparente; cai e bate no centro");
    for (int s = 0; s < 4; s++)
        area(abertura_area_avatar(s), s == 0 ? 2 : (s == 1 ? 0 : (s == 2 ? 5 : 6)),
             TextFormat("abertura/avatar_p%d.png", s + 1), "512 x 768, transparente; aparece com 300 x 450, pes em y 790");
    area((Rectangle){ 140, 920, 660, 104 }, 1, "(quadro em codigo)", "a placa com o nome de cada time");
}

static void dados_do_hud(HudDados *d) {
    *d = (HudDados){ 0 };
    for (int t = 0; t < 2; t++) d->times[t] = t == 0 ? "Os Invencíveis" : "Patos do Brejo";
    for (int s = 0; s < 4; s++) d->jogadores[s] = NOMES_TELAS[s];
    d->daVez = 0;
    d->tempo = 1.0f;
    d->pontos[0] = 7;
    d->pontos[1] = 5;
    d->valorMao = 3;
    d->resultados[0] = 0;
    d->resultados[1] = INDEFINIDO;
    d->resultados[2] = INDEFINIDO;
    d->vira = (Carta){ PAUS, TRES };
    d->bolinhasAlfa = 1.0f;
    d->qtdOrdem = 4;
    for (int k = 0; k < 4; k++) d->ordem[k] = k;
    d->destaque = 0;
    d->pedirAtivo = 1;
    snprintf(d->rotuloPedir, sizeof d->rotuloPedir, "PEDIR SEIS");
}

static void mesa_de_exemplo(void) {
    CartaJogadaTela jogadas[2];
    const Carta naMesa[2] = { { OUROS, SETE }, { COPAS, REI } };
    MesaTela m = { 0 };
    for (int s = 0; s < 2; s++) {
        jogadas[s].carta = naMesa[s];
        jogadas[s].assento = s + 2;
        jogadas[s].pouso = cartas_mesa_pouso_padrao(naMesa[s], s + 2);
        jogadas[s].realce = (RealceCarta)0;
        jogadas[s].desdePouso = -1.0f;
    }
    fundo_mesa_desenhar(0.0f);
    objetos_mesa_desenhar_sombras(0.0f);
    for (int s = 0; s < 4; s++) m.qtdCartas[s] = 3;
    m.vira = (Carta){ PAUS, TRES };
    m.temVira = 1;
    m.qtdMonte = MONTE_CAMADAS;
    m.semente = 1;
    m.jogadas = jogadas;
    m.qtdJogadas = 2;
    m.viraEscala = 1.0f;
    m.viraBrilho = 0.6f;
    m.viraEstouro = -1.0f;
    cartas_mesa_desenhar(&m, 0.0f);
    objetos_mesa_desenhar(0.0f);
    crachas_desenhar(0.0f, NOMES_TELAS);
}

static void tela_partida(void) {
    HudDados d;
    dados_do_hud(&d);
    mesa_de_exemplo();
    hud_desenhar(&d);
    area(HUD_ORDEM, 1, "retratos/pN.png", "ordem da rodada: retratos de 76 x 76 (quadro em codigo)");
    area(HUD_PLACAR, 1, "(quadro em codigo)", "o placar em faixa (as metades na cor do time sao do jogo)");
    area(hud_area_arte_do_time(0), 2, "ui/time_azul.png", "1672 x 941, opaca; fundo da metade do placar e metade do VS");
    area(hud_area_arte_do_time(1), 0, "ui/time_vermelho.png", "1672 x 941, opaca; fundo da metade do placar e metade do VS");
    area(HUD_CARTAS_FORTES, 1, "(quadro em codigo)", "guia das cartas mais fortes (faces das cartas: do jogo)");
    area((Rectangle){ 0, 230, 1920, 850 }, 7, "fundo/tampo_mesa.png, fundo/ambiente.png", "ver tampo_molde.png e mesa_assentoN.png");
    area(HUD_BOTAO_TRUCO, 6, "(do jogo)", "botoes de cor solida e teclas desenhadas: sem imagem");
}

static void tela_anuncio(void) {
    HudDados d;
    dados_do_hud(&d);
    mesa_de_exemplo();
    hud_desenhar(&d);
    telas_anuncio_pedido(3, 12, "DOZE", (Vector2){ 260, 430 }, crachas_area(3, 0.0f, NOMES_TELAS[3], NULL),
                         ANIMA_GRITO_ENTRADA + ANIMA_GRITO_BATIDA + 1.0f, anima_grito_saida_natural(12));
    area(telas_area_grito(12, 0), 3, "ui/grito_truco.png, grito_seis.png, grito_doze.png",
         "letreiro com o balao, transparente (letreiros.py); a palavra na largura do texto de hoje; 1,25 e 1,5 vez");
    area(crachas_area(3, 0.0f, NOMES_TELAS[3], NULL), 0, "cracha de quem pediu (do jogo)", "pisca na cor do time; a palavra nasce aqui e voa ao centro");
}

static void jogar_ate_o_fim(void) {
    /* A raylib sorteia a semente pelo relogio no InitWindow, e as telas
       desenhadas antes consomem o sorteio um numero de vezes que varia:
       sem semente fixa AQUI, no comeco desta partida, as telas de fim e do
       VAR saiam diferentes a cada execucao e o gabarito mudava sem motivo. */
    srand(GABARITO_SEMENTE);
    jogo_iniciar(&jogoTelas, &partidaTelas);
    for (int t = 0; t < 2; t++)
        snprintf(jogoTelas.campo[t == 0 ? CAMPO_TIME_AZUL : CAMPO_TIME_VERMELHO], NOME_TAMANHO, "%s",
                 t == 0 ? "Os Invencíveis" : "Patos do Brejo");
    snprintf(jogoTelas.campo[CAMPO_ASSENTO_0], NOME_TAMANHO, "%s", NOMES_TELAS[0]);
    snprintf(jogoTelas.campo[CAMPO_ASSENTO_1], NOME_TAMANHO, "%s", NOMES_TELAS[1]);
    snprintf(jogoTelas.campo[CAMPO_ASSENTO_2], NOME_TAMANHO, "%s", NOMES_TELAS[2]);
    snprintf(jogoTelas.campo[CAMPO_ASSENTO_3], NOME_TAMANHO, "%s", NOMES_TELAS[3]);
    jogo_jogar(&jogoTelas);
    jogo_soltar_entrada(&jogoTelas, 0);
    jogo_pular_abertura(&jogoTelas);
    for (int passo = 0; passo < 400000 && partidaTelas.estado != PARTIDA_FIM_PARTIDA; passo++) {
        partida_atualizar(&partidaTelas, 0.05f);
        if (partidaTelas.tempoNoEstado < partida_trava(&partidaTelas)) continue;
        if (partidaTelas.estado == PARTIDA_VEZ_DO_JOGADOR) {
            if (partida_pode_pedir(&partidaTelas, NULL) && passo % 3 == 0) partida_pedir_truco(&partidaTelas);
            else partida_jogar_carta(&partidaTelas, 0);
        } else if (partidaTelas.estado == PARTIDA_RESPOSTA) {
            if (passo % 2 || !partida_responder(&partidaTelas, RESPOSTA_CORRER)) partida_responder(&partidaTelas, RESPOSTA_ACEITAR);
        } else {
            partida_confirmar(&partidaTelas);
        }
    }
    jogoTelas.tela = JOGO_FIM;
    jogoTelas.tempo = 5.0f;
    partidaTelas.tempoNoEstado = 5.0f;
}

static void tela_fim(void) {
    fim_desenhar(&jogoTelas);
    area(TELA_INTEIRA, 7, "menu/fundo.png", "o mesmo bar do menu, atras do fim");
    area(fim_area_quadro(), 1, "ui/quadro.png", "o quadro das estatisticas e do mural");
}

static void tela_var(void) {
    jogo_abrir_var(&jogoTelas);
    while (jogoTelas.varAtual->info.qtdEventos < 2 && jogo_var_voltar(&jogoTelas)) { }
    var_desenhar(&jogoTelas);
    jogo_fechar_var(&jogoTelas);
    area(TELA_INTEIRA, 7, "menu/fundo.png", "o bar, escurecido, atras do VAR");
    area(var_area_quadro(), 1, "ui/quadro.png", "o quadro do VAR (cartas, fichas, setas e pontinhos: do jogo; retratos/pN.png)");
}

static void gerar_telas(void) {
    char times[2][NOME_TAMANHO] = { "Os Invencíveis", "Patos do Brejo" }, jogadores[4][NOME_TAMANHO];
    for (int s = 0; s < 4; s++) snprintf(jogadores[s], NOME_TAMANHO, "%s", NOMES_TELAS[s]);
    partida_definir_nomes((const char (*)[NOME_TAMANHO])times, (const char (*)[NOME_TAMANHO])jogadores);
    MakeDirectory(em_pasta("telas"));
    jogar_ate_o_fim();   /* a partida da tela de fim e do VAR (com truco) */
    {
        Jogo menu;
        jogo_iniciar(&menu, &partidaTelas);
        menu.tempo = 3.3f;
        Jogo copia = jogoTelas;
        jogoTelas = menu;
        salvar_tela(tela_menu, "menu");
        jogoTelas = copia;
    }
    {
        Jogo copia = jogoTelas;
        salvar_tela(tela_abertura, "abertura");
        jogoTelas = copia;
    }
    salvar_tela(tela_partida, "partida");
    salvar_tela(tela_anuncio, "anuncio_doze");
    salvar_tela(tela_fim, "fim");
    salvar_tela(tela_var, "var");
    partida_encerrar(&partidaTelas);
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
    bar_iniciar();   /* antes de qualquer tela (gera uma textura de desenho) */
    gerar_telas();
    fundo_mesa_encerrar();
    cartas_mesa_encerrar();
    recursos_descarregar();
    CloseWindow();
    return 0;
}
