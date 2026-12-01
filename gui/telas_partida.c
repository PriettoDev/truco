#include <stddef.h>   /* NULL: mao empatada nao tem dupla vencedora */

#include "telas_partida.h"
#include "layout_mesa.h"   /* o centro da mesa na tela, para os letreiros */
#include "tela.h"
#include "recursos.h"
#include "retrato.h"
#include "hud.h"   /* cor neutra do empate, a mesma das bolinhas do placar */
#include "ui.h"    /* paineis e textos: as pecas de todas as telas */
#include "rodada.h"   /* EMPATE */
#include "carta.h"    /* naipes */
#include "anima.h"
#include "ficha.h"
#include "cartas_mesa.h"   /* as cartas que voam de tras do letreiro */
#include "rlgl.h"
#include <math.h>

#define COR_MOLDURA TEMA_COR_MOLDURA
#define COR_TEXTO   TEMA_COR_TEXTO

/* Caixa do personagem na cobertura: no meio, acima do nome. */
#define COBERTURA_PERSONAGEM ((Rectangle){ 760, 120, 400, 520 })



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
    ui_painel_arte(PAINEL_TROCA, a);   /* painel grande: a moldura de arte */
}

/* A dica ESPACO e o icone de clique no pe do painel: acendem com o convite
   (fim da trava) e respiram para chamar o olho. */
#define COBERTURA_TECLA_Y 900.0f
static void tecla_para_continuar(float tempo, float trava, float a) {
    float c = convite(tempo, trava);
    ui_dica_continuar((Vector2){ TELA_LARGURA * 0.5f, COBERTURA_TECLA_Y }, c * ui_tecla_respiro(tempo), a * c);
}

/* VEZ DE: o retrato grande, "VEZ DE" em dourado na fonte de titulo e o
   nome maior ainda: o elemento mais forte da tela, que se le de longe. */
#define VEZ_DE_Y      636.0f
#define VEZ_DE_LETRA   68.0f
#define VEZ_NOME_Y    712.0f
#define VEZ_NOME_LETRA 128.0f
static void vez_de(int assento, const char *nome, float a) {
    personagem_de_frente_ex(assento, nome, COBERTURA_PERSONAGEM, a);
    ui_titulo("VEZ DE", TELA_LARGURA * 0.5f, VEZ_DE_Y, VEZ_DE_LETRA, com_alfa(COR_MOLDURA, a));
    ui_titulo_que_cabe(nome, TELA_LARGURA * 0.5f, VEZ_NOME_Y, VEZ_NOME_LETRA, PAINEL_TROCA.width - 2.0f * UI_PAINEL_ARTE_MARGEM - 16.0f,
                       com_alfa(COR_TEXTO, a));
}

void telas_cobertura(int assento, const char *nome, float tempo, float trava) {
    /* Entra aos poucos (TELAS_TEMPO_ENTRADA), por cima da mesa que borra e
       gira por baixo (main_gui.c). A tecla so acende quando a camera
       chega, junto com o fim da trava. */
    float a = entrada(tempo);
    painel_da_troca(a);
    vez_de(assento, nome, a);
    tecla_para_continuar(tempo, trava, a);
}

/* A ARTE DO TIME dentro de uma placa (o fim da rodada e o ponto da mao),
   NITIDA, a 85%, cobrindo 'in' inteiro: a dupla numa ponta (azul a
   esquerda, vermelho a direita, como nos arquivos) com o rosto inteiro, e
   a parte LISA da arte (so a cor do time) esticada no resto, onde vai o
   texto. A escala faz a dupla ocupar no maximo DUPLA_FRACAO da largura e,
   se der, a faixa das cabecas e dos ombros (TEMA_TIME_FAIXA_*) na altura
   toda. A dupla e a parte lisa saem de colunas vizinhas da mesma imagem:
   sem emenda. Devolve a parte lisa (o lugar do texto). Sem a arte, so a
   cor e o texto no meio. */
#define PLACA_ARTE_ALFA   0.85f
#define PLACA_DUPLA_FRACAO 0.44f
static Rectangle arte_do_time(int dupla, Rectangle in, float alfa) {
    RecursoId id = dupla == 0 ? REC_UI_TIME_AZUL : REC_UI_TIME_VERMELHO;
    Texture2D t;
    float kt, k, y0 = TEMA_TIME_FAIXA_Y0, alt, dw, lisa = TEMA_TIME_ARTE_L - TEMA_TIME_DUPLA_L;
    Color tinta = Fade(WHITE, PLACA_ARTE_ALFA * alfa);
    if (!recurso_existe(id)) return in;
    t = recurso_textura(id);
    kt = (float)t.width / TEMA_TIME_ARTE_L;   /* uma arte maior tem pixels a mais */
    k = fminf(in.height / (TEMA_TIME_FAIXA_Y1 - TEMA_TIME_FAIXA_Y0), PLACA_DUPLA_FRACAO * in.width / TEMA_TIME_DUPLA_L);
    alt = in.height / k;
    if (y0 + alt > TEMA_TIME_ARTE_A) {   /* a arte acaba: a altura toda dela, e a escala que cobre */
        alt = TEMA_TIME_ARTE_A - y0;
        k = in.height / alt;
    }
    dw = TEMA_TIME_DUPLA_L * k;
    if (dupla == 0) {
        DrawTexturePro(t, (Rectangle){ 0, y0 * kt, TEMA_TIME_DUPLA_L * kt, alt * kt },
                       (Rectangle){ in.x, in.y, dw, in.height }, (Vector2){ 0, 0 }, 0.0f, tinta);
        DrawTexturePro(t, (Rectangle){ TEMA_TIME_DUPLA_L * kt, y0 * kt, lisa * kt, alt * kt },
                       (Rectangle){ in.x + dw, in.y, in.width - dw, in.height }, (Vector2){ 0, 0 }, 0.0f, tinta);
        return (Rectangle){ in.x + dw, in.y, in.width - dw, in.height };
    }
    DrawTexturePro(t, (Rectangle){ 0, y0 * kt, lisa * kt, alt * kt },
                   (Rectangle){ in.x, in.y, in.width - dw, in.height }, (Vector2){ 0, 0 }, 0.0f, tinta);
    DrawTexturePro(t, (Rectangle){ lisa * kt, y0 * kt, TEMA_TIME_DUPLA_L * kt, alt * kt },
                   (Rectangle){ in.x + in.width - dw, in.y, dw, in.height }, (Vector2){ 0, 0 }, 0.0f, tinta);
    return (Rectangle){ in.x, in.y, in.width - dw, in.height };
}

/* O DEGRADE escuro do tom do time sob o texto, na parte lisa: nasce
   transparente junto da dupla e escurece para a ponta de fora (um
   degrade so: nenhuma emenda). */
static void degrade_do_texto(int dupla, Rectangle lisa, float alfa) {
    Color escura = Fade(ColorBrightness(dupla == 0 ? TEMA_MURAL_AZUL_VIVO : TEMA_MURAL_VERMELHO_VIVO, -0.65f), 0.62f * alfa);
    Color nada = Fade(escura, 0.0f);
    if (dupla == 0) DrawRectangleGradientH((int)lisa.x, (int)lisa.y, (int)ceilf(lisa.width), (int)ceilf(lisa.height), nada, escura);
    else DrawRectangleGradientH((int)lisa.x, (int)lisa.y, (int)ceilf(lisa.width), (int)ceilf(lisa.height), escura, nada);
}

/* O texto das placas: fonte de titulo, SEM contorno, so uma sombra macia e
   curta (2 px, 35%; fora do ui_escrever: e fundo, nao outro texto),
   encolhendo para caber em 'largura'. cx o centro, y o alto. */
static void texto_da_placa(FonteId fonte, const char *texto, float cx, float y, float tam, float espaco, float largura,
                           Color cor, float alfa) {
    Vector2 m = ui_medir(fonte, texto, tam, espaco), p;
    Font f = recurso_fonte(fonte);
    if (alfa <= 0.0f) return;
    if (m.x > largura) {
        tam *= largura / m.x;
        m = ui_medir(fonte, texto, tam, espaco);
    }
    p = (Vector2){ cx - m.x * 0.5f, y };
    DrawTextEx(f, texto, (Vector2){ p.x, p.y + 2.0f }, tam, espaco, Fade(BLACK, 0.35f * alfa));
    DrawTextEx(f, texto, (Vector2){ p.x + 1.0f, p.y + 2.0f }, tam, espaco, Fade(BLACK, 0.15f * alfa));
    DrawTextEx(f, texto, (Vector2){ p.x - 1.0f, p.y + 2.0f }, tam, espaco, Fade(BLACK, 0.15f * alfa));
    ui_escrever(fonte, texto, p, tam, espaco, Fade(cor, alfa));
}

/* FIM DA RODADA: a placa na LATERAL ESQUERDA (TELAS_RESULTADO_RODADA),
   fora do centro da mesa (nunca cobre o monte, a vira nem as jogadas):
   moldura fina, o fundo no tom vivo do time com a arte dele nitida,
   "RODADA" pequeno em dourado claro e o nome grande embaixo, na parte
   lisa. Entra DESLIZANDO da esquerda e sai sozinha, deslizando de volta.
   Empate: a lousa com "EMPATE". */
#define RODADA_BORDA        16.0f
#define RODADA_ROTULO_LETRA 26.0f
#define RODADA_NOME_LETRA   60.0f

float telas_placa_alfa(float tempo, float duracao) {
    /* entra (ANIMA_PLACA_ENTRA) e, no fim da apuracao, sai (ANIMA_PLACA_SAI) */
    float entra = anima_suave(tempo / ANIMA_PLACA_ENTRA > 1.0f ? 1.0f : (tempo < 0.0f ? 0.0f : tempo / ANIMA_PLACA_ENTRA));
    float u = (tempo - (duracao - ANIMA_PLACA_SAI)) / ANIMA_PLACA_SAI;
    float sai = anima_suave(u < 0.0f ? 0.0f : (u > 1.0f ? 1.0f : u));
    return entra * (1.0f - sai);
}

/* O texto da placa da rodada: o rotulo e o nome, centrados na parte lisa. */
void telas_rodada_texto(int resultado, Rectangle placa, Rectangle *rotulo, Rectangle *nome) {
    Rectangle in = { placa.x + RODADA_BORDA, placa.y + RODADA_BORDA, placa.width - 2.0f * RODADA_BORDA,
                     placa.height - 2.0f * RODADA_BORDA };
    Rectangle lisa = in;
    float hr = ui_medir(FONTE_TEXTO, "RODADA", RODADA_ROTULO_LETRA, 6.0f).y, hn = RODADA_NOME_LETRA * 1.1f, topo;
    if (resultado == 0 || resultado == 1) {
        RecursoId id = resultado == 0 ? REC_UI_TIME_AZUL : REC_UI_TIME_VERMELHO;
        if (recurso_existe(id)) {
            /* a mesma conta da arte_do_time, sem desenhar */
            float k = fminf(in.height / (TEMA_TIME_FAIXA_Y1 - TEMA_TIME_FAIXA_Y0), PLACA_DUPLA_FRACAO * in.width / TEMA_TIME_DUPLA_L);
            float alt = in.height / k, dw;
            if (TEMA_TIME_FAIXA_Y0 + alt > TEMA_TIME_ARTE_A) k = in.height / (TEMA_TIME_ARTE_A - TEMA_TIME_FAIXA_Y0);
            dw = TEMA_TIME_DUPLA_L * k;
            lisa = resultado == 0 ? (Rectangle){ in.x + dw, in.y, in.width - dw, in.height }
                                  : (Rectangle){ in.x, in.y, in.width - dw, in.height };
        }
    }
    topo = lisa.y + (lisa.height - (hr + 8.0f + hn)) * 0.5f;
    *rotulo = (Rectangle){ lisa.x + 14.0f, topo, lisa.width - 28.0f, hr };
    *nome = (Rectangle){ lisa.x + 14.0f, topo + hr + 8.0f, lisa.width - 28.0f, hn };
}

void telas_resultado_rodada(int resultado, const char *nomeTime, float tempo, float duracao) {
    int ganhou = (resultado == 0 || resultado == 1);
    Rectangle r = TELAS_RESULTADO_RODADA, rotulo, nome;
    float a = telas_placa_alfa(tempo, duracao), fora = r.x + r.width + 40.0f;
    float entra = anima_freia(tempo / ANIMA_PLACA_ENTRA), sai = anima_suave(anima_prender((tempo - (duracao - ANIMA_PLACA_SAI)) / ANIMA_PLACA_SAI));
    if (a <= 0.0f) return;
    /* desliza da esquerda (freando) e volta para ela no fim */
    r.x -= fora * (1.0f - entra) + fora * sai;
    telas_rodada_texto(resultado, r, &rotulo, &nome);
    if (ganhou) {
        Rectangle in = { r.x + RODADA_BORDA, r.y + RODADA_BORDA, r.width - 2.0f * RODADA_BORDA, r.height - 2.0f * RODADA_BORDA };
        ui_quadro_fino_cor(r, RODADA_BORDA, resultado == 0 ? TEMA_MURAL_AZUL_VIVO : TEMA_MURAL_VERMELHO_VIVO, a);
        degrade_do_texto(resultado, arte_do_time(resultado, in, a), a);
    } else {
        ui_quadro_fino(r, RODADA_BORDA, a);   /* empate: a lousa */
    }
    texto_da_placa(FONTE_TEXTO, "RODADA", rotulo.x + rotulo.width * 0.5f, rotulo.y, RODADA_ROTULO_LETRA, 6.0f, rotulo.width,
                   TEMA_COR_ROTULO_PLACA, a);
    texto_da_placa(FONTE_TITULO, ganhou ? nomeTime : "EMPATE", nome.x + nome.width * 0.5f, nome.y, RODADA_NOME_LETRA, 1.0f,
                   nome.width, TEMA_COR_TEXTO, a);
}

/* PONTO DA MAO (o estado FIM_MAO): um momento proprio, no padrao do MURAL.
   O jogo atras borra e escurece (main_gui.c), com o placar nitido por
   cima; no centro, o PAINEL GRANDE no quadro de bar (ui/quadro.png) com a
   arte do time nitida dentro da lousa e, na parte lisa: "PONTO PARA"
   pequeno em dourado claro, o nome do time grande e o "+N" bem grande em
   dourado dentro de um MEDALHAO; embaixo, a dica ESPACO com o icone do
   clique. Uma copia do "+N" voa ate os pontos do time no placar, que
   somam e pulsam (main_gui.c). Empate: o mesmo painel em lousa, com "MÃO
   EMPATADA". Tempos ANIMA_FIM_MAO_*: entra em 0,25 s e segue sozinho em
   ANIMA_FIM_MAO_DURA; ESPACO ou clique adiantam. */
#define PONTO_ROTULO_LETRA  30.0f
#define PONTO_NOME_LETRA    76.0f
#define PONTO_MAIS_LETRA   104.0f
#define PONTO_MEDALHAO      84.0f   /* raio */
#define PONTO_OURO          ((Color){ 255, 214, 92, 255 })

void telas_fim_mao_layout(int dupla, const char *nomeTime, int pontos, FimMaoLayout *l) {
    int ganhou = (dupla == 0 || dupla == 1);
    float m = ui_painel_margem(), hr, hn = PONTO_NOME_LETRA * 1.1f, total, y, cx;
    (void)nomeTime;
    (void)pontos;
    l->painel = TELAS_PONTO_PAINEL;
    l->lousa = (Rectangle){ l->painel.x + m, l->painel.y + m, l->painel.width - 2.0f * m, l->painel.height - 2.0f * m };
    l->lisa = l->lousa;
    if (ganhou && recurso_existe(dupla == 0 ? REC_UI_TIME_AZUL : REC_UI_TIME_VERMELHO)) {
        /* a mesma conta da arte_do_time, sem desenhar */
        float k = fminf(l->lousa.height / (TEMA_TIME_FAIXA_Y1 - TEMA_TIME_FAIXA_Y0),
                        PLACA_DUPLA_FRACAO * l->lousa.width / TEMA_TIME_DUPLA_L), dw;
        if (TEMA_TIME_FAIXA_Y0 + l->lousa.height / k > TEMA_TIME_ARTE_A)
            k = l->lousa.height / (TEMA_TIME_ARTE_A - TEMA_TIME_FAIXA_Y0);
        dw = TEMA_TIME_DUPLA_L * k;
        l->lisa = dupla == 0 ? (Rectangle){ l->lousa.x + dw, l->lousa.y, l->lousa.width - dw, l->lousa.height }
                             : (Rectangle){ l->lousa.x, l->lousa.y, l->lousa.width - dw, l->lousa.height };
    }
    cx = l->lisa.x + l->lisa.width * 0.5f;
    hr = ui_medir(FONTE_TEXTO, "PONTO PARA", PONTO_ROTULO_LETRA, 6.0f).y;
    /* de cima para baixo, com o mesmo respiro: rotulo, nome, medalhao (so
       com ponto) e a dica */
    total = ganhou ? hr + 10.0f + hn + 16.0f + 2.0f * PONTO_MEDALHAO + 22.0f + UI_DICA_TECLA : hn + 40.0f + UI_DICA_TECLA;
    y = l->lisa.y + (l->lisa.height - total) * 0.5f;
    if (ganhou) {
        l->rotulo = (Rectangle){ l->lisa.x + 20.0f, y, l->lisa.width - 40.0f, hr };
        y += hr + 10.0f;
    } else {
        l->rotulo = (Rectangle){ 0 };
    }
    l->nome = (Rectangle){ l->lisa.x + 20.0f, y, l->lisa.width - 40.0f, hn };
    y += hn + (ganhou ? 16.0f : 40.0f);
    if (ganhou) {
        l->medalhao = (Rectangle){ cx - PONTO_MEDALHAO, y, 2.0f * PONTO_MEDALHAO, 2.0f * PONTO_MEDALHAO };
        y += 2.0f * PONTO_MEDALHAO + 22.0f;
    } else {
        l->medalhao = (Rectangle){ 0 };
    }
    l->dica = (Rectangle){ cx - 120.0f, y, 240.0f, UI_DICA_TECLA };
}

void telas_fim_mao_anima(float tempo, float saida, FimMaoAnima *a) {
    float e = anima_prender(tempo / ANIMA_FIM_MAO_ENTRA), m = anima_prender((tempo - ANIMA_FIM_MAO_MAIS0) / ANIMA_FIM_MAO_MAIS_DUR);
    a->painel = anima_suave(e);
    a->escala = 0.94f + 0.06f * anima_suave(e);   /* entra crescendo de 94%, como o MURAL */
    /* o "+N" no medalhao: aparece com um estalo (de 60% passando 12%) */
    a->mais = anima_suave(fminf(1.0f, m / 0.4f));
    a->escalaMais = m < 0.6f ? 0.6f + 0.52f * anima_suave(m / 0.6f) : 1.12f - 0.12f * anima_suave((m - 0.6f) / 0.4f);
    a->voo = anima_prender((tempo - ANIMA_FIM_MAO_SOLTA) / ANIMA_FIM_MAO_VOO);
    a->dica = anima_suave(anima_prender((tempo - ANIMA_FIM_MAO_DICA0) / 0.25f));
    if (saida > 0.0f) {
        /* fecha a partir de como estava (o clique pode ter cortado a entrada) */
        float s = anima_suave(fminf(1.0f, saida));
        a->painel *= 1.0f - s;
        a->escala *= 1.0f - 0.04f * s;
        a->mais *= 1.0f - s;
        a->dica *= 1.0f - s;
    }
}

/* O "+N" em dourado, com a mesma sombra curta das placas, centrado em c. */
static void mais_pontos(int pontos, Vector2 c, float tam, float a) {
    const char *texto = TextFormat("+%d", pontos);
    Vector2 m;
    if (a <= 0.0f || tam <= 1.0f) return;
    m = ui_medir(FONTE_TITULO, texto, tam, 1.0f);
    texto_da_placa(FONTE_TITULO, texto, c.x, c.y - m.y * 0.5f, tam, 1.0f, 4.0f * tam, PONTO_OURO, a);
}

/* O MEDALHAO: um disco escuro do tom do time com um aro dourado (e um
   brilho macio em volta), onde o "+N" fica. */
static void medalhao(int dupla, Rectangle r, float a) {
    Vector2 c = { r.x + r.width * 0.5f, r.y + r.height * 0.5f };
    float raio = r.width * 0.5f;
    Color fundo = ColorBrightness(dupla == 0 ? TEMA_MURAL_AZUL_VIVO : TEMA_MURAL_VERMELHO_VIVO, -0.62f);
    if (a <= 0.0f) return;
    ui_brilho((Rectangle){ c.x - raio * 0.8f, c.y - raio * 0.8f, raio * 1.6f, raio * 1.6f }, raio, PONTO_OURO, 0.35f * a);
    DrawCircleV((Vector2){ c.x, c.y + 4.0f }, raio + 2.0f, Fade(BLACK, 0.30f * a));   /* sombra curta */
    DrawCircleV(c, raio, Fade(fundo, a));
    DrawRing(c, raio - 7.0f, raio, 0.0f, 360.0f, 72, Fade(TEMA_COR_MOLDURA, a));
    DrawRing(c, raio - 12.0f, raio - 10.0f, 0.0f, 360.0f, 72, Fade(TEMA_COR_MOLDURA, 0.6f * a));
    ui_leitura_elemento(r, "medalhao dos pontos");
}

static void desenhar_fim_mao(int dupla, const char *nomeTime, int pontos, const FimMaoAnima *a) {
    FimMaoLayout l;
    int ganhou = (dupla == 0 || dupla == 1);
    Vector2 cm;
    float cx, cy;
    telas_fim_mao_layout(dupla, nomeTime, pontos, &l);
    cm = (Vector2){ l.medalhao.x + l.medalhao.width * 0.5f, l.medalhao.y + l.medalhao.height * 0.5f };
    cx = l.painel.x + l.painel.width * 0.5f;
    cy = l.painel.y + l.painel.height * 0.5f;
    if (a->painel > 0.0f) {
        rlDrawRenderBatchActive();
        rlPushMatrix();
        rlTranslatef(cx, cy, 0.0f);
        rlScalef(a->escala, a->escala, 1.0f);
        rlTranslatef(-cx, -cy, 0.0f);
        ui_sombra_painel(l.painel, a->painel);
        ui_painel_arte(l.painel, a->painel);
        if (ganhou) {
            DrawRectangleRec(l.lousa, Fade(dupla == 0 ? TEMA_MURAL_AZUL_VIVO : TEMA_MURAL_VERMELHO_VIVO, a->painel));
            degrade_do_texto(dupla, arte_do_time(dupla, l.lousa, a->painel), a->painel);
            texto_da_placa(FONTE_TEXTO, "PONTO PARA", l.rotulo.x + l.rotulo.width * 0.5f, l.rotulo.y, PONTO_ROTULO_LETRA,
                           6.0f, l.rotulo.width, TEMA_COR_ROTULO_PLACA, a->painel);
            texto_da_placa(FONTE_TITULO, nomeTime, l.nome.x + l.nome.width * 0.5f, l.nome.y, PONTO_NOME_LETRA, 1.0f,
                           l.nome.width, TEMA_COR_TEXTO, a->painel);
            medalhao(dupla, l.medalhao, a->painel);
            mais_pontos(pontos, cm, PONTO_MAIS_LETRA * a->escalaMais, a->mais * a->painel);
        } else {
            texto_da_placa(FONTE_TITULO, "MÃO EMPATADA", l.nome.x + l.nome.width * 0.5f, l.nome.y, PONTO_NOME_LETRA, 1.0f,
                           l.nome.width, TEMA_COR_TEXTO, a->painel);
        }
        /* a dica ESPACO com o icone do clique, respirando */
        ui_dica_continuar((Vector2){ l.dica.x + l.dica.width * 0.5f, l.dica.y + l.dica.height * 0.5f },
                          a->dica * a->painel * ui_tecla_respiro((float)GetTime()), a->dica * a->painel);
        rlDrawRenderBatchActive();
        rlPopMatrix();
    }
    if (ganhou && a->voo > 0.0f && a->voo < 1.0f) {
        /* uma copia do "+N" VOA do medalhao ate os pontos do placar: sai
           rapido e freia, num arco, encolhendo ate o tamanho deles e
           apagando no fim */
        float tamFim, u = anima_freia(a->voo);
        Vector2 alvo = hud_ponto_dos_pontos(dupla, &tamFim);
        Vector2 p = { cm.x + (alvo.x - cm.x) * u, cm.y + (alvo.y - cm.y) * u - 120.0f * sinf(PI * u) };
        float alfa = 1.0f - anima_prender((a->voo - 0.75f) / 0.25f);
        mais_pontos(pontos, p, PONTO_MAIS_LETRA + (tamFim - PONTO_MAIS_LETRA) * u, alfa * fmaxf(a->mais, 0.0f));
    }
}

void telas_fim_mao(int dupla, const char *nomeTime, int pontos, float tempo) {
    FimMaoAnima a;
    telas_fim_mao_anima(tempo, 0.0f, &a);
    desenhar_fim_mao(dupla, nomeTime, pontos, &a);
}

void telas_fim_mao_saida(int dupla, const char *nomeTime, int pontos, float tempoFinal, float saida) {
    FimMaoAnima a;
    telas_fim_mao_anima(tempoFinal, saida, &a);
    desenhar_fim_mao(dupla, nomeTime, pontos, &a);
}

/* ----------------------------------------------------------------- truco */


/* ANUNCIO DO PEDIDO, em fases (tempos em anima.h, ANIMA_GRITO_*):
   ENTRADA, a palavra (o letreiro pintado ui/grito_truco.png,
   grito_seis.png, grito_doze.png, ja com o balao) nasce pequena no cracha
   de quem pediu e voa crescendo ate o centro, enquanto o cracha pisca na
   cor do time; BATIDA, passa do tamanho e assenta, com o tremor curto da
   tela; PERMANENCIA, respira (escala e balanco) com os efeitos do nivel;
   SAIDA, encolhe e some em direcao ao VALE do placar (que pulsa: hud.c).
   ESCALADA (tabela NIVEIS), tudo saindo de TRAS do letreiro: TRUCO o
   brilho que varre a palavra, o halo macio e algumas particulas de luz;
   SEIS mais particulas, a onda de choque macia da batida e 6 cartas do
   baralho voando em leque; DOZE tudo isso com 12 cartas em duas levas,
   confete dourado caindo, clarao dourado claro na batida e o fundo mais
   escuro nas beiradas. */
typedef struct {
    float escala, tremor, tremorDur, clarao, batida;
    float halo;       /* a forca do halo atras do letreiro */
    int particulas, cartas, levas, onda, confete;
    float escurece;   /* o quanto o fundo escurece a mais em volta (vinheta) */
} NivelPedido;

static NivelPedido nivel_do_pedido(int valor) {
    static const NivelPedido NIVEIS[3] = {
        /* escala tremor dur  clarao batida                  halo  partic cartas levas onda confete escurece */
        { 1.00f,  4.0f, 0.20f, 0.00f, TEMA_GRITO_TRUCO_BATIDA, 0.30f, 10,  0, 0, 0,   0, 0.00f },
        { 1.25f,  7.0f, 0.24f, 0.00f, TEMA_GRITO_SEIS_BATIDA,  0.42f, 22,  6, 1, 1,   0, 0.00f },
        { 1.50f, 12.0f, 0.30f, 0.45f, TEMA_GRITO_DOZE_BATIDA,  0.55f, 32, 12, 2, 1, 110, 0.45f },
    };
    return NIVEIS[valor >= 12 ? 2 : (valor >= 6 ? 1 : 0)];
}

static RecursoId grito_do_valor(int valor) {
    return valor >= 12 ? REC_GRITO_DOZE : (valor >= 6 ? REC_GRITO_SEIS : REC_GRITO_TRUCO);
}

Vector2 telas_tremor_do_pedido(int valor, float tempo) {
    NivelPedido n = nivel_do_pedido(valor);
    float t = tempo - ANIMA_GRITO_ENTRADA, k;   /* treme a partir da batida */
    if (t < 0.0f || t > n.tremorDur) return (Vector2){ 0, 0 };
    k = 1.0f - t / n.tremorDur;
    return (Vector2){ sinf(t * 83.0f) * n.tremor * k, cosf(t * 71.0f) * n.tremor * 0.6f * k };
}

/* O anuncio bate no CENTRO DA MESA (y 505, o meio da zona). Parado (com a
   respiracao e o balanco) nunca cobre a linha do topo (que acaba em y
   174); so a BATIDA pode passar por cima dela. O estouro do provisorio e
   achatado (ESTOURO_ACHATA). A imagem ui/grito_fundo.png (1400 x 900) e
   desenhada numa caixa de 1,62 x 1,04 o raio. */
#define PEDIDO_CENTRO   ((Vector2){ 960.0f, 505.0f })
#define PEDIDO_TETO     184.0f   /* nada do anuncio parado acima disto (linha do topo + 10 px) */
#define PEDIDO_PALAVRA  180.0f   /* tamanho da letra da palavra no truco */
#define PEDIDO_ESTOURO  370.0f   /* raio do estouro no truco */
#define ESTOURO_ACHATA    0.52f  /* altura / largura do estouro desenhado */
#define ESTOURO_IMG_L     1.62f  /* caixa da imagem do estouro, em raios */
#define ESTOURO_IMG_A     1.04f

/* Medidas do letreiro de um nivel: largura assentada, centro da palavra
   na arte (fracao) e a altura assentada. */
static void medidas_do_letreiro(int valor, float *L, float *cx, float *cy, float *h) {
    Texture2D t = recurso_textura(grito_do_valor(valor));
    *L = valor >= 12 ? TEMA_GRITO_DOZE_L : (valor >= 6 ? TEMA_GRITO_SEIS_L : TEMA_GRITO_TRUCO_L);
    *cx = valor >= 12 ? TEMA_GRITO_DOZE_CX : (valor >= 6 ? TEMA_GRITO_SEIS_CX : TEMA_GRITO_TRUCO_CX);
    *cy = valor >= 12 ? TEMA_GRITO_DOZE_CY : (valor >= 6 ? TEMA_GRITO_SEIS_CY : TEMA_GRITO_TRUCO_CY);
    *h = *L * (float)t.height / (float)t.width;
}

/* O quanto a caixa sobe acima do centro da palavra com o fator e o giro
   dados (o canto de cima mais alto da caixa girada em volta do centro da
   palavra). */
static float acima_do_centro(int valor, float fator, float graus) {
    float L, cx, cy, h, w, s = fabsf(sinf(graus * DEG2RAD)), c = cosf(graus * DEG2RAD);
    medidas_do_letreiro(valor, &L, &cx, &cy, &h);
    w = L * fator;
    h *= fator;
    return cy * h * c + fmaxf(cx * w, (1.0f - cx) * w) * s;
}

/* Onde o centro da palavra para: o CENTRO DA MESA na tela (projetado pela
   camera; igual em todo assento), descendo so o minimo para a arte parada
   no MAIOR ponto da respiracao e do balanco nao passar do teto. A arte
   nunca encolhe por causa do teto. */
static Vector2 alvo_do_letreiro(int valor) {
    Vector2 c = layout_projetar((Vector3){ 0.0f, 0.0f, 0.0f }, 0.0f, NULL);
    float topo = c.y - acima_do_centro(valor, 1.0f + ANIMA_GRITO_RESPIRA, ANIMA_GRITO_BALANCO);
    if (topo < PEDIDO_TETO) c.y += PEDIDO_TETO - topo;
    return c;
}

/* A caixa (sem giro) do letreiro com 'fator' do tamanho assentado, posta
   pelo centro da palavra em c. */
static Rectangle caixa_do_letreiro(int valor, Vector2 c, float fator) {
    float L, cx, cy, h, w;
    medidas_do_letreiro(valor, &L, &cx, &cy, &h);
    w = L * fator;
    h *= fator;
    return (Rectangle){ c.x - cx * w, c.y - cy * h, w, h };
}

/* Um pedaco da arte (fracoes da caixa, sx0..sx1 e sy0..sy1), girado em
   volta do centro da palavra como a arte inteira: o brilho que varre e
   desenhado assim, so por cima do que e opaco na arte (sem shader). */
static void letreiro_pedaco(Texture2D t, Rectangle caixa, Vector2 piv, float graus, float sx0, float sy0, float sx1,
                            float sy1, Color tinta) {
    Rectangle src = { sx0 * t.width, sy0 * t.height, (sx1 - sx0) * t.width, (sy1 - sy0) * t.height };
    Rectangle dst = { piv.x, piv.y, (sx1 - sx0) * caixa.width, (sy1 - sy0) * caixa.height };
    Vector2 origem = { piv.x - (caixa.x + sx0 * caixa.width), piv.y - (caixa.y + sy0 * caixa.height) };
    DrawTexturePro(t, src, dst, origem, graus, tinta);
}

/* O BRILHO que varre a palavra uma vez (u de 0 a 1): uma faixa inclinada
   de luz, somada (mistura aditiva) so onde a arte e opaca. Feita em
   fatias horizontais, cada uma deslocada para formar a diagonal. */
static void letreiro_brilho(int valor, Vector2 c, float fator, float graus, float u, float a) {
    const int fatias = 16;
    Texture2D t = recurso_textura(grito_do_valor(valor));
    Rectangle caixa = caixa_do_letreiro(valor, c, fator);
    float meio = -0.25f + 1.5f * anima_suave(u), largura = 0.07f;
    static const float PESO[3] = { 0.30f, 0.75f, 0.30f };
    if (u <= 0.0f || u >= 1.0f || a <= 0.0f) return;
    BeginBlendMode(BLEND_ADDITIVE);
    for (int k = 0; k < fatias; k++) {
        float y0 = (float)k / fatias, y1 = (float)(k + 1) / fatias;
        float x = meio + (0.5f - (y0 + y1) * 0.5f) * 0.30f;   /* a faixa inclinada */
        for (int j = 0; j < 3; j++) {
            float x0 = x + (j - 1.5f) * largura, x1 = x0 + largura;
            if (x0 < 0.0f) x0 = 0.0f;
            if (x1 > 1.0f) x1 = 1.0f;
            if (x1 <= x0) continue;
            letreiro_pedaco(t, caixa, c, graus, x0, y0, x1, y1, Fade((Color){ 255, 238, 196, 255 }, PESO[j] * a));
        }
    }
    EndBlendMode();
}

/* Para onde o anuncio voa: o centro da palavra do letreiro pintado, ou o
   centro da mesa no provisorio em codigo. */
static Vector2 centro_do_pedido(int valor) {
    return recurso_existe(grito_do_valor(valor)) ? alvo_do_letreiro(valor) : PEDIDO_CENTRO;
}

Rectangle telas_area_letreiro_maior(int valor) {
    if (!recurso_existe(grito_do_valor(valor))) return (Rectangle){ 0 };
    return caixa_do_letreiro(valor, alvo_do_letreiro(valor), nivel_do_pedido(valor).batida);
}

float telas_topo_letreiro_parado(int valor) {
    if (!recurso_existe(grito_do_valor(valor))) return TELA_ALTURA;
    return alvo_do_letreiro(valor).y - acima_do_centro(valor, 1.0f + ANIMA_GRITO_RESPIRA, ANIMA_GRITO_BALANCO);
}

Rectangle telas_area_grito(int valor, int fundo) {
    NivelPedido n = nivel_do_pedido(valor);
    float r = PEDIDO_ESTOURO * n.escala, tam = PEDIDO_PALAVRA * n.escala;
    float w = fundo ? ESTOURO_IMG_L * r : 1000.0f * tam / 200.0f;   /* a palavra: 1000 x 360 para letra 200 */
    float h = fundo ? ESTOURO_IMG_A * r : 360.0f * tam / 200.0f;
    /* com o letreiro pintado, a caixa dele (o balao ja vem na arte) */
    if (recurso_existe(grito_do_valor(valor))) return caixa_do_letreiro(valor, alvo_do_letreiro(valor), 1.0f);
    return (Rectangle){ PEDIDO_CENTRO.x - w * 0.5f, PEDIDO_CENTRO.y - h * 0.5f, w, h };
}

static void estouro(Vector2 c, float raio, float giro, float a, int valor) {
    if (recurso_existe(grito_do_valor(valor))) return;   /* o letreiro pintado ja traz o balao */
    if (recurso_existe(REC_GRITO_FUNDO)) {
        float w = ESTOURO_IMG_L * raio, h = ESTOURO_IMG_A * raio;
        recurso_desenhar_girado(REC_GRITO_FUNDO, c, (Vector2){ w, h }, giro * RAD2DEG, Fade(WHITE, a));
        return;
    }
    {
        /* duas estrelas irregulares (pontas de comprimentos diferentes,
           fixas pelo indice), a de fora vermelha, a de dentro laranja */
        const int pontas = 18;
        const Color fora = { 196, 40, 24, 255 }, dentro = { 244, 128, 30, 255 };
        for (int camada = 0; camada < 2; camada++) {
            float r = raio * (camada ? 0.78f : 1.0f);
            Color cor = camada ? dentro : fora;
            for (int k = 0; k < pontas; k++) {
                float a0 = giro + k * 2.0f * PI / pontas, a1 = a0 + PI / pontas, a2 = a0 + 2.0f * PI / pontas;
                float comp = r * (0.82f + 0.18f * sinf(k * 2.3f + valor));
                Vector2 p0 = { c.x + cosf(a0) * r * 0.62f, c.y + sinf(a0) * r * 0.62f * ESTOURO_ACHATA };
                Vector2 p1 = { c.x + cosf(a1) * comp, c.y + sinf(a1) * comp * ESTOURO_ACHATA };
                Vector2 p2 = { c.x + cosf(a2) * r * 0.62f, c.y + sinf(a2) * r * 0.62f * ESTOURO_ACHATA };
                DrawTriangle(c, p2, p1, Fade(cor, a));
                DrawTriangle(c, p1, p0, Fade(cor, a));
            }
        }
    }
}

/* A palavra: o letreiro pintado (fator do tamanho assentado, girado em
   volta do centro da palavra) ou, sem a arte, o texto provisorio. */
static void palavra(int valor, const char *nomeValor, Vector2 c, float fator, float graus, float a) {
    RecursoId id = grito_do_valor(valor);
    if (recurso_existe(id)) {
        Texture2D t = recurso_textura(id);
        letreiro_pedaco(t, caixa_do_letreiro(valor, c, fator), c, graus, 0.0f, 0.0f, 1.0f, 1.0f, Fade(WHITE, a));
        return;
    }
    {
        /* provisorio: a palavra em creme com contorno escuro grosso (o
           contorno e desenho, nao texto a mais) */
        float tam = PEDIDO_PALAVRA * nivel_do_pedido(valor).escala * fator;
        const char *texto = TextFormat("%s!", nomeValor);
        Font f = recurso_fonte(FONTE_TITULO);
        Vector2 m = ui_medir(FONTE_TITULO, texto, tam, 1.0f), p = { c.x - m.x * 0.5f, c.y - m.y * 0.5f };
        float e = tam * 0.04f;
        for (int k = 0; k < 12; k++) {
            float ang = k * PI / 6.0f;
            DrawTextEx(f, texto, (Vector2){ p.x + cosf(ang) * e, p.y + sinf(ang) * e }, tam, 1.0f,
                       Fade((Color){ 46, 10, 6, 255 }, a));
        }
        DrawTextEx(f, texto, (Vector2){ p.x + e * 1.5f, p.y + e * 2.2f }, tam, 1.0f, Fade((Color){ 46, 10, 6, 255 }, a));
        ui_escrever(FONTE_TITULO, texto, p, tam, 1.0f, Fade((Color){ 255, 244, 214, 255 }, a));
    }
}

/* Os EFEITOS que saem de TRAS do letreiro (todos desenhados antes da
   palavra, nenhum acima do teto, sem shader): o halo, a onda de choque,
   as particulas de luz e as cartas voando. 't' e o tempo desde a batida,
   'a' o quanto os efeitos estao acesos (apagam com a saida). */

/* HALO macio atras do letreiro: a sombra macia em mistura aditiva
   (ui_brilho), dourada, pulsando devagar; sem faixas nem bordas duras. A
   caixa fica abaixo do teto mesmo com o espalhamento. */
static void halo_do_letreiro(int valor, Vector2 c, float forca, float t, float a) {
    float L, cx, cy, h, esp = 150.0f, pulso = 0.5f + 0.5f * sinf(t * 2.0f * PI / ANIMA_GRITO_HALO_T);
    Rectangle r;
    if (a <= 0.0f || forca <= 0.0f) return;
    if (recurso_existe(grito_do_valor(valor))) {
        medidas_do_letreiro(valor, &L, &cx, &cy, &h);
        r = (Rectangle){ c.x - L * 0.36f, c.y - h * 0.30f, L * 0.72f, h * 0.60f };
    } else {
        r = (Rectangle){ c.x - 380.0f, c.y - 120.0f, 760.0f, 240.0f };
    }
    if (r.y - esp * 0.5f < PEDIDO_TETO) {   /* nada da luz acima do topo */
        float corte = PEDIDO_TETO - (r.y - esp * 0.5f);
        r.y += corte;
        r.height -= corte;
    }
    ui_brilho(r, esp, (Color){ 255, 200, 96, 255 }, forca * (0.70f + 0.30f * pulso) * a);
}

/* ONDA DE CHOQUE na batida: um anel largo e difuso (transparente na beira
   de dentro e na de fora, mais forte no meio), deitado como no tampo, que
   abre e some rapido. Achatado so o bastante para nunca subir acima do
   teto. u de 0 a 1. */
static void onda_de_choque(Vector2 c, float u, float a) {
    const int lados = 72;
    float rx, larg, k, alfa;
    Color meio, nada;
    if (u <= 0.0f || u >= 1.0f || a <= 0.0f) return;
    rx = 160.0f + 980.0f * anima_freia(u);
    larg = 120.0f + 140.0f * u;
    k = fminf(0.42f, (c.y - PEDIDO_TETO - 4.0f) / (rx + larg));
    alfa = 0.55f * (1.0f - u) * (1.0f - u) * a;
    meio = Fade((Color){ 255, 222, 150, 255 }, alfa);
    nada = Fade((Color){ 255, 222, 150, 255 }, 0.0f);
    rlDrawRenderBatchActive();
    rlDisableBackfaceCulling();
    BeginBlendMode(BLEND_ADDITIVE);
    rlBegin(RL_TRIANGLES);
    for (int i = 0; i < lados; i++) {
        float a0 = i * 2.0f * PI / lados, a1 = (i + 1) * 2.0f * PI / lados;
        float r[3] = { rx - larg, rx, rx + larg };
        Color cor[3] = { nada, meio, nada };
        for (int anel = 0; anel < 2; anel++) {   /* de dentro ao meio e do meio a fora */
            float ra = fmaxf(0.0f, r[anel]), rb = r[anel + 1];
            Vector2 p0 = { c.x + cosf(a0) * ra, c.y + sinf(a0) * ra * k }, p1 = { c.x + cosf(a1) * ra, c.y + sinf(a1) * ra * k };
            Vector2 q0 = { c.x + cosf(a0) * rb, c.y + sinf(a0) * rb * k }, q1 = { c.x + cosf(a1) * rb, c.y + sinf(a1) * rb * k };
            Color ca = cor[anel], cb = cor[anel + 1];
            rlColor4ub(ca.r, ca.g, ca.b, ca.a); rlVertex2f(p0.x, p0.y);
            rlColor4ub(cb.r, cb.g, cb.b, cb.a); rlVertex2f(q0.x, q0.y);
            rlColor4ub(cb.r, cb.g, cb.b, cb.a); rlVertex2f(q1.x, q1.y);
            rlColor4ub(ca.r, ca.g, ca.b, ca.a); rlVertex2f(p0.x, p0.y);
            rlColor4ub(cb.r, cb.g, cb.b, cb.a); rlVertex2f(q1.x, q1.y);
            rlColor4ub(ca.r, ca.g, ca.b, ca.a); rlVertex2f(p1.x, p1.y);
        }
    }
    rlEnd();
    EndBlendMode();
    rlDrawRenderBatchActive();   /* esvazia o lote antes de religar o descarte (CLAUDE.md) */
    rlEnableBackfaceCulling();
}

/* PARTICULAS macias: pontos de luz desfocados (degrade radial somado),
   dourados e creme, de tamanhos variados, subindo devagar em volta do
   letreiro; cada uma nasce, sobe e apaga, e renasce. Nada acima do teto. */
static void particulas(Vector2 c, int quantas, float t, float a) {
    static const Color COR[3] = { { 255, 206, 110, 255 }, { 255, 238, 200, 255 }, { 255, 180, 80, 255 } };
    if (quantas <= 0 || a <= 0.0f) return;
    BeginBlendMode(BLEND_ADDITIVE);
    for (int i = 0; i < quantas; i++) {
        float vida = 1.6f + (float)((i * 29) % 11) * 0.12f;
        float fase = fmodf(t + (float)((i * 53) % 97) / 97.0f * vida, vida) / vida;   /* 0 a 1 na vida dela */
        float x = c.x + ((float)((i * 211) % 1000) / 1000.0f - 0.5f) * 1300.0f + sinf(t * 1.1f + i) * 14.0f;
        float y = c.y + 220.0f - ((float)((i * 97) % 300)) - fase * (90.0f + (float)((i * 17) % 60));
        float r = 7.0f + (float)((i * 37) % 7) * 3.5f;
        float brilho = sinf(PI * fase);   /* nasce e apaga devagar */
        if (y - r < PEDIDO_TETO) continue;
        DrawCircleGradient((Vector2){ x, y }, r, Fade(COR[i % 3], 0.55f * brilho * a), Fade(COR[i % 3], 0.0f));
    }
    EndBlendMode();
}

/* CARTAS voando de tras do letreiro: versos e faces do proprio baralho
   saem do centro em leque, girando, crescem um pouco, desaceleram e caem
   sumindo. Em levas (o doze solta duas); cada carta com direcao, giro e
   face fixos pelo indice. 't' desde a batida. */
#define CARTAS_VOO_VIDA   1.40f
#define CARTAS_VOO_ENTRE  0.55f   /* entre uma leva e outra */
static void cartas_voando(Vector2 c, int quantas, int levas, float t, float a) {
    static const Carta FACES[6] = { { PAUS, QUATRO }, { COPAS, SETE }, { ESPADAS, AS }, { OUROS, SETE },
                                    { COPAS, TRES }, { ESPADAS, REI } };
    int porLeva = levas > 0 ? quantas / levas : 0;
    if (quantas <= 0 || a <= 0.0f) return;
    for (int i = 0; i < quantas; i++) {
        int leva = i / porLeva, k = i % porLeva;
        float u = (t - leva * CARTAS_VOO_ENTRE) / CARTAS_VOO_VIDA, s, lado, ang, alcance, x, y, w, alfa, gira;
        if (u <= 0.0f || u >= 1.0f) continue;
        /* o leque: de quase horizontal para a esquerda ate para a direita,
           passando por cima; cada leva com o leque deslocado */
        ang = PI + (PI * ((float)k + 0.5f + (leva ? 0.5f : 0.0f)) / (float)porLeva);
        lado = cosf(ang);
        s = anima_freia(u);   /* sai rapido e desacelera */
        alcance = 560.0f + (float)((i * 71) % 5) * 45.0f;
        x = c.x + lado * alcance * s;
        y = c.y + sinf(ang) * 170.0f * s + 520.0f * u * u;   /* sobe pouco e cai */
        w = 70.0f + 34.0f * anima_suave(fminf(1.0f, u / 0.5f));   /* cresce um pouco */
        gira = (lado >= 0.0f ? 1.0f : -1.0f) * (260.0f + (float)((i * 43) % 5) * 60.0f) * u + (float)((i * 37) % 40) - 20.0f;
        alfa = fminf(1.0f, u / 0.06f) * (1.0f - anima_suave(fmaxf(0.0f, (u - 0.55f) / 0.45f))) * a;
        if (y - w * 0.8f < PEDIDO_TETO) continue;   /* a linha do topo fica limpa */
        cartas_mesa_carta_2d(FACES[i % 6], i % 2 == 0, (Vector2){ x, y }, w, gira, alfa);
    }
}

/* CONFETE dourado caindo (doze), da linha do topo para baixo, girando e
   virando (a largura acompanha o cosseno). Cada papel com queda, balanco
   e cor fixos pelo indice; quem chega embaixo volta ao alto, aparecendo
   devagar. 't' desde a batida. */
static void confete(int quantos, float t, float a) {
    static const Color OURO[3] = { { 255, 214, 92, 255 }, { 232, 170, 48, 255 }, { 255, 244, 196, 255 } };
    const float altura = TELA_ALTURA - PEDIDO_TETO;
    if (quantos <= 0 || a <= 0.0f) return;
    for (int i = 0; i < quantos; i++) {
        float x0 = (float)((i * 397) % 1900) + 10.0f, v = 150.0f + (float)((i * 53) % 120);
        float y = fmodf((float)((i * 211) % 700) + v * t, altura);
        float x = x0 + sinf(t * (1.3f + (i % 5) * 0.3f) + i) * 24.0f;
        float vira = cosf(t * (4.0f + (i % 7)) + i * 1.7f), gira = t * (90.0f + (i % 9) * 25.0f) + i * 40.0f;
        float lado = 10.0f + (float)(i % 4) * 3.0f, entra = fminf(1.0f, y / 60.0f);
        DrawRectanglePro((Rectangle){ x, PEDIDO_TETO + y, lado * fmaxf(0.15f, fabsf(vira)), lado * 0.6f },
                         (Vector2){ lado * 0.5f * fabsf(vira), lado * 0.3f }, gira, Fade(OURO[i % 3], a * entra));
    }
}

/* O FUNDO escurecendo mais em volta (doze): uma vinheta nas quatro
   beiradas, por cima do veu. */
static void vinheta(float a) {
    Color preto = Fade(BLACK, a), nada = Fade(BLACK, 0.0f);
    if (a <= 0.0f) return;
    DrawRectangleGradientH(0, 0, 560, TELA_ALTURA, preto, nada);
    DrawRectangleGradientH(TELA_LARGURA - 560, 0, 560, TELA_ALTURA, nada, preto);
    DrawRectangleGradientV(0, TELA_ALTURA - 300, TELA_LARGURA, 300, nada, preto);
}

/* "Volta para tras" no fim da entrada: passa um pouco do tamanho e
   assenta (o aviso da manilha). */
static float bate(float u) {
    const float c = 1.9f;
    if (u >= 1.0f) return 1.0f;
    if (u <= 0.0f) return 0.0f;
    u -= 1.0f;
    return 1.0f + (c + 1.0f) * u * u * u + c * u * u;
}

/* A BATIDA: o fator de tamanho passa do assentado ate 'b' e volta, com
   uma pequena sobra para baixo no fim (u de 0 a 1). Comeca e acaba em 1:
   nada salta entre a entrada, a batida e a permanencia. */
static float batida(float u, float b) {
    if (u <= 0.0f || u >= 1.0f) return 1.0f;
    if (u < 0.7f) return 1.0f + (b - 1.0f) * sinf(PI * u / 0.7f);
    return 1.0f - 0.025f * sinf(PI * (u - 0.7f) / 0.3f);
}

void telas_anuncio_pedido(int assento, int valor, const char *nomeValor, Vector2 origem, Rectangle cracha,
                          float tempo, float inicioSaida) {
    NivelPedido n = nivel_do_pedido(valor);
    Vector2 alvo = centro_do_pedido(valor), c;
    Rectangle vale = hud_area_vale();
    Vector2 destino = { vale.x + vale.width * 0.5f, vale.y + vale.height * 0.5f };
    Color corTime = tema_cor_da_dupla(assento);
    float t = tempo - ANIMA_GRITO_ENTRADA;                     /* desde a batida */
    float fica = tempo - ANIMA_GRITO_ENTRADA - ANIMA_GRITO_BATIDA;   /* desde o comeco da permanencia */
    float saiu = (tempo - inicioSaida) / ANIMA_GRITO_SAIDA;    /* 0 a 1 na saida */
    float fator, graus = 0.0f, alfa = 1.0f, efeitos, veu;

    if (saiu >= 1.0f) return;   /* ja chegou ao VALE (o pulso e do placar) */
    if (saiu < 0.0f) saiu = 0.0f;
    /* os efeitos da permanencia (raios, confete, vinheta) acendem na
       batida e apagam com a saida */
    efeitos = anima_prender(t / 0.20f) * (1.0f - anima_suave(saiu));
    veu = fminf(1.0f, tempo / 0.12f) * (1.0f - anima_suave(saiu));

    DrawRectangle(0, 0, TELA_LARGURA, TELA_ALTURA, Fade(BLACK, 0.62f * veu));
    vinheta(n.escurece * efeitos);
    /* o cracha de quem pediu pisca na cor do time, por cima do veu */
    if (cracha.width > 0.0f && veu > 0.0f) {
        /* so contornos (o nome continua a vista): um aro forte e um halo
           largo, acendendo e apagando */
        float p = 0.5f + 0.5f * cosf(tempo * 2.0f * PI / ANIMA_PEDIDO_PISCA);
        Rectangle g = { cracha.x - 6, cracha.y - 6, cracha.width + 12, cracha.height + 12 };
        Rectangle h = { cracha.x - 16, cracha.y - 16, cracha.width + 32, cracha.height + 32 };
        DrawRectangleRoundedLinesEx(h, 0.6f, 8, 12.0f, Fade(ColorBrightness(corTime, 0.4f), (0.15f + 0.35f * p) * veu));
        DrawRectangleRoundedLinesEx(g, 0.5f, 8, 6.0f, Fade(ColorBrightness(corTime, 0.6f), (0.35f + 0.65f * p) * veu));
    }

    if (t < 0.0f) {
        /* ENTRADA: a palavra cresce do tamanho inicial ate o cheio, com um
           rastro de luz na cor do time */
        float voo = anima_suave(tempo / ANIMA_GRITO_ENTRADA);
        c = (Vector2){ origem.x + (alvo.x - origem.x) * voo, origem.y + (alvo.y - origem.y) * voo };
        fator = ANIMA_PEDIDO_TAM_INICIO + (1.0f - ANIMA_PEDIDO_TAM_INICIO) * voo;
        DrawCircleGradient(c, PEDIDO_PALAVRA * n.escala * fator * 0.9f, Fade(ColorBrightness(corTime, 0.4f), 0.55f),
                           Fade(corTime, 0.0f));
        palavra(valor, nomeValor, c, fator, 0.0f, fminf(1.0f, tempo / 0.06f));
        return;
    }

    /* a pose PARADA (batida e permanencia) no instante 'ate' */
    {
        float ate = fminf(tempo, inicioSaida), f = ate - ANIMA_GRITO_ENTRADA - ANIMA_GRITO_BATIDA;
        c = alvo;
        if (f < 0.0f) {
            fator = batida((ate - ANIMA_GRITO_ENTRADA) / ANIMA_GRITO_BATIDA, n.batida);
        } else {
            fator = 1.0f + ANIMA_GRITO_RESPIRA * sinf(f * 2.0f * PI / ANIMA_GRITO_RESPIRA_T);
            graus = ANIMA_GRITO_BALANCO * sinf(f * 2.0f * PI / ANIMA_GRITO_BALANCO_T);
        }
    }
    /* SAIDA: de onde estava, encolhe e vai ao VALE, apagando no fim */
    if (saiu > 0.0f) {
        float e = saiu * saiu;   /* sai devagar e acelera para o placar */
        c = (Vector2){ c.x + (destino.x - c.x) * e, c.y + (destino.y - c.y) * e };
        fator *= 1.0f - 0.94f * anima_suave(saiu);
        graus *= 1.0f - saiu;
        alfa = 1.0f - anima_prender((saiu - 0.55f) / 0.45f);
    }

    /* atras da palavra: o estouro (so no provisorio, sem a arte) */
    {
        float pulso = 1.0f + 0.05f * sinf(t * 2.0f * PI / ANIMA_PEDIDO_PULSO);
        float b = anima_prender(t / ANIMA_GRITO_BATIDA);
        float raio = PEDIDO_ESTOURO * n.escala * (0.4f + 0.6f * b) * pulso * fator;
        estouro(c, raio, t * ANIMA_PEDIDO_GIRO, fminf(1.0f, t / 0.06f + 0.3f) * alfa, valor);
    }
    /* de TRAS do letreiro, nesta ordem: o halo, a onda da batida, as
       particulas e as cartas voando (e o confete do doze) */
    halo_do_letreiro(valor, alvo, n.halo, t, efeitos);
    if (n.onda) onda_de_choque(alvo, t / ANIMA_GRITO_ONDA, efeitos);
    particulas(alvo, n.particulas, t, efeitos);
    cartas_voando(alvo, n.cartas, n.levas, t, efeitos);
    confete(n.confete, t, efeitos);

    palavra(valor, nomeValor, c, fator, graus, alfa);
    /* o brilho que varre a palavra, uma vez, no comeco da permanencia */
    if (recurso_existe(grito_do_valor(valor)))
        letreiro_brilho(valor, c, fator, graus, (fica - ANIMA_GRITO_BRILHO0) / ANIMA_GRITO_BRILHO, alfa);
    /* o clarao da batida (so o doze): dourado claro, no maximo 45%
       (quase branco apagava a mesa inteira) */
    if (n.clarao > 0.0f && t < 0.25f)
        DrawRectangle(0, (int)PEDIDO_TETO, TELA_LARGURA, TELA_ALTURA - (int)PEDIDO_TETO,
                      Fade(TEMA_COR_CLARAO_DOZE, n.clarao * (1.0f - t / 0.25f)));
}

void telas_cobertura_resposta(int assentoResponde, const char *nomeResponde, int assentoPediu, const char *nomePediu,
                              const char *nomeValor, float tempo, float trava) {
    float a = entrada(tempo);
    /* Mesma tela da vez, com a ficha do pedido (a do VAR: retrato de quem
       pediu e a palavra) pequena no alto do quadro; o VEZ DE continua o
       mais forte. */
    painel_da_troca(a);
    ficha_desenhar(assentoPediu, nomePediu, nomeValor, FICHA_PEDIDO,
                   TELA_LARGURA * 0.5f - ficha_largura(nomeValor) * 0.5f, PAINEL_TROCA.y + 84.0f, a);
    vez_de(assentoResponde, nomeResponde, a);
    tecla_para_continuar(tempo, trava, a);
}

/* ------------------------------------------------------------- ESC */

void telas_painel_saida(const UiBotao *sim, const UiBotao *nao, float entrada) {
    Rectangle q = TELAS_SAIDA_PAINEL;
    float cx = q.x + q.width * 0.5f, cy = q.y + q.height * 0.5f, escala = 0.94f + 0.06f * entrada;
    /* por cima do jogo ja borrado (main_gui.c): escurece mais um pouco, e o
       quadro de bar entra crescendo; os botoes no padrao do jogo */
    DrawRectangle(0, 0, TELA_LARGURA, TELA_ALTURA, Fade(BLACK, 0.30f * entrada));
    rlDrawRenderBatchActive();
    rlPushMatrix();
    rlTranslatef(cx, cy, 0.0f);
    rlScalef(escala, escala, 1.0f);
    rlTranslatef(-cx, -cy, 0.0f);
    ui_sombra_painel(q, entrada);
    ui_painel_arte(q, entrada);
    ui_titulo("Voltar ao menu?", cx, q.y + 96.0f, 76.0f, Fade(TEMA_COR_MOLDURA, entrada));
    ui_texto("A partida em andamento será perdida.", cx, q.y + 200.0f, 36.0f, Fade(TEMA_COR_TEXTO, entrada));
    ui_botao_desenhar(sim, TELAS_SAIDA_SIM, "SIM", UI_COR_BOTAO_SAIR, 46.0f, 1);
    /* ESC fecha o painel, que e o mesmo que o NAO: a tecla vai dentro dele */
    ui_botao_com_dica(nao, TELAS_SAIDA_NAO, "NÃO", "ESC", UI_COR_BOTAO_JOGAR, 46.0f, 1);
    rlDrawRenderBatchActive();
    rlPopMatrix();
}

/* ------------------------------------------------------------ manilha */

/* Os nomes das manilhas pelo naipe (a mais forte e o zap). */
static const char *nome_da_manilha(int naipe) {
    switch (naipe) {
    case PAUS: return "ZAP!";
    case COPAS: return "COPAS!";
    case ESPADAS: return "ESPADILHA!";
    default: return "OUROS!";
    }
}

#define MANILHA_DURA 1.0f   /* o aviso dura a pausa do pouso */

void telas_aviso_manilha(int naipe, Vector2 base, float tempo) {
    const char *nome = nome_da_manilha(naipe);
    float entra = tempo / 0.15f, sai = (MANILHA_DURA - tempo) / 0.2f, a, escala;
    Vector2 m;
    Rectangle r;
    if (tempo < 0.0f || tempo > MANILHA_DURA) return;
    a = fminf(1.0f, fminf(entra, sai));
    escala = 0.6f + 0.4f * bate(fminf(1.0f, entra));
    m = ui_medir(FONTE_TITULO, nome, 46.0f * escala, 1.0f);
    r = (Rectangle){ base.x - m.x * 0.5f - 26.0f, base.y - m.y - 20.0f, m.x + 52.0f, m.y + 16.0f };
    ui_sombra_peca(r, a);
    DrawRectangleRounded(r, 0.4f, 8, Fade((Color){ 34, 22, 12, 255 }, a));
    DrawRectangleRoundedLinesEx(r, 0.4f, 8, 3.0f, Fade(TEMA_COR_MOLDURA, a));
    ui_titulo(nome, base.x, r.y + 8.0f, 46.0f * escala, Fade(TEMA_COR_MOLDURA, a));
}
