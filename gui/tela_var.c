#include <stdio.h>
#include "tela_var.h"
#include "ui.h"
#include "tela.h"
#include "retrato.h"
#include "desenho_cartas.h"
#include "bar.h"

/*
 * LAYOUT DO VAR, de cima para baixo, tudo dentro do quadro:
 *   cabecalho numa linha: "VAR", "Mao N · Rodada N", a vira pequena e
 *   "valia N"; as 4 cartas centralizadas na ordem em que foram jogadas,
 *   com o retrato e o nome de quem jogou em cima de cada uma; a linha do
 *   resultado; a negociacao como linha do tempo de fichas; os pontinhos da
 *   posicao na partida e o FECHAR. Setas grandes nas laterais.
 * A conferencia de leitura (leitura.c) confere que nada sai do quadro, com 8
 * fichas na negociacao (o maximo do historico).
 */
#define VAR_QUADRO     ((Rectangle){ 60, 30, 1800, 1020 })
#define VAR_BORDA      UI_QUADRO_BORDA
#define VAR_CABECALHO  110.0f   /* y do meio da linha do cabecalho */
#define VAR_RETRATO_Y  232.0f   /* centro dos retratos de quem jogou */
#define VAR_RETRATO_R   34.0f
#define VAR_NOME_Y     276.0f
#define VAR_CARTA_Y    326.0f
#define VAR_CARTA_L    164.0f
#define VAR_PASSO      300.0f   /* entre os centros das cartas */
#define VAR_RESULTADO_Y 662.0f
#define VAR_FICHAS_Y   764.0f   /* meio da linha do tempo */
#define VAR_FICHA_A     60.0f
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
Rectangle var_area_fechar(void) { return (Rectangle){ 960.0f - 170.0f, 900.0f, 340.0f, 96.0f }; }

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

/* "VAR", "Mao N · Rodada N", a vira pequena e "valia N", numa linha so,
   centrada no quadro. */
static void cabecalho(const RegistroRodada *r, float cx) {
    const float tVar = 64.0f, tMao = 50.0f, tValia = 40.0f, folga = 44.0f;
    const float lv = 56.0f, av = lv * DESENHO_CARTA_PROPORCAO;
    const char *mao = TextFormat("Mão %d · Rodada %d", r->numeroMao, r->numeroRodada);
    char valia[24];
    float wVar = ui_medir(FONTE_TITULO, "VAR", tVar, 1.0f).x, wMao, wValia, total, x, y = VAR_QUADRO.y + VAR_CABECALHO;
    char maoCopia[48];
    snprintf(maoCopia, sizeof maoCopia, "%s", mao);   /* TextFormat reaproveita o buffer */
    snprintf(valia, sizeof valia, "valia %d", r->valorMao);
    wMao = ui_medir(FONTE_TITULO, maoCopia, tMao, 1.0f).x;
    wValia = ui_medir(FONTE_TEXTO, valia, tValia, 1.0f).x;
    total = wVar + folga + wMao + folga + lv + 18.0f + wValia;
    x = cx - total * 0.5f;
    ui_escrever(FONTE_TITULO, "VAR", (Vector2){ x, y - tVar * 0.5f }, tVar, 1.0f, TEMA_COR_MOLDURA);
    x += wVar + folga;
    ui_escrever(FONTE_TITULO, maoCopia, (Vector2){ x, y - tMao * 0.5f }, tMao, 1.0f, TEMA_COR_TEXTO);
    x += wMao + folga;
    {
        Rectangle v = { x, y - av * 0.5f, lv, av };
        desenho_carta_face(r->vira, v);
        ui_leitura_elemento(v, "vira do VAR");
    }
    x += lv + 18.0f;
    ui_escrever(FONTE_TEXTO, valia, (Vector2){ x, y - tValia * 0.5f }, tValia, 1.0f, TEMA_COR_TEXTO_2);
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
            if (esmaece) DrawRectangleRounded(carta, 0.08f, 6, Fade((Color){ 20, 26, 24, 255 }, 0.42f));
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

/* Uma ficha: retrato pequeno de quem agiu e a palavra. tam = letra. */
#define FICHA_RAIO  20.0f
#define FICHA_FOLGA 12.0f
static float largura_ficha(const char *palavra, float tam) {
    return FICHA_FOLGA + 2 * FICHA_RAIO + 10.0f + ui_medir(FONTE_TITULO, palavra, tam, 1.0f).x + FICHA_FOLGA + 4.0f;
}

static void ficha(const EventoAposta *ev, float x, float y, float tam) {
    const char *p = palavra_do_evento(ev);
    int s = ev->indiceJogador;
    float w = largura_ficha(p, tam);
    Rectangle f = { x, y - VAR_FICHA_A * 0.5f, w, VAR_FICHA_A };
    int pedido = ev->tipo == VAR_PEDIU_TRUCO || ev->tipo == VAR_PEDIU_SEIS || ev->tipo == VAR_PEDIU_DOZE;
    Color fundo = pedido ? (Color){ 112, 34, 18, 255 } : (ev->tipo == VAR_ACEITOU ? (Color){ 26, 84, 44, 255 }
                                                                                   : (Color){ 84, 64, 54, 255 });
    DrawRectangleRounded(f, 0.5f, 10, fundo);
    DrawRectangleRoundedLinesEx(f, 0.5f, 10, 2.5f, tema_cor_da_dupla(s));
    ui_leitura_elemento(f, p);
    retrato_desenhar_ex(s, partida_nome(s), (Vector2){ f.x + FICHA_FOLGA + FICHA_RAIO, y }, FICHA_RAIO, 0.0f, 1.0f);
    ui_escrever(FONTE_TITULO, p, (Vector2){ f.x + FICHA_FOLGA + 2 * FICHA_RAIO + 10.0f, y - tam * 0.5f }, tam, 1.0f,
                TEMA_COR_TEXTO);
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
    const float tam = 30.0f, disponivel = VAR_QUADRO.width - 2 * VAR_BORDA - 40.0f;
    float soma = 0.0f, seta = 52.0f, total, x;
    int n = r->qtdEventos < VAR_MAX_EVENTOS ? r->qtdEventos : VAR_MAX_EVENTOS;
    if (n <= 0) return;
    for (int k = 0; k < n; k++) soma += largura_ficha(palavra_do_evento(&r->eventos[k]), tam);
    if (n > 1 && soma + seta * (n - 1) > disponivel) seta = (disponivel - soma) / (n - 1);
    if (seta < 22.0f) seta = 22.0f;
    total = soma + seta * (n - 1);
    x = cx - total * 0.5f;
    for (int k = 0; k < n; k++) {
        float w = largura_ficha(palavra_do_evento(&r->eventos[k]), tam);
        ficha(&r->eventos[k], x, VAR_QUADRO.y + VAR_FICHAS_Y, tam);
        x += w;
        if (k + 1 < n) setinha(x, VAR_QUADRO.y + VAR_FICHAS_Y, seta);
        x += seta;
    }
}

/* ------------------------------------------------------- navegacao */

/* Seta grande lateral: um botao com o triangulo desenhado, e a tecla da
   seta embaixo dele. */
static void seta_lateral(const UiBotao *b, Rectangle r, int direita, int ativo, float tempo) {
    float cx = r.x + r.width * 0.5f, cy = r.y + r.height * 0.5f, s = r.width * 0.26f * (1.0f + 0.05f * b->destaque);
    Color cor = ativo ? TEMA_COR_TEXTO : Fade(TEMA_COR_TEXTO, 0.45f);
    ui_botao_desenhar(b, r, "", (Color){ 84, 64, 54, 255 }, 30.0f, ativo);
    if (direita) DrawTriangle((Vector2){ cx + s, cy }, (Vector2){ cx - s * 0.7f, cy - s * 1.2f }, (Vector2){ cx - s * 0.7f, cy + s * 1.2f }, cor);
    else DrawTriangle((Vector2){ cx - s, cy }, (Vector2){ cx + s * 0.7f, cy + s * 1.2f }, (Vector2){ cx + s * 0.7f, cy - s * 1.2f }, cor);
    if (ativo) ui_tecla(direita ? ">" : "<", (Vector2){ cx, r.y + r.height + 56.0f }, 62.0f, 0.0f, 1.0f);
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
    bar_desenhar(j->tempo, 1.0f, 0);
    DrawRectangle(0, 0, TELA_LARGURA, TELA_ALTURA, Fade(BLACK, 0.55f));
    ui_painel(q);

    cabecalho(r, cx);
    cartas(r, cx);
    resultado(r, cx);
    linha_do_tempo(r, cx);
    pontinhos(pos, total, cx);

    seta_lateral(&botaoAnterior, var_area_anterior(), 0, voltarVar(j->varAtual) != NULL, j->tempo);
    seta_lateral(&botaoProxima, var_area_proxima(), 1, avancarVar(j->varAtual) != NULL, j->tempo);
    ui_botao_desenhar(&botaoFechar, var_area_fechar(), "FECHAR", UI_COR_BOTAO_JOGAR, 44.0f, 1);
    {
        Rectangle f = var_area_fechar();
        ui_tecla("ESC", (Vector2){ f.x + f.width + 70.0f, f.y + f.height * 0.5f }, 62.0f, 0.0f, 1.0f);
    }
}
