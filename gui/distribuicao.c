#include "distribuicao.h"
#include "anima.h"
#include "layout_mesa.h"

#define CARTAS_NO_BARALHO 40

/* Ponto do caminho de uma carta entre duas poses: o centro anda freando no
   fim, sobe num arco e o giro vai pelo menor caminho. */
static CartaSolta no_caminho(Vector3 de, float grausDe, Vector3 para, float grausPara, float u, float arco) {
    CartaSolta s = { 0 };
    float k = anima_freia(u);
    s.centro = (Vector3){ anima_mistura(de.x, para.x, k), anima_mistura(de.y, para.y, k) + arco * sinf(PI * u),
                          anima_mistura(de.z, para.z, k) };
    s.graus = anima_mistura_angulo(grausDe, grausPara, k);
    s.escala = CARTA_PADRAO;
    return s;
}

void distribuicao_montar(const PartidaGui *p, float t, MesaTela *m, CartaSolta soltas[DIST_MAX_SOLTAS]) {
    int abre = p->mao.jogador_abre;
    int saiu = 0;   /* cartas que ja deixaram o monte (sem a vira) */

    for (int s = 0; s < 4; s++) m->qtdCartas[s] = 0;
    m->qtdSoltas = 0;
    m->lequeCheio = 1;
    m->temVira = (t >= DIST_VIRA_POUSA);

    /* As 12 cartas: a k-esima vai para o assento (abre + k) % 4, na posicao
       k / 4 do leque (3 voltas de 4, como na mesa de verdade). */
    for (int k = 0; k < 12; k++) {
        float inicio = DIST_PRIMEIRA + DIST_INTERVALO * k;
        int assento = (abre + k) % 4, indice = k / 4;
        if (t < inicio) continue;
        saiu++;
        if (t >= inicio + DIST_VOO) {
            m->qtdCartas[assento]++;
        } else if (m->qtdSoltas < DIST_MAX_SOLTAS) {
            Vector3 de, para;
            float gDe, gPara;
            /* sai do topo do monte de quando ela saiu */
            cartas_mesa_pose_monte(abre, m->semente, cartas_mesa_camadas_do_monte(CARTAS_NO_BARALHO - k), &de, &gDe);
            cartas_mesa_pose_leque(assento, indice, 3, &para, &gPara);
            soltas[m->qtdSoltas++] = no_caminho(de, gDe, para, gPara, (t - inicio) / DIST_VOO, DIST_ARCO);
        }
    }
    /* O monte: o baralho menos o que saiu; a vira e a carta de cima ate
       levantar. */
    m->qtdMonte = cartas_mesa_camadas_do_monte(CARTAS_NO_BARALHO - saiu - (t >= DIST_VIRA_INICIO ? 1 : 0));

    /* A vira no ar: sobe (0 a 30%), gira mostrando a face e vai para o lugar
       dela (20 a 80%), desce e pousa (80 a 100%). */
    if (t >= DIST_VIRA_INICIO && t < DIST_VIRA_POUSA && m->qtdSoltas < DIST_MAX_SOLTAS) {
        float u = (t - DIST_VIRA_INICIO) / DIST_VIRA_DURACAO;
        float sobe = anima_suave(anima_trecho(u, 0.0f, 0.3f)), desce = anima_suave(anima_trecho(u, 0.8f, 0.2f));
        float anda = anima_entra_e_sai(anima_trecho(u, 0.2f, 0.6f));
        Vector3 de, para;
        float gDe, gPara;
        CartaSolta v = { 0 };
        cartas_mesa_pose_monte(abre, m->semente, cartas_mesa_camadas_do_monte(CARTAS_NO_BARALHO - 12), &de, &gDe);
        cartas_mesa_pose_vira(abre, &para, &gPara);
        v.centro = (Vector3){ anima_mistura(de.x, para.x, anda),
                              anima_mistura(de.y, para.y, anda) + DIST_VIRA_ALTURA * sobe * (1.0f - desce),
                              anima_mistura(de.z, para.z, anda) };
        v.graus = anima_mistura_angulo(gDe, gPara, anda);
        v.virada = 180.0f * anima_entra_e_sai(anima_trecho(u, 0.2f, 0.55f));
        v.escala = anima_mistura(MONTE_ESCALA, VIRA_ESCALA, anda);
        v.carta = p->mesa.vira;
        soltas[m->qtdSoltas++] = v;
    }
    m->soltas = soltas;
}
