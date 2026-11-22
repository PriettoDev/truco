#include "cena.h"
#include "distribuicao.h"
#include "recolhimento.h"

void cena_montar_mesa(const PartidaGui *p, const Inventario *inv, MesaTela *m, CartaJogadaTela jogadas[TOTAL_CARTAS],
                      CartaSolta soltas[CENA_MAX_SOLTAS]) {
    unsigned semente = inventario_semente(p);   /* numero da MAO (nome enganoso), a da mesa */
    *m = (MesaTela){ 0 };
    m->abre = inventario_quem_abriu(p);
    m->semente = semente;
    m->vira = p->mesa.vira;
    /* O leque de quem tem a mao no ar (ou no caminho) nao fica na mesa:
       sao as mesmas cartas, desenhadas por desenhar_mao (LUGAR_MAO). */
    m->visto = inventario_dono_da_mao(p);
    for (int s = 0; s < 4; s++) {
        m->qtdCartas[s] = inventario_contar(inv, LUGAR_LEQUE, s);
        /* O leque fica nas posicoes da mao inteira: na distribuicao ele
           cresce e no recolhimento esvazia sem as outras pularem. */
        m->lequeTotal[s] = (p->estado == PARTIDA_DISTRIBUINDO) ? 3 : p->mesa.jogadores[s].qtdCartas;
    }
    m->cartasMonte = inventario_contar(inv, LUGAR_MONTE, -1);
    m->qtdMonte = cartas_mesa_camadas_do_monte(m->cartasMonte);
    m->temVira = inventario_contar(inv, LUGAR_VIRA, -1) > 0;
    m->jogadas = jogadas;
    m->soltas = soltas;
    for (int i = 0; i < inv->qtd; i++) {
        const CartaNoLugar *c = &inv->cartas[i];
        if (c->lugar == LUGAR_MESA && m->qtdJogadas < TOTAL_CARTAS) {
            CartaJogadaTela *j = &jogadas[m->qtdJogadas++];
            j->carta = c->carta;
            j->assento = c->assento;
            j->pouso = cartas_mesa_pouso_padrao(c->carta, c->assento);
            j->realce = REALCE_NENHUM;
            j->desdePouso = -1.0f;
            j->indice = c->indice;
        } else if (c->lugar == LUGAR_MOVENDO && c->trajeto != TRAJETO_VOO && m->qtdSoltas < CENA_MAX_SOLTAS) {
            /* (a carta em voo e desenhada por cima da mao: camada (e)) */
            CartaSolta *s = &soltas[m->qtdSoltas++];
            switch (c->trajeto) {
            case TRAJETO_DISTRIBUIR: distribuicao_carta(p, c->ordem, c->u, s); break;
            case TRAJETO_VIRA_SAI: distribuicao_vira(p, c->u, s); break;
            case TRAJETO_FIM_RODADA:
                /* o monte antes das que ja chegaram desta rodada */
                recolhimento_fim_rodada(p, c->ordem, c->u, m->cartasMonte - inventario_fim_rodada_chegaram(p), s);
                break;
            case TRAJETO_RECOLHER: recolhimento_carta(p, semente, c->ordem, c->u, s); break;
            case TRAJETO_VIRA_VOLTA:
                if (recolhimento_vira(p, c->u, s)) m->soltaNoMonte = m->qtdSoltas;
                break;
            default: break;
            }
        }
    }
    m->embaralhar = (p->estado == PARTIDA_RECOLHENDO) ? recolhimento_embaralhar(p) : -1.0f;
    m->sementeNova = (unsigned)p->mesa.numeroDaRodada;   /* a mao seguinte (ja avancada no fim da mao) */
    m->abreNovo = (p->estado == PARTIDA_RECOLHENDO) ? partida_quem_abre_a_proxima(p) : m->abre;
}

int cena_cartas_desenhadas(const PartidaGui *p, const MesaTela *m) {
    int n = m->qtdJogadas + m->qtdSoltas + (m->temVira ? 1 : 0) + m->cartasMonte;
    for (int s = 0; s < 4; s++) n += (s == m->visto) ? p->mesa.jogadores[s].qtdCartas : m->qtdCartas[s];
    if (p->estado == PARTIDA_CARTA_VOANDO) n++;   /* a carta em voo */
    return n;
}
