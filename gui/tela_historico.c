#include <stdio.h>
#include "tela_historico.h"
#include "tabela_fregueses.h"
#include "ui.h"
#include "tela.h"
#include "tema.h"
#include "anima.h"
#include "rlgl.h"

/* A janela no meio da tela: grande o bastante para 7 linhas da tabela,
   com o menu aparecendo borrado em volta. */
#define HIST_JANELA ((Rectangle){ 240, 90, 1440, 900 })

static UiBotao botaoFechar;
static TabelaFregueses tabela;
static int abertaAntes;

Rectangle historico_area_janela(void) { return HIST_JANELA; }
Rectangle historico_area_fechar(void) {
    Rectangle q = HIST_JANELA;
    return (Rectangle){ q.x + q.width * 0.5f - 160.0f, q.y + q.height - 116.0f, 320.0f, 84.0f };
}
Rectangle historico_area_tabela(void) {
    Rectangle q = HIST_JANELA;
    return (Rectangle){ q.x + 60.0f, q.y + 184.0f, q.width - 120.0f, q.height - 184.0f - 136.0f };
}

float historico_entrada(const Jogo *j) {
    return j->vendoHistorico ? anima_suave(j->tempoHistorico / ANIMA_HISTORICO_ENTRADA) : 0.0f;
}

int historico_atualizar(Jogo *j, Vector2 mouse, float dt) {
    int clique = IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
    int pode = jogo_aceita_entrada(j) && j->tempoHistorico >= ANIMA_HISTORICO_ENTRADA * 0.5f;
    int fechar = ui_botao_atualizar(&botaoFechar, historico_area_fechar(), pode, mouse, clique, dt);
    if (!abertaAntes) {   /* cada abertura comeca no topo, rolada ate quem esta no menu */
        tabela_fregueses_abrir(&tabela);
        abertaAntes = 1;
    }
    tabela_fregueses_atualizar(&tabela, historico_area_tabela(), mouse);
    SetMouseCursor(pode && ui_sobre(historico_area_fechar(), mouse) ? MOUSE_CURSOR_POINTING_HAND : MOUSE_CURSOR_DEFAULT);
    /* ESC, o FECHAR ou um clique fora da janela */
    if (IsKeyPressed(KEY_ESCAPE)) fechar = 1;
    if (pode && clique && !ui_sobre(HIST_JANELA, mouse)) fechar = 1;
    if (fechar && jogo_fechar_historico(j)) {
        abertaAntes = 0;
        return 1;
    }
    return 0;
}

void historico_desenhar(const Jogo *j) {
    Rectangle q = HIST_JANELA;
    float e = historico_entrada(j), cx = q.x + q.width * 0.5f, cy = q.y + q.height * 0.5f;
    float escala = 0.94f + 0.06f * e;
    char nomes[4][NOME_TAMANHO];
    DestaqueFregueses d;
    /* os 4 nomes do menu, arrumados como no JOGAR: quem vai sentar na mesa
       aparece na cor do time */
    for (int c = 0; c < JOGO_CAMPOS; c++) {
        int s = jogo_assento_do_campo(c);
        if (s < 0) continue;
        snprintf(nomes[s], NOME_TAMANHO, "%s", j->campo[c]);
        nome_arrumar(nomes[s], jogo_padrao_do_campo(c));
        d.nomes[s] = nomes[s];
    }
    if (e <= 0.0f) return;
    rlDrawRenderBatchActive();
    rlPushMatrix();
    rlTranslatef(cx, cy + (1.0f - e) * 30.0f, 0.0f);
    rlScalef(escala, escala, 1.0f);
    rlTranslatef(-cx, -cy, 0.0f);
    /* o quadro de bar com a sombra de painel grande (ui_quadro): o plano da
       frente salta do menu borrado */
    ui_painel_ex(q, e);
    ui_titulo("HISTÓRICO", cx, q.y + 44.0f, 84.0f, Fade(TEMA_COR_MOLDURA, e));
    ui_texto("Mural do Bar", cx, q.y + 132.0f, 34.0f, Fade(TEMA_COR_TEXTO_2, e));
    tabela_fregueses_desenhar(&tabela, historico_area_tabela(), &d, e, j->tempoHistorico);
    ui_botao_com_dica(&botaoFechar, historico_area_fechar(), "FECHAR", "ESC", UI_COR_BOTAO_SAIR, 46.0f,
                      jogo_aceita_entrada(j));
    rlDrawRenderBatchActive();
    rlPopMatrix();
}
