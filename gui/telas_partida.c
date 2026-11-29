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
#include "rlgl.h"
#include <math.h>

#define COR_MOLDURA TEMA_COR_MOLDURA
#define COR_TEXTO   TEMA_COR_TEXTO

/* Caixa do personagem na cobertura: no meio, acima do nome. */
#define COBERTURA_PERSONAGEM ((Rectangle){ 760, 120, 400, 520 })



/* Texto centralizado (pelo ui.c, que a conferencia de leitura ve). */
static void texto_em(FonteId fonte, const char *texto, float cx, float y, float tamanho, Color cor) {
    Vector2 medida = ui_medir(fonte, texto, tamanho, 1.0f);
    ui_escrever(fonte, texto, (Vector2){ cx - medida.x * 0.5f, y }, tamanho, 1.0f, cor);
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

float telas_placa_alfa(float tempo, float duracao) {
    /* entra (ANIMA_PLACA_ENTRA) e, no fim da apuracao, sai (ANIMA_PLACA_SAI) */
    float entra = anima_suave(tempo / ANIMA_PLACA_ENTRA > 1.0f ? 1.0f : (tempo < 0.0f ? 0.0f : tempo / ANIMA_PLACA_ENTRA));
    float u = (tempo - (duracao - ANIMA_PLACA_SAI)) / ANIMA_PLACA_SAI;
    float sai = anima_suave(u < 0.0f ? 0.0f : (u > 1.0f ? 1.0f : u));
    return entra * (1.0f - sai);
}

void telas_resultado_rodada(int resultado, const char *nomeTime, float tempo, float duracao) {
    const FonteId texto = FONTE_TEXTO;
    Rectangle r = TELAS_RESULTADO_RODADA;
    float a = telas_placa_alfa(tempo, duracao), cx, nome, tam = 70.0f;
    float escala = ANIMA_PLACA_DE + (1.0f - ANIMA_PLACA_DE) * a;
    float dentro = 2.0f * (UI_QUADRO_BORDA + TELAS_RESULTADO_FOLGA);   /* madeira e folga dos dois lados */
    const char *rotulo = "Empate";
    Color cor = HUD_COR_EMPATE;

    if (a <= 0.0f) return;
    if (resultado == 0 || resultado == 1) {
        rotulo = nomeTime;
        cor = tema_cor_texto_da_dupla(resultado);
    }
    /* a placa do tamanho do nome mais a folga, presa no canto esquerdo;
       passou do maximo (nome muito largo), a letra e que encolhe */
    nome = ui_medir(FONTE_TITULO, rotulo, tam, 1.0f).x;
    if (nome + dentro > r.width) {
        tam *= (r.width - dentro) / nome;
        nome = r.width - dentro;
    }
    r.width = nome + dentro < TELAS_RESULTADO_MINIMA ? TELAS_RESULTADO_MINIMA : nome + dentro;
    cx = r.x + r.width * 0.5f;
    /* so o quadro com a sombra macia: a cor de quem levou esta no nome;
       cresce de 85% em volta do proprio centro, com o alfa */
    rlDrawRenderBatchActive();
    rlPushMatrix();
    rlTranslatef(cx, r.y + r.height * 0.5f, 0.0f);
    rlScalef(escala, escala, 1.0f);
    rlTranslatef(-cx, -(r.y + r.height * 0.5f), 0.0f);
    ui_painel_ex(r, a);
    if (resultado == 0 || resultado == 1) texto_em(texto, "Rodada:", cx, r.y + 12.0f, 36.0f, Fade(COR_TEXTO, a));
    ui_titulo(rotulo, cx, r.y + (resultado == 0 || resultado == 1 ? 56.0f : 32.0f) + (70.0f - tam) * 0.5f, tam,
              Fade(cor, a));
    rlDrawRenderBatchActive();
    rlPopMatrix();
}

/* FIM DA MAO: uma faixa escura de lado a lado, CENTRADA na altura da tela
   (y 540), com o miolo a 88% e as bordas esmaecendo num degrade curto, e um
   fio de 3 px na cor do time vencedor logo dentro de cada borda. Fora dela
   a mesa escurece so 35%. O conteudo e um bloco centrado DENTRO da faixa,
   com o mesmo espaco entre os niveis: "FIM DA MÃO" (dourado, espacado), o
   time (grande, na cor dele), a ficha "+N PONTOS", "<time> correu" quando
   houver e o ESPACO com o icone de clique. As contas ficam em
   telas_fim_mao_layout e telas_fim_mao_anima (a conferencia mede as duas). */
#define FIM_MAO_ROTULO_LETRA  28.0f
#define FIM_MAO_ROTULO_ESP     9.0f
#define FIM_MAO_NOME_LETRA    92.0f
#define FIM_MAO_FICHA_ALT     56.0f
#define FIM_MAO_FICHA_LETRA   38.0f
#define FIM_MAO_CORREU_LETRA  28.0f
#define FIM_MAO_ESPACO        20.0f   /* o mesmo entre todos os niveis */

static float trecho(float t, float inicio, float dur) {
    float u = (t - inicio) / dur;
    return u < 0.0f ? 0.0f : (u > 1.0f ? 1.0f : u);
}

static const char *rotulo_nome(int dupla, const char *nomeTime) {
    return (dupla == 0 || dupla == 1) ? nomeTime : "Mão empatada";
}

static const char *texto_ficha(int pontos) {
    return TextFormat("+%d %s", pontos, pontos == 1 ? "PONTO" : "PONTOS");
}

void telas_fim_mao_layout(int dupla, const char *nomeTime, const char *timeCorreu, int pontos, FimMaoLayout *l) {
    float h[5], total = 0.0f, y;
    int n = 0, ganhou = (dupla == 0 || dupla == 1);
    Rectangle *nivel[5];
    l->faixa = (Rectangle){ 0, TELAS_FIM_MAO_CENTRO - TELAS_FIM_MAO_ALT * 0.5f, TELA_LARGURA, TELAS_FIM_MAO_ALT };
    l->temCorreu = ganhou && timeCorreu != NULL;
    /* a altura de cada nivel, na ordem em que aparecem */
    h[n] = ui_medir(FONTE_TEXTO, "FIM DA MÃO", FIM_MAO_ROTULO_LETRA, FIM_MAO_ROTULO_ESP).y; nivel[n++] = &l->rotulo;
    h[n] = ui_medir(FONTE_TITULO, rotulo_nome(dupla, nomeTime), FIM_MAO_NOME_LETRA, 1.0f).y; nivel[n++] = &l->nome;
    /* empate: no lugar da ficha, "ninguém pontua" na mesma altura */
    h[n] = FIM_MAO_FICHA_ALT; nivel[n++] = &l->ficha;
    if (l->temCorreu) { h[n] = ui_medir(FONTE_TEXTO, "correu", FIM_MAO_CORREU_LETRA, 1.0f).y; nivel[n++] = &l->correu; }
    else l->correu = (Rectangle){ 0 };
    h[n] = UI_DICA_TECLA; nivel[n++] = &l->teclas;
    for (int k = 0; k < n; k++) total += h[k];
    total += FIM_MAO_ESPACO * (n - 1);
    y = TELAS_FIM_MAO_CENTRO - total * 0.5f;
    for (int k = 0; k < n; k++) {
        *nivel[k] = (Rectangle){ 0, y, TELA_LARGURA, h[k] };
        y += h[k] + FIM_MAO_ESPACO;
    }
    {   /* a largura de verdade de cada nivel (a conferencia ve o bloco) */
        float wr = ui_medir(FONTE_TEXTO, "FIM DA MÃO", FIM_MAO_ROTULO_LETRA, FIM_MAO_ROTULO_ESP).x;
        float wn = ui_medir(FONTE_TITULO, rotulo_nome(dupla, nomeTime), FIM_MAO_NOME_LETRA, 1.0f).x;
        float wf = ui_medir(FONTE_TITULO, texto_ficha(pontos), FIM_MAO_FICHA_LETRA, 1.0f).x + 56.0f;
        float cx = TELA_LARGURA * 0.5f;
        if (wn > 1600.0f) wn = 1600.0f;
        l->rotulo.x = cx - wr * 0.5f; l->rotulo.width = wr;
        l->nome.x = cx - wn * 0.5f; l->nome.width = wn;
        l->ficha.x = cx - wf * 0.5f; l->ficha.width = wf;
    }
    l->centroBloco = (l->rotulo.y + l->teclas.y + l->teclas.height) * 0.5f;
}

/* De e para com a curva suave: a entrada, e a saida por cima dela. */
static float suave_trecho(float t, float inicio, float dur) {
    return anima_suave(trecho(t, inicio, dur));
}

void telas_fim_mao_anima(float tempo, float saida, FimMaoAnima *a) {
    float u = trecho(tempo, ANIMA_FIM_MAO_NOME0, ANIMA_FIM_MAO_NOME_DUR);
    float f = trecho(tempo, ANIMA_FIM_MAO_FICHA0, ANIMA_FIM_MAO_FICHA_DUR);
    a->abre = suave_trecho(tempo, 0.0f, ANIMA_FIM_MAO_ABRE);
    a->rotulo = suave_trecho(tempo, ANIMA_FIM_MAO_ROTULO0, ANIMA_FIM_MAO_ROTULO_DUR);
    /* o nome: acende no comeco e cresce de 85% ate passar 4%, depois assenta */
    a->nome = anima_suave(u / 0.4f > 1.0f ? 1.0f : u / 0.4f);
    a->escalaNome = u < 0.65f ? ANIMA_FIM_MAO_NOME_DE + (ANIMA_FIM_MAO_NOME_PASSA - ANIMA_FIM_MAO_NOME_DE) * anima_suave(u / 0.65f)
                              : ANIMA_FIM_MAO_NOME_PASSA + (1.0f - ANIMA_FIM_MAO_NOME_PASSA) * anima_suave((u - 0.65f) / 0.35f);
    /* a ficha: um pulso (cresce passando 12% e volta) e o numero contando */
    a->ficha = anima_suave(f / 0.4f > 1.0f ? 1.0f : f / 0.4f);
    a->escalaFicha = f < 0.6f ? 0.7f + 0.42f * anima_suave(f / 0.6f) : 1.12f - 0.12f * anima_suave((f - 0.6f) / 0.4f);
    a->conta = suave_trecho(tempo, ANIMA_FIM_MAO_FICHA0, ANIMA_FIM_MAO_CONTA);
    a->correu = suave_trecho(tempo, ANIMA_FIM_MAO_CORREU0, ANIMA_FIM_MAO_SURGE);
    a->teclas = suave_trecho(tempo, ANIMA_FIM_MAO_TECLAS0, ANIMA_FIM_MAO_SURGE);
    if (saida > 0.0f) {
        /* fecha na ordem inversa, cada um saindo de onde estava (a entrada
           pode ter sido cortada pelo clique): teclas, correu, ficha, nome,
           rotulo e por ultimo a faixa, para o centro */
        a->teclas *= 1.0f - suave_trecho(saida, 0.00f, 0.40f);
        a->correu *= 1.0f - suave_trecho(saida, 0.10f, 0.40f);
        a->ficha *= 1.0f - suave_trecho(saida, 0.20f, 0.40f);
        a->nome *= 1.0f - suave_trecho(saida, 0.30f, 0.40f);
        a->rotulo *= 1.0f - suave_trecho(saida, 0.40f, 0.35f);
        a->abre *= 1.0f - suave_trecho(saida, 0.45f, 0.55f);
    }
}

/* A faixa aberta ate a fracao 'abre', a partir do centro: miolo a 88%,
   degrade curto nas bordas e o fio na cor do time logo dentro delas. */
static void faixa_fim_mao(const FimMaoLayout *l, float abre, Color fio) {
    float meio = l->faixa.y + l->faixa.height * 0.5f, h = l->faixa.height * abre, topo = meio - h * 0.5f;
    float d = TELAS_FIM_MAO_DEGRADE < h * 0.5f ? TELAS_FIM_MAO_DEGRADE : h * 0.5f;
    Color cheia = { TEMA_COR_PAINEL.r, TEMA_COR_PAINEL.g, TEMA_COR_PAINEL.b, (unsigned char)(255 * 0.88f) };
    Color vazia = Fade(cheia, 0.0f);
    if (h <= 0.5f) return;
    DrawRectangleGradientV(0, (int)topo, TELA_LARGURA, (int)d, vazia, cheia);
    DrawRectangle(0, (int)(topo + d), TELA_LARGURA, (int)(h - 2.0f * d), cheia);
    DrawRectangleGradientV(0, (int)(topo + h - d), TELA_LARGURA, (int)d, cheia, vazia);
    if (h > 2.0f * TELAS_FIM_MAO_DEGRADE) {
        DrawRectangle(0, (int)(topo + d - 3.0f), TELA_LARGURA, 3, Fade(fio, abre));
        DrawRectangle(0, (int)(topo + h - d), TELA_LARGURA, 3, Fade(fio, abre));
    }
}

/* A ficha dourada dos pontos (texto escuro sobre o dourado, o par da aba
   escolhida do fim), do tamanho do texto final: o numero conta por dentro
   sem a ficha mudar de largura. */
static void ficha_pontos(Rectangle lugar, int pontos, int mostrado, float escala, float a) {
    float cx = lugar.x + lugar.width * 0.5f, cy = lugar.y + lugar.height * 0.5f;
    float w = lugar.width * escala, h = lugar.height * escala, tam = FIM_MAO_FICHA_LETRA * escala;
    Rectangle r = { cx - w * 0.5f, cy - h * 0.5f, w, h };
    (void)pontos;
    if (a <= 0.0f) return;
    ui_sombra_peca(r, a);
    DrawRectangleRounded(r, 0.5f, 10, Fade(TEMA_COR_MOLDURA, a));
    ui_leitura_elemento(r, "ficha dos pontos");
    ui_titulo(texto_ficha(mostrado), cx, cy - tam * 0.5f, tam, Fade((Color){ 30, 20, 12, 255 }, a));
}

static void desenhar_fim_mao(int dupla, const char *nomeTime, const char *timeCorreu, int pontos, const FimMaoAnima *a,
                             float convite) {
    FimMaoLayout l;
    int ganhou = (dupla == 0 || dupla == 1);
    float cx = TELA_LARGURA * 0.5f;
    telas_fim_mao_layout(dupla, nomeTime, timeCorreu, pontos, &l);

    DrawRectangle(0, 0, TELA_LARGURA, TELA_ALTURA, Fade(BLACK, 0.35f * a->abre));
    faixa_fim_mao(&l, a->abre, ganhou ? tema_cor_da_dupla(dupla) : HUD_COR_EMPATE);
    if (a->abre <= 0.0f) return;

    ui_escrever(FONTE_TEXTO, "FIM DA MÃO", (Vector2){ l.rotulo.x, l.rotulo.y }, FIM_MAO_ROTULO_LETRA, FIM_MAO_ROTULO_ESP,
                Fade(COR_MOLDURA, a->rotulo));
    {   /* o nome cresce e assenta em volta do proprio centro */
        float tam = FIM_MAO_NOME_LETRA * a->escalaNome, meio = l.nome.y + l.nome.height * 0.5f;
        Color cor = ganhou ? tema_cor_texto_da_dupla(dupla) : COR_TEXTO;
        if (a->nome > 0.0f)
            ui_titulo_que_cabe(rotulo_nome(dupla, nomeTime), cx, meio - l.nome.height * 0.5f * a->escalaNome, tam,
                               1600.0f * a->escalaNome, Fade(cor, a->nome));
    }
    if (ganhou) {
        ficha_pontos(l.ficha, pontos, (int)lroundf(pontos * a->conta), a->escalaFicha, a->ficha);
        if (l.temCorreu)
            ui_texto_que_cabe(TextFormat("%s correu", timeCorreu), cx, l.correu.y, FIM_MAO_CORREU_LETRA, 1600.0f,
                              Fade(TEMA_COR_TEXTO_2, a->correu));
    } else {
        ui_texto("ninguém pontua", cx, l.ficha.y + (l.ficha.height - 34.0f) * 0.5f, 34.0f, Fade(TEMA_COR_TEXTO_2, a->ficha));
    }
    {   /* o ESPACO e o clique, respirando pelo relogio (continua igual na
           saida, sem saltar) */
        float t = a->teclas * convite;
        ui_dica_continuar((Vector2){ cx, l.teclas.y + l.teclas.height * 0.5f }, t * ui_tecla_respiro((float)GetTime()), t);
    }
}

void telas_fim_mao(int dupla, const char *nomeTime, const char *timeCorreu, int pontos, float tempo, float trava) {
    FimMaoAnima a;
    telas_fim_mao_anima(tempo, 0.0f, &a);
    desenhar_fim_mao(dupla, nomeTime, timeCorreu, pontos, &a, convite(tempo, trava));
}

void telas_fim_mao_saida(int dupla, const char *nomeTime, const char *timeCorreu, int pontos, float tempoFinal,
                         float trava, float saida) {
    FimMaoAnima a;
    telas_fim_mao_anima(tempoFinal, saida, &a);
    desenhar_fim_mao(dupla, nomeTime, timeCorreu, pontos, &a, convite(tempoFinal, trava));
}

/* ----------------------------------------------------------------- truco */


/* ANUNCIO DO PEDIDO, em fases (tempos em anima.h, ANIMA_GRITO_*):
   ENTRADA, a palavra (o letreiro pintado ui/grito_truco.png,
   grito_seis.png, grito_doze.png, ja com o balao) nasce pequena no cracha
   de quem pediu e voa crescendo ate o centro, enquanto o cracha pisca na
   cor do time; BATIDA, passa do tamanho e assenta, com o tremor curto da
   tela; PERMANENCIA, respira (escala e balanco) com os efeitos do nivel;
   SAIDA, encolhe e some em direcao ao VALE do placar (que pulsa: hud.c).
   ESCALADA (tabela NIVEIS): TRUCO so o brilho que varre a palavra; SEIS o
   brilho, raios girando devagar atras e faiscas; DOZE tudo isso, mais os
   aneis, confete dourado caindo, clarao na batida e o fundo mais escuro
   em volta. */
typedef struct {
    float escala, tremor, tremorDur, clarao, batida;
    int faiscas, aneis, raios, confete;
    float escurece;   /* o quanto o fundo escurece a mais em volta (vinheta) */
} NivelPedido;

static NivelPedido nivel_do_pedido(int valor) {
    static const NivelPedido NIVEIS[3] = {
        /* escala tremor dur  clarao batida            faiscas aneis raios confete escurece */
        { 1.00f,  4.0f, 0.20f, 0.00f, TEMA_GRITO_TRUCO_BATIDA,   0, 0,  0,   0, 0.00f },
        { 1.25f,  7.0f, 0.24f, 0.00f, TEMA_GRITO_SEIS_BATIDA,   70, 0, 14,   0, 0.00f },
        { 1.50f, 12.0f, 0.30f, 0.45f, TEMA_GRITO_DOZE_BATIDA,  120, 2, 18, 110, 0.45f },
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
#define ANEL_ACHATA       0.32f  /* os aneis do doze sao elipses deitadas na mesa */
#define RAIOS_ACHATA      0.62f  /* os raios do seis e do doze, achatados como o estouro */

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

/* Faiscas do seis e do doze: saem do centro, rapidas e freando, e caem um
   pouco. 'leva' muda o desenho de cada rajada (as da permanencia nao
   repetem a primeira). */
static void faiscas(Vector2 centro, int quantas, float u, float alcance, int leva, float a) {
    if (u <= 0.0f || u >= 1.0f) return;
    for (int i = 0; i < quantas; i++) {
        float ang = i * 2.399963f + leva * 0.77f, vel = 0.45f + 0.55f * (((i + leva * 7) * 37) % 23) / 23.0f;
        float d = alcance * vel * (1.0f - (1.0f - u) * (1.0f - u));
        Vector2 p = { centro.x + cosf(ang) * d, centro.y + sinf(ang) * d * 0.7f + 140.0f * u * u };
        if (p.y < PEDIDO_TETO) continue;   /* a linha do topo fica limpa */
        Color cor = (i % 3 == 0) ? WHITE : (i % 3 == 1 ? (Color){ 255, 200, 60, 255 } : (Color){ 255, 110, 40, 255 });
        float lado = 6.0f + (i % 4) * 2.0f;
        DrawRectanglePro((Rectangle){ p.x, p.y, lado * 2.2f, lado * 0.5f }, (Vector2){ lado * 1.1f, lado * 0.25f },
                         ang * RAD2DEG, Fade(cor, (1.0f - u) * a));
    }
}

/* Um anel do estouro duplo, abrindo e sumindo: uma elipse deitada (como
   uma onda no tampo), achatada para nao subir ate a linha do topo. */
static void anel(Vector2 centro, float u, float raioFinal, float a) {
    const int lados = 96;
    float r, e;
    Color cor;
    if (u <= 0.0f || u >= 1.0f) return;
    r = raioFinal * (0.25f + 0.75f * (1.0f - (1.0f - u) * (1.0f - u)));
    e = 14.0f * (1.0f - u) + 3.0f;
    cor = Fade((Color){ 255, 236, 180, 255 }, 0.9f * (1.0f - u) * a);
    for (int k = 0; k < lados; k++) {
        float a0 = k * 2.0f * PI / lados, a1 = (k + 1) * 2.0f * PI / lados;
        Vector2 f0 = { centro.x + cosf(a0) * r, centro.y + sinf(a0) * r * ANEL_ACHATA };
        Vector2 f1 = { centro.x + cosf(a1) * r, centro.y + sinf(a1) * r * ANEL_ACHATA };
        Vector2 d0 = { centro.x + cosf(a0) * (r - e), centro.y + sinf(a0) * (r - e) * ANEL_ACHATA };
        Vector2 d1 = { centro.x + cosf(a1) * (r - e), centro.y + sinf(a1) * (r - e) * ANEL_ACHATA };
        DrawTriangle(f0, d0, d1, cor);   /* sentido anti-horario na tela */
        DrawTriangle(f0, d1, f1, cor);
    }
}

/* Um ponto a 'r' do centro no angulo dado, com os raios achatados e
   encurtados para nunca passar do teto (o topo fica limpo). */
static Vector2 ponta_do_raio(Vector2 c, float ang, float r) {
    float dy = sinf(ang) * RAIOS_ACHATA;
    if (dy < 0.0f) r = fminf(r, (c.y - PEDIDO_TETO) / -dy);
    return (Vector2){ c.x + cosf(ang) * r, c.y + dy * r };
}

/* RAIOS girando devagar atras da palavra (seis e doze): fachos dourados
   somados (mistura aditiva), alternando forte e fraco. */
static void raios(Vector2 c, int quantos, float giro, float a) {
    const float alcance = 1300.0f;
    if (quantos <= 0 || a <= 0.0f) return;
    BeginBlendMode(BLEND_ADDITIVE);
    for (int k = 0; k < quantos; k++) {
        float a0 = giro + k * 2.0f * PI / quantos, a1 = a0 + PI / quantos * 0.55f;
        Color cor = Fade((Color){ 255, 196, 90, 255 }, (k % 2 ? 0.10f : 0.17f) * a);
        DrawTriangle(c, ponta_do_raio(c, a1, alcance), ponta_do_raio(c, a0, alcance), cor);
    }
    EndBlendMode();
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

    /* atras da palavra: o estouro (provisorio), os raios, os aneis e as
       faiscas, no centro de parada */
    {
        float pulso = 1.0f + 0.05f * sinf(t * 2.0f * PI / ANIMA_PEDIDO_PULSO);
        float b = anima_prender(t / ANIMA_GRITO_BATIDA);
        float raio = PEDIDO_ESTOURO * n.escala * (0.4f + 0.6f * b) * pulso * fator;
        estouro(c, raio, t * ANIMA_PEDIDO_GIRO, fminf(1.0f, t / 0.06f + 0.3f) * alfa, valor);
    }
    raios(alvo, n.raios, t * ANIMA_PEDIDO_RAIOS_GIRO, efeitos);
    if (n.aneis > 0) {
        /* o par da batida e mais um a cada tanto na permanencia */
        float desde = fmodf(t, ANIMA_PEDIDO_ANEIS_A_CADA);
        int leva = (int)(t / ANIMA_PEDIDO_ANEIS_A_CADA);
        if (tempo < inicioSaida || leva == (int)((inicioSaida - ANIMA_GRITO_ENTRADA) / ANIMA_PEDIDO_ANEIS_A_CADA)) {
            anel(alvo, desde / ANIMA_PEDIDO_ANEL, 760.0f, efeitos);
            if (n.aneis >= 2) anel(alvo, (desde - ANIMA_PEDIDO_ANEL2) / ANIMA_PEDIDO_ANEL, 980.0f, efeitos);
        }
    }
    if (n.faiscas > 0) {
        /* uma rajada na batida e outras na permanencia, mais leves */
        float desde = fmodf(t, 0.90f);
        int leva = (int)(t / 0.90f);
        faiscas(alvo, leva == 0 ? n.faiscas : n.faiscas / 2, desde / 0.70f, 900.0f * n.escala, leva, efeitos);
    }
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

void telas_painel_saida(const UiBotao *sim, const UiBotao *nao) {
    DrawRectangle(0, 0, TELA_LARGURA, TELA_ALTURA, TEMA_FUNDO_ESCURO);   /* opaco: nenhuma carta aparece */
    ui_painel(TELAS_SAIDA_PAINEL);
    ui_titulo("Voltar ao menu?", TELA_LARGURA * 0.5f, TELAS_SAIDA_PAINEL.y + 70.0f, 80.0f, TEMA_COR_MOLDURA);
    ui_texto("A partida em andamento será perdida.", TELA_LARGURA * 0.5f, TELAS_SAIDA_PAINEL.y + 184.0f, 38.0f,
             TEMA_COR_TEXTO);
    ui_botao_desenhar(sim, TELAS_SAIDA_SIM, "SIM", UI_COR_BOTAO_SAIR, 46.0f, 1);
    /* ESC fecha o painel, que e o mesmo que o NAO: a tecla vai dentro dele */
    ui_botao_com_dica(nao, TELAS_SAIDA_NAO, "NÃO", "ESC", UI_COR_BOTAO_JOGAR, 46.0f, 1);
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
