#include "recolhimento.h"
#include "anima.h"
#include "layout_mesa.h"
#include "raymath.h"   /* Vector3Normalize */

#include "inventario.h"

#define CARTAS_NO_BARALHO 40

/* Sorteio fixo de -1 a 1 pela mao e pela carta (o mesmo caminho se a mao
   se repete; cartas diferentes, caminhos diferentes). */
static float sorteio(unsigned semente, int carta, int canal) {
    unsigned h = semente * 2654435761u + (unsigned)(carta + 700) * 40503u + (unsigned)canal * 2246822519u;
    h ^= h >> 15; h *= 2246822519u; h ^= h >> 13; h *= 3266489917u; h ^= h >> 16;
    return (float)(h % 2001u) / 1000.0f - 1.0f;
}

/* De onde a carta k sai: as jogadas da mesa (na ordem em que foram
   jogadas), depois os leques a partir de quem abriu, sempre a de cima. */
typedef struct {
    int jogada;            /* indice em naMesa, ou -1 (carta de leque) */
    int assento, indice;   /* leque: dono e posicao */
} Origem;

static int origens(const PartidaGui *p, Origem lista[16]) {
    int n = 0, abre = inventario_quem_abriu(p);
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
    Vector3 para, lado;
    float gPara, anda, arco, desvio;
    origens(p, lista);
    de = pose_de_origem(p, semente, lista[k]);
    /* chega no topo do monte do tamanho que ele tera com ela (o monte tem
       tudo menos as que voltam e a vira), por baixo da vira */
    cartas_mesa_pose_monte(inventario_quem_abriu(p), semente,
                           cartas_mesa_camadas_do_monte(CARTAS_NO_BARALHO - 1 - origens(p, lista) + k + 1), &para,
                           &gPara);
    u = anima_prender(u);
    if (u <= 0.0f) { *s = de; return; }
    anda = anima_freia(u);
    /* Variacao sorteada pela mao: a altura do arco e para que lado o
       caminho abre (no plano do tampo, de lado em relacao ao caminho). */
    arco = ANIMA_RECOLHER_ARCO * (1.0f + ANIMA_RECOLHER_ARCO_VARIA * sorteio(semente, k, 0));
    desvio = ANIMA_RECOLHER_DESVIO * sorteio(semente, k, 1) * sinf(PI * u);
    lado = Vector3Normalize((Vector3){ -(para.z - de.centro.z), 0.0f, para.x - de.centro.x });
    *s = de;
    s->centro = (Vector3){ anima_mistura(de.centro.x, para.x, anda) + lado.x * desvio,
                           anima_mistura(de.centro.y, para.y, anda) + arco * sinf(PI * u),
                           anima_mistura(de.centro.z, para.z, anda) + lado.z * desvio };
    s->graus = anima_mistura_angulo(de.graus, gPara, anda);
    /* as jogadas viram de costas no ar */
    s->virada = de.virada * (1.0f - anima_suave(anima_trecho(u, 0.1f, 0.6f)));
    s->escala = CARTA_PADRAO;
    s->porBaixoDaVira = 1;
    s->viradaBaixa = 1;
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
    cartas_mesa_pose_monte(inventario_quem_abriu(p), inventario_semente(p),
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
    s->viradaBaixa = 1;
    if (u >= 1.0f) { s->centro = para; s->graus = gPara; s->virada = 0.0f; }
}

int recolhimento_vira(const PartidaGui *p, float u, CartaSolta *v) {
    int abre = inventario_quem_abriu(p), camadas = cartas_mesa_camadas_do_monte(CARTAS_NO_BARALHO);
    unsigned semente = inventario_semente(p);
    Vector3 de, para;
    float gDe, gPara, anda = anima_entra_e_sai(u);
    /* Por ultimo: sai de cima do monte (todas as outras ja voltaram),
       levanta em arco, vira de costas e entra na camada do meio (desenhada
       entre as duas metades). */
    cartas_mesa_pose_vira(abre, cartas_mesa_camadas_do_monte(CARTAS_NO_BARALHO - 1), &de, &gDe);
    cartas_mesa_pose_monte(abre, semente, CARTAS_MESA_MEIO_DO_MONTE(camadas) + 1, &para, &gPara);
    *v = (CartaSolta){ 0 };
    v->centro = (Vector3){ anima_mistura(de.x, para.x, anda),
                           anima_mistura(de.y, para.y, anda) + ANIMA_RECOLHER_VIRA_ARCO * sinf(PI * anima_prender(u / 0.7f)),
                           anima_mistura(de.z, para.z, anda) };
    v->graus = anima_mistura_angulo(gDe, gPara, anda);
    v->virada = 180.0f * (1.0f - anima_entra_e_sai(anima_trecho(u, 0.0f, 0.55f)));
    v->escala = CARTA_PADRAO;
    v->carta = p->mesa.vira;
    v->viradaBaixa = 1;
    return u > 0.6f;   /* ja rente ao monte: entre as metades */
}

float recolhimento_embaralhar(const PartidaGui *p) {
    float t = p->tempoNoEstado - inventario_recolher_embaralhar_inicio(p);
    return t < 0.0f ? -1.0f : t;
}
