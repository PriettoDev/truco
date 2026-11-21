#include "distribuicao.h"
#include "anima.h"
#include "layout_mesa.h"

#define CARTAS_NO_BARALHO 40
#define CARTAS_DADAS 12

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
   hora marcada). */
static void horarios(unsigned semente, float saida[CARTAS_DADAS]) {
    for (int k = 0; k < CARTAS_DADAS; k++) {
        float t = ANIMA_DIST_PRIMEIRA + ANIMA_DIST_INTERVALO * k + ANIMA_DIST_INTERVALO_VARIA * sorteio(semente, k, 0);
        if (k > 0 && t < saida[k - 1] + 0.05f) t = saida[k - 1] + 0.05f;
        if (k >= ANIMA_DIST_NO_AR && t < saida[k - ANIMA_DIST_NO_AR] + ANIMA_DIST_VOO)
            t = saida[k - ANIMA_DIST_NO_AR] + ANIMA_DIST_VOO;
        saida[k] = t;
    }
    /* Se as esperas empurraram demais, encolhe tudo por igual. */
    if (saida[CARTAS_DADAS - 1] + ANIMA_DIST_VOO > ANIMA_DIST_ULTIMA_POUSA) {
        float k = (ANIMA_DIST_ULTIMA_POUSA - ANIMA_DIST_VOO) / saida[CARTAS_DADAS - 1];
        for (int i = 0; i < CARTAS_DADAS; i++) saida[i] *= k;
    }
}

/* Uma carta indo do monte ao leque: sai rapido e chega freando; levanta e
   faz o arco ate tocar o tampo no comeco do trecho final, e ai desliza os
   ultimos centimetros (a fracao do caminho que falta nessa hora) ate
   parar. O giro no plano vai pelo menor caminho ate o do leque. */
static CartaSolta no_caminho(Vector3 de, float grausDe, Vector3 para, float grausPara, float u, float arco) {
    CartaSolta s = { 0 };
    float toque = 1.0f - ANIMA_DIST_ESCORREGA;
    float anda = 1.0f - (1.0f - u) * (1.0f - u);   /* chega freando: sobra ~5% no toque */
    float noAr = anima_prender(u / toque);
    s.centro = (Vector3){ anima_mistura(de.x, para.x, anda),
                          anima_mistura(de.y, para.y, anima_suave(noAr)) + arco * sinf(PI * noAr),
                          anima_mistura(de.z, para.z, anda) };
    s.graus = anima_mistura_angulo(grausDe, grausPara, anima_suave(anima_prender(u / (toque + 0.1f))));
    s.escala = CARTA_PADRAO;
    return s;
}

void distribuicao_montar(const PartidaGui *p, float t, MesaTela *m, CartaSolta soltas[DIST_MAX_SOLTAS]) {
    int abre = p->mao.jogador_abre;
    int saiu = 0;   /* cartas que ja deixaram o monte (sem a vira) */
    float inicio[CARTAS_DADAS];

    horarios(m->semente, inicio);
    for (int s = 0; s < 4; s++) m->qtdCartas[s] = 0;
    m->qtdSoltas = 0;
    for (int s = 0; s < 4; s++) m->lequeTotal[s] = 3;   /* o leque cresce sem pular */
    m->temVira = (t >= ANIMA_DIST_VIRA_POUSA);

    /* A k-esima vai para o assento (abre + k) % 4, na posicao k / 4 do leque
       (3 voltas de 4, como na mesa de verdade). O ponto final ja e o do
       leque desalinhado: a carta para onde o leque vai ficar. */
    for (int k = 0; k < CARTAS_DADAS; k++) {
        int assento = (abre + k) % 4, indice = k / 4;
        if (t < inicio[k]) continue;
        saiu++;
        if (t >= inicio[k] + ANIMA_DIST_VOO) {
            m->qtdCartas[assento]++;
        } else if (m->qtdSoltas < DIST_MAX_SOLTAS) {
            Vector3 de, para;
            float gDe, gPara;
            float arco = ANIMA_DIST_ARCO * (1.0f + ANIMA_DIST_ARCO_VARIA * sorteio(m->semente, k, 1));
            cartas_mesa_pose_monte(abre, m->semente, cartas_mesa_camadas_do_monte(CARTAS_NO_BARALHO - k), &de, &gDe);
            cartas_mesa_pose_leque(assento, indice, 3, m->semente, &para, &gPara);
            soltas[m->qtdSoltas++] = no_caminho(de, gDe, para, gPara, (t - inicio[k]) / ANIMA_DIST_VOO, arco);
        }
    }
    /* O monte: o baralho menos o que saiu; a vira e a carta de cima ate
       levantar. */
    m->qtdMonte = cartas_mesa_camadas_do_monte(CARTAS_NO_BARALHO - saiu - (t >= ANIMA_DIST_VIRA_INICIO ? 1 : 0));

    /* A vira no ar: levanta (0 a 25%), vira mostrando a face e vai para o
       lugar dela (20 a 75%), desce e pousa (75 a 100%). */
    if (t >= ANIMA_DIST_VIRA_INICIO && t < ANIMA_DIST_VIRA_POUSA && m->qtdSoltas < DIST_MAX_SOLTAS) {
        float u = (t - ANIMA_DIST_VIRA_INICIO) / ANIMA_DIST_VIRA;
        float sobe = anima_suave(anima_trecho(u, 0.0f, 0.25f)), desce = anima_suave(anima_trecho(u, 0.75f, 0.25f));
        float anda = anima_entra_e_sai(anima_trecho(u, 0.2f, 0.55f));
        Vector3 de, para;
        float gDe, gPara;
        CartaSolta v = { 0 };
        cartas_mesa_pose_monte(abre, m->semente, cartas_mesa_camadas_do_monte(CARTAS_NO_BARALHO - CARTAS_DADAS),
                               &de, &gDe);
        cartas_mesa_pose_vira(abre, &para, &gPara);
        v.centro = (Vector3){ anima_mistura(de.x, para.x, anda),
                              anima_mistura(de.y, para.y, anda) + ANIMA_DIST_ALTURA_VIRA * sobe * (1.0f - desce),
                              anima_mistura(de.z, para.z, anda) };
        v.graus = anima_mistura_angulo(gDe, gPara, anda);
        v.virada = 180.0f * anima_entra_e_sai(anima_trecho(u, 0.2f, 0.55f));
        v.escala = anima_mistura(MONTE_ESCALA, VIRA_ESCALA, anda);
        v.carta = p->mesa.vira;
        soltas[m->qtdSoltas++] = v;
    }
    m->soltas = soltas;
}
