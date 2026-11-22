#include <stddef.h>   /* NULL: mao empatada nao tem dupla vencedora */

#include "telas_partida.h"
#include "tela.h"
#include "recursos.h"
#include "retrato.h"
#include "hud.h"   /* cor neutra do empate, a mesma das bolinhas do placar */
#include "ui.h"    /* paineis e textos: as pecas de todas as telas */
#include "rodada.h"   /* EMPATE */

static const Color COR_COBERTURA = {  18,  14,  12, 246 };   /* quase opaca: nada da mesa vaza */
static const Color COR_MOLDURA   = { 214, 170,  80, 255 };
static const Color COR_TEXTO     = { 245, 236, 214, 255 };

/* Caixa do personagem na cobertura: no meio, acima do nome. */
#define COBERTURA_PERSONAGEM ((Rectangle){ 760, 120, 400, 520 })

/* Fim de partida: os dois vencedores lado a lado, acima do texto. */
#define FIM_PERSONAGEM_A ((Rectangle){ 520, 80, 400, 470 })
#define FIM_PERSONAGEM_B ((Rectangle){ 1000, 80, 400, 470 })

#define TEMPO_SURGIR 0.2f   /* plaquinha da rodada aparece aos poucos */

static void texto_em(Font fonte, const char *texto, float cx, float y, float tamanho, Color cor) {
    Vector2 medida = MeasureTextEx(fonte, texto, tamanho, 1.0f);
    DrawTextEx(fonte, texto, (Vector2){ cx - medida.x * 0.5f, y }, tamanho, 1.0f, cor);
}

static void texto_centro(Font fonte, const char *texto, float y, float tamanho, Color cor) {
    texto_em(fonte, texto, TELA_LARGURA * 0.5f, y, tamanho, cor);
}

/* Sem corpos na mesa: as telas mostram o retrato grande, com anel na cor
   da dupla, no meio da caixa que antes era do personagem. */
static void personagem_de_frente_ex(int assento, const char *nome, Rectangle caixa, float alfa) {
    float raio = (caixa.width < caixa.height ? caixa.width : caixa.height) * 0.42f;
    retrato_desenhar_ex(assento, nome, (Vector2){ caixa.x + caixa.width * 0.5f, caixa.y + caixa.height * 0.55f },
                        raio, raio * 0.07f, alfa);
}

static void personagem_de_frente(int assento, const char *nome, Rectangle caixa) {
    personagem_de_frente_ex(assento, nome, caixa, 1.0f);
}

/* Multiplica o alfa que a cor ja tem (a cobertura e quase opaca, nao
   opaca: Fade trocaria o 246 por 255). */
static Color com_alfa(Color c, float alfa) {
    c.a = (unsigned char)(c.a * alfa);
    return c;
}

/* O convite para clicar acende no fim da trava (nas coberturas, quando a
   camera termina de girar): enquanto esta apagado, clicar nao adianta, e a
   tela mostra isso sem precisar de aviso. */
#define CONVITE_ACENDER 0.25f
static float convite(float tempo, float trava) {
    float a = (tempo - (trava - CONVITE_ACENDER)) / CONVITE_ACENDER;
    return a < 0.0f ? 0.0f : (a > 1.0f ? 1.0f : a);
}

/* Entrada das coberturas: de 0 a 1 em TELAS_TEMPO_ENTRADA, comecando e
   terminando devagar. */
static float entrada(float tempo) {
    float a = tempo / TELAS_TEMPO_ENTRADA;
    if (a < 0.0f) a = 0.0f;   /* a cobertura pode esperar a mao baixar (tempo negativo) */
    if (a > 1.0f) a = 1.0f;
    return a * a * (3.0f - 2.0f * a);
}

/* Painel atras do recado da troca de jogador: a mesa borrada aparece em
   volta, mas o texto fica sempre legivel. */
#define PAINEL_TROCA ((Rectangle){ 560, 70, 800, 900 })
static void painel_da_troca(float a) {
    ui_painel_ex(PAINEL_TROCA, a);
}

void telas_cobertura(int assento, const char *nome, const char *resumo, Color corResumo, float tempo, float trava) {
    Font texto = recurso_fonte(FONTE_TEXTO);
    /* Entra aos poucos (TELAS_TEMPO_ENTRADA), por cima da mesa que borra e
       gira por baixo (main_gui.c). O convite so acende quando a camera
       chega, junto com o fim da trava. */
    float a = entrada(tempo);

    painel_da_troca(a);
    /* O retrato grande diz de longe de quem e a vez, antes do nome. */
    personagem_de_frente_ex(assento, nome, COBERTURA_PERSONAGEM, a);
    texto_centro(texto, "VEZ DE", 670.0f, 40.0f, com_alfa(COR_MOLDURA, a));
    ui_titulo_que_cabe(nome, TELA_LARGURA * 0.5f, 714.0f, 110.0f, PAINEL_TROCA.width - 60.0f, com_alfa(COR_TEXTO, a));
    if (resumo != NULL && resumo[0] != '\0')
        ui_texto_que_cabe(resumo, TELA_LARGURA * 0.5f, 836.0f, 40.0f, PAINEL_TROCA.width - 60.0f, com_alfa(corResumo, 0.9f * a));
    texto_centro(texto, "clique ou ESPAÇO para ver suas cartas", 904.0f, 40.0f,
                 Fade(COR_MOLDURA, a * convite(tempo, trava)));
}

void telas_resultado_rodada(int resultado, const char *nomeTime, float tempo) {
    Font texto = recurso_fonte(FONTE_TEXTO);
    Rectangle r = TELAS_RESULTADO_RODADA;
    float cx = r.x + r.width * 0.5f;
    float a = tempo / TEMPO_SURGIR;
    const char *rotulo = "Empate";
    Color cor = HUD_COR_EMPATE;

    if (a > 1.0f) a = 1.0f;
    if (resultado == 0 || resultado == 1) {
        rotulo = nomeTime;
        cor = resultado == 0 ? TEMA_COR_DUPLA_A : TEMA_COR_DUPLA_B;
    }
    ui_painel_ex(r, a);
    DrawRectangleRoundedLinesEx(r, 0.08f, 12, 4.0f, Fade(cor, a));   /* a moldura na cor de quem levou */
    if (resultado == 0 || resultado == 1) texto_em(texto, "Rodada:", cx, r.y + 12.0f, 36.0f, Fade(COR_TEXTO, a));
    ui_titulo_que_cabe(rotulo, cx, r.y + (resultado == 0 || resultado == 1 ? 56.0f : 32.0f), 70.0f, r.width - 30.0f,
                       Fade(cor, a));
}

void telas_fim_mao(int dupla, const char *nomeTime, const char *jogadores, const char *correram, int pontos,
                   float tempo, float trava) {
    Font texto = recurso_fonte(FONTE_TEXTO);
    /* Termina em y 580, acima da cruz (que comeca em 606): a ultima rodada,
       com o realce de quem ganhou, continua aparecendo embaixo. */
    Rectangle faixa = { 0, 260, TELA_LARGURA, 320 };
    float cx = TELA_LARGURA * 0.5f;

    /* A mesa continua visivel por baixo (a ultima rodada e o placar), so
       mais escura: o recado e o que importa agora. */
    DrawRectangle(0, 0, TELA_LARGURA, TELA_ALTURA, Fade(BLACK, 0.45f));
    DrawRectangleRec(faixa, TEMA_COR_PAINEL);
    DrawLineEx((Vector2){ 0, faixa.y }, (Vector2){ TELA_LARGURA, faixa.y }, 4.0f, COR_MOLDURA);
    DrawLineEx((Vector2){ 0, faixa.y + faixa.height }, (Vector2){ TELA_LARGURA, faixa.y + faixa.height },
               4.0f, COR_MOLDURA);

    texto_centro(texto, "FIM DA MÃO", faixa.y + 24.0f, 38.0f, COR_MOLDURA);
    if (dupla != 0 && dupla != 1) {
        ui_titulo("Mão empatada: ninguém pontua", cx, faixa.y + 92.0f, 84.0f, COR_TEXTO);
    } else {
        Color cor = dupla == 0 ? TEMA_COR_DUPLA_A : TEMA_COR_DUPLA_B;
        ui_titulo_que_cabe(nomeTime, cx, faixa.y + 70.0f, 90.0f, 1600.0f, cor);
        ui_texto_que_cabe(TextFormat("%s levaram %d %s", jogadores, pontos, pontos == 1 ? "ponto" : "pontos"), cx,
                          faixa.y + 166.0f, 46.0f, 1700.0f, COR_TEXTO);
        /* Dupla e plural: "Dona Marlene e Kiko correram do truco". */
        if (correram != NULL)
            ui_texto_que_cabe(TextFormat("%s correram do truco", correram), cx, faixa.y + 216.0f, 34.0f, 1700.0f,
                              Fade(COR_TEXTO, 0.75f));
    }
    texto_centro(texto, "clique ou ESPAÇO para continuar", faixa.y + 262.0f, 34.0f,
                 Fade(COR_MOLDURA, convite(tempo, trava)));
}

void telas_fim_partida(int assentoA, const char *nomeA, int assentoB, const char *nomeB,
                       const char *timeVencedor, Color corTime,
                       int pontosVencedora, int pontosPerdedora, float tempo, float trava) {
    Font titulo = recurso_fonte(FONTE_TITULO);
    Font texto = recurso_fonte(FONTE_TEXTO);

    /* Opaca como a cobertura: a partida acabou, a mesa nao interessa mais. */
    DrawRectangle(0, 0, TELA_LARGURA, TELA_ALTURA, COR_COBERTURA);
    personagem_de_frente(assentoA, nomeA, FIM_PERSONAGEM_A);
    personagem_de_frente(assentoB, nomeB, FIM_PERSONAGEM_B);

    texto_centro(texto, "FIM DE PARTIDA", 580.0f, 44.0f, COR_MOLDURA);
    ui_titulo_que_cabe(timeVencedor, TELA_LARGURA * 0.5f, 632.0f, 100.0f, 1600.0f, corTime);
    ui_texto_que_cabe(TextFormat("%s e %s venceram!", nomeA, nomeB), TELA_LARGURA * 0.5f, 744.0f, 52.0f, 1700.0f,
                      COR_TEXTO);
    texto_centro(titulo, TextFormat("%d x %d", pontosVencedora, pontosPerdedora), 812.0f, 72.0f,
                 COR_MOLDURA);
    texto_centro(texto, "clique para jogar de novo", 940.0f, 46.0f,
                 Fade(COR_TEXTO, convite(tempo, trava)));
}

/* ----------------------------------------------------------------- truco */

static const Color COR_TRUCO = { 236, 92, 44, 255 };   /* laranja do botao de pedir */

#define TEMPO_ENTRAR 0.25f   /* a palavra do anuncio entra crescendo */

void telas_anuncio_pedido(const char *nomePediu, Color corPediu, const char *nomeValor, float tempo) {
    Font titulo = recurso_fonte(FONTE_TITULO);
    Font texto = recurso_fonte(FONTE_TEXTO);
    const char *palavra = TextFormat("%s!", nomeValor);
    float a = tempo / TEMPO_ENTRAR, tamanho;
    Vector2 medida, pos;

    if (a > 1.0f) a = 1.0f;
    /* Entra grande e assenta (1,4x ate 1x): chama o olho de toda a mesa,
       como o grito de truco. */
    tamanho = 230.0f * (1.4f - 0.4f * a);
    medida = MeasureTextEx(titulo, palavra, tamanho, 1.0f);
    pos = (Vector2){ TELA_LARGURA * 0.5f - medida.x * 0.5f, 470.0f - medida.y * 0.5f };

    DrawRectangle(0, 0, TELA_LARGURA, TELA_ALTURA, Fade(BLACK, 0.45f * a));
    /* quem pediu, na cor do time dele */
    texto_centro(texto, TextFormat("%s pediu", nomePediu), 250.0f, 56.0f, Fade(corPediu, a));
    /* Sombra em vez de contorno: a fonte de titulo ja e grossa. */
    DrawTextEx(titulo, palavra, (Vector2){ pos.x + 8.0f, pos.y + 10.0f }, tamanho, 1.0f, Fade(BLACK, 0.6f * a));
    DrawTextEx(titulo, palavra, pos, tamanho, 1.0f, Fade(COR_TRUCO, a));
}

void telas_cobertura_resposta(int assentoResponde, const char *nomeResponde, const char *nomePediu,
                              const char *nomeValor, float tempo, float trava) {
    Font texto = recurso_fonte(FONTE_TEXTO);
    float a = entrada(tempo);

    /* Mesmo jeito da cobertura: por cima da mesa borrada e girando. */
    painel_da_troca(a);
    personagem_de_frente_ex(assentoResponde, nomeResponde, (Rectangle){ 760, 60, 400, 460 }, a);
    ui_titulo_que_cabe(TextFormat("%s pediu %s!", nomePediu, nomeValor), TELA_LARGURA * 0.5f, 540.0f, 64.0f,
                       PAINEL_TROCA.width - 60.0f, com_alfa(COR_TRUCO, a));
    texto_centro(texto, "VEZ DE", 650.0f, 40.0f, com_alfa(COR_MOLDURA, a));
    ui_titulo_que_cabe(nomeResponde, TELA_LARGURA * 0.5f, 694.0f, 110.0f, PAINEL_TROCA.width - 60.0f, com_alfa(COR_TEXTO, a));
    texto_centro(texto, "responder", 820.0f, 46.0f, com_alfa(COR_MOLDURA, a));
    texto_centro(texto, "clique ou ESPAÇO para ver suas cartas", 904.0f, 40.0f,
                 Fade(COR_MOLDURA, a * convite(tempo, trava)));
}

void telas_pedido_pendente(const char *nomePediu, const char *nomeValor) {
    Font titulo = recurso_fonte(FONTE_TITULO);
    Rectangle r = TELAS_RESULTADO_RODADA;
    float cx = r.x + r.width * 0.5f;

    ui_painel(r);
    DrawRectangleRoundedLinesEx(r, 0.08f, 12, 4.0f, COR_TRUCO);
    ui_texto_que_cabe(TextFormat("%s pediu", nomePediu), cx, r.y + 14.0f, 32.0f, r.width - 30.0f, COR_TEXTO);
    texto_em(titulo, TextFormat("%s!", nomeValor), cx, r.y + 52.0f, 74.0f, COR_TRUCO);
}
