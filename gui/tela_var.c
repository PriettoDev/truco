#include <stdio.h>
#include "tela_var.h"
#include "ui.h"
#include "tela.h"
#include "retrato.h"
#include "desenho_cartas.h"
#include "bar.h"

#define VAR_QUADRO ((Rectangle){ 60, 30, 1800, 890 })
#define VAR_CARTA_L 170.0f

static UiBotao botaoAnterior, botaoProxima, botaoFechar;

Rectangle var_area_quadro(void) { return VAR_QUADRO; }
Rectangle var_area_anterior(void) { return (Rectangle){ 330, 950, 340, 100 }; }
Rectangle var_area_fechar(void) { return (Rectangle){ 790, 950, 340, 100 }; }
Rectangle var_area_proxima(void) { return (Rectangle){ 1250, 950, 340, 100 }; }

void var_atualizar(Jogo *j, Vector2 mouse, float dt) {
    int clique = IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && jogo_aceita_entrada(j);
    int temAnterior = voltarVar(j->varAtual) != NULL, temProxima = avancarVar(j->varAtual) != NULL;
    int ant = ui_botao_atualizar(&botaoAnterior, var_area_anterior(), temAnterior, mouse, clique, dt);
    int prox = ui_botao_atualizar(&botaoProxima, var_area_proxima(), temProxima, mouse, clique, dt);
    int fechar = ui_botao_atualizar(&botaoFechar, var_area_fechar(), 1, mouse, clique, dt);
    SetMouseCursor((ui_sobre(var_area_anterior(), mouse) && temAnterior) || (ui_sobre(var_area_proxima(), mouse) && temProxima) ||
                           ui_sobre(var_area_fechar(), mouse)
                       ? MOUSE_CURSOR_POINTING_HAND : MOUSE_CURSOR_DEFAULT);
    if (IsKeyPressed(KEY_LEFT) || IsKeyPressedRepeat(KEY_LEFT)) ant = 1;
    if (IsKeyPressed(KEY_RIGHT) || IsKeyPressedRepeat(KEY_RIGHT)) prox = 1;
    if (IsKeyPressed(KEY_ESCAPE)) fechar = 1;
    if (ant) jogo_var_voltar(j);
    if (prox) jogo_var_avancar(j);
    if (fechar) jogo_fechar_var(j);
}

static const char *nome_do_pedido(int valor) {
    return valor == 3 ? "TRUCO" : (valor == 6 ? "SEIS" : (valor == 12 ? "DOZE" : TextFormat("%d", valor)));
}

/* Uma linha da negociacao, como foi registrada (historico 1/2 para a
   dupla; o jogador pelo indice 0 a 3). */
static const char *texto_do_evento(const EventoAposta *ev) {
    const char *quem = partida_nome(ev->indiceJogador);
    switch (ev->tipo) {
    case VAR_PEDIU_TRUCO:
    case VAR_PEDIU_SEIS:
    case VAR_PEDIU_DOZE:
        return TextFormat("%s pediu %s (de %d para %d)", quem, nome_do_pedido(ev->valorSolicitado), ev->valorAnterior,
                          ev->valorSolicitado);
    case VAR_ACEITOU:
        return TextFormat("%s aceitou: a mão passou a valer %d", quem, ev->valorSolicitado);
    case VAR_CORREU:
        return TextFormat("%s correu", quem);
    }
    return "";
}

/* A carta que levou a rodada: a mais forte (com a manilha da vira) da dupla
   que venceu; -1 no empate, na corrida ou sem vencedor. */
static int carta_vencedora(const RegistroRodada *r) {
    int melhor = -1, forca = -1;
    if (r->encerradaPorCorrida || (r->duplaVencedora != 1 && r->duplaVencedora != 2)) return -1;
    for (int i = 0; i < r->qtdJogadas; i++) {
        int s = r->indicesJogadores[i], f = carta_forca(r->cartas[i], r->manilha_da_vira);
        if (s % 2 == r->duplaVencedora - 1 && f > forca) {
            forca = f;
            melhor = i;
        }
    }
    return melhor;
}

void var_desenhar(const Jogo *j) {
    const RegistroRodada *r;
    Rectangle q = VAR_QUADRO;
    float cx = q.x + q.width * 0.5f;
    int pos, total, vence;
    if (!j->vendoVar || !j->varAtual) return;
    r = &j->varAtual->info;
    jogo_var_posicao(j, &pos, &total);
    vence = carta_vencedora(r);

    /* opaca: nada da mesa (nem a mao de ninguem) aparece por tras */
    bar_desenhar(j->tempo, 1.0f, 0);
    DrawRectangle(0, 0, TELA_LARGURA, TELA_ALTURA, Fade(BLACK, 0.55f));
    ui_painel(q);

    /* cabecalho: VAR, mao e rodada, a posicao e a vira */
    ui_titulo("VAR", q.x + 130.0f, q.y + 30.0f, 72.0f, TEMA_COR_MOLDURA);
    ui_titulo(TextFormat("Mão %d · Rodada %d", r->numeroMao, r->numeroRodada), cx, q.y + 34.0f, 56.0f, TEMA_COR_TEXTO);
    ui_texto(TextFormat("rodada %d de %d da partida · a mão valia %d", pos, total, r->valorMao), cx, q.y + 100.0f, 30.0f,
             TEMA_COR_TEXTO_2);
    {
        Rectangle v = { q.x + q.width - 160.0f, q.y + 36.0f, 84.0f, 126.0f };
        desenho_carta_face(r->vira, v);
        ui_titulo("VIRA", v.x + v.width * 0.5f, v.y + v.height + 6.0f, 30.0f, TEMA_COR_MOLDURA);
    }

    /* as cartas na ordem em que foram jogadas */
    {
        float passo = 330.0f, x0 = cx - passo * 1.5f, y = q.y + 250.0f;
        for (int i = 0; i < 4; i++) {
            float x = x0 + i * passo;
            Rectangle carta = { x - VAR_CARTA_L * 0.5f, y + 74.0f, VAR_CARTA_L, VAR_CARTA_L * DESENHO_CARTA_PROPORCAO };
            ui_texto(TextFormat("%dª", i + 1), x, y - 46.0f, 28.0f, TEMA_COR_TEXTO_2);
            if (i >= r->qtdJogadas) {
                DrawRectangleRoundedLinesEx(carta, 0.08f, 6, 2.0f, Fade(TEMA_COR_TEXTO_2, 0.5f));
                ui_texto(r->encerradaPorCorrida ? "não jogou" : "—", x, carta.y + carta.height * 0.5f - 16.0f, 28.0f,
                         TEMA_COR_TEXTO_2);
                continue;
            }
            {
                int s = r->indicesJogadores[i];
                retrato_desenhar_ex(s, partida_nome(s), (Vector2){ x - 110.0f, y + 26.0f }, 26.0f, 3.0f, 1.0f);
                ui_texto_que_cabe(partida_nome(s), x + 18.0f, y + 10.0f, 30.0f, 230.0f, tema_cor_texto_da_dupla(s % 2));
                if (i == vence) {
                    DrawRectangleRounded((Rectangle){ carta.x - 12, carta.y - 12, carta.width + 24, carta.height + 24 },
                                         0.1f, 8, Fade(TEMA_COR_MOLDURA, 0.55f));
                }
                desenho_carta_face(r->cartas[i], carta);
                if (i == vence) {
                    Rectangle chip = { x - 80.0f, carta.y + carta.height + 14.0f, 160.0f, 44.0f };
                    DrawRectangleRounded(chip, 0.4f, 8, TEMA_COR_MOLDURA);
                    ui_titulo("VENCEU", x, chip.y + 7.0f, 30.0f, (Color){ 30, 20, 12, 255 });
                }
            }
        }
    }

    /* o resultado da rodada */
    {
        const char *res = "";
        Color cor = TEMA_COR_TEXTO;
        if (r->encerradaPorCorrida) {
            int d = r->duplaVencedora - 1;
            res = TextFormat("%s levou a mão: a outra dupla correu", d == 0 || d == 1 ? partida_nome_do_time(d) : "");
            cor = d == 0 || d == 1 ? tema_cor_texto_da_dupla(d) : TEMA_COR_TEXTO;
        } else if (r->duplaVencedora == 0) {
            res = "Rodada empatada";
        } else if (r->duplaVencedora == 1 || r->duplaVencedora == 2) {
            res = TextFormat("Rodada: %s", partida_nome_do_time(r->duplaVencedora - 1));
            cor = tema_cor_texto_da_dupla(r->duplaVencedora - 1);
        }
        ui_titulo_que_cabe(res, cx, q.y + 640.0f, 50.0f, q.width - 120.0f, cor);
    }

    /* a negociacao da aposta nesta rodada */
    {
        float y = q.y + 714.0f;
        if (r->qtdEventos == 0) {
            ui_texto("Sem pedido de truco nesta rodada", cx, y + 20.0f, 30.0f, TEMA_COR_TEXTO_2);
        } else {
            ui_texto("NEGOCIAÇÃO", cx, y, 28.0f, TEMA_COR_MOLDURA);
            /* ate 4 linhas numa coluna; mais que isso (o maximo do VAR e 8),
               duas colunas */
            int duas = r->qtdEventos > 4;
            for (int k = 0; k < r->qtdEventos && k < VAR_MAX_EVENTOS; k++) {
                float x = duas ? cx + (k < 4 ? -440.0f : 440.0f) : cx;
                ui_texto_que_cabe(texto_do_evento(&r->eventos[k]), x, y + 36.0f + (k % 4) * 34.0f, 28.0f,
                                  duas ? 840.0f : q.width - 160.0f, TEMA_COR_TEXTO);
            }
        }
    }

    ui_botao_desenhar(&botaoAnterior, var_area_anterior(), "ANTERIOR", UI_COR_BOTAO_SAIR, 44.0f,
                      voltarVar(j->varAtual) != NULL);
    ui_botao_desenhar(&botaoFechar, var_area_fechar(), "FECHAR", UI_COR_BOTAO_JOGAR, 44.0f, 1);
    ui_botao_desenhar(&botaoProxima, var_area_proxima(), "PRÓXIMA", UI_COR_BOTAO_SAIR, 44.0f, avancarVar(j->varAtual) != NULL);
}
