#include <stdio.h>
#include "tela_mural.h"
#include "tabela_fregueses.h"
#include "ui.h"
#include "tela.h"
#include "tema.h"
#include "anima.h"
#include "rlgl.h"

/* A janela no meio da tela: grande o bastante para 7 linhas da tabela,
   com o menu aparecendo borrado em volta. */
#define MURAL_JANELA ((Rectangle){ 240, 90, 1440, 900 })

static UiBotao botaoFechar;
static TabelaFregueses tabela;
static int abertaAntes;

Rectangle mural_area_janela(void) { return MURAL_JANELA; }
Rectangle mural_area_fechar(void) {
    Rectangle q = MURAL_JANELA;
    /* acima da madeira de baixo da moldura (a lousa acaba 40 px antes da beirada) */
    return (Rectangle){ q.x + q.width * 0.5f - 160.0f, q.y + q.height - 132.0f, 320.0f, 84.0f };
}
Rectangle mural_area_tabela(void) {
    Rectangle q = MURAL_JANELA;
    return (Rectangle){ q.x + 60.0f, q.y + 184.0f, q.width - 120.0f, q.height - 184.0f - 152.0f };
}

float mural_entrada(const Jogo *j) {
    return j->vendoMural ? anima_suave(j->tempoMural / ANIMA_MURAL_ENTRADA) : 0.0f;
}

int mural_atualizar(Jogo *j, Vector2 mouse, float dt) {
    int clique = IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
    int pode = jogo_aceita_entrada(j) && j->tempoMural >= ANIMA_MURAL_ENTRADA * 0.5f;
    int fechar = ui_botao_atualizar(&botaoFechar, mural_area_fechar(), pode, mouse, clique, dt);
    if (!abertaAntes) {   /* cada abertura comeca no topo, rolada ate quem esta no menu */
        tabela_fregueses_abrir(&tabela);
        abertaAntes = 1;
    }
    tabela_fregueses_atualizar(&tabela, mural_area_tabela(), mouse);
    SetMouseCursor(pode && ui_sobre(mural_area_fechar(), mouse) ? MOUSE_CURSOR_POINTING_HAND : MOUSE_CURSOR_DEFAULT);
    /* ESC, o FECHAR ou um clique fora da janela */
    if (IsKeyPressed(KEY_ESCAPE)) fechar = 1;
    if (pode && clique && !ui_sobre(MURAL_JANELA, mouse)) fechar = 1;
    if (fechar && jogo_fechar_mural(j)) {
        abertaAntes = 0;
        return 1;
    }
    return 0;
}

void mural_desenhar(const Jogo *j) {
    Rectangle q = MURAL_JANELA;
    float e = mural_entrada(j), cx = q.x + q.width * 0.5f, cy = q.y + q.height * 0.5f;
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
    /* o quadro de bar sobre cenario (sombra forte e a moldura caramelo): o
       plano da frente salta do menu borrado, ainda mais com a mancha */
    ui_cenario_escurecer(q, e);
    ui_painel_cenario(q, e);
    ui_titulo("MURAL DO BAR", cx, q.y + 52.0f, 84.0f, Fade(TEMA_COR_MOLDURA, e));
    tabela_fregueses_desenhar(&tabela, mural_area_tabela(), &d, e, j->tempoMural);
    ui_botao_com_dica(&botaoFechar, mural_area_fechar(), "FECHAR", "ESC", UI_COR_BOTAO_SAIR, 46.0f,
                      jogo_aceita_entrada(j));
    rlDrawRenderBatchActive();
    rlPopMatrix();
}
