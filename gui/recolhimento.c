#include "recolhimento.h"
#include "anima.h"
#include "layout_mesa.h"

#include "inventario.h"

#define CARTAS_NO_BARALHO 40

/* De onde a carta k sai: as jogadas da mesa (na ordem em que foram
   jogadas), depois os leques a partir de quem abriu, sempre a de cima. */
typedef struct {
    int jogada;            /* indice em naMesa, ou -1 (carta de leque) */
    int assento, indice;   /* leque: dono e posicao */
} Origem;

static int origens(const PartidaGui *p, Origem lista[16]) {
    int n = 0, abre = p->mao.jogador_abre;
    for (int i = 0; i < p->qtdNaMesa && n < 16; i++) lista[n++] = (Origem){ i, p->naMesa[i].assento, 0 };
    for (int k = 0; k < 4; k++) {
        int s = (abre + k) % 4;
        for (int i = p->mesa.jogadores[s].qtdCartas - 1; i >= 0 && n < 16; i--) lista[n++] = (Origem){ -1, s, i };
    }
    return n;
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
    Origem lista[16];
    CartaSolta de;
    Vector3 para;
    float gPara, anda;
    origens(p, lista);
    de = pose_de_origem(p, semente, lista[k]);
    /* chega no topo do monte do tamanho que ele tera com ela: o monte tem
       tudo menos as que voltam e a vira */
    cartas_mesa_pose_monte(p->mao.jogador_abre, semente,
                           cartas_mesa_camadas_do_monte(CARTAS_NO_BARALHO - 1 - origens(p, lista) + k + 1), &para,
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
    s->escala = CARTA_PADRAO;
    if (u >= 1.0f) {
        s->centro = para;
        s->graus = gPara;
        s->virada = 0.0f;
        s->escala = CARTA_PADRAO;
    }
}

void recolhimento_fim_rodada(const PartidaGui *p, int k, float u, int monteAntes, CartaSolta *s) {
    const CartaNaMesa *c = &p->rodadaVoltando[k];
    Vector3 de, para;
    float gDe, gPara, anda, vira;
    cartas_mesa_pose_jogada(c->assento, cartas_mesa_pouso_padrao(c->carta, c->assento), &de, &gDe);
    cartas_mesa_pose_monte(p->mao.jogador_abre, (unsigned)p->mesa.numeroDaRodada,
                           cartas_mesa_camadas_do_monte(monteAntes + k + 1), &para, &gPara);
    u = anima_prender(u);
    anda = anima_entra_e_sai(u);
    /* vira de costas no comeco, rente ao tampo (levanta so o bastante para
       girar), e o resto e deslizar */
    vira = anima_suave(anima_trecho(u, 0.0f, 0.45f));
    *s = (CartaSolta){ 0 };
    s->centro = (Vector3){ anima_mistura(de.x, para.x, anda),
                           anima_mistura(de.y, para.y, anda) + ANIMA_FIM_RODADA_ARCO * sinf(PI * vira),
                           anima_mistura(de.z, para.z, anda) };
    s->graus = anima_mistura_angulo(gDe, gPara, anda);
    s->virada = 180.0f * (1.0f - vira);
    s->escala = CARTA_PADRAO;
    s->carta = c->carta;
    s->porBaixoDaVira = 1;
    if (u >= 1.0f) { s->centro = para; s->graus = gPara; s->virada = 0.0f; }
}

int recolhimento_vira(const PartidaGui *p, float u, CartaSolta *v) {
    int abre = p->mao.jogador_abre, camadas = cartas_mesa_camadas_do_monte(CARTAS_NO_BARALHO);
    unsigned semente = (unsigned)p->mesa.numeroDaRodada;
    Vector3 de, para;
    float gDe, gPara, anda = anima_entra_e_sai(u);
    /* Sai de cima do monte (todas as outras ja voltaram) e entra na camada
       do meio: fica entre as duas metades. Levanta em arco e vira de costas. */
    cartas_mesa_pose_vira(abre, cartas_mesa_camadas_do_monte(CARTAS_NO_BARALHO - 1), &de, &gDe);
    cartas_mesa_pose_monte(abre, semente, CARTAS_MESA_MEIO_DO_MONTE(camadas) + 1, &para, &gPara);
    *v = (CartaSolta){ 0 };
    v->centro = (Vector3){ anima_mistura(de.x, para.x, anda),
                           anima_mistura(de.y, para.y, anda) + 0.05f * sinf(PI * anima_prender(u / 0.7f)),
                           anima_mistura(de.z, para.z, anda) };
    v->graus = anima_mistura_angulo(gDe, gPara, anda);
    v->virada = 180.0f * (1.0f - anima_entra_e_sai(anima_trecho(u, 0.0f, 0.55f)));
    v->escala = CARTA_PADRAO;
    v->carta = p->mesa.vira;
    return u > 0.6f;   /* ja rente ao monte: entre as metades */
}

/* Embaralhar: as metades vao para os lados e voltam. */
float recolhimento_abertura(float t) {
    if (t < ANIMA_EMBARALHAR_INICIO) return 0.0f;
    return sinf(PI * anima_prender((t - ANIMA_EMBARALHAR_INICIO) / ANIMA_EMBARALHAR));
}
