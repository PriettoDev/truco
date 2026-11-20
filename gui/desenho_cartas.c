#include <math.h>   /* expf, para a animacao independente do FPS */
#include <stddef.h> /* NULL: mao so de versos */

#include "desenho_cartas.h"
#include "recursos.h"
#include "tema.h"
#include "cartas_mesa.h"   /* verso 2D tirado do atlas */
#include "rlgl.h"    /* matriz de rotacao para a face girada; depois do raylib.h */

#define MAX_CARTAS_MAO 3

/* Cores da face. Vermelho e preto vem do naipe (enum), nao do texto, para
   nao depender de comparar simbolos UTF-8. */
static const Color COR_PAPEL    = { 250, 246, 236, 255 };
static const Color COR_BORDA    = {  70,  64,  58, 255 };
static const Color COR_VERMELHO = { 196,  30,  45, 255 };
static const Color COR_PRETO    = {  28,  28,  32, 255 };
static const Color COR_VERSO       = { 150,  32,  38, 255 };   /* vermelho de baralho */
static const Color COR_VERSO_ESCURO = { 108,  20,  28, 255 };
static const Color COR_VERSO_FRISO  = { 236, 200, 130, 255 };

/* Quanto cada carta da mao esta levantada agora (0 ate DESENHO_MAO_ELEVACAO). */
static float elevacao[MAX_CARTAS_MAO];

/* x atual do centro de cada carta da mao, valido para qtdPosicoes cartas.
   Quando uma carta sai, as outras continuam onde estavam e deslizam ate o
   lugar novo, em vez de pular. Se a quantidade desenhada nao bate (mao
   nova, outro jogador), as posicoes de repouso valem e nada desliza. */
static float posicaoX[MAX_CARTAS_MAO];
static int qtdPosicoes = -1;

static Color cor_do_naipe(Naipe naipe) {
    return (naipe == OUROS || naipe == COPAS) ? COR_VERMELHO : COR_PRETO;
}

/* Valor e naipe empilhados e centralizados numa coluna, como no canto de um
   baralho de verdade. rotacao 180 desenha o canto de baixo, de ponta-cabeca. */
static void desenhar_canto(Carta carta, Vector2 ponto, float largura, float rotacao) {
    Font fonteValor = recurso_fonte(FONTE_TITULO);
    Font fonteNaipe = recurso_fonte(FONTE_NAIPES);
    const char *valor = valor_texto(carta.valor);
    const char *naipe = naipe_texto(carta.naipe);
    float tamValor = largura * 0.26f;
    float tamNaipe = largura * 0.19f;
    Vector2 medValor = MeasureTextEx(fonteValor, valor, tamValor, 0.0f);
    Vector2 medNaipe = MeasureTextEx(fonteNaipe, naipe, tamNaipe, 0.0f);
    float coluna = largura * 0.14f;   /* centro da coluna, a partir da borda */
    Color cor = cor_do_naipe(carta.naipe);

    /* origin e medido a partir do ponto: com rotacao 180 o mesmo desenho
       "cresce" para cima e para a esquerda, espelhando o canto de cima. */
    DrawTextPro(fonteValor, valor, ponto,
                (Vector2){ -(coluna - medValor.x * 0.5f), 0.0f }, rotacao, tamValor, 0.0f, cor);
    DrawTextPro(fonteNaipe, naipe, ponto,
                (Vector2){ -(coluna - medNaipe.x * 0.5f), -medValor.y * 0.92f },
                rotacao, tamNaipe, 0.0f, cor);
}

void desenho_carta_face_ex(Carta carta, Rectangle area, int sombra) {
    Font fonteNaipe = recurso_fonte(FONTE_NAIPES);
    const char *naipe = naipe_texto(carta.naipe);
    float largura = area.width;
    float margem = largura * 0.05f;
    float tamCentro = largura * 0.62f;
    Vector2 medCentro = MeasureTextEx(fonteNaipe, naipe, tamCentro, 0.0f);

    /* Sombra deslocada: separa a carta da mesa sem precisar de imagem. No
       atlas ela fica de fora (a carta em perspectiva tem sombra propria, no
       plano da mesa). */
    if (sombra) {
        DrawRectangleRounded((Rectangle){ area.x + largura * 0.03f, area.y + largura * 0.04f,
                                          area.width, area.height },
                             0.12f, 12, Fade(BLACK, 0.35f));
    }
    DrawRectangleRounded(area, 0.12f, 12, COR_PAPEL);
    DrawRectangleRoundedLinesEx(area, 0.12f, 12, largura * 0.012f, COR_BORDA);

    desenhar_canto(carta, (Vector2){ area.x + margem * 0.4f, area.y + margem }, largura, 0.0f);
    desenhar_canto(carta, (Vector2){ area.x + area.width - margem * 0.4f,
                                     area.y + area.height - margem },
                   largura, 180.0f);

    DrawTextEx(fonteNaipe, naipe,
               (Vector2){ area.x + (area.width - medCentro.x) * 0.5f,
                          area.y + (area.height - medCentro.y) * 0.5f },
               tamCentro, 0.0f, cor_do_naipe(carta.naipe));
}

void desenho_carta_face(Carta carta, Rectangle area) {
    desenho_carta_face_ex(carta, area, 1);
}

void desenho_carta_verso(Rectangle area) {
    float l = area.width;
    Rectangle dentro = { area.x + l * 0.07f, area.y + l * 0.07f, area.width - l * 0.14f, area.height - l * 0.14f };
    Vector2 c = { area.x + area.width * 0.5f, area.y + area.height * 0.5f };

    if (recurso_existe(REC_UI_VERSO_CARTA)) {
        recurso_desenhar(REC_UI_VERSO_CARTA, area, 0, WHITE);
        return;
    }
    /* Substituto: verso classico de baralho, simetrico (se le igual de
       qualquer lado da mesa): borda clara, campo vermelho com treliça e um
       losango no meio. */
    DrawRectangleRounded(area, 0.12f, 12, COR_PAPEL);
    DrawRectangleRounded(dentro, 0.08f, 8, COR_VERSO);
    BeginScissorMode((int)dentro.x, (int)dentro.y, (int)dentro.width, (int)dentro.height);
    for (float d = -dentro.height; d < dentro.width + dentro.height; d += l * 0.11f) {
        DrawLineEx((Vector2){ dentro.x + d, dentro.y }, (Vector2){ dentro.x + d - dentro.height, dentro.y + dentro.height },
                   l * 0.012f, COR_VERSO_ESCURO);
        DrawLineEx((Vector2){ dentro.x + d - dentro.height, dentro.y }, (Vector2){ dentro.x + d, dentro.y + dentro.height },
                   l * 0.012f, COR_VERSO_ESCURO);
    }
    EndScissorMode();
    DrawRectangleRoundedLinesEx(dentro, 0.08f, 8, l * 0.02f, COR_VERSO_FRISO);
    DrawPoly(c, 4, l * 0.22f, 0.0f, COR_VERSO_FRISO);
    DrawPoly(c, 4, l * 0.17f, 0.0f, COR_VERSO);
    DrawRectangleRoundedLinesEx(area, 0.12f, 12, l * 0.012f, COR_BORDA);
}

void desenho_carta_face_girada(Carta carta, Vector2 centro, float largura, float graus) {
    float altura = largura * DESENHO_CARTA_PROPORCAO;

    /* Gira o sistema de coordenadas em vez de reescrever a face: a carta e
       desenhada centrada na origem e a matriz leva para o lugar certo. */
    rlPushMatrix();
    rlTranslatef(centro.x, centro.y, 0.0f);
    rlRotatef(graus, 0.0f, 0.0f, 1.0f);
    desenho_carta_face(carta, (Rectangle){ -largura * 0.5f, -altura * 0.5f, largura, altura });
    rlPopMatrix();
}

/* Carta em voo: onde esta agora e para onde vai (na tela). PROVISORIO: o
   voo em arco, com antecipacao e sombra, vem no commit do voo. */
static struct {
    int ativo;
    Carta carta;
    Vector2 centro, centroAlvo;
    float largura, larguraAlvo;
    float graus, grausAlvo;
} voo;

static Rectangle area_na_mao(int i, int quantidade);

void desenho_voo_iniciar(Carta carta, int posicaoNaMao, int quantidadeNaMao,
                         Vector2 destino, float larguraDestino, float grausDestino) {
    Rectangle origem = area_na_mao(posicaoNaMao, quantidadeNaMao);

    /* Sai de onde a carta estava desenhada (com a elevacao do mouse), para
       nao dar salto no primeiro quadro. */
    voo.ativo = 1;
    voo.carta = carta;
    voo.centro = (Vector2){ origem.x + origem.width * 0.5f, origem.y + origem.height * 0.5f };
    voo.largura = origem.width;
    voo.graus = 0.0f;
    voo.centroAlvo = destino;
    voo.larguraAlvo = larguraDestino;
    voo.grausAlvo = grausDestino;
}

void desenho_voo_atualizar(float dt) {
    float passo = 1.0f - expf(-DESENHO_VOO_SUAVIDADE * dt);
    if (!voo.ativo) return;
    voo.centro.x += (voo.centroAlvo.x - voo.centro.x) * passo;
    voo.centro.y += (voo.centroAlvo.y - voo.centro.y) * passo;
    voo.largura += (voo.larguraAlvo - voo.largura) * passo;
    voo.graus += (voo.grausAlvo - voo.graus) * passo;
}

void desenho_voo(void) {
    if (voo.ativo) desenho_carta_face_girada(voo.carta, voo.centro, voo.largura, voo.graus);
}

static float centro_x_na_mao(int i, int quantidade) {
    /* Centraliza qualquer quantidade (3, 2 ou 1 carta) no meio da tela. */
    return 960.0f + ((float)i - (quantidade - 1) * 0.5f) * DESENHO_MAO_ESPACO;
}

/* Onde a carta i esta agora: deslizando, se as posicoes valem para esta
   quantidade, ou no lugar de repouso. */
static float x_atual_na_mao(int i, int quantidade) {
    return (quantidade == qtdPosicoes) ? posicaoX[i] : centro_x_na_mao(i, quantidade);
}

static Rectangle area_na_mao(int i, int quantidade) {
    float altura = DESENHO_MAO_LARGURA_CARTA * DESENHO_CARTA_PROPORCAO;
    return (Rectangle){ x_atual_na_mao(i, quantidade) - DESENHO_MAO_LARGURA_CARTA * 0.5f,
                        DESENHO_MAO_TOPO - elevacao[i],
                        DESENHO_MAO_LARGURA_CARTA, altura };
}

void desenho_mao_atualizar(int quantidade, Vector2 mouse, float dt) {
    /* Aproximacao exponencial: anda uma fracao do caminho a cada quadro,
       com a fracao calculada pelo tempo real. Fica suave e igual a 30 ou
       120 FPS, sem guardar inicio nem duracao de animacao. */
    float passo = 1.0f - expf(-DESENHO_MAO_SUAVIDADE * dt);

    if (quantidade > MAX_CARTAS_MAO) quantidade = MAX_CARTAS_MAO;
    for (int i = 0; i < quantidade; i++) {
        Rectangle area = area_na_mao(i, quantidade);
        float alvo;

        /* A area de toque vai da posicao levantada ate a base: sem isso, com
           o mouse na borda de baixo, a carta subiria, sairia de baixo do
           mouse, desceria e ficaria tremendo. */
        area.height += elevacao[i];
        alvo = CheckCollisionPointRec(mouse, area) ? DESENHO_MAO_ELEVACAO : 0.0f;
        elevacao[i] += (alvo - elevacao[i]) * passo;
    }
    for (int i = quantidade; i < MAX_CARTAS_MAO; i++) elevacao[i] = 0.0f;
}

void desenho_mao_retirar(int posicao, int quantidadeAntes) {
    if (quantidadeAntes > MAX_CARTAS_MAO) quantidadeAntes = MAX_CARTAS_MAO;
    if (posicao < 0 || posicao >= quantidadeAntes) return;

    /* Fotografa onde as cartas estao agora e tira a que saiu do meio; as da
       direita herdam o x e a elevacao que tinham (o modulo jogador tambem
       empurra as cartas para a esquerda ao tirar uma da mao). */
    for (int i = 0; i < quantidadeAntes; i++) posicaoX[i] = x_atual_na_mao(i, quantidadeAntes);
    for (int i = posicao; i < quantidadeAntes - 1; i++) {
        posicaoX[i] = posicaoX[i + 1];
        elevacao[i] = elevacao[i + 1];
    }
    elevacao[quantidadeAntes - 1] = 0.0f;
    qtdPosicoes = quantidadeAntes - 1;
}

void desenho_mao_deslizar(int quantidade, float dt) {
    /* Mesma aproximacao pelo tempo da elevacao: com 14, depois dos 0,35 s
       do voo falta menos de 1% do caminho. */
    float passo = 1.0f - expf(-DESENHO_MAO_SUAVIDADE * dt);

    if (quantidade > MAX_CARTAS_MAO) quantidade = MAX_CARTAS_MAO;
    if (quantidade != qtdPosicoes) {
        for (int i = 0; i < quantidade; i++) posicaoX[i] = centro_x_na_mao(i, quantidade);
        qtdPosicoes = quantidade;
        return;
    }
    for (int i = 0; i < quantidade; i++) {
        posicaoX[i] += (centro_x_na_mao(i, quantidade) - posicaoX[i]) * passo;
    }
}

void desenho_mao_ex(const Carta cartas[], int quantidade, float virada, float descida) {
    if (quantidade > MAX_CARTAS_MAO) quantidade = MAX_CARTAS_MAO;
    if (virada < 0.0f) virada = 0.0f;
    if (virada > 1.0f) virada = 1.0f;
    for (int i = 0; i < quantidade; i++) {
        Rectangle a = area_na_mao(i, quantidade);
        /* Face so na primeira metade da virada, e so se ha cartas: sem
           elas (mao de outro), sempre o verso. */
        int face = (cartas != NULL && virada < 0.5f);
        /* Virar = estreitar ate o meio e voltar ja do outro lado. A escala
           vai na matriz (e nao no retangulo) para o texto da face estreitar
           junto com o papel. */
        float largura = fabsf(cosf(PI * virada));
        Vector2 centro = { a.x + a.width * 0.5f, a.y + a.height * 0.5f + descida };
        Rectangle local = { -a.width * 0.5f, -a.height * 0.5f, a.width, a.height };
        rlPushMatrix();
        rlTranslatef(centro.x, centro.y, 0.0f);
        rlScalef(largura < 0.02f ? 0.02f : largura, 1.0f, 1.0f);
        if (face) desenho_carta_face(cartas[i], local);
        else cartas_mesa_verso_2d(local);
        rlPopMatrix();
    }
}

void desenho_mao(const Carta cartas[], int quantidade) {
    desenho_mao_ex(cartas, quantidade, 0.0f, 0.0f);
}

void desenho_mao_versos(int quantidade) {
    desenho_mao_ex(NULL, quantidade, 1.0f, 0.0f);
}

int desenho_mao_carta_sob(int quantidade, Vector2 mouse) {
    if (quantidade > MAX_CARTAS_MAO) quantidade = MAX_CARTAS_MAO;
    for (int i = 0; i < quantidade; i++) {
        Rectangle area = area_na_mao(i, quantidade);
        area.height += elevacao[i];   /* igual ao destaque: sem buraco embaixo */
        if (CheckCollisionPointRec(mouse, area)) return i;
    }
    return -1;
}

Rectangle desenho_area_mao(int quantidade) {
    float altura = DESENHO_MAO_LARGURA_CARTA * DESENHO_CARTA_PROPORCAO;
    float esquerda, direita;

    if (quantidade < 1) return (Rectangle){ 0, 0, 0, 0 };
    if (quantidade > MAX_CARTAS_MAO) quantidade = MAX_CARTAS_MAO;
    esquerda = centro_x_na_mao(0, quantidade) - DESENHO_MAO_LARGURA_CARTA * 0.5f;
    direita = centro_x_na_mao(quantidade - 1, quantidade) + DESENHO_MAO_LARGURA_CARTA * 0.5f;
    /* Comeca na altura da carta levantada ao maximo: a area protegida vale
       em qualquer momento da animacao. */
    return (Rectangle){ esquerda, DESENHO_MAO_TOPO - DESENHO_MAO_ELEVACAO,
                        direita - esquerda, DESENHO_MAO_ELEVACAO + altura };
}
