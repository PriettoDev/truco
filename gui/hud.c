#include <math.h>   /* expf */
#include <stdio.h>  /* snprintf */

#include "hud.h"
#include "rodada.h"          /* EMPATE e INDEFINIDO */
#include "desenho_cartas.h"
#include "recursos.h"
#include "rlgl.h"   /* escala dos paineis (desenhados no tamanho de referencia) */
#include "ui.h"     /* painel e botao: as pecas de todas as telas */
#include "tema.h"

#define HUD_SUAVIDADE 16.0f   /* rapidez do destaque dos botoes */

static const Color COR_PAINEL  = {  18,  14,  12, 210 };
static const Color COR_MOLDURA = { 214, 170,  80, 255 };
static const Color COR_TEXTO   = { 245, 236, 214, 255 };

/* Destaque atual de cada botao (0 = normal, 1 = mouse em cima), na ordem
   de HudAcao: o indice e a propria acao. */
#define QTD_BOTOES 6
static float destaque[QTD_BOTOES];
static int sobreBotao;



/* Texto centralizado horizontalmente em cx, com o topo em y. */
static void texto_centro(Font fonte, const char *texto, float cx, float y, float tamanho, Color cor) {
    Vector2 medida = MeasureTextEx(fonte, texto, tamanho, 1.0f);
    DrawTextEx(fonte, texto, (Vector2){ cx - medida.x * 0.5f, y }, tamanho, 1.0f, cor);
}

/* ---------------------------------------------------------------- placar */

/* Cor da bolinha: a do time que fez a rodada (azul ou vermelho), neutra
   no empate. A mesma para quem quer que esteja olhando. */
static void bolinha_rodada(Vector2 c, int resultado, float alfa) {
    const float raio = 11.0f;
    if (resultado == INDEFINIDO) {
        DrawCircleLinesV(c, raio, Fade(COR_TEXTO, 0.6f));   /* ainda nao jogada */
        return;
    }
    /* apagando (fim da mao): a cor some e fica o contorno de "nao jogada" */
    if (alfa < 1.0f) DrawCircleLinesV(c, raio, Fade(COR_TEXTO, 0.6f * (1.0f - alfa)));
    if (resultado == EMPATE) DrawCircleV(c, raio, Fade(HUD_COR_EMPATE, alfa));
    else DrawCircleV(c, raio, Fade(resultado == 0 ? TEMA_COR_DUPLA_A : TEMA_COR_DUPLA_B, alfa));
}

/* Texto centralizado em cx que CABE em largura: a fonte diminui ate caber
   (nomes de ate 14 letras, sem cortar e sem reticencias). */
static void texto_que_cabe(Font f, const char *texto, float cx, float y, float tamanho, float largura, Color cor) {
    Vector2 m = MeasureTextEx(f, texto, tamanho, 1.0f);
    if (m.x > largura) tamanho *= largura / m.x;
    m = MeasureTextEx(f, texto, tamanho, 1.0f);
    DrawTextEx(f, texto, (Vector2){ cx - m.x * 0.5f, y }, tamanho, 1.0f, cor);
}

/* "VALE 1 -> 3?" enquanto o pedido nao foi respondido. A seta vem da fonte
   de naipes: as de titulo e de texto nao tem U+2192 (conferir_fontes.py),
   entao o trecho e desenhado em tres pedacos. O chip fica mais largo e
   claro, para todo mundo ver que a mao esta em negociacao. */
#define SETA "\xE2\x86\x92"   /* U+2192 em UTF-8, igual em qualquer compilador */

static void desenhar_vale_pedido(const HudDados *d, float meio, Rectangle chip) {
    Font titulo = recurso_fonte(FONTE_TITULO);
    Font texto = recurso_fonte(FONTE_TEXTO);
    Font naipes = recurso_fonte(FONTE_NAIPES);
    const float tam = 40.0f, tamSeta = 34.0f, folga = 6.0f;
    const char *antes = TextFormat("%d", d->valorMao);
    char depois[16];
    Vector2 mAntes, mSeta, mDepois;
    float x, y = chip.y + 32.0f;

    snprintf(depois, sizeof depois, "%d?", d->valorPedido);
    mAntes = MeasureTextEx(titulo, antes, tam, 1.0f);
    mSeta = MeasureTextEx(naipes, SETA, tamSeta, 1.0f);
    mDepois = MeasureTextEx(titulo, depois, tam, 1.0f);

    chip.width = 156.0f;
    chip.x = meio - chip.width * 0.5f;
    DrawRectangleRounded(chip, 0.3f, 8, ColorBrightness(COR_MOLDURA, 0.25f));
    DrawRectangleRoundedLinesEx(chip, 0.3f, 8, 3.0f, COR_TEXTO);
    texto_centro(texto, "VALE", meio, chip.y + 4.0f, 22.0f, COR_PAINEL);

    x = meio - (mAntes.x + folga + mSeta.x + folga + mDepois.x) * 0.5f;
    DrawTextEx(titulo, antes, (Vector2){ x, y }, tam, 1.0f, COR_PAINEL);
    x += mAntes.x + folga;
    DrawTextEx(naipes, SETA, (Vector2){ x, y + (tam - mSeta.y) * 0.5f }, tamSeta, 1.0f, COR_PAINEL);
    x += mSeta.x + folga;
    DrawTextEx(titulo, depois, (Vector2){ x, y }, tam, 1.0f, COR_PAINEL);
}

/* Uma coluna do placar: nome do time na cor dele, os pontos e os dois
   jogadores embaixo, o da vez destacado (fundo na cor do time). */
static void coluna_do_time(const HudDados *d, int dupla, float cx, float largura, float y0) {
    Font titulo = recurso_fonte(FONTE_TITULO);
    Font texto = recurso_fonte(FONTE_TEXTO);
    Color cor = dupla == 0 ? TEMA_COR_DUPLA_A : TEMA_COR_DUPLA_B;
    texto_que_cabe(titulo, d->times[dupla] ? d->times[dupla] : "", cx, y0 + 10.0f, 30.0f, largura, cor);
    texto_centro(titulo, TextFormat("%d", d->pontos[dupla]), cx, y0 + 40.0f, 64.0f, COR_TEXTO);
    for (int k = 0; k < 2; k++) {
        int assento = dupla + 2 * k;
        float y = y0 + 110.0f + 38.0f * k;
        const char *nome = d->jogadores[assento] ? d->jogadores[assento] : "";
        /* legivel no projetor: fonte maior e os que nao sao da vez quase
           brancos (so o fundo colorido diz quem e da vez) */
        if (assento == d->daVez) {
            DrawRectangleRounded((Rectangle){ cx - largura * 0.5f, y - 3.0f, largura, 36.0f }, 0.5f, 8, Fade(cor, 0.6f));
            texto_que_cabe(texto, nome, cx, y, 30.0f, largura - 12.0f, COR_TEXTO);
        } else {
            texto_que_cabe(texto, nome, cx, y, 30.0f, largura - 12.0f, Fade(COR_TEXTO, 0.88f));
        }
    }
}

static void desenhar_placar_base(const HudDados *d, Rectangle r) {
    Font titulo = recurso_fonte(FONTE_TITULO);
    Font texto = recurso_fonte(FONTE_TEXTO);
    const float coluna = 182.0f;   /* um nome de 14 letras cabe (a fonte encolhe se precisar) */
    float meio = r.x + r.width * 0.5f;
    Rectangle chip = { meio - 54.0f, r.y + 18.0f, 108.0f, 84.0f };

    ui_painel(r);
    /* time azul SEMPRE a esquerda, vermelho a direita */
    coluna_do_time(d, 0, r.x + 14.0f + coluna * 0.5f, coluna, r.y);
    coluna_do_time(d, 1, r.x + r.width - 14.0f - coluna * 0.5f, coluna, r.y);

    /* Valor da mao no meio, em destaque: e o que muda com o truco. */
    if (d->valorPedido > 0) {
        desenhar_vale_pedido(d, meio, chip);
    } else {
        DrawRectangleRounded(chip, 0.3f, 8, COR_MOLDURA);
        texto_centro(texto, "VALE", meio, chip.y + 4.0f, 22.0f, COR_PAINEL);
        texto_centro(titulo, TextFormat("%d", d->valorMao), meio, chip.y + 24.0f, 58.0f, COR_PAINEL);
    }

    for (int i = 0; i < 3; i++)
        bolinha_rodada((Vector2){ meio + (i - 1) * 32.0f, r.y + 132.0f }, d->resultados[i], d->bolinhasAlfa);
}

/* ------------------------------------------------- cartas mais fortes */

/* Uma carta do painel virando: 0 de face, 1 de costas. A carta estreita
   ate virar um risco, troca de lado e alarga de novo (centrada). */
static void carta_virando(Carta c, Rectangle r, float versos) {
    float k = versos < 0.5f ? 1.0f - 2.0f * versos : 2.0f * versos - 1.0f;
    Rectangle e = { r.x + r.width * (1.0f - k) * 0.5f, r.y, r.width * k, r.height };
    if (e.width < 1.0f) return;
    if (versos < 0.5f) desenho_carta_face(c, e);
    else desenho_carta_verso(e);
}

/* A ordem vem de carta_forca do modulo carta, e nao de uma tabela aqui: se
   a regra de desempate entre naipes mudar, o painel acompanha sozinho. */
static void manilhas_em_ordem(Carta vira, Carta saida[4]) {
    Valor manilha = manilha_da_vira(vira);

    for (int n = 0; n < NUM_NAIPES; n++) {
        saida[n].naipe = (Naipe)n;
        saida[n].valor = manilha;
    }
    /* Ordenacao por insercao, da mais forte para a mais fraca (sao so 4). */
    for (int i = 1; i < 4; i++) {
        Carta atual = saida[i];
        int j = i - 1;
        while (j >= 0 && carta_forca(saida[j], manilha) < carta_forca(atual, manilha)) {
            saida[j + 1] = saida[j];
            j--;
        }
        saida[j + 1] = atual;
    }
}

static void desenhar_cartas_fortes_base(const HudDados *d, Rectangle r) {
    Font texto = recurso_fonte(FONTE_TEXTO);
    const float largura = 62.0f, altura = largura * DESENHO_CARTA_PROPORCAO, passo = 74.0f;
    float y = r.y + 64.0f;
    float x = r.x + 20.0f;
    Carta manilhas[4];

    ui_painel(r);
    texto_centro(texto, "CARTAS MAIS FORTES", r.x + r.width * 0.5f, r.y + 12.0f, 30.0f, COR_MOLDURA);

    /* O painel acompanha a vira da mesa: vira de costas quando ela entra no
       monte (fim da mao) e de face quando ela pousa na distribuicao, para
       nao estragar a revelacao. */
    carta_virando(d->vira, (Rectangle){ x, y, largura, altura }, d->viraVersos);
    texto_centro(texto, "vira", x + largura * 0.5f, y + altura + 8.0f, 22.0f, COR_TEXTO);

    /* Separador entre a vira e as manilhas: a vira nao e uma delas. */
    DrawLineEx((Vector2){ x + largura + 16.0f, y + 6.0f },
               (Vector2){ x + largura + 16.0f, y + altura - 6.0f }, 2.0f, Fade(COR_MOLDURA, 0.7f));

    manilhas_em_ordem(d->vira, manilhas);
    x += largura + 34.0f;
    for (int i = 0; i < 4; i++) {
        carta_virando(manilhas[i], (Rectangle){ x + i * passo, y, largura, altura }, d->viraVersos);
    }
    /* So caracteres carregados em recursos.c: uma seta viraria "?". */
    texto_centro(texto, "da mais forte à mais fraca", x + (3 * passo + largura) * 0.5f,
                 y + altura + 8.0f, 22.0f, COR_TEXTO);
}

/* Os dois paineis sao desenhados no tamanho de referencia (onde os numeros
   internos foram acertados) e uma matriz leva para o retangulo do layout:
   trocar o tamanho no hud.h nao obriga a mexer em nenhum numero aqui. */
#define PLACAR_REF        ((Vector2){ 540.0f, 196.0f })
#define CARTAS_FORTES_REF ((Vector2){ 436.0f, 222.0f })

static void comecar_escala(Rectangle r, Vector2 ref) {
    rlPushMatrix();
    rlTranslatef(r.x, r.y, 0.0f);
    rlScalef(r.width / ref.x, r.height / ref.y, 1.0f);
}

static void desenhar_placar(const HudDados *d) {
    comecar_escala(HUD_PLACAR, PLACAR_REF);
    desenhar_placar_base(d, (Rectangle){ 0, 0, PLACAR_REF.x, PLACAR_REF.y });
    rlPopMatrix();
}

static void desenhar_cartas_fortes(const HudDados *d) {
    comecar_escala(HUD_CARTAS_FORTES, CARTAS_FORTES_REF);
    desenhar_cartas_fortes_base(d, (Rectangle){ 0, 0, CARTAS_FORTES_REF.x, CARTAS_FORTES_REF.y });
    rlPopMatrix();
}

/* ---------------------------------------------------------------- botoes */

/* Os botoes de cada momento: na vez, PEDIR TRUCO e VAR; na resposta,
   ACEITAR, PEDIR MAIS (so se o modulo aceitar), CORRER e VAR. */
typedef struct {
    HudAcao acao;
    Rectangle area;
    const char *rotulo;
    Color cor;
    float tamanhoTexto;
    int ativo;
} Botao;

static int montar_botoes(const HudDados *d, Botao b[QTD_BOTOES]) {
    int n = 0;
    if (d->resposta) {
        b[n++] = (Botao){ HUD_ACEITAR, HUD_BOTAO_ACEITAR, "ACEITAR", { 46, 130, 70, 255 }, 44.0f, d->respostaAtiva };
        if (d->pedirAtivo)
            b[n++] = (Botao){ HUD_AUMENTAR, HUD_BOTAO_AUMENTAR, d->rotuloPedir, { 190, 60, 30, 255 }, 40.0f,
                              d->respostaAtiva };
        b[n++] = (Botao){ HUD_CORRER, HUD_BOTAO_CORRER, "CORRER", { 110, 84, 70, 255 }, 44.0f, d->respostaAtiva };
    } else {
        b[n++] = (Botao){ HUD_PEDIR_TRUCO, HUD_BOTAO_TRUCO, d->rotuloPedir, { 190, 60, 30, 255 }, 40.0f,
                          d->pedirAtivo };
    }
    b[n++] = (Botao){ HUD_VAR, HUD_BOTAO_VAR, "VAR", { 40, 70, 120, 255 }, 38.0f, d->varAtivo };
    return n;
}

HudAcao hud_atualizar(const HudDados *dados, Vector2 mouse, float dt) {
    float passo = 1.0f - expf(-HUD_SUAVIDADE * dt);   /* igual em qualquer FPS */
    Botao b[QTD_BOTOES];
    int n = montar_botoes(dados, b);
    HudAcao clicado = HUD_NENHUMA;
    float alvo[QTD_BOTOES] = { 0 };

    sobreBotao = 0;
    for (int i = 0; i < n; i++) {
        /* Desativado nao destaca nem recebe clique: ninguem acha que travou. */
        if (!b[i].ativo || !CheckCollisionPointRec(mouse, b[i].area)) continue;
        alvo[b[i].acao] = 1.0f;
        sobreBotao = 1;
        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) clicado = b[i].acao;
    }
    for (int i = 0; i < QTD_BOTOES; i++) destaque[i] += (alvo[i] - destaque[i]) * passo;
    return clicado;
}

int hud_mouse_sobre_botao(void) {
    return sobreBotao;
}

void hud_desenhar(const HudDados *dados) {
    Botao b[QTD_BOTOES];
    int n = montar_botoes(dados, b);

    desenhar_placar(dados);
    desenhar_cartas_fortes(dados);
    for (int i = 0; i < n; i++) {
        UiBotao estado = { destaque[b[i].acao] };   /* o mesmo botao de todas as telas (ui.c) */
        ui_botao_desenhar(&estado, b[i].area, b[i].rotulo, b[i].cor, b[i].tamanhoTexto, b[i].ativo);
    }
}
