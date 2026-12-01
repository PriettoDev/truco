#include "distribuicao.h"
#include "anima.h"
#include "layout_mesa.h"
#include "inventario.h"

#define CARTAS_NO_BARALHO 40
#define CARTAS_DADAS 12

/* Mesmo sorteio fixo do monte (cartas_mesa.c): de -1 a 1, sempre igual
   para a mesma mao, carta e canal. */
static float sorteio(unsigned semente, int carta, int canal) {
    unsigned h = semente * 2654435761u + (unsigned)(carta + 500) * 40503u + (unsigned)canal * 2246822519u;
    h ^= h >> 15; h *= 2246822519u; h ^= h >> 13; h *= 3266489917u; h ^= h >> 16;
    return (float)(h % 2001u) / 1000.0f - 1.0f;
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

void distribuicao_carta(const PartidaGui *p, int k, float u, CartaSolta *s) {
    int abre = inventario_quem_abriu(p), assento = (abre + k) % 4, indice = k / 4;
    unsigned semente = (unsigned)p->mesa.numeroDaRodada;
    Vector3 de, para;
    float gDe, gPara;
    float arco = ANIMA_DIST_ARCO * (1.0f + ANIMA_DIST_ARCO_VARIA * sorteio(semente, k, 1));
    /* Sai do topo do monte como ele estava (o baralho menos as que ja
       sairam) e para onde o leque vai ficar: o ponto final ja e o do leque
       desalinhado. */
    cartas_mesa_pose_monte(abre, semente, cartas_mesa_camadas_do_monte(CARTAS_NO_BARALHO - k), &de, &gDe);
    cartas_mesa_pose_leque(assento, indice, 3, semente, &para, &gPara);
    *s = no_caminho(de, gDe, para, gPara, u, arco);
    s->carta = p->mesa.jogadores[assento].mao[indice];   /* de costas: so a identidade (continuidade) */
}

/* A vira no ar: levanta (0 a 25%), vira mostrando a face e vai para o
   lugar dela (20 a 75%), desce e pousa (75 a 100%). */
void distribuicao_vira(const PartidaGui *p, float u, CartaSolta *v) {
    int abre = inventario_quem_abriu(p);
    float sobe = anima_suave(anima_trecho(u, 0.0f, 0.25f)), desce = anima_suave(anima_trecho(u, 0.75f, 0.25f));
    float anda = anima_entra_e_sai(anima_trecho(u, 0.2f, 0.55f));
    Vector3 de, para;
    float gDe, gPara;
    *v = (CartaSolta){ 0 };
    cartas_mesa_pose_monte(abre, (unsigned)p->mesa.numeroDaRodada,
                           cartas_mesa_camadas_do_monte(CARTAS_NO_BARALHO - CARTAS_DADAS), &de, &gDe);
    cartas_mesa_pose_vira(abre, cartas_mesa_camadas_do_monte(CARTAS_NO_BARALHO - CARTAS_DADAS - 1), &para, &gPara);
    v->centro = (Vector3){ anima_mistura(de.x, para.x, anda),
                           anima_mistura(de.y, para.y, anda) + ANIMA_DIST_ALTURA_VIRA * sobe * (1.0f - desce),
                           anima_mistura(de.z, para.z, anda) };
    v->graus = anima_mistura_angulo(gDe, gPara, anda);
    v->virada = 180.0f * anima_entra_e_sai(anima_trecho(u, 0.2f, 0.55f));
    v->escala = CARTA_PADRAO;
    v->carta = p->mesa.vira;
}
