#include <stdio.h>
#include "inventario.h"
#include "anima.h"

#define CARTAS_DADAS 12

/* ------------------------------------------------------------ ritmos */

/* Mesmo sorteio fixo do monte (cartas_mesa.c): de -1 a 1, sempre igual
   para a mesma mao, carta e canal. */
static float sorteio(unsigned semente, int carta, int canal) {
    unsigned h = semente * 2654435761u + (unsigned)(carta + 500) * 40503u + (unsigned)canal * 2246822519u;
    h ^= h >> 15; h *= 2246822519u; h ^= h >> 13; h *= 3266489917u; h ^= h >> 16;
    return (float)(h % 2001u) / 1000.0f - 1.0f;
}

/* Quando cada carta sai: o intervalo com a variacao sorteada, e nunca antes
   de a carta de ANIMA_DIST_NO_AR antes dela ter pousado (no maximo duas no
   ar). A ultima nunca pousa depois de ANIMA_DIST_ULTIMA_POUSA (a vira tem
   hora marcada): se as esperas empurraram demais, encolhe tudo por igual. */
float inventario_saida_distribuicao(unsigned semente, int k) {
    float saida[CARTAS_DADAS];
    for (int i = 0; i < CARTAS_DADAS; i++) {
        float t = ANIMA_DIST_PRIMEIRA + ANIMA_DIST_INTERVALO * i + ANIMA_DIST_INTERVALO_VARIA * sorteio(semente, i, 0);
        if (i > 0 && t < saida[i - 1] + 0.05f) t = saida[i - 1] + 0.05f;
        if (i >= ANIMA_DIST_NO_AR && t < saida[i - ANIMA_DIST_NO_AR] + ANIMA_DIST_VOO)
            t = saida[i - ANIMA_DIST_NO_AR] + ANIMA_DIST_VOO;
        saida[i] = t;
    }
    if (saida[CARTAS_DADAS - 1] + ANIMA_DIST_VOO > ANIMA_DIST_ULTIMA_POUSA) {
        float e = (ANIMA_DIST_ULTIMA_POUSA - ANIMA_DIST_VOO) / saida[CARTAS_DADAS - 1];
        for (int i = 0; i < CARTAS_DADAS; i++) saida[i] *= e;
    }
    if (k < 0) k = 0;
    if (k >= CARTAS_DADAS) k = CARTAS_DADAS - 1;
    return saida[k];
}

int inventario_quantas_recolher(const PartidaGui *p) {
    int n = p->qtdNaMesa;
    for (int s = 0; s < 4; s++) n += p->mesa.jogadores[s].qtdCartas;
    return n;
}

/* Uma a cada ANIMA_RECOLHER_INTERVALO, sempre (sequencia visivel: a
   duracao do estado acompanha quantas voltam). */
float inventario_saida_recolher(int k) {
    return ANIMA_RECOLHER_INTERVALO * (float)k;
}

/* A vira sai quando a ultima carta chegou; o embaralhar, quando a vira
   entrou. */
float inventario_recolher_vira_inicio(const PartidaGui *p) {
    int n = inventario_quantas_recolher(p);
    return n > 0 ? inventario_saida_recolher(n - 1) + ANIMA_RECOLHER_VOO : 0.0f;
}

float inventario_recolher_embaralhar_inicio(const PartidaGui *p) {
    return inventario_recolher_vira_inicio(p) + ANIMA_RECOLHER_VIRA;
}

float inventario_tempo_recolher(const PartidaGui *p) {
    return inventario_recolher_embaralhar_inicio(p) + ANIMA_EMBARALHAR;
}

int inventario_quem_abriu(const PartidaGui *p) {
    int a = p->mesa.inicioDaRodada;
    return (a >= 0 && a < 4) ? a : p->mao.jogador_abre;
}

unsigned inventario_semente(const PartidaGui *p) {
    /* encerrar_mao ja avancou o numero (main.c 470): no fim da mao a mesa
       ainda e a da mao que acabou */
    int depois = p->estado == PARTIDA_FIM_MAO || p->estado == PARTIDA_RECOLHENDO || p->estado == PARTIDA_FIM_PARTIDA;
    return (unsigned)(p->mesa.numeroDaRodada - (depois ? 1 : 0));
}

/* --------------------------------------------------------------- mao */

int inventario_dono_da_mao(const PartidaGui *p) {
    switch (p->estado) {
    case PARTIDA_VEZ_DO_JOGADOR:
    case PARTIDA_RESPOSTA:
        return partida_mao_visivel(p);
    case PARTIDA_CARTA_VOANDO:
        return p->assentoDaVez;
    default:
        /* baixando ao leque (ou ainda no alto, esperando para baixar) */
        if (p->maoBaixando >= 0 && p->tempoNoEstado < p->maoBaixaFim) return p->maoBaixando;
        return -1;
    }
}

/* ---------------------------------------------------------- inventario */

static void por(Inventario *inv, Carta c, Lugar lugar, int assento, int indice) {
    if (inv->qtd >= INVENTARIO_CARTAS + 16) return;
    inv->cartas[inv->qtd++] = (CartaNoLugar){ c, lugar, assento, indice, TRAJETO_NENHUM, 0, 0.0f };
}

/* Movendo se 0 < u < 1; antes, no lugar de onde sai; depois, onde chega. */
static void por_no_caminho(Inventario *inv, Carta c, float u, Lugar de, Lugar para, int assento, int indice,
                           Trajeto trajeto, int ordem) {
    if (u <= 0.0f) { por(inv, c, de, assento, indice); return; }
    if (u >= 1.0f) { por(inv, c, para, assento, indice); return; }
    if (inv->qtd >= INVENTARIO_CARTAS + 16) return;
    inv->cartas[inv->qtd++] = (CartaNoLugar){ c, LUGAR_MOVENDO, assento, indice, trajeto, ordem, u };
}

/* O que sobrou no Baralho depois de dar as cartas e a vira (retiraCarta
   tira de cartas[topo] e desce o topo): o monte da mao. */
static void baralho_no_monte(const PartidaGui *p, Inventario *inv) {
    for (int i = 0; i <= p->baralho.topo && i < MAX_CARTAS; i++) por(inv, p->baralho.cartas[i], LUGAR_MONTE, -1, 0);
}

static int mesma(Carta a, Carta b) { return a.naipe == b.naipe && a.valor == b.valor; }

/* Indice da carta em naMesa, ou -1. */
static int na_mesa(const PartidaGui *p, Carta c) {
    for (int i = 0; i < p->qtdNaMesa; i++)
        if (mesma(p->naMesa[i].carta, c)) return i;
    return -1;
}

/* Posicao da carta entre as que voltam ao monte no fim da rodada, ou -1. */
static int voltando(const PartidaGui *p, Carta c) {
    for (int k = 0; k < p->qtdRodadaVoltando; k++)
        if (mesma(p->rodadaVoltando[k].carta, c)) return k;
    return -1;
}

/* As cartas jogadas nas rodadas ja encerradas desta mao (as do modulo
   mao: rodadas[].jogadas) que nao estao mais na mesa nem voltando ja
   estao no monte. */
static void rodadas_no_monte(const PartidaGui *p, Inventario *inv) {
    for (int r = 0; r < MAX_RODADAS_MAO; r++)
        for (int j = 0; j < p->mao.rodadas[r].qtd; j++) {
            Carta c = p->mao.rodadas[r].jogadas[j].carta;
            if (na_mesa(p, c) < 0 && voltando(p, c) < 0) por(inv, c, LUGAR_MONTE, -1, 0);
        }
}

float inventario_saida_fim_rodada(int k) {
    return ANIMA_FIM_RODADA_DESTAQUE + ANIMA_FIM_RODADA_INTERVALO * (float)k;
}

int inventario_fim_rodada_chegaram(const PartidaGui *p) {
    int n = 0;
    for (int k = 0; k < p->qtdRodadaVoltando; k++)
        if (p->tempoRodadaVoltando >= inventario_saida_fim_rodada(k) + ANIMA_FIM_RODADA_VOO) n++;
    return n;
}

/* Fim da rodada: a vencedora em destaque; depois uma a uma, de costas,
   para dentro do monte (por baixo da vira). Na mesa, ficam no lugar em
   que pousaram (indice em naMesa enquanto ela ainda nao foi limpa). */
static void rodada_voltando(const PartidaGui *p, Inventario *inv) {
    for (int k = 0; k < p->qtdRodadaVoltando; k++) {
        const CartaNaMesa *c = &p->rodadaVoltando[k];
        float u = (p->tempoRodadaVoltando - inventario_saida_fim_rodada(k)) / ANIMA_FIM_RODADA_VOO;
        por_no_caminho(inv, c->carta, u, LUGAR_MESA, LUGAR_MONTE, c->assento, na_mesa(p, c->carta),
                       TRAJETO_FIM_RODADA, k);
    }
}

/* As maos: no leque, ou na mao (fora do leque) se for o dono dela. */
static void maos(const PartidaGui *p, Inventario *inv) {
    int dono = inventario_dono_da_mao(p);
    for (int s = 0; s < 4; s++)
        for (int i = 0; i < p->mesa.jogadores[s].qtdCartas; i++)
            por(inv, p->mesa.jogadores[s].mao[i], s == dono ? LUGAR_MAO : LUGAR_LEQUE, s, i);
}

static void distribuindo(const PartidaGui *p, Inventario *inv) {
    float t = p->tempoNoEstado;
    unsigned semente = inventario_semente(p);
    int abre = inventario_quem_abriu(p);
    baralho_no_monte(p, inv);
    /* A k-esima vai para o assento (abre + k) % 4, na posicao k / 4. */
    for (int k = 0; k < CARTAS_DADAS; k++) {
        int s = (abre + k) % 4, i = k / 4;
        float u = (t - inventario_saida_distribuicao(semente, k)) / ANIMA_DIST_VOO;
        por_no_caminho(inv, p->mesa.jogadores[s].mao[i], u, LUGAR_MONTE, LUGAR_LEQUE, s, i, TRAJETO_DISTRIBUIR, k);
    }
    por_no_caminho(inv, p->mesa.vira, (t - ANIMA_DIST_VIRA_INICIO) / ANIMA_DIST_VIRA, LUGAR_MONTE, LUGAR_VIRA, -1, 0,
                   TRAJETO_VIRA_SAI, 0);
    /* Jogadas na mesa: nenhuma (a mao e nova; comecar_mao limpa naMesa).
       Se sobrasse alguma da mao anterior, ela estaria tambem no baralho
       novo, e a conferencia acusaria a carta em dois lugares. */
    for (int i = 0; i < p->qtdNaMesa; i++) por(inv, p->naMesa[i].carta, LUGAR_MESA, p->naMesa[i].assento, i);
}

static void recolhendo(const PartidaGui *p, Inventario *inv) {
    float t = p->tempoNoEstado;
    int k = 0, abre = inventario_quem_abriu(p);
    baralho_no_monte(p, inv);
    rodadas_no_monte(p, inv);
    /* primeiro as jogadas da mesa, depois os leques a partir de quem abriu,
       sempre a de cima */
    for (int i = 0; i < p->qtdNaMesa; i++, k++) {
        float u = (t - inventario_saida_recolher(k)) / ANIMA_RECOLHER_VOO;
        por_no_caminho(inv, p->naMesa[i].carta, u, LUGAR_MESA, LUGAR_MONTE, p->naMesa[i].assento, i,
                       TRAJETO_RECOLHER, k);
    }
    for (int j = 0; j < 4; j++) {
        int s = (abre + j) % 4;
        for (int i = p->mesa.jogadores[s].qtdCartas - 1; i >= 0; i--, k++) {
            float u = (t - inventario_saida_recolher(k)) / ANIMA_RECOLHER_VOO;
            por_no_caminho(inv, p->mesa.jogadores[s].mao[i], u, LUGAR_LEQUE, LUGAR_MONTE, s, i, TRAJETO_RECOLHER, k);
        }
    }
    por_no_caminho(inv, p->mesa.vira, (t - inventario_recolher_vira_inicio(p)) / ANIMA_RECOLHER_VIRA, LUGAR_VIRA, LUGAR_MONTE,
                   -1, 0, TRAJETO_VIRA_VOLTA, 0);
}

void inventario_montar(const PartidaGui *p, Inventario *inv) {
    inv->qtd = 0;
    if (p->estado == PARTIDA_INICIO_MAO) {
        /* Antes de dar as cartas (um quadro so, tela preta): o baralho
           inteiro no monte. */
        Baralho b;
        criaBaralho(&b);
        for (int i = 0; i < MAX_CARTAS; i++) por(inv, b.cartas[i], LUGAR_MONTE, -1, 0);
        return;
    }
    if (p->estado == PARTIDA_DISTRIBUINDO) { distribuindo(p, inv); return; }
    if (p->estado == PARTIDA_RECOLHENDO) { recolhendo(p, inv); return; }

    baralho_no_monte(p, inv);
    rodadas_no_monte(p, inv);
    rodada_voltando(p, inv);
    maos(p, inv);
    por(inv, p->mesa.vira, LUGAR_VIRA, -1, 0);
    for (int i = 0; i < p->qtdNaMesa; i++) {
        if (voltando(p, p->naMesa[i].carta) >= 0) continue;   /* ja contada, voltando */
        /* a ultima jogada ainda esta no ar */
        if (p->estado == PARTIDA_CARTA_VOANDO && i == p->qtdNaMesa - 1)
            por_no_caminho(inv, p->naMesa[i].carta, p->tempoNoEstado / PARTIDA_TEMPO_VOO + 1e-6f, LUGAR_MESA,
                           LUGAR_MESA, p->naMesa[i].assento, i, TRAJETO_VOO, 0);
        else
            por(inv, p->naMesa[i].carta, LUGAR_MESA, p->naMesa[i].assento, i);
    }
}

/* ----------------------------------------------------------- conferir */

int inventario_contar(const Inventario *inv, Lugar lugar, int assento) {
    int n = 0;
    for (int i = 0; i < inv->qtd; i++)
        if (inv->cartas[i].lugar == lugar && (assento < 0 || inv->cartas[i].assento == assento)) n++;
    return n;
}

static const char *NOME_LUGAR[LUGARES] = { "monte", "leque", "mao", "mesa", "vira", "movendo" };

int inventario_conferir(const Inventario *inv, char *erro, int tamanho) {
    int onde[NUM_NAIPES][NUM_VALORES];
    for (int n = 0; n < NUM_NAIPES; n++)
        for (int v = 0; v < NUM_VALORES; v++) onde[n][v] = -1;
    for (int i = 0; i < inv->qtd; i++) {
        Carta c = inv->cartas[i].carta;
        if ((int)c.naipe < 0 || c.naipe >= NUM_NAIPES || (int)c.valor < 0 || c.valor >= NUM_VALORES) {
            snprintf(erro, (size_t)tamanho, "carta invalida (%d, %d) em %s", (int)c.naipe, (int)c.valor,
                     NOME_LUGAR[inv->cartas[i].lugar]);
            return 0;
        }
        if (onde[c.naipe][c.valor] >= 0) {
            snprintf(erro, (size_t)tamanho, "carta %s%s em dois lugares: %s e %s", valor_texto(c.valor),
                     naipe_texto(c.naipe), NOME_LUGAR[onde[c.naipe][c.valor]], NOME_LUGAR[inv->cartas[i].lugar]);
            return 0;
        }
        onde[c.naipe][c.valor] = (int)inv->cartas[i].lugar;
    }
    if (inv->qtd != INVENTARIO_CARTAS) {
        snprintf(erro, (size_t)tamanho, "%d cartas em vez de 40 (monte %d, leques %d, mao %d, mesa %d, vira %d, "
                 "movendo %d)", inv->qtd, inventario_contar(inv, LUGAR_MONTE, -1),
                 inventario_contar(inv, LUGAR_LEQUE, -1), inventario_contar(inv, LUGAR_MAO, -1),
                 inventario_contar(inv, LUGAR_MESA, -1), inventario_contar(inv, LUGAR_VIRA, -1),
                 inventario_contar(inv, LUGAR_MOVENDO, -1));
        return 0;
    }
    return 1;
}
