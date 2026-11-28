#include <stdio.h>
#include <string.h>
#include "tabela_fregueses.h"
#include "caderneta_gui.h"
#include "times_gui.h"
#include "retrato.h"
#include "ui.h"
#include "tema.h"
#include "anima.h"

#define TAB_CAB_ALT    44.0f   /* o cabecalho das colunas */
#define TAB_LINHA_ALT  62.0f
#define TAB_RODAPE_ALT 36.0f   /* "1 a 6 de 12", sempre reservado */
#define TAB_ICONE_RAIO 22.0f
#define TAB_BARRA      10.0f   /* largura da barra de rolagem */
#define TAB_COL_FOLGA  36.0f   /* entre duas colunas de numeros */
#define TAB_MAX     10000      /* o limite da caderneta (CADERNETA_LIMITE) */

/* A copia da caderneta, uma so para as duas telas: refeita quando ela
   grava (cadgui_versao muda a cada gravacao e a cada troca). */
static FreguesAVL lista[TAB_MAX];
static int qtd;
static unsigned versao = (unsigned)-1;

static void atualizar_copia(void) {
    if (versao == cadgui_versao()) return;
    versao = cadgui_versao();
    qtd = cadgui_mural(lista, TAB_MAX);
}

int tabela_fregueses_quantos(void) {
    atualizar_copia();
    return qtd;
}

int tabela_fregueses_linhas(Rectangle area) {
    int n = (int)((area.height - TAB_CAB_ALT - 4.0f - TAB_RODAPE_ALT) / TAB_LINHA_ALT);
    return n < 1 ? 1 : n;
}

void tabela_fregueses_abrir(TabelaFregueses *t) {
    t->rolagem = 0;
    t->focar = 1;
}

void tabela_fregueses_rolar(TabelaFregueses *t, Rectangle area, int passo) {
    int linhas = tabela_fregueses_linhas(area), max;
    atualizar_copia();
    max = qtd > linhas ? qtd - linhas : 0;
    if (passo != 0) t->focar = 0;   /* quem rola escolheu onde ficar */
    t->rolagem += passo;
    if (t->rolagem > max) t->rolagem = max;
    if (t->rolagem < 0) t->rolagem = 0;
}

void tabela_fregueses_atualizar(TabelaFregueses *t, Rectangle area, Vector2 mouse) {
    float roda = GetMouseWheelMove();
    int linhas = tabela_fregueses_linhas(area), passo = 0;
    if (ui_sobre(area, mouse) && roda != 0.0f) passo = roda > 0 ? -1 : 1;
    if (IsKeyPressed(KEY_DOWN) || IsKeyPressedRepeat(KEY_DOWN)) passo = 1;
    if (IsKeyPressed(KEY_UP) || IsKeyPressedRepeat(KEY_UP)) passo = -1;
    if (IsKeyPressed(KEY_PAGE_DOWN)) passo = linhas;
    if (IsKeyPressed(KEY_PAGE_UP)) passo = -linhas;
    if (passo != 0) tabela_fregueses_rolar(t, area, passo);
}

/* O tom de uma linha: a cor do ULTIMO time do freguês (times_gui), viva
   se ele jogou a ultima partida desta sessao, apagada se outra pessoa
   jogou, normal se ainda nao houve partida; sem time, neutra. */
typedef enum { LINHA_NEUTRA, LINHA_NORMAL, LINHA_VIVA, LINHA_APAGADA } TomLinha;
typedef struct {
    TomLinha tom;
    Color faixa, contorno, icone, texto;
} EstiloLinha;

static EstiloLinha estilo_da_linha(const char *nome) {
    EstiloLinha e = { LINHA_NEUTRA, BLANK, BLANK, (Color){ 120, 108, 96, 255 }, TEMA_COR_TEXTO };
    int time = times_gui_time(nome);
    if (time != 0 && time != 1) return e;
    if (!times_gui_tem_destaque()) {
        e.tom = LINHA_NORMAL;
        e.faixa = time == 0 ? TEMA_MURAL_AZUL : TEMA_MURAL_VERMELHO;
        e.icone = ColorBrightness(e.faixa, 0.45f);
    } else if (times_gui_destacado(nome)) {
        e.tom = LINHA_VIVA;
        e.faixa = time == 0 ? TEMA_MURAL_AZUL_VIVO : TEMA_MURAL_VERMELHO_VIVO;
        e.contorno = time == 0 ? TEMA_MURAL_AZUL_CONTORNO : TEMA_MURAL_VERMELHO_CONTORNO;
        e.icone = e.contorno;
    } else {
        e.tom = LINHA_APAGADA;
        e.faixa = time == 0 ? TEMA_MURAL_AZUL_APAGADO : TEMA_MURAL_VERMELHO_APAGADO;
        e.icone = ColorBrightness(e.faixa, 0.55f);
        e.texto = TEMA_COR_TEXTO_2;   /* um pouco mais fraco, ainda dentro do contraste */
    }
    return e;
}

/* As colunas de numeros, da direita para a esquerda: cada uma com a
   largura do proprio cabecalho (no minimo a de 3 algarismos), centradas. */
static const char *const COL_NOME[4] = { "PARTIDAS", "MÃOS GANHAS", "TRUCOS PEDIDOS", "CORREU" };
static void colunas(Rectangle area, float centro[4]) {
    float x = area.x + area.width - TAB_BARRA - 24.0f;
    for (int c = 3; c >= 0; c--) {
        float w = ui_medir(FONTE_TEXTO, COL_NOME[c], 28.0f, 1.0f).x;
        if (w < 100.0f) w = 100.0f;
        centro[c] = x - w * 0.5f;
        x -= w + TAB_COL_FOLGA;
    }
}

static void mensagem(Rectangle area, const char *texto, float alfa) {
    ui_texto(texto, area.x + area.width * 0.5f, area.y + area.height * 0.45f - 18.0f, 36.0f,
             Fade(TEMA_COR_TEXTO_2, alfa));
}

void tabela_fregueses_desenhar(TabelaFregueses *t, Rectangle area, float alfa, float tempo) {
    float col[4], y, x0 = area.x, largura = area.width - TAB_BARRA - 14.0f;
    int n, linhas = tabela_fregueses_linhas(area);
    if (cadgui_estado() != CADGUI_ABERTA) {
        mensagem(area, cadgui_estado() == CADGUI_ILEGIVEL ? "A caderneta.txt não pôde ser lida" : "Sem caderneta nesta mesa",
                 alfa);
        return;
    }
    n = tabela_fregueses_quantos();
    if (n == 0) {
        mensagem(area, "Nenhum freguês ainda. Jogue a primeira partida.", alfa);
        return;
    }
    if (t->focar) {
        /* depois de uma partida: se o primeiro dos quatro esta fora da
           janela (com a lista no topo), rola ate eles (os quatro centrados
           se cabem juntos; senao, o primeiro no topo). Sem partida nesta
           sessao, fica no topo. */
        int primeira = -1, ultima = -1;
        for (int i = 0; i < n; i++)
            if (times_gui_destacado(lista[i].nome)) {
                if (primeira < 0) primeira = i;
                ultima = i;
            }
        t->rolagem = 0;
        if (primeira >= linhas) {
            int vao = linhas - (ultima - primeira + 1);
            t->rolagem = vao >= 0 ? primeira - vao / 2 : primeira;
        }
        t->focar = 0;
    }
    tabela_fregueses_rolar(t, area, 0);   /* a caderneta pode ter encolhido */
    colunas(area, col);

    /* cabecalho fixo */
    ui_escrever(FONTE_TEXTO, "FREGUÊS", (Vector2){ x0 + 16.0f, area.y + 8.0f }, 28.0f, 1.0f, Fade(TEMA_COR_TEXTO_2, alfa));
    for (int c = 0; c < 4; c++) ui_texto(COL_NOME[c], col[c], area.y + 8.0f, 28.0f, Fade(TEMA_COR_TEXTO_2, alfa));
    DrawRectangle((int)x0, (int)(area.y + TAB_CAB_ALT - 4.0f), (int)largura, 2, Fade(TEMA_COR_MOLDURA, 0.6f * alfa));

    y = area.y + TAB_CAB_ALT + 4.0f;
    for (int k = 0; k < linhas && t->rolagem + k < n; k++) {
        const FreguesAVL *f = &lista[t->rolagem + k];
        EstiloLinha e = estilo_da_linha(f->nome);
        float u = alfa * anima_suave((tempo - 0.10f - k * 0.06f) / 0.25f);   /* as linhas entram uma a uma */
        Rectangle faixa = { x0, y + 3.0f, largura, TAB_LINHA_ALT - 6.0f };
        float meio = y + TAB_LINHA_ALT * 0.5f;
        unsigned long long v[4] = { f->partidas_jogadas, f->maos_ganhas, f->trucos_pedidos, f->vezes_correu };
        /* a faixa na cor do time (opaca: a leitura mede o texto contra ela),
           o contorno claro so nos vivos; sem time, a zebra discreta */
        if (e.tom != LINHA_NEUTRA) DrawRectangleRounded(faixa, 0.3f, 8, Fade(e.faixa, u));
        else if ((t->rolagem + k) % 2 == 0) DrawRectangleRounded(faixa, 0.3f, 8, Fade(BLACK, 0.22f * u));
        if (e.tom == LINHA_VIVA) DrawRectangleRoundedLinesEx(faixa, 0.3f, 8, 2.0f, Fade(e.contorno, u));
        /* o icone: sempre as duas iniciais, no tom da linha (o retrato e da
           cadeira, e o mural lista nomes, nao cadeiras) */
        retrato_iniciais(f->nome, (Vector2){ x0 + 38.0f, meio }, TAB_ICONE_RAIO, e.icone, u);
        ui_escrever(FONTE_TEXTO, f->nome, (Vector2){ x0 + 76.0f, meio - 17.0f }, 34.0f, 1.0f, Fade(e.texto, u));
        for (int c = 0; c < 4; c++)
            ui_titulo(TextFormat("%llu", v[c]), col[c], meio - 22.0f, 44.0f, Fade(e.texto, u));
        y += TAB_LINHA_ALT;
    }

    /* barra de rolagem e rodape, so quando nao cabe tudo */
    if (n > linhas) {
        Rectangle trilho = { area.x + area.width - TAB_BARRA, area.y + TAB_CAB_ALT + 8.0f, TAB_BARRA,
                             linhas * TAB_LINHA_ALT - 8.0f };
        float alt = trilho.height * linhas / n, livre;
        float pos;
        if (alt < 24.0f) alt = 24.0f;
        livre = trilho.height - alt;
        pos = livre * t->rolagem / (float)(n - linhas);
        DrawRectangleRounded(trilho, 1.0f, 6, Fade(BLACK, 0.35f * alfa));
        DrawRectangleRounded((Rectangle){ trilho.x, trilho.y + pos, trilho.width, alt }, 1.0f, 6, Fade(TEMA_COR_MOLDURA, alfa));
        ui_escrever(FONTE_TEXTO, TextFormat("%d a %d de %d", t->rolagem + 1, t->rolagem + linhas, n),
                    (Vector2){ x0 + 16.0f, area.y + TAB_CAB_ALT + 4.0f + linhas * TAB_LINHA_ALT + 4.0f }, 26.0f, 1.0f,
                    Fade(TEMA_COR_TEXTO_2, alfa));
    }
}
