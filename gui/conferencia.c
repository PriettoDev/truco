#include <math.h>   /* fminf, fmaxf */

#include "conferencia.h"
#include "tela.h"
#include "desenho_cartas.h"
#include "cartas_mesa.h"
#include "layout_mesa.h"
#include "hud.h"
#include "telas_partida.h"
#include "objetos_mesa.h"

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

/* O centro da mesa visto de cada um dos 4 assentos: nenhuma carta jogada
   (de nenhum assento, com o pouso nos dois extremos e no meio) cobre a
   vira (ja na pulsada), o monte, o rotulo, um leque ou outra jogada; a
   mao de quem
   ve nao cobre nada disso; e os 3 leques cabem inteiros na tela. */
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
            cartas_mesa_contorno_vira(giro, abre, CARTAS_MESA_VIRA_PULSO, vira);
            for (unsigned semente = 0; semente < 16; semente++) {
                Vector2 monte[4], rotulo[4];
                cantos_do_retangulo(cartas_mesa_area_rotulo_vira(giro, abre, semente), rotulo);
                cartas_mesa_contorno_monte(giro, abre, semente, monte);
                if (convexos_cruzam(mao, 4, vira, 4) || convexos_cruzam(mao, 4, monte, 4) ||
                    convexos_cruzam(mao, 4, rotulo, 4)) {
                    TraceLog(LOG_WARNING, "CONFERENCIA: a mao cobre o centro da mesa (assento %d)", visto);
                    achou++;
                }
                for (int lado = 0; lado < 4; lado++) {
                    for (int k = 0; k < 3; k++) {
                        Vector2 c[4];
                        cartas_mesa_contorno_jogada((visto + lado) % 4, pousos[k], giro, c);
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
                    Vector2 leque[4];
                    cantos_do_retangulo(cartas_mesa_area_leque((visto + l2) % 4, 3, giro), leque);
                    if (convexos_cruzam(c, 4, leque, 4)) {
                        TraceLog(LOG_WARNING, "CONFERENCIA: a carta jogada %s encosta no leque %s (assento %d)",
                                 NOME_LADO[lado], NOME_LADO[l2], visto);
                        achou++;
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
            if (lado != 0) {
                Rectangle l = cartas_mesa_area_leque(assento, 3, giro);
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
   outro canto): longe da zona central, dos leques, do HUD, da mao e da
   plaquinha da rodada, e inteiros na tela. */
static int conferir_objetos(const Area hud[], int qtdHud) {
    int achou = 0;
    for (int visto = 0; visto < 4; visto++) {
        float giro = layout_angulo_do_assento(visto);
        Vector2 contorno[ZONA_PONTOS];
        Area objetos[OBJETOS_QTD];
        const Area outros[] = { { desenho_area_mao(3), "mao do jogador" } };
        layout_contorno_zona_central(giro, contorno);
        for (int i = 0; i < OBJETOS_QTD; i++) {
            Rectangle r = objetos_mesa_area(i, giro);
            Vector2 cantos[4];
            objetos[i] = (Area){ r, objetos_mesa_nome(i) };
            if (r.x < 0 || r.y < 0 || r.x + r.width > TELA_LARGURA || r.y + r.height > TELA_ALTURA) {
                TraceLog(LOG_WARNING, "CONFERENCIA: o objeto %s sai da tela (assento %d)", objetos_mesa_nome(i), visto);
                achou++;
            }
            /* Leques carta a carta (o retangulo deles tem cantos vazios). */
            cantos_do_retangulo(r, cantos);
            for (int l = 1; l < 4; l++) {
                Vector2 cartas[3][4];
                int n = cartas_mesa_contornos_leque((visto + l) % 4, 3, giro, cartas);
                for (int k = 0; k < n; k++) {
                    if (convexos_cruzam(cantos, 4, cartas[k], 4)) {
                        TraceLog(LOG_WARNING, "CONFERENCIA: o objeto %s encosta num leque (assento %d)",
                                 objetos_mesa_nome(i), visto);
                        achou++;
                    }
                }
            }
        }
        achou += cruzar(objetos, OBJETOS_QTD, outros, QTD(outros), "encosta em");
        achou += cruzar(objetos, OBJETOS_QTD, hud, qtdHud, "fica embaixo de");
        achou += contra_zona(objetos, OBJETOS_QTD, contorno, ZONA_PONTOS, "invade");
    }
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
        { HUD_BOTAO_ACEITAR, "botao ACEITAR" },
        { HUD_BOTAO_AUMENTAR, "botao PEDIR MAIS" },
        { HUD_BOTAO_CORRER, "botao CORRER" },
        { TELAS_RESULTADO_RODADA, "plaquinha da rodada / pedido" },
    };
    const Area mesa[] = {
        { cartas_mesa_area_leque(2, 3, giro), "leque da frente" },
        { cartas_mesa_area_leque(3, 3, giro), "leque da esquerda" },
        { cartas_mesa_area_leque(1, 3, giro), "leque da direita" },
    };
    Vector2 contorno[ZONA_PONTOS];
    const Area mao[] = { { desenho_area_mao(3), "mao do jogador" } };
    int achou = 0;

    layout_contorno_zona_central(giro, contorno);
    /* A interface nao cobre nada do que se joga. */
    achou += cruzar(hud, QTD(hud), mesa, QTD(mesa), "cobre");
    achou += contra_zona(hud, QTD(hud), contorno, ZONA_PONTOS, "cobre");
    achou += cruzar(hud, QTD(hud), mao, QTD(mao), "cobre");
    /* Zona central: so vira, monte, cartas jogadas, efeitos e anuncios. */
    achou += contra_zona(mesa, QTD(mesa), contorno, ZONA_PONTOS, "invade");
    achou += contra_zona(mao, QTD(mao), contorno, ZONA_PONTOS, "invade");
    /* Os leques nao se encostam. */
    for (int i = 0; i < QTD(mesa); i++)
        achou += cruzar(&mesa[i], 1, &mesa[i + 1], QTD(mesa) - i - 1, "encosta em");
    achou += conferir_centro();
    achou += conferir_objetos(hud, QTD(hud));
    if (achou == 0) TraceLog(LOG_INFO, "CONFERENCIA: nenhuma area de tela se sobrepoe");
    return achou == 0;
}
