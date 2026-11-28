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


/* ANUNCIO DO PEDIDO: (1) o ESTOURO de quadrinho atras (ui/grito_fundo.png),
   girando devagar e pulsando, e (2) a PALAVRA (ui/grito_truco.png,
   grito_seis.png, grito_doze.png). Quem pediu aparece sem texto: a palavra
   nasce pequena no lugar dele e voa ate o centro, e o cracha dele pisca na
   cor do time. ESCALADA bem marcada (tudo dentro dos 1,2 s do estado, que
   e ritmo da partida e nao muda): TRUCO bate uma vez com tremor curto; SEIS
   e maior, treme mais e solta faiscas; DOZE e o maior, com estouro duplo
   (dois aneis), clarao e tremor longo. */
typedef struct {
    float escala, tremor, tremorDur, clarao;
    int faiscas, aneis;
} NivelPedido;

static NivelPedido nivel_do_pedido(int valor) {
    static const NivelPedido NIVEIS[3] = {
        { 1.00f,  9.0f, 0.22f, 0.00f,   0, 0 },   /* truco: so a batida */
        { 1.25f, 20.0f, 0.50f, 0.00f,  70, 0 },   /* seis: maior, treme mais, faiscas */
        { 1.50f, 34.0f, 0.85f, 0.85f, 120, 2 },   /* doze: o maior, dois aneis, clarao, tremor longo */
    };
    return NIVEIS[valor >= 12 ? 2 : (valor >= 6 ? 1 : 0)];
}

static RecursoId grito_do_valor(int valor) {
    return valor >= 12 ? REC_GRITO_DOZE : (valor >= 6 ? REC_GRITO_SEIS : REC_GRITO_TRUCO);
}

Vector2 telas_tremor_do_pedido(int valor, float tempo) {
    NivelPedido n = nivel_do_pedido(valor);
    float t = tempo - ANIMA_PEDIDO_VOO, k;   /* treme a partir da batida */
    if (t < 0.0f || t > n.tremorDur) return (Vector2){ 0, 0 };
    k = 1.0f - t / n.tremorDur;
    return (Vector2){ sinf(t * 83.0f) * n.tremor * k, cosf(t * 71.0f) * n.tremor * 0.6f * k };
}

/* "Volta para tras" no fim da entrada: passa um pouco do tamanho e
   assenta. */
static float bate(float u) {
    const float c = 1.9f;
    if (u >= 1.0f) return 1.0f;
    if (u <= 0.0f) return 0.0f;
    u -= 1.0f;
    return 1.0f + (c + 1.0f) * u * u * u + c * u * u;
}

/* O anuncio bate no CENTRO DA MESA (y 505, o meio da zona) e nunca cobre
   a linha do topo (que acaba em y 174), nem no doze: o estouro e achatado
   (ESTOURO_ACHATA) e o tamanho maximo, com a batida passando do ponto e a
   pulsada, fica abaixo de PEDIDO_TETO. A imagem ui/grito_fundo.png
   (1400 x 900) e desenhada numa caixa de 1,62 x 1,04 o raio, que obedece
   ao mesmo teto. */
#define PEDIDO_CENTRO   ((Vector2){ 960.0f, 505.0f })
#define PEDIDO_TETO     184.0f   /* nada do anuncio acima disto (linha do topo + 10 px) */
#define PEDIDO_PALAVRA  180.0f   /* tamanho da letra da palavra no truco */
#define PEDIDO_ESTOURO  370.0f   /* raio do estouro no truco */
#define ESTOURO_ACHATA    0.52f  /* altura / largura do estouro desenhado */
#define ESTOURO_IMG_L     1.62f  /* caixa da imagem do estouro, em raios */
#define ESTOURO_IMG_A     1.04f
#define ANEL_ACHATA       0.32f  /* os aneis do doze sao elipses deitadas na mesa */

/* Medidas do letreiro de um nivel: largura assentada, centro da palavra
   na arte (fracao) e a altura assentada. */
static void medidas_do_letreiro(int valor, float *L, float *cx, float *cy, float *h) {
    Texture2D t = recurso_textura(grito_do_valor(valor));
    *L = valor >= 12 ? TEMA_GRITO_DOZE_L : (valor >= 6 ? TEMA_GRITO_SEIS_L : TEMA_GRITO_TRUCO_L);
    *cx = valor >= 12 ? TEMA_GRITO_DOZE_CX : (valor >= 6 ? TEMA_GRITO_SEIS_CX : TEMA_GRITO_TRUCO_CX);
    *cy = valor >= 12 ? TEMA_GRITO_DOZE_CY : (valor >= 6 ? TEMA_GRITO_SEIS_CY : TEMA_GRITO_TRUCO_CY);
    *h = *L * (float)t.height / (float)t.width;
}

/* Onde o centro da palavra para: o CENTRO DA MESA na tela (projetado pela
   camera; igual em todo assento), descendo so o minimo para a arte
   assentada nao passar do teto; e a maior batida que ainda cabe (ate
   TEMA_GRITO_BATIDA). A arte nunca encolhe por causa do teto. */
static Vector2 alvo_do_letreiro(int valor, float *batidaMaxima) {
    Vector2 c = layout_projetar((Vector3){ 0.0f, 0.0f, 0.0f }, 0.0f, NULL);
    float L, cx, cy, h, topo, f;
    medidas_do_letreiro(valor, &L, &cx, &cy, &h);
    topo = c.y - cy * h;
    if (topo < PEDIDO_TETO) c.y += PEDIDO_TETO - topo;
    f = (c.y - PEDIDO_TETO) / (cy * h);
    if (batidaMaxima) *batidaMaxima = fmaxf(1.0f, fminf(TEMA_GRITO_BATIDA, f));
    return c;
}

/* O LETREIRO pintado (a palavra com o balao): a arte inteira com
   TEMA_GRITO_*_L px de largura vezes 'fator' (1 assentado), posta pelo
   CENTRO DA PALAVRA em c. Na batida o fator e limitado ao que cabe no
   ponto final; no VOO (a palavra pequena saindo do cracha, perto do
   topo) a caixa ainda e travada no teto, so por seguranca. */
static Rectangle caixa_do_letreiro(int valor, Vector2 c, float fator) {
    float L, cx, cy, h, batidaMaxima, w;
    medidas_do_letreiro(valor, &L, &cx, &cy, &h);
    alvo_do_letreiro(valor, &batidaMaxima);
    if (fator > batidaMaxima) fator = batidaMaxima;
    w = L * fator;
    h *= fator;
    if (c.y - cy * h < PEDIDO_TETO) {
        float k = (c.y - PEDIDO_TETO) / (cy * h);
        if (k < 0.0f) k = 0.0f;
        w *= k; h *= k;
    }
    return (Rectangle){ c.x - cx * w, c.y - cy * h, w, h };
}

/* Para onde o anuncio voa: o centro da palavra do letreiro pintado, ou o
   centro da mesa no provisorio em codigo. */
static Vector2 centro_do_pedido(int valor) {
    return recurso_existe(grito_do_valor(valor)) ? alvo_do_letreiro(valor, NULL) : PEDIDO_CENTRO;
}

Rectangle telas_area_letreiro_maior(int valor) {
    if (!recurso_existe(grito_do_valor(valor))) return (Rectangle){ 0 };
    return caixa_do_letreiro(valor, alvo_do_letreiro(valor, NULL), TEMA_GRITO_BATIDA);
}

Rectangle telas_area_grito(int valor, int fundo) {
    NivelPedido n = nivel_do_pedido(valor);
    float r = PEDIDO_ESTOURO * n.escala, tam = PEDIDO_PALAVRA * n.escala;
    float w = fundo ? ESTOURO_IMG_L * r : 1000.0f * tam / 200.0f;   /* a palavra: 1000 x 360 para letra 200 */
    float h = fundo ? ESTOURO_IMG_A * r : 360.0f * tam / 200.0f;
    /* com o letreiro pintado, a caixa dele (o balao ja vem na arte) */
    if (recurso_existe(grito_do_valor(valor))) return caixa_do_letreiro(valor, alvo_do_letreiro(valor, NULL), 1.0f);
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

static void palavra(int valor, const char *nomeValor, Vector2 c, float tam, float a) {
    RecursoId id = grito_do_valor(valor);
    if (recurso_existe(id)) {
        /* o tamanho da animacao vem como fracao do final (tam / letra do nivel) */
        float fator = tam / (PEDIDO_PALAVRA * nivel_do_pedido(valor).escala);
        recurso_desenhar(id, caixa_do_letreiro(valor, c, fator), 0, Fade(WHITE, a));
        return;
    }
    {
        /* provisorio: a palavra em creme com contorno escuro grosso (o
           contorno e desenho, nao texto a mais) */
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

/* Faiscas do seis e do doze: saem do centro na batida, rapidas e freando,
   e caem um pouco. */
static void faiscas(Vector2 centro, int quantas, float u, float alcance) {
    for (int i = 0; i < quantas; i++) {
        float ang = i * 2.399963f, vel = 0.45f + 0.55f * ((i * 37) % 23) / 23.0f;
        float d = alcance * vel * (1.0f - (1.0f - u) * (1.0f - u));
        Vector2 p = { centro.x + cosf(ang) * d, centro.y + sinf(ang) * d * 0.7f + 140.0f * u * u };
        if (p.y < PEDIDO_TETO) continue;   /* a linha do topo fica limpa */
        Color cor = (i % 3 == 0) ? WHITE : (i % 3 == 1 ? (Color){ 255, 200, 60, 255 } : (Color){ 255, 110, 40, 255 });
        float lado = 6.0f + (i % 4) * 2.0f;
        DrawRectanglePro((Rectangle){ p.x, p.y, lado * 2.2f, lado * 0.5f }, (Vector2){ lado * 1.1f, lado * 0.25f },
                         ang * RAD2DEG, Fade(cor, 1.0f - u));
    }
}

/* Um anel do estouro duplo, abrindo e sumindo: uma elipse deitada (como
   uma onda no tampo), achatada para nao subir ate a linha do topo. */
static void anel(Vector2 centro, float u, float raioFinal) {
    const int lados = 96;
    float r, e;
    Color cor;
    if (u <= 0.0f || u >= 1.0f) return;
    r = raioFinal * (0.25f + 0.75f * (1.0f - (1.0f - u) * (1.0f - u)));
    e = 14.0f * (1.0f - u) + 3.0f;
    cor = Fade((Color){ 255, 236, 180, 255 }, 0.9f * (1.0f - u));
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

void telas_anuncio_pedido(int assento, int valor, const char *nomeValor, Vector2 origem, Rectangle cracha,
                          float tempo) {
    NivelPedido n = nivel_do_pedido(valor);
    float voo = anima_suave(tempo / ANIMA_PEDIDO_VOO);   /* 0 na origem, 1 no centro */
    float t = tempo - ANIMA_PEDIDO_VOO;                    /* desde a batida */
    float tamFinal = PEDIDO_PALAVRA * n.escala, tam;
    Vector2 alvo = centro_do_pedido(valor);
    /* o letreiro pintado passa menos na batida (TEMA_GRITO_BATIDA) */
    float passa = recurso_existe(grito_do_valor(valor)) ? TEMA_GRITO_BATIDA - 1.0f : 0.25f;
    Vector2 c = { origem.x + (alvo.x - origem.x) * voo, origem.y + (alvo.y - origem.y) * voo };
    Color corTime = tema_cor_da_dupla(assento);

    DrawRectangle(0, 0, TELA_LARGURA, TELA_ALTURA, Fade(BLACK, 0.62f * fminf(1.0f, tempo / 0.12f)));
    /* o cracha de quem pediu pisca na cor do time, por cima do veu */
    if (cracha.width > 0.0f) {
        /* so contornos (o nome continua a vista): um aro forte e um halo
           largo, acendendo e apagando */
        float p = 0.5f + 0.5f * cosf(tempo * 2.0f * PI / ANIMA_PEDIDO_PISCA);
        Rectangle g = { cracha.x - 6, cracha.y - 6, cracha.width + 12, cracha.height + 12 };
        Rectangle h = { cracha.x - 16, cracha.y - 16, cracha.width + 32, cracha.height + 32 };
        DrawRectangleRoundedLinesEx(h, 0.6f, 8, 12.0f, Fade(ColorBrightness(corTime, 0.4f), 0.15f + 0.35f * p));
        DrawRectangleRoundedLinesEx(g, 0.5f, 8, 6.0f, Fade(ColorBrightness(corTime, 0.6f), 0.35f + 0.65f * p));
    }
    if (t < 0.0f) {
        /* VOANDO: a palavra cresce do tamanho inicial ate o cheio, com um
           rastro de luz na cor do time */
        tam = tamFinal * (ANIMA_PEDIDO_TAM_INICIO + (1.0f - ANIMA_PEDIDO_TAM_INICIO) * voo);
        DrawCircleGradient(c, tam * 0.9f, Fade(ColorBrightness(corTime, 0.4f), 0.55f), Fade(corTime, 0.0f));
        palavra(valor, nomeValor, c, tam, fminf(1.0f, tempo / 0.06f));
        return;
    }
    {
        /* BATEU: o estouro aparece com a batida, depois gira devagar e
           pulsa atras da palavra; a palavra passa do tamanho e assenta */
        float b = bate(t / ANIMA_PEDIDO_BATIDA);
        float pulso = 1.0f + 0.05f * sinf(t * 2.0f * PI / ANIMA_PEDIDO_PULSO);
        float raio = PEDIDO_ESTOURO * n.escala * (0.4f + 0.6f * b) * pulso;
        estouro(c, raio, t * ANIMA_PEDIDO_GIRO, fminf(1.0f, t / 0.06f + 0.3f), valor);
        if (n.aneis >= 1) anel(alvo, t / ANIMA_PEDIDO_ANEL, 760.0f);
        if (n.aneis >= 2) anel(alvo, (t - ANIMA_PEDIDO_ANEL2) / ANIMA_PEDIDO_ANEL, 980.0f);
        if (n.faiscas > 0 && t < 0.7f) faiscas(alvo, n.faiscas, t / 0.7f, 900.0f * n.escala);
        tam = tamFinal * (1.0f + passa * (1.0f - b));
        palavra(valor, nomeValor, c, tam, 1.0f);
        /* o clarao da batida (so o doze) */
        if (n.clarao > 0.0f && t < 0.25f)
            DrawRectangle(0, (int)PEDIDO_TETO, TELA_LARGURA, TELA_ALTURA - (int)PEDIDO_TETO,
                          Fade(WHITE, n.clarao * (1.0f - t / 0.25f)));
    }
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
