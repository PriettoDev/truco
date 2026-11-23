#include <stdio.h>
#include "tela_fim.h"
#include "ui.h"
#include "tela.h"
#include "retrato.h"
#include "estatisticas.h"
#include "anima.h"

#define FIM_ENTRADA 0.40f   /* a tela entra por cima da mesa */

/* Um quadro so, na largura toda, com duas abas (ESTATISTICAS e MURAL DO
   BAR). As estatisticas sao frente a frente: o time azul a esquerda, o nome
   da estatistica no meio, o vermelho a direita, como no placar. */
#define FIM_QUADRO    ((Rectangle){ 60, 200, 1800, 700 })
#define FIM_ABA_LARG  212.0f   /* as duas abas no alto do quadro, entre as colunas dos times */
#define FIM_ABA_ALT    56.0f
#define FIM_LINHA_PASSO 104.0f /* uma linha a cada 104 px: 76 de faixa e 28 de folga */
#define FIM_LINHA_ALT  76.0f
#define FIM_MEIO_LARG 440.0f   /* a coluna dos nomes das estatisticas */

static UiBotao botaoRevanche, botaoMenu, botaoSair, botaoAba[2];
static int aba;              /* 0 = ESTATISTICAS, 1 = MURAL DO BAR */
static int abaDaPartida = -1;   /* cada partida nova abre nas estatisticas */

Rectangle fim_area_revanche(void) { return (Rectangle){ 430, 920, 380, 100 }; }
Rectangle fim_area_menu(void) { return (Rectangle){ 840, 920, 420, 100 }; }
Rectangle fim_area_sair(void) { return (Rectangle){ 1290, 920, 200, 100 }; }
Rectangle fim_area_aba(int i) {
    Rectangle q = FIM_QUADRO;
    float meio = q.x + q.width * 0.5f;
    return (Rectangle){ i == 0 ? meio - FIM_ABA_LARG - 6.0f : meio + 6.0f, q.y + 40.0f, FIM_ABA_LARG, FIM_ABA_ALT };
}

void fim_mostrar_aba(int i) {
    aba = (i == 1);
}

static int ativo(const Jogo *j) {
    return j->tempo >= FIM_ENTRADA && j->partida->tempoNoEstado >= PARTIDA_TEMPO_TRAVA && jogo_aceita_entrada(j);
}

AcaoFim fim_atualizar(const Jogo *j, Vector2 mouse, float dt) {
    int clique = IsMouseButtonPressed(MOUSE_BUTTON_LEFT), pode = ativo(j), sobre = 0;
    int revanche = ui_botao_atualizar(&botaoRevanche, fim_area_revanche(), pode, mouse, clique, dt);
    int menu = ui_botao_atualizar(&botaoMenu, fim_area_menu(), pode, mouse, clique, dt);
    int sair = ui_botao_atualizar(&botaoSair, fim_area_sair(), pode, mouse, clique, dt);
    if (abaDaPartida != j->partidas) {
        abaDaPartida = j->partidas;
        aba = 0;
    }
    for (int i = 0; i < 2; i++) {
        if (ui_botao_atualizar(&botaoAba[i], fim_area_aba(i), pode && aba != i, mouse, clique, dt)) aba = i;
        sobre |= pode && aba != i && ui_sobre(fim_area_aba(i), mouse);
    }
    sobre |= pode && (ui_sobre(fim_area_revanche(), mouse) || ui_sobre(fim_area_menu(), mouse) ||
                      ui_sobre(fim_area_sair(), mouse));
    SetMouseCursor(sobre ? MOUSE_CURSOR_POINTING_HAND : MOUSE_CURSOR_DEFAULT);
    if (pode && (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_KP_ENTER))) revanche = 1;
    if (pode && IsKeyPressed(KEY_TAB)) aba = !aba;
    if (revanche) return FIM_REVANCHE;
    if (menu) return FIM_MENU;
    if (sair) return FIM_SAIR;
    return FIM_NADA;
}

static Color cor_cheia(int dupla) {
    return dupla == 0 ? TEMA_COR_DUPLA_A : TEMA_COR_DUPLA_B;
}

/* Uma aba: a escolhida e dourada com texto escuro (parte do quadro); a
   outra e escura, e clicavel. */
static void desenhar_aba(int i, const char *rotulo, float a) {
    Rectangle r = fim_area_aba(i);
    int escolhida = (aba == i);
    float d = botaoAba[i].destaque;
    Color fundo = escolhida ? TEMA_COR_MOLDURA : ColorBrightness((Color){ 52, 44, 36, 255 }, 0.3f * d);
    Color texto = escolhida ? (Color){ 30, 20, 12, 255 } : TEMA_COR_TEXTO;
    DrawRectangleRounded(r, 0.3f, 8, Fade(fundo, a));
    if (!escolhida) DrawRectangleRoundedLinesEx(r, 0.3f, 8, 2.0f, Fade(TEMA_COR_MOLDURA, a));
    ui_titulo_que_cabe(rotulo, r.x + r.width * 0.5f, r.y + (r.height - 30.0f) * 0.5f, 30.0f, r.width - 16.0f, Fade(texto, a));
}

/* Uma linha frente a frente: o valor de cada time sobre um fundo leve na
   cor dele, o nome no meio. Valor NULL: um traco (nao se aplica). */
static void linha(float y, const char *nome, const char *azul, const char *vermelho, float a) {
    Rectangle q = FIM_QUADRO;
    float meio = q.x + q.width * 0.5f;
    float lado = (q.width - 80.0f - FIM_MEIO_LARG) * 0.5f;
    Rectangle esq = { q.x + 40.0f, y, lado, FIM_LINHA_ALT };
    Rectangle dir = { meio + FIM_MEIO_LARG * 0.5f, y, lado, FIM_LINHA_ALT };
    const char *v[2] = { azul ? azul : "—", vermelho ? vermelho : "—" };
    Rectangle lados[2] = { esq, dir };
    for (int d = 0; d < 2; d++) {
        DrawRectangleRounded(lados[d], 0.25f, 8, Fade(ColorBrightness(cor_cheia(d), -0.45f), 0.85f * a));
        ui_titulo(v[d], lados[d].x + lados[d].width * 0.5f, y + (FIM_LINHA_ALT - 60.0f) * 0.5f, 60.0f,
                  Fade(TEMA_COR_TEXTO, a));
    }
    ui_texto(nome, meio, y + (FIM_LINHA_ALT - 32.0f) * 0.5f, 32.0f, Fade(TEMA_COR_TEXTO_2, a));
}

/* "X de Y" (corridas de quantos pedidos o time respondeu); sem pedido
   respondido, o traco. */
static const char *taxa(char *buf, int n, int corridas, int respostas) {
    if (respostas == 0) return NULL;
    snprintf(buf, (size_t)n, "%d de %d", corridas, respostas);
    return buf;
}

/* Em cima de cada coluna: o nome do time e os pontos finais dele, grandes
   (o placar final mora aqui, sem repetir o nome do time em outra linha). */
static void cabecalho(const PartidaGui *p, float a) {
    Rectangle q = FIM_QUADRO;
    float lado = (q.width - 80.0f - FIM_MEIO_LARG) * 0.5f;
    for (int d = 0; d < 2; d++) {
        float cx = d == 0 ? q.x + 40.0f + lado * 0.5f : q.x + q.width - 40.0f - lado * 0.5f;
        float y = q.y + 34.0f;
        Color cor = tema_cor_texto_da_dupla(d);
        const char *pts = TextFormat("%d", partida_pontos(p, d));
        float wp = ui_medir(FONTE_TITULO, pts, 76.0f, 1.0f).x;
        /* nome e pontos lado a lado, centrados na coluna */
        float wn = ui_medir(FONTE_TITULO, partida_nome_do_time(d), 44.0f, 1.0f).x;
        if (wn > lado - wp - 60.0f) wn = lado - wp - 60.0f;
        ui_titulo_que_cabe(partida_nome_do_time(d), cx - (wp + 24.0f) * 0.5f, y + 18.0f, 44.0f, lado - wp - 60.0f,
                           Fade(cor, a));
        ui_titulo(pts, cx + (wn + 24.0f) * 0.5f, y, 76.0f, Fade(TEMA_COR_TEXTO, a));
    }
}

static void aba_estatisticas(const PartidaGui *p, float a) {
    Rectangle q = FIM_QUADRO;
    EstatisticasPartida e;
    char m[2][8], t[2][8], c[2][16], x[2][8];
    float topo = q.y + 140.0f, fundo = q.y + q.height - 30.0f;
    estatisticas_calcular(p->historico, &e);
    for (int d = 0; d < 2; d++) {
        snprintf(m[d], sizeof m[d], "%d", e.maosGanhas[d]);
        snprintf(t[d], sizeof t[d], "%d", e.pedidosTime[d]);
        snprintf(x[d], sizeof x[d], "%d", e.maiorMao[d]);
    }
    cabecalho(p, a);
    if (e.pedidos == 0) {
        /* Sem truco: so as duas linhas que valem, centradas na altura que
           sobra no quadro, e a nota embaixo delas. */
        float bloco = FIM_LINHA_PASSO + FIM_LINHA_ALT + 26.0f + 40.0f;
        float y = topo + (fundo - topo - bloco) * 0.5f;
        linha(y, "MÃOS GANHAS", m[0], m[1], a);
        linha(y + FIM_LINHA_PASSO, "MAIOR MÃO LEVADA", e.maiorMao[0] > 0 ? x[0] : NULL, e.maiorMao[1] > 0 ? x[1] : NULL,
              a);
        ui_texto("Ninguém pediu truco nesta partida", q.x + q.width * 0.5f, y + FIM_LINHA_PASSO + FIM_LINHA_ALT + 26.0f,
                 32.0f, Fade(TEMA_COR_TEXTO_2, a));
        return;
    }
    {
        float y = topo + (fundo - topo - (3 * FIM_LINHA_PASSO + FIM_LINHA_ALT)) * 0.5f;
        linha(y, "MÃOS GANHAS", m[0], m[1], a);
        linha(y + FIM_LINHA_PASSO, "TRUCOS PEDIDOS", t[0], t[1], a);
        linha(y + 2 * FIM_LINHA_PASSO, "CORRERAM DO TRUCO", taxa(c[0], 16, e.corridasTime[0], e.respondeuTime[0]),
              taxa(c[1], 16, e.corridasTime[1], e.respondeuTime[1]), a);
        linha(y + 3 * FIM_LINHA_PASSO, "MAIOR MÃO LEVADA", e.maiorMao[0] > 0 ? x[0] : NULL,
              e.maiorMao[1] > 0 ? x[1] : NULL, a);
    }
}

/* Reservado: a caderneta e o mural sao modulos dos colegas, que ainda nao
   existem. */
static void aba_mural(float a) {
    Rectangle q = FIM_QUADRO;
    ui_texto("aguardando a caderneta", q.x + q.width * 0.5f, q.y + q.height * 0.5f, 40.0f, Fade(TEMA_COR_TEXTO_2, a));
}

void fim_desenhar(const Jogo *j) {
    const PartidaGui *p = j->partida;
    int d = p->duplaVencedoraPartida;
    float a = anima_suave(j->tempo / FIM_ENTRADA), cx = TELA_LARGURA * 0.5f;
    Color cor = tema_cor_texto_da_dupla(d);
    if (d != 0 && d != 1) return;

    ui_fundo(a);
    /* FAIXA DO TOPO, baixa: o time vencedor com os dois retratos dos lados e
       os jogadores. O placar final fica no alto das colunas do quadro. */
    ui_texto("FIM DE PARTIDA", cx, 18.0f, 32.0f, Fade(TEMA_COR_MOLDURA, a));
    ui_titulo_que_cabe(partida_nome_do_time(d), cx, 52.0f, 84.0f, 900.0f, Fade(cor, a));
    retrato_desenhar_ex(d, partida_nome(d), (Vector2){ cx - 560.0f, 100.0f }, 50.0f, 5.0f, a);
    retrato_desenhar_ex(d + 2, partida_nome(d + 2), (Vector2){ cx + 560.0f, 100.0f }, 50.0f, 5.0f, a);
    ui_texto_que_cabe(TextFormat("%s e %s venceram!", partida_nome(d), partida_nome(d + 2)), cx, 142.0f, 36.0f, 1100.0f,
                      Fade(TEMA_COR_TEXTO, a));

    ui_painel_ex(FIM_QUADRO, a);
    desenhar_aba(0, "ESTATÍSTICAS", a);
    desenhar_aba(1, "MURAL DO BAR", a);
    if (aba == 0) aba_estatisticas(p, a);
    else aba_mural(a);

    ui_botao_desenhar(&botaoRevanche, fim_area_revanche(), "REVANCHE", UI_COR_BOTAO_JOGAR, 50.0f, ativo(j));
    ui_botao_desenhar(&botaoMenu, fim_area_menu(), "MENU PRINCIPAL", UI_COR_BOTAO_SAIR, 46.0f, ativo(j));
    ui_botao_desenhar(&botaoSair, fim_area_sair(), "SAIR", UI_COR_BOTAO_SAIR, 50.0f, ativo(j));
}
