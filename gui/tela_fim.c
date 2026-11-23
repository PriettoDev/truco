#include <stdio.h>
#include "tela_fim.h"
#include "ui.h"
#include "tela.h"
#include "retrato.h"
#include "estatisticas.h"
#include "anima.h"

#define FIM_ENTRADA      0.40f   /* a tela entra por cima da mesa */
#define FIM_PAINEL_ESTAT ((Rectangle){ 150, 430, 780, 440 })
#define FIM_PAINEL_MURAL ((Rectangle){ 990, 430, 780, 440 })

static UiBotao botaoRevanche, botaoMenu, botaoSair;

Rectangle fim_area_revanche(void) { return (Rectangle){ 430, 920, 380, 100 }; }
Rectangle fim_area_menu(void) { return (Rectangle){ 840, 920, 420, 100 }; }
Rectangle fim_area_sair(void) { return (Rectangle){ 1290, 920, 200, 100 }; }

static int ativo(const Jogo *j) {
    return j->tempo >= FIM_ENTRADA && j->partida->tempoNoEstado >= PARTIDA_TEMPO_TRAVA && jogo_aceita_entrada(j);
}

AcaoFim fim_atualizar(const Jogo *j, Vector2 mouse, float dt) {
    int clique = IsMouseButtonPressed(MOUSE_BUTTON_LEFT), pode = ativo(j);
    int revanche = ui_botao_atualizar(&botaoRevanche, fim_area_revanche(), pode, mouse, clique, dt);
    int menu = ui_botao_atualizar(&botaoMenu, fim_area_menu(), pode, mouse, clique, dt);
    int sair = ui_botao_atualizar(&botaoSair, fim_area_sair(), pode, mouse, clique, dt);
    SetMouseCursor(pode && (ui_sobre(fim_area_revanche(), mouse) || ui_sobre(fim_area_menu(), mouse) ||
                            ui_sobre(fim_area_sair(), mouse))
                       ? MOUSE_CURSOR_POINTING_HAND : MOUSE_CURSOR_DEFAULT);
    if (pode && (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_KP_ENTER))) revanche = 1;
    if (revanche) return FIM_REVANCHE;
    if (menu) return FIM_MENU;
    if (sair) return FIM_SAIR;
    return FIM_NADA;
}

/* texto na cor do time: o tom claro, que passa na regra de leitura */
static Color cor_do_time(int dupla) {
    return tema_cor_texto_da_dupla(dupla);
}

/* As estatisticas da partida, do historico. */
static void painel_estatisticas(const PartidaGui *p, float a) {
    Rectangle r = FIM_PAINEL_ESTAT;
    float cx = r.x + r.width * 0.5f, y = r.y + 96.0f;
    EstatisticasPartida e;
    estatisticas_calcular(p->historico, &e);
    ui_painel_ex(r, a);
    ui_titulo("ESTATÍSTICAS", cx, r.y + 26.0f, 46.0f, Fade(TEMA_COR_MOLDURA, a));

    ui_texto("Mão mais cara", cx, y, 32.0f, Fade(TEMA_COR_TEXTO_2, a));
    if (e.valor > 0) {
        ui_titulo_que_cabe(TextFormat("Mão %d valeu %d %s", e.numeroMao, e.valor, e.valor == 1 ? "ponto" : "pontos"), cx,
                           y + 38.0f, 46.0f, r.width - 60.0f, Fade(TEMA_COR_TEXTO, a));
        ui_texto_que_cabe(TextFormat("levada por %s", partida_nome_do_time(e.dupla)), cx, y + 92.0f, 34.0f,
                          r.width - 60.0f, Fade(cor_do_time(e.dupla), a));
    } else {
        ui_texto("nenhuma mão foi levada", cx, y + 44.0f, 34.0f, Fade(TEMA_COR_TEXTO, a));
    }

    y += 156.0f;
    ui_texto("Correram do truco", cx, y, 32.0f, Fade(TEMA_COR_TEXTO_2, a));
    if (e.pedidos == 0) {
        ui_texto("Ninguém pediu truco nesta partida", cx, y + 60.0f, 36.0f, Fade(TEMA_COR_TEXTO, a));
        return;
    }
    for (int s = 0; s < 4; s++) {
        /* duas colunas: o time azul a esquerda, o vermelho a direita, como
           no placar; a taxa conta so os pedidos que o jogador respondeu */
        float col = r.x + (s % 2 == 0 ? r.width * 0.27f : r.width * 0.73f);
        float yy = y + 42.0f + (s / 2) * 70.0f;
        const char *taxa = e.respondeu[s] == 0 ? "nenhum pedido"
                                               : TextFormat("correu %d de %d", e.corridas[s], e.respondeu[s]);
        ui_texto_que_cabe(partida_nome(s), col, yy, 32.0f, r.width * 0.44f, Fade(cor_do_time(s % 2), a));
        ui_texto(taxa, col, yy + 32.0f, 28.0f, Fade(TEMA_COR_TEXTO_2, a));
    }
}

/* Reservado: a caderneta e o mural sao modulos dos colegas, que ainda nao
   existem. */
static void painel_mural(float a) {
    Rectangle r = FIM_PAINEL_MURAL;
    float cx = r.x + r.width * 0.5f;
    ui_painel_ex(r, a);
    ui_titulo("MURAL DO BAR", cx, r.y + 26.0f, 46.0f, Fade(TEMA_COR_MOLDURA, a));
    ui_texto("aguardando a caderneta", cx, r.y + r.height * 0.5f - 20.0f, 36.0f, Fade(TEMA_COR_TEXTO_2, a));
}

void fim_desenhar(const Jogo *j) {
    const PartidaGui *p = j->partida;
    int d = p->duplaVencedoraPartida;
    float a = anima_suave(j->tempo / FIM_ENTRADA), cx = TELA_LARGURA * 0.5f;
    Color cor = cor_do_time(d);
    if (d != 0 && d != 1) return;

    ui_fundo(a);
    ui_texto("FIM DE PARTIDA", cx, 40.0f, 40.0f, Fade(TEMA_COR_MOLDURA, a));
    /* o time vencedor, com os retratos dos dois jogadores dos lados */
    ui_titulo_que_cabe(partida_nome_do_time(d), cx, 86.0f, 120.0f, 1240.0f, Fade(cor, a));
    retrato_desenhar_ex(d, partida_nome(d), (Vector2){ 200.0f, 170.0f }, 74.0f, 6.0f, a);
    retrato_desenhar_ex(d + 2, partida_nome(d + 2), (Vector2){ TELA_LARGURA - 200.0f, 170.0f }, 74.0f, 6.0f, a);
    ui_texto_que_cabe(TextFormat("%s e %s venceram!", partida_nome(d), partida_nome(d + 2)), cx, 222.0f, 46.0f, 1240.0f,
                      Fade(TEMA_COR_TEXTO, a));

    /* o placar final dos dois times: azul a esquerda, vermelho a direita */
    ui_texto_que_cabe(partida_nome_do_time(0), cx - 380.0f, 320.0f, 50.0f, 520.0f, Fade(TEMA_COR_TEXTO_A, a));
    ui_texto_que_cabe(partida_nome_do_time(1), cx + 380.0f, 320.0f, 50.0f, 520.0f, Fade(TEMA_COR_TEXTO_B, a));
    ui_titulo(TextFormat("%d  x  %d", partida_pontos(p, 0), partida_pontos(p, 1)), cx, 296.0f, 96.0f,
              Fade(TEMA_COR_TEXTO, a));

    painel_estatisticas(p, a);
    painel_mural(a);
    ui_botao_desenhar(&botaoRevanche, fim_area_revanche(), "REVANCHE", UI_COR_BOTAO_JOGAR, 50.0f, ativo(j));
    ui_botao_desenhar(&botaoMenu, fim_area_menu(), "MENU PRINCIPAL", UI_COR_BOTAO_SAIR, 46.0f, ativo(j));
    ui_botao_desenhar(&botaoSair, fim_area_sair(), "SAIR", UI_COR_BOTAO_SAIR, 50.0f, ativo(j));
}
