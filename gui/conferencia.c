#include <math.h>   /* fminf, fmaxf */

#include <stddef.h>   /* NULL */

#include "conferencia.h"
#include "tela.h"
#include "desenho_cartas.h"
#include "cartas_mesa.h"
#include "layout_mesa.h"
#include "hud.h"
#include "tema.h"   /* a faixa da arte dos times */
#include "telas_partida.h"
#include "objetos_mesa.h"
#include "distribuicao.h"
#include "recolhimento.h"
#include "cena.h"
#include "jogo.h"
#include "crachas.h"
#include "tela_menu.h"
#include "recursos.h"   /* a parte opaca do ui/logo.png */
#include "anima.h"      /* o balanco do logo */
#include "telas_partida.h"
#include <stdlib.h>
#include <stdio.h>
#include <time.h>
#include "raymath.h"   /* Vector2Distance (depois do raylib.h) */

typedef struct {
    Rectangle area;
    const char *nome;
} Area;

#define QTD(v) ((int)(sizeof(v) / sizeof((v)[0])))

/* Retangulo contra a elipse da zona central: cruza se um canto do
   retangulo cai dentro do contorno ou um ponto do contorno cai dentro do
   retangulo (os dois sao convexos, entao isso basta). O retangulo da zona
   tem cantos vazios onde a elipse nao chega: testar contra ele acusaria
   sobreposicao que nao existe. */
static int cruza_zona(Rectangle r, const Vector2 *contorno, int n) {
    Vector2 cantos[4] = { { r.x, r.y }, { r.x + r.width, r.y }, { r.x + r.width, r.y + r.height },
                          { r.x, r.y + r.height } };
    for (int i = 0; i < 4; i++) if (CheckCollisionPointPoly(cantos[i], contorno, n)) return 1;
    for (int i = 0; i < n; i++) if (CheckCollisionPointRec(contorno[i], r)) return 1;
    return 0;
}

static int contra_zona(const Area quem[], int qtd, const Vector2 *contorno, int n, const char *verbo) {
    int achou = 0;
    for (int i = 0; i < qtd; i++) {
        if (cruza_zona(quem[i].area, contorno, n)) {
            TraceLog(LOG_WARNING, "CONFERENCIA: %s %s a zona central (ajuste as constantes)", quem[i].nome, verbo);
            achou++;
        }
    }
    return achou;
}

/* Compara cada area de "quem" com cada area de "contra" e avisa as que se
   cruzam. Devolve quantas sobreposicoes achou. */
static int cruzar(const Area quem[], int qtdQuem, const Area contra[], int qtdContra,
                  const char *verbo) {
    int achou = 0;
    for (int i = 0; i < qtdQuem; i++) {
        for (int j = 0; j < qtdContra; j++) {
            if (CheckCollisionRecs(quem[i].area, contra[j].area)) {
                TraceLog(LOG_WARNING, "CONFERENCIA: %s %s %s (ajuste as constantes)",
                         quem[i].nome, verbo, contra[j].nome);
                achou++;
            }
        }
    }
    return achou;
}

/* Dois poligonos convexos se cruzam se nenhum lado de nenhum dos dois os
   separa (teorema do eixo separador). As cartas na tela sao
   quadrilateros convexos: um retangulo envolvente acusaria cruzamento
   onde so os cantos vazios se tocam. */
static int convexos_cruzam(const Vector2 *a, int na, const Vector2 *b, int nb) {
    for (int lado = 0; lado < 2; lado++) {
        const Vector2 *p = lado ? b : a;
        int np = lado ? nb : na;
        for (int i = 0; i < np; i++) {
            Vector2 e = { p[(i + 1) % np].x - p[i].x, p[(i + 1) % np].y - p[i].y };
            Vector2 n = { -e.y, e.x };
            float minA = 1e9f, maxA = -1e9f, minB = 1e9f, maxB = -1e9f;
            for (int k = 0; k < na; k++) { float d = n.x * a[k].x + n.y * a[k].y; minA = fminf(minA, d); maxA = fmaxf(maxA, d); }
            for (int k = 0; k < nb; k++) { float d = n.x * b[k].x + n.y * b[k].y; minB = fminf(minB, d); maxB = fmaxf(maxB, d); }
            if (maxA < minB || maxB < minA) return 0;
        }
    }
    return 1;
}

static void cantos_do_retangulo(Rectangle r, Vector2 saida[4]) {
    saida[0] = (Vector2){ r.x, r.y };
    saida[1] = (Vector2){ r.x + r.width, r.y };
    saida[2] = (Vector2){ r.x + r.width, r.y + r.height };
    saida[3] = (Vector2){ r.x, r.y + r.height };
}

/* Area de um poligono (formula do laco). */
static float area_poligono(const Vector2 *p, int n) {
    float s = 0.0f;
    for (int i = 0; i < n; i++) s += p[i].x * p[(i + 1) % n].y - p[(i + 1) % n].x * p[i].y;
    return fabsf(s) * 0.5f;
}

/* Parte do quadrilatero 'carta' dentro do convexo 'recorte' (Sutherland-
   Hodgman, um lado do recorte por vez). Devolve quantos pontos. */
static int recortar(const Vector2 carta[4], const Vector2 *recorte, int nr, Vector2 *saida, int max) {
    Vector2 a[2][OBJETOS_CONTORNO_MAX + 8];
    int n = 4, atual = 0;
    float sentido = 0.0f;
    for (int i = 0; i < 4; i++) a[0][i] = carta[i];
    for (int i = 0; i < nr; i++) {
        Vector2 p = recorte[i], q = recorte[(i + 1) % nr], r = recorte[(i + 2) % nr];
        sentido += (q.x - p.x) * (r.y - p.y) - (q.y - p.y) * (r.x - p.x);
    }
    sentido = sentido > 0.0f ? 1.0f : -1.0f;
    for (int i = 0; i < nr && n > 0; i++) {
        Vector2 e0 = recorte[i], e1 = recorte[(i + 1) % nr];
        int m = 0;
        for (int j = 0; j < n; j++) {
            Vector2 p = a[atual][j], q = a[atual][(j + 1) % n];
            float dp = sentido * ((e1.x - e0.x) * (p.y - e0.y) - (e1.y - e0.y) * (p.x - e0.x));
            float dq = sentido * ((e1.x - e0.x) * (q.y - e0.y) - (e1.y - e0.y) * (q.x - e0.x));
            if (dp >= 0.0f && m < OBJETOS_CONTORNO_MAX + 8) a[1 - atual][m++] = p;
            if ((dp >= 0.0f) != (dq >= 0.0f) && m < OBJETOS_CONTORNO_MAX + 8) {
                float t = dp / (dp - dq);
                a[1 - atual][m++] = (Vector2){ p.x + (q.x - p.x) * t, p.y + (q.y - p.y) * t };
            }
        }
        n = m;
        atual = 1 - atual;
    }
    if (n > max) n = max;
    for (int i = 0; i < n; i++) saida[i] = a[atual][i];
    return n;
}

/* Os objetos em pe sao desenhados DEPOIS de tudo o que esta deitado (as
   camadas do main_gui.c). Uma carta JOGADA nunca pode ficar atras de um
   objeto (nem encostar na silhueta dele). */
static int jogada_escondida(const Vector2 carta[4], float giro, const char *lado, int visto, int abre) {
    int achou = 0;
    for (int i = 0; i < OBJETOS_QTD; i++) {
        Vector2 o[OBJETOS_CONTORNO_MAX];
        int n = objetos_mesa_contorno(i, giro, o);
        if (convexos_cruzam(carta, 4, o, n)) {
            TraceLog(LOG_WARNING, "CONFERENCIA: a carta jogada %s fica atras do objeto %s (assento %d, abre %d)",
                     lado, objetos_mesa_nome(i), visto, abre);
            achou++;
        }
    }
    return achou;
}

/* Um LEQUE atras de um objeto pode ficar coberto em parte (oclusao certa,
   as camadas ja desenham assim): ate OBJETO_COBRE_LEQUE da area de cada
   carta, e a ponta de cada carta (o lado que aponta para o centro, onde as
   cartas do leque aberto se separam) continua a vista, para dar para
   contar as cartas. */
#define OBJETO_COBRE_LEQUE 0.30f
static int leque_escondido(const Vector2 carta[4], float giro, const char *lado, int visto, int abre) {
    int achou = 0;
    /* Ponta: meio da borda c0-c1 (o lado do centro no quad_deitado), um
       pouco para dentro da carta. */
    Vector2 m = { (carta[0].x + carta[1].x) * 0.5f, (carta[0].y + carta[1].y) * 0.5f };
    Vector2 c = { (carta[0].x + carta[2].x) * 0.5f, (carta[0].y + carta[2].y) * 0.5f };
    Vector2 ponta = { m.x + 0.15f * (c.x - m.x), m.y + 0.15f * (c.y - m.y) };
    for (int i = 0; i < OBJETOS_QTD; i++) {
        Vector2 o[OBJETOS_CONTORNO_MAX], dentro[OBJETOS_CONTORNO_MAX + 8];
        int n = objetos_mesa_contorno(i, giro, o), nd;
        float cobre;
        if (!convexos_cruzam(carta, 4, o, n)) continue;
        nd = recortar(carta, o, n, dentro, OBJETOS_CONTORNO_MAX + 8);
        cobre = nd >= 3 ? area_poligono(dentro, nd) / area_poligono(carta, 4) : 0.0f;
        if (cobre > OBJETO_COBRE_LEQUE) {
            TraceLog(LOG_WARNING, "CONFERENCIA: o objeto %s cobre %.0f%% de uma carta do leque %s (assento %d, abre %d)",
                     objetos_mesa_nome(i), cobre * 100.0f, lado, visto, abre);
            achou++;
        } else if (CheckCollisionPointPoly(ponta, o, n)) {
            TraceLog(LOG_WARNING, "CONFERENCIA: o objeto %s esconde a ponta de uma carta do leque %s (assento %d, abre %d)",
                     objetos_mesa_nome(i), lado, visto, abre);
            achou++;
        }
    }
    return achou;
}

/* O centro da mesa visto de cada um dos 4 assentos: nenhuma carta jogada
   (de nenhum assento, com o pouso nos dois extremos e no meio) cobre a
   vira (ja na pulsada), o monte, o rotulo, um leque ou outra jogada; a
   mao de quem
   ve nao cobre nada disso; e os 3 leques cabem inteiros na tela. */
/* Sorteios da mao conferidos: a bagunca do monte e o desalinho dos leques
   mudam com o numero da mao. */
#define SEMENTES 16u

static int conferir_centro(void) {
    static const char *const NOME_LADO[4] = { "de quem ve", "da direita", "da frente", "da esquerda" };
    const float pousos[3] = { -JOGADA_POUSO_MAX, 0.0f, JOGADA_POUSO_MAX };
    const Rectangle telaInteira = { 0.0f, 0.0f, (float)TELA_LARGURA, (float)TELA_ALTURA };
    int achou = 0;

    for (int visto = 0; visto < 4; visto++) {
        float giro = layout_angulo_do_assento(visto);
        Vector2 mao[4];

        cantos_do_retangulo(desenho_area_mao(3), mao);
        for (int abre = 0; abre < 4; abre++) {
            /* Monte e vira giram com quem abre a mao: os 4 casos, e o monte
               com varias baguncas sorteadas. O monte fica de proposito
               embaixo da vira: so as jogadas e a mao nao podem encostar. */
            Vector2 vira[4];
            /* Leques dos outros 3, com 16 sorteios do desalinho: nenhuma
               carta escondida alem do permitido atras de um objeto. */
            for (unsigned semente = 0; semente < SEMENTES; semente++) {
                for (int lado = 1; lado < 4; lado++) {
                    Vector2 cartas[3][4];
                    int n = cartas_mesa_contornos_leque((visto + lado) % 4, 3, semente, giro, cartas);
                    for (int k = 0; k < n; k++)
                        achou += leque_escondido(cartas[k], giro, NOME_LADO[lado], visto, abre);
                }
            }
            /* O monte cresce durante a mao (as rodadas voltam para ele): do
               monte da mao (27 cartas) ao mais alto (35, depois de duas
               rodadas), com a vira em cima. */
            for (unsigned caso = 0; caso < 2 * SEMENTES; caso++) {
                unsigned semente = caso % SEMENTES;
                int camadas = caso < SEMENTES ? MONTE_CAMADAS : cartas_mesa_camadas_do_monte(MONTE_MAIS_ALTO);
                Vector2 monte[4], rotulo[4];
                cartas_mesa_contorno_vira(giro, abre, camadas, CARTAS_MESA_VIRA_PULSO, vira);
                cantos_do_retangulo(cartas_mesa_area_rotulo_vira(giro, abre, semente, camadas), rotulo);
                cartas_mesa_contorno_monte(giro, abre, semente, camadas, monte);
                if (convexos_cruzam(mao, 4, vira, 4) || convexos_cruzam(mao, 4, monte, 4) ||
                    convexos_cruzam(mao, 4, rotulo, 4)) {
                    TraceLog(LOG_WARNING, "CONFERENCIA: a mao cobre o centro da mesa (assento %d)", visto);
                    achou++;
                }
                for (int lado = 0; lado < 4; lado++) {
                    for (int k = 0; k < 3; k++) {
                        Vector2 c[4];
                        cartas_mesa_contorno_jogada((visto + lado) % 4, pousos[k], giro, c);
                        if (semente == 0) achou += jogada_escondida(c, giro, NOME_LADO[lado], visto, abre);
                        if (convexos_cruzam(c, 4, vira, 4) || convexos_cruzam(c, 4, monte, 4) ||
                            convexos_cruzam(c, 4, rotulo, 4)) {
                            TraceLog(LOG_WARNING, "CONFERENCIA: a carta jogada %s cobre a vira, o monte ou o "
                                     "rotulo (assento %d, abre %d, pouso %.0f)", NOME_LADO[lado], visto, abre,
                                     pousos[k]);
                            achou++;
                        }
                    }
                }
            }
        }
        for (int lado = 0; lado < 4; lado++) {
            int assento = (visto + lado) % 4;
            for (int k = 0; k < 3; k++) {
                Vector2 c[4];
                cartas_mesa_contorno_jogada(assento, pousos[k], giro, c);
                for (int l2 = 1; l2 < 4; l2++) {
                    for (unsigned semente = 0; semente < SEMENTES; semente++) {
                        Vector2 leque[4];
                        cantos_do_retangulo(cartas_mesa_area_leque((visto + l2) % 4, 3, semente, giro), leque);
                        if (convexos_cruzam(c, 4, leque, 4)) {
                            TraceLog(LOG_WARNING, "CONFERENCIA: a carta jogada %s encosta no leque %s (assento %d)",
                                     NOME_LADO[lado], NOME_LADO[l2], visto);
                            achou++;
                        }
                    }
                }
                if (convexos_cruzam(c, 4, mao, 4)) {
                    TraceLog(LOG_WARNING, "CONFERENCIA: a mao cobre a carta jogada %s (assento %d)",
                             NOME_LADO[lado], visto);
                    achou++;
                }
            }
            /* As jogadas entre si: nenhuma cobre outra, em nenhum pouso. */
            for (int outro = lado + 1; outro < 4; outro++) {
                int a2 = (visto + outro) % 4;
                for (int k = 0; k < 3; k++) {
                    for (int k2 = 0; k2 < 3; k2++) {
                        Vector2 c1[4], c2[4];
                        cartas_mesa_contorno_jogada(assento, pousos[k], giro, c1);
                        cartas_mesa_contorno_jogada(a2, pousos[k2], giro, c2);
                        if (convexos_cruzam(c1, 4, c2, 4)) {
                            TraceLog(LOG_WARNING, "CONFERENCIA: as cartas jogadas %s e %s se cobrem (assento %d)",
                                     NOME_LADO[lado], NOME_LADO[outro], visto);
                            achou++;
                        }
                    }
                }
            }
            for (unsigned semente = 0; semente < SEMENTES && lado != 0; semente++) {
                Rectangle l = cartas_mesa_area_leque(assento, 3, semente, giro);
                if (l.x < telaInteira.x || l.y < telaInteira.y || l.x + l.width > telaInteira.width ||
                    l.y + l.height > telaInteira.height) {
                    TraceLog(LOG_WARNING, "CONFERENCIA: o leque %s sai da tela (assento %d)", NOME_LADO[lado], visto);
                    achou++;
                }
            }
        }
    }
    return achou;
}

/* Objetos da mesa nos 4 assentos (presos ao tampo, cada vista os poe em
   outro canto), pela silhueta (casca convexa): inteiros na tela, fora da
   zona central, da mao, dos botoes, do placar e do painel das cartas mais
   fortes. Os leques podem ficar cobertos em parte (leque_escondido, no
   conferir_centro). A plaquinha da rodada e os paineis de troca ficam por
   cima de tudo e podem cobrir um objeto.
   UNICA EXCECAO (22/11/2026): a PONTA da garrafa atras do placar, nos
   assentos em que ela fica do outro lado da mesa. Nenhum lugar do tampo a
   poe nos vaos da linha do topo sem tira-la da tela nos assentos de perto;
   o placar e uma placa por cima do cenario, com sombra. Vale so para a
   garrafa e o placar, e so se o placar cobre no maximo GARRAFA_PONTA da
   altura dela (a base e o corpo continuam a vista). */
#define GARRAFA_PONTA 0.45f
static int conferir_objetos(void) {
    const Area proibido[] = {
        { HUD_PLACAR, "o placar" },
        { HUD_CARTAS_FORTES, "o painel das cartas mais fortes" },
        { HUD_BOTAO_TRUCO, "o botao PEDIR TRUCO" },
        { HUD_BOTAO_VAR, "o botao VAR" },
        { HUD_ORDEM, "o painel da ordem da rodada" },
        { desenho_area_mao(3), "a mao do jogador" },
        { TELAS_RESULTADO_RODADA, "a placa da rodada" },
    };
    int achou = 0;
    float pontaMaior = 0.0f;
    for (int visto = 0; visto < 4; visto++) {
        float giro = layout_angulo_do_assento(visto);
        Vector2 zona[ZONA_PONTOS];
        layout_contorno_zona_central(giro, zona);
        for (int i = 0; i < OBJETOS_QTD; i++) {
            Vector2 o[OBJETOS_CONTORNO_MAX];
            int n = objetos_mesa_contorno(i, giro, o);
            Rectangle r = objetos_mesa_area(i, giro);
            if (r.x < 0 || r.y < 0 || r.x + r.width > TELA_LARGURA || r.y + r.height > TELA_ALTURA) {
                TraceLog(LOG_WARNING, "CONFERENCIA: o objeto %s sai da tela (assento %d)", objetos_mesa_nome(i), visto);
                achou++;
            }
            if (convexos_cruzam(o, n, zona, ZONA_PONTOS)) {
                TraceLog(LOG_WARNING, "CONFERENCIA: o objeto %s toca a zona central (assento %d)",
                         objetos_mesa_nome(i), visto);
                achou++;
            }
            for (int k = 0; k < QTD(proibido); k++) {
                Vector2 c[4];
                cantos_do_retangulo(proibido[k].area, c);
                if (convexos_cruzam(o, n, c, 4)) {
                    float coberto = (proibido[k].area.y + proibido[k].area.height - r.y) / r.height;
                    if (i == OBJETO_GARRAFA && k == 0 && coberto <= GARRAFA_PONTA) {
                        if (coberto > pontaMaior) pontaMaior = coberto;
                        continue;   /* a ponta da garrafa atras do placar: o caso aceito */
                    }
                    TraceLog(LOG_WARNING, "CONFERENCIA: o objeto %s fica embaixo de %s (assento %d)",
                             objetos_mesa_nome(i), proibido[k].nome, visto);
                    achou++;
                }
            }
        }
    }
    if (pontaMaior > 0.0f)
        TraceLog(LOG_INFO, "CONFERENCIA: a ponta da garrafa fica atras do placar (%.0f%% da altura dela; limite %.0f%%)",
                 pontaMaior * 100.0f, GARRAFA_PONTA * 100.0f);
    return achou;
}

/* O voo da carta jogada e uma carta so: no primeiro quadro os 4 cantos
   caem no retangulo da carta na mao e, no ultimo, nos cantos da carta
   pousada (no maximo 1 px de diferenca), em cada assento, em cada
   posicao da mao e nos pousos dos extremos e do meio. */
static int conferir_voo(void) {
    const float pousos[3] = { -JOGADA_POUSO_MAX, 0.0f, JOGADA_POUSO_MAX };
    const Carta carta = { COPAS, AS };
    float pior = 0.0f;
    int achou = 0;
    for (int s = 0; s < 4; s++) {
        float giro = layout_angulo_do_assento(s);
        for (int pos = 0; pos < 3; pos++) {
            Rectangle r = desenho_mao_area_carta(pos, 3);
            Vector2 naMao[4] = { { r.x, r.y }, { r.x + r.width, r.y }, { r.x + r.width, r.y + r.height },
                                 { r.x, r.y + r.height } };
            for (int k = 0; k < 3; k++) {
                Vector3 c[4];
                Vector2 pousada[4];
                cartas_mesa_voo_iniciar(carta, r, giro, s, pousos[k]);
                cartas_mesa_contorno_jogada(s, pousos[k], giro, pousada);
                cartas_mesa_voo_cantos(0.0f, c);
                for (int i = 0; i < 4; i++) pior = fmaxf(pior, Vector2Distance(layout_projetar(c[i], giro, NULL), naMao[i]));
                cartas_mesa_voo_cantos(1.0f, c);
                for (int i = 0; i < 4; i++) pior = fmaxf(pior, Vector2Distance(layout_projetar(c[i], giro, NULL), pousada[i]));
            }
        }
    }
    if (pior > 1.0f) {
        TraceLog(LOG_WARNING, "CONFERENCIA: o voo da carta salta %.2f px no comeco ou no fim (maximo 1 px)", pior);
        achou++;
    } else {
        TraceLog(LOG_INFO, "CONFERENCIA: voo da carta: maior diferenca no comeco/fim %.3f px", pior);
    }
    return achou;
}

/* Crachas (nome perto do leque), no tamanho maximo de um nome de 14
   letras, nos 4 assentos: inteiros na tela, sem cobrir nenhuma carta de
   leque (16 sorteios do desalinho), nenhum objeto, a zona central, o HUD,
   a mao, a plaquinha da rodada nem outro cracha. */
#define CRACHA_FOLGA_PLACAR 16.0f
/* PLACAR com a arte do time: o ponto mais baixo dos rostos (o bigode do
   Seu Bigode) fica ACIMA da faixa do nome na base de cada metade, com a
   escala que o placar usa (a faixa TEMA_TIME_FAIXA_* na altura da metade):
   nenhuma letra do nome cai em cima de um rosto. */
/* Os LETREIROS pintados: PARADOS (no maior ponto da respiracao e do
   balanco da permanencia) abaixo da linha do topo, com a folga de 10 px;
   no maior tamanho da BATIDA, inteiros na tela (so a batida pode passar
   por cima dos paineis do topo, por um instante). */
static int conferir_letreiros(void) {
    static const int valores[3] = { 3, 6, 12 };
    int achou = 0;
    float teto = HUD_PLACAR.y + HUD_PLACAR.height + 10.0f;
    for (int i = 0; i < 3; i++) {
        Rectangle r = telas_area_letreiro_maior(valores[i]);
        float topo = telas_topo_letreiro_parado(valores[i]);
        if (r.width <= 0.0f) continue;
        if (r.x < 0.0f || r.y < 0.0f || r.x + r.width > TELA_LARGURA || r.y + r.height > TELA_ALTURA || topo < teto - 0.5f) {
            TraceLog(LOG_WARNING, "CONFERENCIA: letreiro do %d: batida (%.0f, %.0f, %.0f x %.0f) sai da tela ou, parado, "
                     "o topo (y %.1f) passa da linha do topo (%.0f)", valores[i], r.x, r.y, r.width, r.height, topo, teto);
            achou++;
        } else {
            TraceLog(LOG_INFO, "CONFERENCIA: letreiro do %d: parado respirando, topo em y %.1f (limite %.0f); "
                     "na batida %.0f x %.0f, de y %.0f a %.0f, dentro da tela",
                     valores[i], topo, teto, r.width, r.height, r.y, r.y + r.height);
        }
    }
    return achou;
}

static int conferir_placar_rostos(void) {
    int achou = 0;
    for (int dupla = 0; dupla < 2; dupla++) {
        Rectangle h = hud_area_arte_do_time(dupla);
        float k = h.height / (TEMA_TIME_FAIXA_Y1 - TEMA_TIME_FAIXA_Y0);
        float rosto = h.y + (TEMA_TIME_ROSTO_Y - TEMA_TIME_FAIXA_Y0) * k;
        float faixa = h.y + h.height - HUD_FAIXA_NOME;
        if (rosto > faixa) {
            TraceLog(LOG_WARNING, "CONFERENCIA: placar: os rostos descem ate y %.0f, abaixo do topo da faixa do nome (%.0f)",
                     rosto, faixa);
            achou++;
        } else if (dupla == 0) {
            TraceLog(LOG_INFO, "CONFERENCIA: placar: os rostos terminam %.0f px acima da faixa do nome; cabecas com %.3f da arte",
                     faixa - rosto, k);
        }
    }
    return achou;
}

static int conferir_crachas(void) {
    float menorFolga = 1e9f;
    static const char *const NOME_LADO[4] = { "de quem ve", "da direita", "da frente", "da esquerda" };
    const Area proibido[] = {
        { HUD_PLACAR, "o placar" },
        { HUD_CARTAS_FORTES, "o painel das cartas mais fortes" },
        { HUD_BOTAO_TRUCO, "o botao PEDIR TRUCO" },
        { HUD_BOTAO_VAR, "o botao VAR" },
        { HUD_ORDEM, "o painel da ordem da rodada" },
        { HUD_BOTAO_ACEITAR, "o botao ACEITAR" },
        { HUD_BOTAO_AUMENTAR, "o botao PEDIR MAIS" },
        { HUD_BOTAO_CORRER, "o botao CORRER" },
        { HUD_BOTAO_VAR_RESPOSTA, "o botao VAR da resposta" },
        { desenho_area_mao(3), "a mao do jogador" },
    };
    int achou = 0;
    for (int visto = 0; visto < 4; visto++) {
        float giro = layout_angulo_do_assento(visto);
        Vector2 zona[ZONA_PONTOS];
        layout_contorno_zona_central(giro, zona);
        for (int lado = 1; lado < 4; lado++) {
            int s = (visto + lado) % 4;
            Rectangle r = crachas_area(s, giro, NULL, NULL);
            Vector2 c[4];
            cantos_do_retangulo(r, c);
            if (r.x < 0 || r.y < 0 || r.x + r.width > TELA_LARGURA || r.y + r.height > TELA_ALTURA) {
                TraceLog(LOG_WARNING, "CONFERENCIA: o cracha %s sai da tela (assento %d)", NOME_LADO[lado], visto);
                achou++;
            }
            if (convexos_cruzam(c, 4, zona, ZONA_PONTOS)) {
                TraceLog(LOG_WARNING, "CONFERENCIA: o cracha %s toca a zona central (assento %d)", NOME_LADO[lado], visto);
                achou++;
            }
            /* o da frente fica logo abaixo do placar: folga minima, para
               nao parecer grudado nele */
            if (lado == 2) {
                float folga = r.y - (HUD_PLACAR.y + HUD_PLACAR.height);
                if (folga < CRACHA_FOLGA_PLACAR) {
                    TraceLog(LOG_WARNING, "CONFERENCIA: o cracha da frente fica a %.0f px do placar (minimo %.0f, assento %d)",
                             folga, CRACHA_FOLGA_PLACAR, visto);
                    achou++;
                }
                if (folga < menorFolga) menorFolga = folga;
            }
            for (int k = 0; k < QTD(proibido); k++) {
                if (CheckCollisionRecs(r, proibido[k].area)) {
                    TraceLog(LOG_WARNING, "CONFERENCIA: o cracha %s cobre %s (assento %d)", NOME_LADO[lado],
                             proibido[k].nome, visto);
                    achou++;
                }
            }
            for (int i = 0; i < OBJETOS_QTD; i++) {
                Vector2 o[OBJETOS_CONTORNO_MAX];
                int n = objetos_mesa_contorno(i, giro, o);
                if (convexos_cruzam(c, 4, o, n)) {
                    TraceLog(LOG_WARNING, "CONFERENCIA: o cracha %s cobre o objeto %s (assento %d)", NOME_LADO[lado],
                             objetos_mesa_nome(i), visto);
                    achou++;
                }
            }
            for (int outro = 1; outro < 4; outro++) {
                int dono = (visto + outro) % 4, bateu = 0;
                for (unsigned semente = 0; semente < SEMENTES && !bateu; semente++) {
                    Vector2 cartas[3][4];
                    int n = cartas_mesa_contornos_leque(dono, 3, semente, giro, cartas);
                    for (int k = 0; k < n && !bateu; k++) bateu = convexos_cruzam(c, 4, cartas[k], 4);
                }
                if (bateu) {
                    TraceLog(LOG_WARNING, "CONFERENCIA: o cracha %s cobre o leque %s (assento %d)", NOME_LADO[lado],
                             NOME_LADO[outro], visto);
                    achou++;
                }
                if (outro > lado) {
                    Vector2 d[4];
                    cantos_do_retangulo(crachas_area(dono, giro, NULL, NULL), d);
                    if (convexos_cruzam(c, 4, d, 4)) {
                        TraceLog(LOG_WARNING, "CONFERENCIA: os crachas %s e %s se cobrem (assento %d)",
                                 NOME_LADO[lado], NOME_LADO[outro], visto);
                        achou++;
                    }
                }
            }
        }
    }
    TraceLog(LOG_INFO, "CONFERENCIA: cracha da frente a %.0f px do placar (minimo %.0f)", menorFolga, CRACHA_FOLGA_PLACAR);
    return achou;
}

/* Distribuicao, em 16 maos e nos 4 casos de quem abre, de 0,01 em 0,01 s
   (a mesa montada pela cena, do inventario): no maximo ANIMA_DIST_NO_AR
   cartas no ar (sem contar a vira), todas pousadas antes da vira sair, e
   a mesma mao montando a mesma mesa. */
static int conferir_distribuicao(void) {
    static PartidaGui p;   /* so o estado, o tempo, a mao, quem abre e a vira sao lidos */
    static Inventario inv;
    static CartaSolta soltas[CENA_MAX_SOLTAS], outra[CENA_MAX_SOLTAS];
    CartaJogadaTela jogadas[TOTAL_CARTAS];
    int achou = 0, maxNoAr = 0;
    p.estado = PARTIDA_DISTRIBUINDO;
    for (int s = 0; s < 4; s++) p.mesa.jogadores[s].qtdCartas = 3;
    for (unsigned semente = 0; semente < SEMENTES; semente++) {
        p.mesa.numeroDaRodada = (int)semente;
        for (int abre = 0; abre < 4; abre++) {
            p.mao.jogador_abre = abre;
        p.mesa.inicioDaRodada = abre;
            p.mesa.inicioDaRodada = abre;
            for (float t = 0.0f; t < PARTIDA_TEMPO_DISTRIBUICAO; t += 0.01f) {
                MesaTela m, m2;
                int noAr, total = 0;
                p.tempoNoEstado = t;
                inventario_montar(&p, &inv);
                cena_montar_mesa(&p, &inv, &m, jogadas, soltas);
                cena_montar_mesa(&p, &inv, &m2, jogadas, outra);
                noAr = m.qtdSoltas - (t >= ANIMA_DIST_VIRA_INICIO && t < ANIMA_DIST_VIRA_POUSA ? 1 : 0);
                if (noAr > maxNoAr) maxNoAr = noAr;
                for (int s = 0; s < 4; s++) total += m.qtdCartas[s];
                if (t >= ANIMA_DIST_VIRA_INICIO && total != 12) {
                    TraceLog(LOG_WARNING, "CONFERENCIA: a vira saiu com %d cartas dadas (mao %u)", total, semente);
                    achou++;
                    break;
                }
                for (int i = 0; i < m.qtdSoltas && m.qtdSoltas == m2.qtdSoltas; i++) {
                    if (Vector3Distance(soltas[i].centro, outra[i].centro) > 0.0f) {
                        TraceLog(LOG_WARNING, "CONFERENCIA: a mesma mao deu caminhos diferentes");
                        achou++;
                    }
                }
            }
        }
    }
    if (maxNoAr > ANIMA_DIST_NO_AR) {
        TraceLog(LOG_WARNING, "CONFERENCIA: %d cartas no ar ao mesmo tempo na distribuicao (maximo %d)", maxNoAr,
                 ANIMA_DIST_NO_AR);
        achou++;
    }
    return achou;
}

/* Chave de continuidade de um objeto: a carta, quando se sabe qual e (as
   do leque viram a carta da mao do dono naquela posicao). */
static int chave_da_carta(const PartidaGui *p, int chave) {
    if (chave >= CHAVE_LEQUE && chave < CHAVE_MONTE) {
        int s = (chave - CHAVE_LEQUE) / 10, i = (chave - CHAVE_LEQUE) % 10;
        Carta c = p->mesa.jogadores[s].mao[i];
        return c.naipe * 10 + c.valor;
    }
    return chave;
}

#define CONTINUIDADE_MAX 64
#define PX_POR_MUNDO (138.0f / (CARTA_MUNDO_LARGURA * CARTA_PADRAO))
/* Limites de um quadro para o seguinte, a 60 quadros por segundo (o giro
   da camera nao conta: e ela que anda, nao a carta). O passo e medido em
   pixels do centro da mesa. O movimento mais rapido que existe (21/11/2026):
   a carta do leque de perto saindo para o monte no recolher, 150 px e 24,5
   graus num quadro; os saltos que esta conferencia pegou eram de 90 e 180
   graus de uma vez. Limites com folga de ~20%. */
#define CONTINUIDADE_PX    180.0f
#define CONTINUIDADE_GRAUS 30.0f

/* REGRA DAS 40 CARTAS e CONTINUIDADE na mesa DESENHADA: uma partida jogada
   sozinha (sempre a primeira carta, sem truco), a 60 quadros por segundo,
   inclusive a distribuicao, o fim de cada rodada, o recolhimento e as
   trocas de estado. Em cada quadro o inventario tem as 40 cartas, cada uma
   num lugar so, e a mesa montada pela cena mostra exatamente 40 (leques,
   mao, jogadas, cartas no ar, voo, vira e monte); e nenhum objeto da mesa
   anda mais que CONTINUIDADE_PX nem gira mais que CONTINUIDADE_GRAUS de um
   quadro para o seguinte. */
static int conferir_quarenta(void) {
    static PartidaGui p;
    static Inventario inv;
    static CartaSolta soltas[CENA_MAX_SOLTAS];
    static ObjetoMesa antes[CONTINUIDADE_MAX], agora[CONTINUIDADE_MAX];
    CartaJogadaTela jogadas[TOTAL_CARTAS];
    int achou = 0, quadros = 0, maos = 0, nAntes = 0, saltos = 0, altas = 0;
    float maisAlta = 0.0f, maiorTamanho = 0.0f;
    float maiorPx = 0.0f, maiorGraus = 0.0f, giro = layout_angulo_do_assento(0);
    char erro[160], onde[160] = "";
    EstadoPartida estadoAntes = PARTIDA_INICIO_MAO;
    static Jogo jogo;
    srand(20261121u);   /* as mesmas partidas toda vez que o jogo abre */
    /* Pelo caminho das telas, como no jogo: a primeira partida comeca em
       11 x 11 (acaba na primeira mao), REVANCHE, e a segunda vai do
       zero por 12 maos. As duas sao conferidas. */
    jogo_iniciar(&jogo, &p);
    jogo_jogar(&jogo);
    jogo_soltar_entrada(&jogo, 0);   /* ninguem segura o mouse aqui */
    p.mesa.pontosDupla1 = p.mesa.pontosDupla2 = PONTOS_PARA_VENCER - 1;
    jogo_pular_abertura(&jogo);
    for (int passo = 0; passo < 400000 && maos < 13; passo++) {
        MesaTela m;
        int n;
        EstadoPartida antesDoPasso = p.estado;
        if (jogo.tela == JOGO_FIM) {
            /* a segunda partida pela REVANCHE (mesmos nomes); entre um
               clique e outro o mouse foi solto */
            jogo_soltar_entrada(&jogo, 0);
            jogo_revanche(&jogo);
            jogo_soltar_entrada(&jogo, 0);
            jogo_pular_abertura(&jogo);
            nAntes = 0;   /* partida nova: nada a comparar com a anterior */
            antesDoPasso = p.estado;
        }
        jogo_atualizar(&jogo, 1.0f / 60.0f);
        if (p.estado == PARTIDA_DISTRIBUINDO && antesDoPasso != PARTIDA_DISTRIBUINDO) maos++;
        if (p.estado == antesDoPasso && p.tempoNoEstado >= partida_trava(&p)) {
            if (p.estado == PARTIDA_VEZ_DO_JOGADOR) partida_jogar_carta(&p, 0);
            else partida_confirmar(&p);
        }
        inventario_montar(&p, &inv);
        cena_montar_mesa(&p, &inv, &m, jogadas, soltas);
        quadros++;
        if (!inventario_conferir(&inv, erro, (int)sizeof erro)) {
            if (achou++ < 3) TraceLog(LOG_WARNING, "CONFERENCIA: 40 cartas: %s (estado %d, t %.2f)", erro,
                                      (int)p.estado, p.tempoNoEstado);
        } else if (cena_cartas_desenhadas(&p, &m) != INVENTARIO_CARTAS) {
            if (achou++ < 3) TraceLog(LOG_WARNING, "CONFERENCIA: a mesa desenha %d cartas (estado %d, t %.2f)",
                                      cena_cartas_desenhadas(&p, &m), (int)p.estado, p.tempoNoEstado);
        }
        /* Voltando ao monte (fim da rodada, recolher e a vira): rente ao
           tampo. O centro nunca acima de ANIMA_VOLTA_ALTURA_MAX_CM e, vista
           dos 4 assentos, a carta nunca maior que ANIMA_VOLTA_TAMANHO_MAX
           vezes ela deitada no mesmo ponto. As soltas estao na ordem do
           inventario (cena.c). */
        {
            int k = 0;
            for (int i = 0; i < inv.qtd; i++) {
                const CartaNoLugar *c = &inv.cartas[i];
                CartaSolta deitada;
                Vector3 cantos[4], chao[4];
                float y = 0.0f;
                if (c->lugar != LUGAR_MOVENDO || c->trajeto == TRAJETO_VOO) continue;
                if (k >= m.qtdSoltas) break;
                if (c->trajeto != TRAJETO_FIM_RODADA && c->trajeto != TRAJETO_RECOLHER &&
                    c->trajeto != TRAJETO_VIRA_VOLTA) { k++; continue; }
                cartas_mesa_cantos_da_solta(&soltas[k], cantos);
                deitada = soltas[k];
                deitada.virada = 0.0f;
                deitada.viradaBaixa = 0;
                deitada.centro.y = JOGADA_ALTURA;
                cartas_mesa_cantos_da_solta(&deitada, chao);
                for (int q = 0; q < 4; q++) y += cantos[q].y * 0.25f;
                maisAlta = fmaxf(maisAlta, y / MUNDO_CM);
                for (int s = 0; s < 4; s++) {
                    float g = layout_angulo_do_assento(s);
                    Rectangle a = cartas_mesa_caixa_na_tela(cantos, g), b = cartas_mesa_caixa_na_tela(chao, g);
                    maiorTamanho = fmaxf(maiorTamanho, fmaxf(a.width / b.width, a.height / b.height));
                }
                if (y > ANIMA_VOLTA_ALTURA_MAX_CM * MUNDO_CM || maiorTamanho > ANIMA_VOLTA_TAMANHO_MAX) altas++;
                k++;
            }
        }
        /* continuidade: cada objeto contra ele mesmo no quadro anterior */
        n = cartas_mesa_objetos(&m, giro, agora, CONTINUIDADE_MAX);
        for (int i = 0; i < n; i++) agora[i].chave = chave_da_carta(&p, agora[i].chave);
        for (int i = 0; i < n; i++) {
            for (int j = 0; j < nAntes; j++) {
                float px = 0.0f, graus;
                Vector3 a, b;
                if (antes[j].chave != agora[i].chave) continue;
                /* em pixels do CENTRO da mesa (a carta padrao tem 138 px de
                   largura la): o mesmo passo vale o mesmo em qualquer lugar,
                   sem a lupa da perspectiva nas cartas perto da camera */
                for (int k = 0; k < 4; k++)
                    px = fmaxf(px, Vector3Distance(antes[j].c[k], agora[i].c[k]) * PX_POR_MUNDO);
                /* giro: a direcao do comprimento da carta (a virada no ar so
                   estreita a largura) */
                a = Vector3Normalize(Vector3Subtract(antes[j].c[3], antes[j].c[0]));
                b = Vector3Normalize(Vector3Subtract(agora[i].c[3], agora[i].c[0]));
                graus = acosf(fminf(1.0f, fmaxf(-1.0f, Vector3DotProduct(a, b)))) * RAD2DEG;
                if (px > maiorPx || graus > maiorGraus) {
                    snprintf(onde, sizeof onde, "objeto %d, estado %d -> %d, t %.3f", agora[i].chave,
                             (int)estadoAntes, (int)p.estado, p.tempoNoEstado);
                    maiorPx = fmaxf(maiorPx, px);
                    maiorGraus = fmaxf(maiorGraus, graus);
                }
                if (px > CONTINUIDADE_PX || graus > CONTINUIDADE_GRAUS) {
                    if (saltos++ < 5)
                        TraceLog(LOG_WARNING, "CONFERENCIA: salto de %.0f px e %.0f graus (objeto %d, estado %d -> %d, "
                                 "t %.3f)", px, graus, agora[i].chave, (int)estadoAntes, (int)p.estado,
                                 p.tempoNoEstado);
                }
                break;
            }
        }
        for (int i = 0; i < n; i++) antes[i] = agora[i];
        nAntes = n;
        estadoAntes = p.estado;
    }
    srand((unsigned)time(NULL));   /* devolve o sorteio de verdade ao jogo */
    achou += saltos + altas;
    TraceLog(altas ? LOG_WARNING : LOG_INFO, "CONFERENCIA: voltando ao monte: centro no maximo a %.1f cm do tampo "
             "(limite %.0f) e %.2f vez o tamanho deitada (limite %.2f)", maisAlta, ANIMA_VOLTA_ALTURA_MAX_CM,
             maiorTamanho, ANIMA_VOLTA_TAMANHO_MAX);
    TraceLog(saltos ? LOG_WARNING : LOG_INFO, "CONFERENCIA: continuidade: maior passo %.1f px e %.1f graus por "
             "quadro (%s); %d saltos acima de %.0f px ou %.0f graus", maiorPx, maiorGraus, onde, saltos,
             CONTINUIDADE_PX, CONTINUIDADE_GRAUS);
    if (achou == 0)
        TraceLog(LOG_INFO, "CONFERENCIA: 40 cartas em %d quadros de %d maos, em %d partidas (a segunda depois do "
                 "REVANCHE; inventario e mesa desenhada)", quadros, maos, jogo.partidas);
    return achou;
}

/* Distancia do ponto p ao canto mais perto entre os 4 (as poses guardam os
   cantos em outra ordem que os quadrilateros do leque). */
static float ao_canto_mais_perto(Vector2 p, const Vector2 c[4]) {
    float d = 1e9f;
    for (int i = 0; i < 4; i++) d = fminf(d, Vector2Distance(p, c[i]));
    return d;
}

/* Mao de quem joga: as pontas de levantar e baixar caem nos cantos do
   leque e do retangulo da mao (1 px). E a regra do tamanho: no VIRAR,
   nenhum quadro (a cada 1/200 s) passa do retangulo final da carta na mao,
   em largura nem em altura; no ARRASTAR a carta so encolhe (ela sai do
   leque, que fica quase todo abaixo da tela e e maior que a mao); na
   fileira as cartas ficam lado a lado, sem encostar. */
static int conferir_mao(void) {
    float pior = 0.0f, passou = -1e9f, cresceu = 0.0f;
    int encostou = 0, achou = 0;
    const Vector3 desvio = { 0.05f, 0.0f, -0.03f };
    for (int s = 0; s < 4; s++) {
        float giro = layout_angulo_do_assento(s);
        for (int qtd = 1; qtd <= 3; qtd++) {
            for (unsigned semente = 0; semente < 4; semente++) {
                Vector2 leque[3][4];
                Rectangle filaAnterior = { 0 };
                cartas_mesa_contornos_leque(s, qtd, semente, giro, leque);
                for (int i = 0; i < qtd; i++) {
                    Rectangle r = desenho_mao_area_carta(i, qtd), caixa, antes;
                    Vector2 naMao[4] = { { r.x, r.y }, { r.x + r.width, r.y }, { r.x + r.width, r.y + r.height },
                                         { r.x, r.y + r.height } };
                    PoseCarta mesa, fileira, mao;
                    Vector3 c[4];
                    cartas_mesa_pose_mesa(s, i, qtd, semente, &mesa);
                    cartas_mesa_pose_fileira(r, giro, &fileira);
                    cartas_mesa_pose_mao(r, giro, &mao);
                    /* levantar: comeca no leque e acaba na mao */
                    cartas_mesa_levantar_mao(&mesa, &fileira, &mao, 0.0f, 0.0f, r, giro, c);
                    for (int k = 0; k < 4; k++)
                        pior = fmaxf(pior, ao_canto_mais_perto(layout_projetar(c[k], giro, NULL), leque[i]));
                    cartas_mesa_levantar_mao(&mesa, &fileira, &mao, 1.0f, 1.0f, r, giro, c);
                    for (int k = 0; k < 4; k++)
                        pior = fmaxf(pior, Vector2Distance(layout_projetar(c[k], giro, NULL), naMao[k]));
                    /* baixar (com inclinacao e desvio quaisquer: zeram nas pontas) */
                    cartas_mesa_baixar_mao(&mesa, &mao, 1.0f, 3.0f, desvio, c);
                    for (int k = 0; k < 4; k++)
                        pior = fmaxf(pior, ao_canto_mais_perto(layout_projetar(c[k], giro, NULL), leque[i]));
                    cartas_mesa_baixar_mao(&mesa, &mao, 0.0f, 3.0f, desvio, c);
                    for (int k = 0; k < 4; k++)
                        pior = fmaxf(pior, Vector2Distance(layout_projetar(c[k], giro, NULL), naMao[k]));

                    /* ARRASTAR: so encolhe (meio pixel de folga para o arredondamento) */
                    cartas_mesa_levantar_mao(&mesa, &fileira, &mao, 0.0f, 0.0f, r, giro, c);
                    antes = cartas_mesa_caixa_na_tela(c, giro);
                    for (int q = 1; q <= 70; q++) {
                        cartas_mesa_levantar_mao(&mesa, &fileira, &mao, q / 70.0f, 0.0f, r, giro, c);
                        caixa = cartas_mesa_caixa_na_tela(c, giro);
                        cresceu = fmaxf(cresceu, fmaxf(caixa.width - antes.width, caixa.height - antes.height));
                        antes = caixa;
                    }
                    /* na fileira, lado a lado */
                    if (i > 0 && caixa.x < filaAnterior.x + filaAnterior.width) encostou++;
                    filaAnterior = caixa;
                    /* VIRAR (e a fileira, que e o primeiro quadro dele) */
                    for (int q = 0; q <= 80; q++) {
                        cartas_mesa_levantar_mao(&mesa, &fileira, &mao, 1.0f, q / 80.0f, r, giro, c);
                        caixa = cartas_mesa_caixa_na_tela(c, giro);
                        passou = fmaxf(passou, fmaxf(caixa.width - r.width, caixa.height - r.height));
                    }
                }
            }
        }
    }
    if (pior > 1.0f) {
        TraceLog(LOG_WARNING, "CONFERENCIA: a mao salta %.2f px no comeco ou no fim de levantar/baixar", pior);
        achou++;
    } else {
        TraceLog(LOG_INFO, "CONFERENCIA: mao: maior diferenca no comeco/fim de levantar e baixar %.3f px", pior);
    }
    if (passou > 0.5f) {
        TraceLog(LOG_WARNING, "CONFERENCIA: ao virar, a carta passa %.2f px do tamanho dela na mao", passou);
        achou++;
    } else if (cresceu > 0.5f) {
        TraceLog(LOG_WARNING, "CONFERENCIA: ao arrastar, a carta cresce %.2f px", cresceu);
        achou++;
    } else if (encostou) {
        TraceLog(LOG_WARNING, "CONFERENCIA: na fileira, %d cartas encostam na vizinha", encostou);
        achou++;
    } else {
        TraceLog(LOG_INFO, "CONFERENCIA: mao: nunca maior que a mao (folga %.2f px ao virar), so encolhe ao "
                 "arrastar", -passou);
    }
    return achou;
}

/* Recolhimento: cada carta e um objeto so. No primeiro quadro do voo dela,
   os 4 cantos caem nos da carta como estava (jogada de face ou no leque,
   1 px); no ultimo, no topo do monte. Mesa montada com 3 jogadas e
   leques de 2, 1, 0 e 1 carta, nos 4 assentos e nos 4 casos de quem abre. */
static int conferir_recolhimento(void) {
    static PartidaGui p;
    const Carta mesa[3] = { { OUROS, SETE }, { COPAS, REI }, { ESPADAS, DOIS } };
    const int naMao[4] = { 2, 1, 0, 1 };
    float pior = 0.0f;
    int achou = 0;
    for (int i = 0; i < 3; i++) p.naMesa[i] = (CartaNaMesa){ mesa[i], (i + 1) % 4, 0 };
    p.qtdNaMesa = 3;
    for (int s = 0; s < 4; s++) {
        p.mesa.jogadores[s].qtdCartas = naMao[s];
        for (int c = 0; c < naMao[s]; c++) p.mesa.jogadores[s].mao[c] = (Carta){ PAUS, (Valor)(c + s) };
    }
    for (int abre = 0; abre < 4; abre++) {
        p.mao.jogador_abre = abre;
        p.mesa.inicioDaRodada = abre;
        for (int visto = 0; visto < 4; visto++) {
            float giro = layout_angulo_do_assento(visto);
            int n = inventario_quantas_recolher(&p);
            for (int k = 0; k < n; k++) {
                CartaSolta sol;
                Vector3 c[4];
                Vector2 antes[4];
                int jogada = k < p.qtdNaMesa;
                recolhimento_carta(&p, 1u, k, 0.0f, &sol);
                cartas_mesa_cantos_da_solta(&sol, c);
                if (jogada) {
                    const CartaNaMesa *j = &p.naMesa[k];
                    cartas_mesa_contorno_jogada(j->assento, cartas_mesa_pouso_padrao(j->carta, j->assento), giro,
                                                antes);
                } else {
                    Vector2 leque[3][4];
                    int resto = k - p.qtdNaMesa, s = -1, indice = 0;
                    for (int q = 0; q < 4 && s < 0; q++) {   /* a mesma ordem do recolhimento */
                        int quem = (abre + q) % 4;
                        if (resto < naMao[quem]) { s = quem; indice = naMao[quem] - 1 - resto; }
                        else resto -= naMao[quem];
                    }
                    cartas_mesa_contornos_leque(s, naMao[s], 1u, giro, leque);
                    for (int i = 0; i < 4; i++) antes[i] = leque[indice][i];
                }
                for (int i = 0; i < 4; i++)
                    pior = fmaxf(pior, ao_canto_mais_perto(layout_projetar(c[i], giro, NULL), antes));
            }
        }
    }
    if (pior > 1.0f) {
        TraceLog(LOG_WARNING, "CONFERENCIA: o recolhimento salta %.2f px quando a carta sai do lugar", pior);
        achou++;
    } else {
        TraceLog(LOG_INFO, "CONFERENCIA: recolhimento: maior diferenca na saida de cada carta %.3f px", pior);
    }
    return achou;
}

/* PONTO DA MAO: o painel no centro da tela (ate 2 px), a parte lisa da
   arte dentro da lousa e o rotulo, o nome, o medalhao e a dica dentro da
   parte lisa (o texto nunca cobre a dupla), nos dois times com o nome de
   14 letras e no empate. FIM DA RODADA: a placa da lateral inteira na
   tela, com o rotulo e o nome dentro dela. E NADA SALTA: a entrada e a
   saida (cortada em varios pontos, como pelo clique) a 60 quadros por
   segundo, e a placa da rodada na apuracao inteira. */
#define FIM_MAO_CENTRO_MAX   2.0f
#define FIM_MAO_SALTO_ALFA   0.40f
#define FIM_MAO_SALTO_ESCALA 0.06f
static float maior_salto(const FimMaoAnima *a, const FimMaoAnima *b, float *escala) {
    float d[3] = { a->painel - b->painel, a->mais - b->mais, a->dica - b->dica };
    float m = 0.0f;
    for (int k = 0; k < 3; k++) m = fmaxf(m, fabsf(d[k]));
    *escala = fmaxf(fabsf(a->escala - b->escala), fabsf(a->escalaMais - b->escalaMais) * 0.5f);
    return m;
}
static int dentro_de(Rectangle a, Rectangle b) {
    return a.x >= b.x - 0.5f && a.y >= b.y - 0.5f && a.x + a.width <= b.x + b.width + 0.5f &&
           a.y + a.height <= b.y + b.height + 0.5f;
}
static int conferir_fim_mao(void) {
    const char *nome = "WWWWWWWWWWWWWW";
    const int duplas[3] = { 0, 1, -1 };
    const float cortes[] = { 0.35f, 0.90f, 1.60f, ANIMA_FIM_MAO_DURA };   /* quando o painel acaba (clique ou sozinho) */
    const float dt = 1.0f / 60.0f;
    float piorCentro = 0.0f, piorSalto = 0.0f, piorEscala = 0.0f, e;
    int achou = 0;
    for (int c = 0; c < 3; c++) {
        FimMaoLayout l;
        int ganhou = duplas[c] >= 0, ok;
        Rectangle r = TELAS_RESULTADO_RODADA, rot, nom;
        Rectangle in = { r.x + 16.0f, r.y + 16.0f, r.width - 32.0f, r.height - 32.0f };
        telas_fim_mao_layout(duplas[c], nome, 12, &l);
        piorCentro = fmaxf(piorCentro, fmaxf(fabsf(l.painel.x + l.painel.width * 0.5f - TELA_LARGURA * 0.5f),
                                             fabsf(l.painel.y + l.painel.height * 0.5f - TELA_ALTURA * 0.5f)));
        ok = dentro_de(l.lisa, l.lousa) && dentro_de(l.nome, l.lisa) && dentro_de(l.dica, l.lisa) &&
             (!ganhou || (dentro_de(l.rotulo, l.lisa) && dentro_de(l.medalhao, l.lisa)));
        if (!ok) {
            TraceLog(LOG_WARNING, "CONFERENCIA: ponto da mao (dupla %d): texto, medalhao ou dica fora da parte lisa da arte",
                     duplas[c]);
            achou++;
        }
        telas_rodada_texto(ganhou ? duplas[c] : EMPATE, r, &rot, &nom);
        if (r.x < 0.0f || r.y < 0.0f || r.x + r.width > TELA_LARGURA || r.y + r.height > TELA_ALTURA ||
            !dentro_de(rot, in) || !dentro_de(nom, in)) {
            TraceLog(LOG_WARNING, "CONFERENCIA: fim da rodada (dupla %d): placa fora da tela ou texto fora dela", duplas[c]);
            achou++;
        }
    }
    /* a entrada e, para cada corte, a saida continuando do mesmo quadro */
    for (int k = 0; k < QTD(cortes); k++) {
        FimMaoAnima antes, agora;
        telas_fim_mao_anima(0.0f, 0.0f, &antes);
        for (float t = dt; t <= cortes[k] + 1e-4f; t += dt) {
            telas_fim_mao_anima(t, 0.0f, &agora);
            piorSalto = fmaxf(piorSalto, maior_salto(&antes, &agora, &e));
            piorEscala = fmaxf(piorEscala, e);
            antes = agora;
        }
        for (float t = dt; t <= ANIMA_FIM_MAO_SAIDA + 1e-4f; t += dt) {
            telas_fim_mao_anima(cortes[k], t / ANIMA_FIM_MAO_SAIDA, &agora);
            piorSalto = fmaxf(piorSalto, maior_salto(&antes, &agora, &e));
            piorEscala = fmaxf(piorEscala, e);
            antes = agora;
        }
        if (agora.painel > 0.001f || agora.mais > 0.001f || agora.dica > 0.001f) {
            TraceLog(LOG_WARNING, "CONFERENCIA: ponto da mao: a saida (corte em %.2f s) nao fechou tudo", cortes[k]);
            achou++;
        }
    }
    {   /* a placa da rodada: entra, fica e sai dentro da apuracao, terminando em 0 */
        float antes = telas_placa_alfa(0.0f, PARTIDA_TEMPO_APURACAO);
        for (float t = dt; t <= PARTIDA_TEMPO_APURACAO + 1e-4f; t += dt) {
            float agora = telas_placa_alfa(t, PARTIDA_TEMPO_APURACAO);
            piorSalto = fmaxf(piorSalto, fabsf(agora - antes));
            antes = agora;
        }
        if (antes > 0.001f) {
            TraceLog(LOG_WARNING, "CONFERENCIA: a placa da rodada ainda aparece (%.2f) quando a apuracao acaba", antes);
            achou++;
        }
    }
    if (piorSalto > FIM_MAO_SALTO_ALFA || piorEscala > FIM_MAO_SALTO_ESCALA || piorCentro > FIM_MAO_CENTRO_MAX) {
        TraceLog(LOG_WARNING, "CONFERENCIA: ponto da mao: painel a %.1f px do centro, salto de %.2f (alfa) e %.3f (escala) "
                 "num quadro (limites %.0f, %.2f e %.2f)", piorCentro, piorSalto, piorEscala, FIM_MAO_CENTRO_MAX,
                 FIM_MAO_SALTO_ALFA, FIM_MAO_SALTO_ESCALA);
        achou++;
    }
    TraceLog(achou ? LOG_WARNING : LOG_INFO,
             "CONFERENCIA: ponto da mao: painel a %.1f px do centro (max %.0f), texto, medalhao e dica na parte lisa da arte; "
             "fim da rodada na lateral com o texto dentro; maior passo por quadro %.2f de alfa e %.3f de escala",
             piorCentro, FIM_MAO_CENTRO_MAX, piorSalto, piorEscala);
    return achou;
}

/* MENU, a base em equilibrio: o JOGAR no centro exato da tela (ate 2 px);
   MURAL e SAIR com a mesma altura e a mesma linha de base; nenhum dos tres
   encosta nos quadros dos times nem um no outro (folga minima de
   MENU_FOLGA_MIN). O LOGO pela parte opaca: centrada em x (ate 2 px) e,
   GIRADA nas duas pontas do balanco (ANIMA_LOGO_GRAUS), dentro da tela e
   sem encostar nas colunas. */
#define MENU_FOLGA_MIN 8.0f
static int encosta(Rectangle a, Rectangle b) {
    Rectangle g = { a.x - MENU_FOLGA_MIN, a.y - MENU_FOLGA_MIN, a.width + 2 * MENU_FOLGA_MIN, a.height + 2 * MENU_FOLGA_MIN };
    return CheckCollisionRecs(g, b);
}
static int conferir_menu(void) {
    Rectangle jogar = menu_area_jogar(), mural = menu_area_mural(), sair = menu_area_sair();
    const Area botoes[] = { { jogar, "JOGAR" }, { mural, "MURAL" }, { sair, "SAIR" } };
    const Area fixos[] = { { menu_area_coluna(0), "o quadro do time azul" }, { menu_area_coluna(1), "o quadro do time vermelho" } };
    float centro = jogar.x + jogar.width * 0.5f - TELA_LARGURA * 0.5f;
    Rectangle opaco = menu_area_logo_opaca(), girado;
    float logoCentro = opaco.x + opaco.width * 0.5f - TELA_LARGURA * 0.5f;
    float base = (mural.y + mural.height) - (sair.y + sair.height);
    int achou = 0;
    {   /* a caixa da parte opaca girada no maximo do balanco (o pior caso dos
           dois lados e o mesmo): meia largura e meia altura crescem */
        float g = ANIMA_LOGO_GRAUS * DEG2RAD, c = cosf(g), sn = sinf(g);
        float mw = opaco.width * 0.5f * c + opaco.height * 0.5f * sn, mh = opaco.height * 0.5f * c + opaco.width * 0.5f * sn;
        Vector2 pivo = { opaco.x + opaco.width * 0.5f, opaco.y + opaco.height * 0.5f };
        girado = (Rectangle){ pivo.x - mw, pivo.y - mh, 2 * mw, 2 * mh };
    }
    if (fabsf(centro) > 2.0f) {
        TraceLog(LOG_WARNING, "CONFERENCIA: menu: o JOGAR esta a %.1f px do centro da tela (max 2)", centro);
        achou++;
    }
    if (fabsf(logoCentro) > 2.0f) {
        TraceLog(LOG_WARNING, "CONFERENCIA: menu: a parte opaca do logo esta a %.1f px do centro da tela (max 2)", logoCentro);
        achou++;
    }
    if (girado.x < 0 || girado.y < 0 || girado.x + girado.width > TELA_LARGURA || girado.y + girado.height > TELA_ALTURA) {
        TraceLog(LOG_WARNING, "CONFERENCIA: menu: o logo sai da tela no balanco (%.0f,%.0f %.0fx%.0f)", girado.x, girado.y,
                 girado.width, girado.height);
        achou++;
    }
    if (encosta(girado, menu_area_coluna(0)) || encosta(girado, menu_area_coluna(1))) {
        TraceLog(LOG_WARNING, "CONFERENCIA: menu: o logo encosta nos quadros dos times no balanco (vai ate y %.0f)",
                 girado.y + girado.height);
        achou++;
    }
    TraceLog(LOG_INFO, "CONFERENCIA: menu: logo %.0f x %.0f na tela (parte opaca %.0f x %.0f); no balanco de %.0f grau vai de "
             "y %.1f a %.1f, %.1f px acima das colunas",
             menu_area_logo().width, menu_area_logo().height, opaco.width, opaco.height, ANIMA_LOGO_GRAUS, girado.y,
             girado.y + girado.height, menu_area_coluna(0).y - (girado.y + girado.height));
    if (fabsf(mural.height - sair.height) > 0.5f || fabsf(base) > 0.5f) {
        TraceLog(LOG_WARNING, "CONFERENCIA: menu: MURAL (%.0f de altura) e SAIR (%.0f) fora da mesma linha de base (%.1f px)",
                 mural.height, sair.height, base);
        achou++;
    }
    for (int b = 0; b < QTD(botoes); b++) {
        for (int f = 0; f < QTD(fixos); f++)
            if (encosta(botoes[b].area, fixos[f].area)) {
                TraceLog(LOG_WARNING, "CONFERENCIA: menu: o botao %s encosta em %s", botoes[b].nome, fixos[f].nome);
                achou++;
            }
        for (int o = b + 1; o < QTD(botoes); o++)
            if (encosta(botoes[b].area, botoes[o].area)) {
                TraceLog(LOG_WARNING, "CONFERENCIA: menu: %s encosta em %s", botoes[b].nome, botoes[o].nome);
                achou++;
            }
    }
    TraceLog(achou ? LOG_WARNING : LOG_INFO,
             "CONFERENCIA: menu: JOGAR a %.1f px e o logo a %.1f px do centro; MURAL e SAIR com %.0f px de altura e a base a "
             "%.1f px; nada encosta nos times (folga %.0f)",
             centro, logoCentro, sair.height, base, MENU_FOLGA_MIN);
    return achou;
}

int conferir_posicoes(void) {
    /* Bordas medidas pela camera do assento 0: para qualquer outro assento
       a tela e a mesma, so com a mesa girada. Leques com 3 cartas (o
       maior). O centro (vira, monte, jogadas) e medido nos 4 assentos. */
    const float giro = 0.0f;
    const Area hud[] = {
        { HUD_PLACAR, "HUD placar" },
        { HUD_CARTAS_FORTES, "HUD cartas mais fortes" },
        { HUD_BOTAO_TRUCO, "botao PEDIR TRUCO" },
        { HUD_BOTAO_VAR, "botao VAR" },
        { HUD_ORDEM, "HUD ordem da rodada" },
        { HUD_BOTAO_ACEITAR, "botao ACEITAR" },
        { HUD_BOTAO_AUMENTAR, "botao PEDIR MAIS" },
        { HUD_BOTAO_CORRER, "botao CORRER" },
        { HUD_BOTAO_VAR_RESPOSTA, "botao VAR da resposta" },
        { TELAS_RESULTADO_RODADA, "placa da rodada" },
    };
    Vector2 contorno[ZONA_PONTOS];
    const Area mao[] = { { desenho_area_mao(3), "mao do jogador" } };
    int achou = 0;

    layout_contorno_zona_central(giro, contorno);
    achou += cruzar(hud, QTD(hud), mao, QTD(mao), "cobre");
    achou += contra_zona(hud, QTD(hud), contorno, ZONA_PONTOS, "cobre");
    achou += contra_zona(mao, QTD(mao), contorno, ZONA_PONTOS, "invade");
    /* Leques com cada sorteio do desalinho. */
    for (unsigned semente = 0; semente < SEMENTES; semente++) {
        const Area mesa[] = {
            { cartas_mesa_area_leque(2, 3, semente, giro), "leque da frente" },
            { cartas_mesa_area_leque(3, 3, semente, giro), "leque da esquerda" },
            { cartas_mesa_area_leque(1, 3, semente, giro), "leque da direita" },
        };
        /* A interface nao cobre nada do que se joga. */
        achou += cruzar(hud, QTD(hud), mesa, QTD(mesa), "cobre");
        /* Zona central: so vira, monte, cartas jogadas, efeitos e anuncios. */
        achou += contra_zona(mesa, QTD(mesa), contorno, ZONA_PONTOS, "invade");
        /* Os leques nao se encostam. */
        for (int i = 0; i < QTD(mesa); i++)
            achou += cruzar(&mesa[i], 1, &mesa[i + 1], QTD(mesa) - i - 1, "encosta em");
    }
    achou += conferir_centro();
    achou += conferir_objetos();
    achou += conferir_voo();
    achou += conferir_mao();
    achou += conferir_recolhimento();
    achou += conferir_distribuicao();
    achou += conferir_crachas();
    achou += conferir_quarenta();
    achou += conferir_fim_mao();
    achou += conferir_menu();
    achou += conferir_placar_rostos();
    achou += conferir_letreiros();
    if (achou == 0) TraceLog(LOG_INFO, "CONFERENCIA: nenhuma area de tela se sobrepoe");
    return achou == 0;
}
