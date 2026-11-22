#include <stddef.h>   /* NULL: mao empatada nao tem dupla vencedora */

#include "telas_partida.h"
#include "tela.h"
#include "recursos.h"
#include "retrato.h"
#include "hud.h"   /* cor neutra do empate, a mesma das bolinhas do placar */
#include "ui.h"    /* paineis e textos: as pecas de todas as telas */
#include "rodada.h"   /* EMPATE */

#define COR_MOLDURA TEMA_COR_MOLDURA
#define COR_TEXTO   TEMA_COR_TEXTO

/* Caixa do personagem na cobertura: no meio, acima do nome. */
#define COBERTURA_PERSONAGEM ((Rectangle){ 760, 120, 400, 520 })


#define TEMPO_SURGIR 0.2f   /* plaquinha da rodada aparece aos poucos */

/* Texto centralizado (pelo ui.c, que a conferencia de leitura ve). */
static void texto_em(FonteId fonte, const char *texto, float cx, float y, float tamanho, Color cor) {
    Vector2 medida = ui_medir(fonte, texto, tamanho, 1.0f);
    ui_escrever(fonte, texto, (Vector2){ cx - medida.x * 0.5f, y }, tamanho, 1.0f, cor);
}

static void texto_centro(FonteId fonte, const char *texto, float y, float tamanho, Color cor) {
    texto_em(fonte, texto, TELA_LARGURA * 0.5f, y, tamanho, cor);
}

/* Sem corpos na mesa: as telas mostram o retrato grande, com anel na cor
   da dupla, no meio da caixa que antes era do personagem. */
static void personagem_de_frente_ex(int assento, const char *nome, Rectangle caixa, float alfa) {
    float raio = (caixa.width < caixa.height ? caixa.width : caixa.height) * 0.42f;
    retrato_desenhar_ex(assento, nome, (Vector2){ caixa.x + caixa.width * 0.5f, caixa.y + caixa.height * 0.55f },
                        raio, raio * 0.07f, alfa);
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
    const FonteId texto = FONTE_TEXTO;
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
        ui_texto_que_cabe(resumo, TELA_LARGURA * 0.5f, 836.0f, 40.0f, PAINEL_TROCA.width - 60.0f, com_alfa(corResumo, a));
    texto_centro(texto, "clique ou ESPAÇO para ver suas cartas", 904.0f, 40.0f,
                 Fade(COR_MOLDURA, a * convite(tempo, trava)));
}

void telas_resultado_rodada(int resultado, const char *nomeTime, float tempo) {
    const FonteId texto = FONTE_TEXTO;
    Rectangle r = TELAS_RESULTADO_RODADA;
    float cx = r.x + r.width * 0.5f;
    float a = tempo / TEMPO_SURGIR;
    const char *rotulo = "Empate";
    Color cor = HUD_COR_EMPATE;

    if (a > 1.0f) a = 1.0f;
    if (resultado == 0 || resultado == 1) {
        rotulo = nomeTime;
        cor = tema_cor_texto_da_dupla(resultado);
    }
    ui_painel_ex(r, a);
    DrawRectangleRoundedLinesEx(r, 0.08f, 12, 4.0f, Fade(cor, a));   /* a moldura na cor de quem levou */
    if (resultado == 0 || resultado == 1) texto_em(texto, "Rodada:", cx, r.y + 12.0f, 36.0f, Fade(COR_TEXTO, a));
    ui_titulo_que_cabe(rotulo, cx, r.y + (resultado == 0 || resultado == 1 ? 56.0f : 32.0f), 70.0f, r.width - 30.0f,
                       Fade(cor, a));
}

void telas_fim_mao(int dupla, const char *nomeTime, const char *jogadores, const char *correram, int pontos,
                   float tempo, float trava) {
    const FonteId texto = FONTE_TEXTO;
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
        Color cor = tema_cor_texto_da_dupla(dupla);
        ui_titulo_que_cabe(nomeTime, cx, faixa.y + 70.0f, 90.0f, 1600.0f, cor);
        ui_texto_que_cabe(TextFormat("%s levaram %d %s", jogadores, pontos, pontos == 1 ? "ponto" : "pontos"), cx,
                          faixa.y + 166.0f, 46.0f, 1700.0f, COR_TEXTO);
        /* Dupla e plural: "Dona Marlene e Kiko correram do truco". */
        if (correram != NULL)
            ui_texto_que_cabe(TextFormat("%s correram do truco", correram), cx, faixa.y + 216.0f, 34.0f, 1700.0f,
                              TEMA_COR_TEXTO_2);
    }
    texto_centro(texto, "clique ou ESPAÇO para continuar", faixa.y + 262.0f, 34.0f,
                 Fade(COR_MOLDURA, convite(tempo, trava)));
}

/* ----------------------------------------------------------------- truco */

static const Color COR_TRUCO = { 236, 92, 44, 255 };   /* laranja do botao de pedir */
/* o laranja escrito sobre fundo escuro: mais claro, para passar na regra de
   leitura */
static const Color COR_TRUCO_TEXTO = { 255, 136, 84, 255 };

#define TEMPO_ENTRAR 0.25f   /* a palavra do anuncio entra crescendo */

void telas_anuncio_pedido(const char *nomePediu, Color corPediu, const char *nomeValor, float tempo) {
    const FonteId titulo = FONTE_TITULO;
    const FonteId texto = FONTE_TEXTO;
    const char *palavra = TextFormat("%s!", nomeValor);
    float a = tempo / TEMPO_ENTRAR, tamanho;
    Vector2 medida, pos;

    if (a > 1.0f) a = 1.0f;
    /* Entra grande e assenta (1,4x ate 1x): chama o olho de toda a mesa,
       como o grito de truco. */
    tamanho = 230.0f * (1.4f - 0.4f * a);
    medida = ui_medir(titulo, palavra, tamanho, 1.0f);
    pos = (Vector2){ TELA_LARGURA * 0.5f - medida.x * 0.5f, 470.0f - medida.y * 0.5f };

    DrawRectangle(0, 0, TELA_LARGURA, TELA_ALTURA, Fade(BLACK, 0.70f * a));   /* veu forte: o letreiro tem de ler em qualquer mesa */
    /* quem pediu, na cor do time dele */
    texto_centro(texto, TextFormat("%s pediu", nomePediu), 250.0f, 56.0f, Fade(corPediu, a));
    /* Sombra em vez de contorno: a fonte de titulo ja e grossa. */
    DrawTextEx(recurso_fonte(titulo), palavra, (Vector2){ pos.x + 8.0f, pos.y + 10.0f }, tamanho, 1.0f,
               Fade(BLACK, 0.6f * a));   /* a sombra nao e texto a mais */
    ui_escrever(titulo, palavra, pos, tamanho, 1.0f, Fade(COR_TRUCO_TEXTO, a));
}

void telas_cobertura_resposta(int assentoResponde, const char *nomeResponde, const char *nomePediu,
                              const char *nomeValor, float tempo, float trava) {
    const FonteId texto = FONTE_TEXTO;
    float a = entrada(tempo);

    /* Mesmo jeito da cobertura: por cima da mesa borrada e girando. */
    painel_da_troca(a);
    personagem_de_frente_ex(assentoResponde, nomeResponde, (Rectangle){ 760, 60, 400, 460 }, a);
    ui_titulo_que_cabe(TextFormat("%s pediu %s!", nomePediu, nomeValor), TELA_LARGURA * 0.5f, 540.0f, 64.0f,
                       PAINEL_TROCA.width - 60.0f, com_alfa(COR_TRUCO_TEXTO, a));
    texto_centro(texto, "VEZ DE", 650.0f, 40.0f, com_alfa(COR_MOLDURA, a));
    ui_titulo_que_cabe(nomeResponde, TELA_LARGURA * 0.5f, 694.0f, 110.0f, PAINEL_TROCA.width - 60.0f, com_alfa(COR_TEXTO, a));
    texto_centro(texto, "responder", 820.0f, 46.0f, com_alfa(COR_MOLDURA, a));
    texto_centro(texto, "clique ou ESPAÇO para ver suas cartas", 904.0f, 40.0f,
                 Fade(COR_MOLDURA, a * convite(tempo, trava)));
}

void telas_pedido_pendente(const char *nomePediu, const char *nomeValor) {
    const FonteId titulo = FONTE_TITULO;
    Rectangle r = TELAS_RESULTADO_RODADA;
    float cx = r.x + r.width * 0.5f;

    ui_painel(r);
    DrawRectangleRoundedLinesEx(r, 0.08f, 12, 4.0f, COR_TRUCO);
    ui_texto_que_cabe(TextFormat("%s pediu", nomePediu), cx, r.y + 14.0f, 32.0f, r.width - 30.0f, COR_TEXTO);
    texto_em(titulo, TextFormat("%s!", nomeValor), cx, r.y + 52.0f, 74.0f, COR_TRUCO_TEXTO);
}

/* ------------------------------------------------------------- ESC */

void telas_painel_saida(const UiBotao *sim, const UiBotao *nao) {
    DrawRectangle(0, 0, TELA_LARGURA, TELA_ALTURA, TEMA_FUNDO_ESCURO);   /* opaco: nenhuma carta aparece */
    ui_painel(TELAS_SAIDA_PAINEL);
    ui_titulo("Voltar ao menu?", TELA_LARGURA * 0.5f, TELAS_SAIDA_PAINEL.y + 70.0f, 80.0f, TEMA_COR_MOLDURA);
    ui_texto("A partida em andamento será perdida.", TELA_LARGURA * 0.5f, TELAS_SAIDA_PAINEL.y + 184.0f, 38.0f,
             TEMA_COR_TEXTO);
    ui_botao_desenhar(sim, TELAS_SAIDA_SIM, "SIM", UI_COR_BOTAO_SAIR, 46.0f, 1);
    ui_botao_desenhar(nao, TELAS_SAIDA_NAO, "NÃO", UI_COR_BOTAO_JOGAR, 46.0f, 1);
    ui_texto("ESC também fecha", TELA_LARGURA * 0.5f, TELAS_SAIDA_PAINEL.y + TELAS_SAIDA_PAINEL.height - 56.0f, 28.0f,
             TEMA_COR_TEXTO_2);
}
