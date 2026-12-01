#include <stdio.h>
#include "tela_var.h"
#include "ui.h"
#include "tela.h"
#include "retrato.h"
#include "desenho_cartas.h"
#include "bar.h"
#include "ficha.h"

/*
 * LAYOUT DO VAR, de cima para baixo, tudo dentro do quadro:
 *   cabecalho em tres blocos (selo VAR, "MAO N · RODADA N", a vira e a
 *   ficha VALE N) e uma linha fina; as 4 cartas centralizadas na ordem em que foram jogadas,
 *   com o retrato e o nome de quem jogou em cima de cada uma; a linha do
 *   resultado; a negociacao como linha do tempo de fichas; os pontinhos da
 *   posicao na partida e o FECHAR. Setas grandes nas laterais.
 * A conferencia de leitura (leitura.c) confere que nada sai do quadro, com 8
 * fichas na negociacao (o maximo do historico).
 */
#define VAR_QUADRO     ((Rectangle){ 60, 30, 1800, 1020 })
#define VAR_BORDA      UI_QUADRO_BORDA
#define VAR_CABECALHO  100.0f   /* y do meio da linha do cabecalho */
#define VAR_LINHA_Y    180.0f   /* a linha fina entre o cabecalho e as cartas */
#define VAR_RETRATO_Y  232.0f   /* centro dos retratos de quem jogou */
#define VAR_RETRATO_R   34.0f
#define VAR_NOME_Y     276.0f
#define VAR_CARTA_Y    326.0f
#define VAR_CARTA_L    164.0f
#define VAR_PASSO      300.0f   /* entre os centros das cartas */
#define VAR_RESULTADO_Y 662.0f
#define VAR_FICHAS_Y   764.0f   /* meio da linha do tempo */
#define VAR_PONTOS_Y   850.0f
#define VAR_SETA       ((Vector2){ 120.0f, 200.0f })   /* largura e altura das setas laterais */

static UiBotao botaoAnterior, botaoProxima, botaoFechar;

Rectangle var_area_quadro(void) { return VAR_QUADRO; }
Rectangle var_area_anterior(void) {
    Rectangle q = VAR_QUADRO;
    return (Rectangle){ q.x + VAR_BORDA + 24.0f, VAR_CARTA_Y + VAR_CARTA_L * DESENHO_CARTA_PROPORCAO * 0.5f - VAR_SETA.y * 0.5f,
                        VAR_SETA.x, VAR_SETA.y };
}
Rectangle var_area_proxima(void) {
    Rectangle q = VAR_QUADRO, a = var_area_anterior();
    return (Rectangle){ q.x + q.width - VAR_BORDA - 24.0f - VAR_SETA.x, a.y, VAR_SETA.x, VAR_SETA.y };
}
Rectangle var_area_fechar(void) { return (Rectangle){ 960.0f - 190.0f, 900.0f, 380.0f, 96.0f }; }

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

/* A palavra de cada ficha da negociacao. */
static const char *palavra_do_evento(const EventoAposta *ev) {
    switch (ev->tipo) {
    case VAR_PEDIU_TRUCO: return "TRUCO";
    case VAR_PEDIU_SEIS: return "SEIS";
    case VAR_PEDIU_DOZE: return "DOZE";
    case VAR_ACEITOU: return "ACEITOU";
    case VAR_CORREU: return "CORREU";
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

/* --------------------------------------------------------- cabecalho */

/* CABECALHO EM TRES BLOCOS: a esquerda o selo VAR; no centro "MAO N ·
   RODADA N", grande; a direita a vira (com a plaquinha VIRA, como no guia
   das cartas mais fortes) e a ficha dourada VALE N, igual a do placar. Uma
   linha fina separa o cabecalho das cartas. */
#define CHIP_ESCURO ((Color){ 30, 20, 12, 255 })
static void cabecalho(const RegistroRodada *r, float cx) {
    Rectangle q = VAR_QUADRO;
    float y = q.y + VAR_CABECALHO, esq = q.x + VAR_BORDA + 36.0f, dir = q.x + q.width - VAR_BORDA - 36.0f;
    {   /* o selo */
        Rectangle selo = { esq, y - 40.0f, 170.0f, 80.0f };
        DrawRectangleRounded(selo, 0.3f, 8, (Color){ 26, 20, 16, 255 });
        DrawRectangleRoundedLinesEx(selo, 0.3f, 8, 3.0f, TEMA_COR_MOLDURA);
        ui_leitura_elemento(selo, "selo VAR");
        ui_titulo("VAR", selo.x + selo.width * 0.5f, y - 30.0f, 60.0f, TEMA_COR_MOLDURA);
    }
    ui_titulo_que_cabe(TextFormat("MÃO %d · RODADA %d", r->numeroMao, r->numeroRodada), cx, y - 33.0f, 66.0f, 900.0f,
                       TEMA_COR_TEXTO);
    {   /* a ficha VALE e, a esquerda dela, a vira com a plaquinha */
        Rectangle chip = { dir - 128.0f, y - 44.0f, 128.0f, 88.0f };
        const float lv = 62.0f, av = lv * DESENHO_CARTA_PROPORCAO;
        Rectangle v = { chip.x - 22.0f - lv, y - av * 0.5f, lv, av };
        Rectangle placa = { v.x - 4.0f, v.y + v.height - 34.0f, lv + 8.0f, 34.0f };
        DrawRectangleRounded(chip, 0.3f, 8, TEMA_COR_MOLDURA);
        ui_leitura_elemento(chip, "ficha VALE");
        ui_escrever(FONTE_TEXTO, "VALE", (Vector2){ chip.x + (chip.width - ui_medir(FONTE_TEXTO, "VALE", 26.0f, 2.0f).x) * 0.5f,
                                                    chip.y + 6.0f }, 26.0f, 2.0f, CHIP_ESCURO);
        ui_titulo(TextFormat("%d", r->valorMao), chip.x + chip.width * 0.5f, chip.y + 32.0f, 52.0f, CHIP_ESCURO);
        desenho_carta_face(r->vira, v);
        ui_leitura_elemento(v, "vira do VAR");
        ui_sombra_peca(placa, 1.0f);
        DrawRectangleRounded(placa, 0.4f, 6, (Color){ 26, 20, 16, 255 });
        DrawRectangleRoundedLinesEx(placa, 0.4f, 6, 2.0f, TEMA_COR_MOLDURA);
        ui_titulo("VIRA", placa.x + placa.width * 0.5f, placa.y + 3.0f, 28.0f, TEMA_COR_MOLDURA);
    }
    DrawLineEx((Vector2){ q.x + VAR_BORDA + 30.0f, q.y + VAR_LINHA_Y }, (Vector2){ q.x + q.width - VAR_BORDA - 30.0f, q.y + VAR_LINHA_Y },
               2.0f, Fade(TEMA_COR_TEXTO_2, 0.35f));
}

/* ------------------------------------------------------------ cartas */

static void cartas(const RegistroRodada *r, float cx) {
    int vence = carta_vencedora(r);
    float x0 = cx - VAR_PASSO * 1.5f, ac = VAR_CARTA_L * DESENHO_CARTA_PROPORCAO;
    for (int i = 0; i < 4; i++) {
        float x = x0 + i * VAR_PASSO;
        Rectangle carta = { x - VAR_CARTA_L * 0.5f, VAR_QUADRO.y + VAR_CARTA_Y, VAR_CARTA_L, ac };
        if (i >= r->qtdJogadas) {
            /* nao jogou (a mao acabou por corrida): o lugar vazio */
            DrawRectangleRoundedLinesEx(carta, 0.08f, 6, 2.0f, Fade(TEMA_COR_TEXTO_2, 0.5f));
            ui_leitura_elemento(carta, "lugar vazio");
            continue;
        }
        {
            int s = r->indicesJogadores[i], esmaece = vence >= 0 && i != vence;
            /* em cima da carta, centrados com ela: o retrato e o nome */
            retrato_desenhar_ex(s, partida_nome(s), (Vector2){ x, VAR_QUADRO.y + VAR_RETRATO_Y }, VAR_RETRATO_R, 3.0f,
                                esmaece ? 0.6f : 1.0f);
            ui_texto_que_cabe(partida_nome(s), x, VAR_QUADRO.y + VAR_NOME_Y, 30.0f, VAR_PASSO - 24.0f,
                              tema_cor_texto_da_dupla(s % 2));
            if (i == vence) {   /* a moldura dourada da vencedora */
                DrawRectangleRounded((Rectangle){ carta.x - 12, carta.y - 12, carta.width + 24, carta.height + 24 }, 0.1f, 8,
                                     Fade(TEMA_COR_MOLDURA, 0.30f));
                DrawRectangleRoundedLinesEx((Rectangle){ carta.x - 10, carta.y - 10, carta.width + 20, carta.height + 20 },
                                            0.1f, 8, 5.0f, TEMA_COR_MOLDURA);
            }
            desenho_carta_face(r->cartas[i], carta);
            ui_leitura_elemento(carta, "carta do VAR");
            /* as que perderam, um pouco esmaecidas */
            if (esmaece) DrawRectangleRounded(carta, 0.08f, 6, Fade((Color){ 20, 26, 24, 255 }, 0.22f));
            if (i == vence) {
                Rectangle chip = { x - 78.0f, carta.y + carta.height + 18.0f, 156.0f, 44.0f };
                DrawRectangleRounded(chip, 0.4f, 8, TEMA_COR_MOLDURA);
                ui_leitura_elemento(chip, "etiqueta VENCEU");
                ui_titulo("VENCEU", x, chip.y + 7.0f, 30.0f, (Color){ 30, 20, 12, 255 });
            }
        }
    }
}

/* --------------------------------------------------------- resultado */

static void resultado(const RegistroRodada *r, float cx) {
    const char *res = "";
    Color cor = TEMA_COR_TEXTO;
    int d = r->duplaVencedora - 1;   /* historico 1/2 -> 0/1 */
    if (r->encerradaPorCorrida) {
        res = TextFormat("%s levou: a outra dupla correu", d == 0 || d == 1 ? partida_nome_do_time(d) : "");
        if (d == 0 || d == 1) cor = tema_cor_texto_da_dupla(d);
    } else if (r->duplaVencedora == 0) {
        res = "Rodada empatada";
    } else if (d == 0 || d == 1) {
        res = TextFormat("Rodada: %s", partida_nome_do_time(d));
        cor = tema_cor_texto_da_dupla(d);
    }
    ui_titulo_que_cabe(res, cx, VAR_QUADRO.y + VAR_RESULTADO_Y, 46.0f, VAR_QUADRO.width - 2 * VAR_SETA.x - 120.0f, cor);
}

/* ------------------------------------------------- linha do tempo */

/* Uma ficha (ficha.c): retrato pequeno de quem agiu e a palavra. */
static void ficha(const EventoAposta *ev, float x, float y) {
    int s = ev->indiceJogador;
    TipoFicha t = ev->tipo == VAR_ACEITOU ? FICHA_ACEITOU : (ev->tipo == VAR_CORREU ? FICHA_CORREU : FICHA_PEDIDO);
    ficha_desenhar(s, partida_nome(s), palavra_do_evento(ev), t, x, y, 1.0f);
}

/* Setinha entre duas fichas (desenhada: as fontes nao tem a seta). */
static void setinha(float x, float y, float w) {
    Color c = TEMA_COR_TEXTO_2;
    DrawLineEx((Vector2){ x + 4.0f, y }, (Vector2){ x + w - 12.0f, y }, 4.0f, c);
    DrawTriangle((Vector2){ x + w - 2.0f, y }, (Vector2){ x + w - 14.0f, y - 9.0f }, (Vector2){ x + w - 14.0f, y + 9.0f }, c);
}

/* Da esquerda para a direita, ligadas por setinhas, centradas; sem
   negociacao, a linha some. Ate 8 fichas cabem numa linha: a largura
   disponivel e a do quadro, e o espaco das setas encolhe se precisar. */
static void linha_do_tempo(const RegistroRodada *r, float cx) {
    const float disponivel = VAR_QUADRO.width - 2 * VAR_BORDA - 40.0f;
    float soma = 0.0f, seta = 52.0f, total, x;
    int n = r->qtdEventos < VAR_MAX_EVENTOS ? r->qtdEventos : VAR_MAX_EVENTOS;
    if (n <= 0) return;
    for (int k = 0; k < n; k++) soma += ficha_largura(palavra_do_evento(&r->eventos[k]));
    if (n > 1 && soma + seta * (n - 1) > disponivel) seta = (disponivel - soma) / (n - 1);
    if (seta < 22.0f) seta = 22.0f;
    total = soma + seta * (n - 1);
    x = cx - total * 0.5f;
    for (int k = 0; k < n; k++) {
        float w = ficha_largura(palavra_do_evento(&r->eventos[k]));
        ficha(&r->eventos[k], x, VAR_QUADRO.y + VAR_FICHAS_Y);
        x += w;
        if (k + 1 < n) setinha(x, VAR_QUADRO.y + VAR_FICHAS_Y, seta);
        x += seta;
    }
}

/* ------------------------------------------------------- navegacao */

/* Seta grande lateral: um botao com o triangulo desenhado, e a dica da
   tecla de seta (so a tecla: o botao ja diz) embaixo dele. */
static void seta_lateral(const UiBotao *b, Rectangle r, int direita, int ativo, float tempo) {
    float cx = r.x + r.width * 0.5f, cy = r.y + r.height * 0.5f, s = r.width * 0.26f * (1.0f + 0.05f * b->destaque);
    Color cor = ativo ? TEMA_COR_TEXTO : Fade(TEMA_COR_TEXTO, 0.45f);
    ui_botao_desenhar(b, r, "", (Color){ 84, 64, 54, 255 }, 30.0f, ativo);
    if (direita) DrawTriangle((Vector2){ cx + s, cy }, (Vector2){ cx - s * 0.7f, cy - s * 1.2f }, (Vector2){ cx - s * 0.7f, cy + s * 1.2f }, cor);
    else DrawTriangle((Vector2){ cx - s, cy }, (Vector2){ cx + s * 0.7f, cy + s * 1.2f }, (Vector2){ cx + s * 0.7f, cy - s * 1.2f }, cor);
    if (ativo) ui_dica(direita ? ">" : "<", (Vector2){ cx, r.y + r.height + 20.0f + UI_DICA_TECLA * 0.5f }, 0.0f, 1.0f);
    (void)tempo;
}

/* Os pontinhos: um por rodada guardada, o da atual aceso e maior. O passo
   encolhe para caber qualquer partida numa linha. */
static void pontinhos(int pos, int total, float cx) {
    float largura = VAR_QUADRO.width - 2 * VAR_BORDA - 200.0f, passo = 26.0f, x0;
    if (total <= 0) return;
    if (passo * (total - 1) > largura) passo = largura / (total - 1);
    x0 = cx - passo * (total - 1) * 0.5f;
    for (int k = 1; k <= total; k++) {
        Vector2 c = { x0 + (k - 1) * passo, VAR_QUADRO.y + VAR_PONTOS_Y };
        if (k == pos) {
            DrawCircleV(c, 9.0f, TEMA_COR_MOLDURA);
            DrawCircleLinesV(c, 9.0f, TEMA_COR_TEXTO);
        } else {
            DrawCircleV(c, 5.0f, Fade(TEMA_COR_TEXTO_2, 0.55f));
        }
    }
    ui_leitura_elemento((Rectangle){ x0 - 9.0f, VAR_QUADRO.y + VAR_PONTOS_Y - 9.0f, passo * (total - 1) + 18.0f, 18.0f },
                        "pontinhos da posicao");
}

void var_desenhar(const Jogo *j) {
    const RegistroRodada *r;
    Rectangle q = VAR_QUADRO;
    float cx = q.x + q.width * 0.5f;
    int pos, total;
    if (!j->vendoVar || !j->varAtual) return;
    r = &j->varAtual->info;
    jogo_var_posicao(j, &pos, &total);

    /* opaca: nada da mesa (nem a mao de ninguem) aparece por tras */
    bar_desenhar(j->tempo, 1.0f);
    DrawRectangle(0, 0, TELA_LARGURA, TELA_ALTURA, Fade(BLACK, 0.55f));
    ui_cenario_escurecer(q, 1.0f);
    ui_painel_cenario(q, 1.0f);

    cabecalho(r, cx);
    cartas(r, cx);
    resultado(r, cx);
    linha_do_tempo(r, cx);
    pontinhos(pos, total, cx);

    seta_lateral(&botaoAnterior, var_area_anterior(), 0, voltarVar(j->varAtual) != NULL, j->tempo);
    seta_lateral(&botaoProxima, var_area_proxima(), 1, avancarVar(j->varAtual) != NULL, j->tempo);
    ui_botao_com_dica(&botaoFechar, var_area_fechar(), "FECHAR", "ESC", UI_COR_BOTAO_JOGAR, 44.0f, 1);
}
