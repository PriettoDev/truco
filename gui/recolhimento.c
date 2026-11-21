#include "recolhimento.h"
#include "anima.h"
#include "layout_mesa.h"

#define CARTAS_NO_BARALHO 40
/* O monte da mao tem as 27 cartas que sobram de dar 12 e a vira
   (MONTE_CAMADAS camadas): o recolhimento parte dele. */
#define MONTE_DA_MAO 27

/* De onde a carta k sai: as jogadas da mesa (na ordem em que foram
   jogadas), depois os leques a partir de quem abriu, sempre a de cima. */
typedef struct {
    int jogada;            /* indice em naMesa, ou -1 (carta de leque) */
    int assento, indice;   /* leque: dono e posicao */
} Origem;

static int origens(const PartidaGui *p, Origem lista[13]) {
    int n = 0, abre = p->mao.jogador_abre;
    for (int i = 0; i < p->qtdNaMesa && n < 13; i++) lista[n++] = (Origem){ i, p->naMesa[i].assento, 0 };
    for (int k = 0; k < 4; k++) {
        int s = (abre + k) % 4;
        for (int i = p->mesa.jogadores[s].qtdCartas - 1; i >= 0 && n < 13; i--) lista[n++] = (Origem){ -1, s, i };
    }
    return n;
}

int recolhimento_quantas(const PartidaGui *p) {
    Origem lista[13];
    return origens(p, lista);
}

/* Quando a carta k sai: uma a cada ANIMA_RECOLHER_INTERVALO, encurtando se
   forem muitas, para a ultima sair ate ANIMA_RECOLHER_ULTIMA. */
static float saida(int k, int n) {
    float passo = ANIMA_RECOLHER_INTERVALO;
    if (n > 1 && passo * (n - 1) > ANIMA_RECOLHER_ULTIMA) passo = ANIMA_RECOLHER_ULTIMA / (n - 1);
    return passo * k;
}

/* Pose de partida: exatamente a carta como esta na mesa (jogada de face,
   virada 180; leque de costas). */
static CartaSolta pose_de_origem(const PartidaGui *p, unsigned semente, Origem o) {
    CartaSolta s = { 0 };
    s.escala = CARTA_PADRAO;
    if (o.jogada >= 0) {
        const CartaNaMesa *c = &p->naMesa[o.jogada];
        cartas_mesa_pose_jogada(c->assento, cartas_mesa_pouso_padrao(c->carta, c->assento), &s.centro, &s.graus);
        s.virada = 180.0f;
        s.carta = c->carta;
    } else {
        cartas_mesa_pose_leque(o.assento, o.indice, p->mesa.jogadores[o.assento].qtdCartas, semente, &s.centro,
                               &s.graus);
        s.carta = p->mesa.jogadores[o.assento].mao[o.indice];   /* nunca aparece: virada 0 */
    }
    return s;
}

void recolhimento_carta(const PartidaGui *p, unsigned semente, int k, float u, CartaSolta *s) {
    Origem lista[13];
    CartaSolta de;
    Vector3 para;
    float gPara, anda;
    origens(p, lista);
    de = pose_de_origem(p, semente, lista[k]);
    /* chega no topo do monte do tamanho que ele tera com ela */
    cartas_mesa_pose_monte(p->mao.jogador_abre, semente, cartas_mesa_camadas_do_monte(MONTE_DA_MAO + k + 1), &para,
                           &gPara);
    u = anima_prender(u);
    if (u <= 0.0f) { *s = de; return; }
    anda = anima_freia(u);
    *s = de;
    s->centro = (Vector3){ anima_mistura(de.centro.x, para.x, anda),
                           anima_mistura(de.centro.y, para.y, anda) + ANIMA_RECOLHER_ARCO * sinf(PI * u),
                           anima_mistura(de.centro.z, para.z, anda) };
    s->graus = anima_mistura_angulo(de.graus, gPara, anda);
    /* as jogadas viram de costas no ar */
    s->virada = de.virada * (1.0f - anima_suave(anima_trecho(u, 0.1f, 0.6f)));
    s->escala = anima_mistura(CARTA_PADRAO, MONTE_ESCALA, anda);
    if (u >= 1.0f) {
        s->centro = para;
        s->graus = gPara;
        s->virada = 0.0f;
        s->escala = MONTE_ESCALA;
    }
}

void recolhimento_montar(const PartidaGui *p, float t, MesaTela *m, CartaJogadaTela jogadas[],
                         CartaSolta soltas[RECOLHER_MAX_SOLTAS]) {
    Origem lista[13];
    int n = origens(p, lista), chegaram = 0, saiuDoLeque[4] = { 0, 0, 0, 0 }, saiuJogada[TOTAL_CARTAS] = { 0 };
    int abre = p->mao.jogador_abre;
    float monte;

    m->qtdSoltas = 0;
    m->soltaNoMonte = 0;
    m->monteAbertura = 0.0f;
    for (int k = 0; k < n; k++) {
        float u = (t - saida(k, n)) / ANIMA_RECOLHER_VOO;
        if (u <= 0.0f) continue;
        if (lista[k].jogada >= 0) saiuJogada[lista[k].jogada] = 1;
        else saiuDoLeque[lista[k].assento]++;
        if (u >= 1.0f) chegaram++;
        else if (m->qtdSoltas < RECOLHER_MAX_SOLTAS) recolhimento_carta(p, m->semente, k, u, &soltas[m->qtdSoltas++]);
    }
    /* Leques: nas posicoes de quando a mao acabou, sem as que ja sairam. */
    for (int s = 0; s < 4; s++) {
        m->lequeTotal[s] = p->mesa.jogadores[s].qtdCartas;
        m->qtdCartas[s] = p->mesa.jogadores[s].qtdCartas - saiuDoLeque[s];
    }
    /* Jogadas que ainda estao na mesa, sem realce (a mao acabou). */
    m->qtdJogadas = 0;
    for (int i = 0; i < p->qtdNaMesa; i++) {
        CartaJogadaTela j;
        if (saiuJogada[i]) continue;
        j.carta = p->naMesa[i].carta;
        j.assento = p->naMesa[i].assento;
        j.pouso = cartas_mesa_pouso_padrao(j.carta, j.assento);
        j.realce = REALCE_NENHUM;
        j.desdePouso = -1.0f;
        jogadas[m->qtdJogadas++] = j;
    }
    m->jogadas = jogadas;
    monte = (float)(MONTE_DA_MAO + chegaram);

    /* A vira: levanta (arco), vira de costas e entra no meio do monte. */
    m->temVira = (t < ANIMA_RECOLHER_VIRA_INICIO);
    if (t >= ANIMA_RECOLHER_VIRA_INICIO) {
        float u = (t - ANIMA_RECOLHER_VIRA_INICIO) / ANIMA_RECOLHER_VIRA;
        if (u < 1.0f && m->qtdSoltas < RECOLHER_MAX_SOLTAS) {
            int camadas = cartas_mesa_camadas_do_monte((int)monte + 1);
            CartaSolta v = { 0 };
            Vector3 de, para;
            float gDe, gPara, anda = anima_entra_e_sai(u);
            cartas_mesa_pose_vira(abre, &de, &gDe);
            /* a camada do meio do monte: a vira fica entre as duas metades */
            cartas_mesa_pose_monte(abre, m->semente, CARTAS_MESA_MEIO_DO_MONTE(camadas) + 1, &para, &gPara);
            v.centro = (Vector3){ anima_mistura(de.x, para.x, anda),
                                  anima_mistura(de.y, para.y, anda) + 0.05f * sinf(PI * anima_prender(u / 0.7f)),
                                  anima_mistura(de.z, para.z, anda) };
            v.graus = anima_mistura_angulo(gDe, gPara, anda);
            v.virada = 180.0f * (1.0f - anima_entra_e_sai(anima_trecho(u, 0.0f, 0.55f)));
            v.escala = anima_mistura(VIRA_ESCALA, MONTE_ESCALA, anda);
            v.carta = p->mesa.vira;
            soltas[m->qtdSoltas++] = v;
            if (u > 0.6f) m->soltaNoMonte = m->qtdSoltas;   /* ja rente ao monte: entre as metades */
        } else {
            monte += 1.0f;   /* a vira entrou */
        }
    }
    /* Embaralhar: as metades vao para os lados e voltam; o monte chega ao
       baralho inteiro (a distribuicao seguinte comeca dali). */
    if (t >= ANIMA_EMBARALHAR_INICIO) {
        float u = anima_prender((t - ANIMA_EMBARALHAR_INICIO) / ANIMA_EMBARALHAR);
        m->monteAbertura = sinf(PI * u);
        monte = anima_mistura(monte, (float)CARTAS_NO_BARALHO, anima_suave(u));
    }
    m->qtdMonte = cartas_mesa_camadas_do_monte((int)(monte + 0.5f));
    m->soltas = soltas;
}
