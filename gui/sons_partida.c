#include "sons_partida.h"
#include "inventario.h"
#include "anima.h"

/* Os trajetos em que uma carta que COMECA A ANDAR desliza: a distribuicao
   (e a vira saindo do monte), a carta jogada e a volta ao monte no fim de
   uma rodada. No recolhimento do fim da mao (dezenas de cartas a cada
   0,08 s) toca o som do recolher, uma vez, em vez de uma rajada. */
static int desliza(Trajeto t) {
    return t == TRAJETO_DISTRIBUIR || t == TRAJETO_VIRA_SAI || t == TRAJETO_VOO || t == TRAJETO_FIM_RODADA;
}

static int chave(Carta c) {
    return ((int)c.naipe * 16 + (int)c.valor) & 63;
}

void sons_partida_reiniciar(SonsPartida *s) {
    s->iniciado = 0;
    s->telaAntes = -1;
    s->estadoAntes = PARTIDA_INICIO_MAO;
    s->tempoAntes = 0.0f;
    s->mouseAntes = -1;
    s->mouseDesde = 1000.0f;   /* a primeira carta ja pode soar */
    s->muralAntes = 0;
}

int sons_partida_mouse(SonsPartida *s, int carta, float dt) {
    int toca = 0;
    s->mouseDesde += dt;
    if (carta >= 0 && carta != s->mouseAntes && s->mouseDesde >= ANIMA_SOM_MOUSE_INTERVALO) {
        toca = 1;
        s->mouseDesde = 0.0f;
    }
    s->mouseAntes = carta;
    return toca;
}

int sons_partida_musica_fim(SonsPartida *s, int telaFim, int vitoriaTocando) {
    /* depois de comecar, segue ate a tela de fim fechar */
    int toca = telaFim && (s->muralAntes || !vitoriaTocando);
    int mudou = toca - (s->muralAntes != 0);
    s->muralAntes = toca;
    return mudou;
}

float sons_partida_instante_sobe(void) {
    return ANIMA_MAO_INICIO_LEVANTAR + ANIMA_MAO_ARRASTA;
}

/* O instante t foi cruzado neste quadro (no mesmo estado) ou o estado
   acabou de comecar ja depois dele. */
static int cruzou(const SonsPartida *s, const PartidaGui *p, float t) {
    if (p->estado != s->estadoAntes) return p->tempoNoEstado >= t;
    return s->tempoAntes < t && p->tempoNoEstado >= t;
}

int sons_partida_quadro(SonsPartida *s, const Jogo *j, const PartidaGui *p, SomId saida[SONS_POR_QUADRO]) {
    int n = 0;
    Inventario inv;
    unsigned char lugar[64] = { 0 }, trajeto[64] = { 0 };

    if (j->tela == JOGO_FIM && s->telaAntes != JOGO_FIM) saida[n++] = SOM_VITORIA;
    s->telaAntes = j->tela;
    if (j->tela != JOGO_PARTIDA) {
        s->iniciado = 0;
        return n;
    }

    /* carta por carta: comecou a andar (num trajeto que desliza) ou pousou
       vinda do voo da jogada */
    inventario_montar(p, &inv);
    for (int k = 0; k < 64; k++) lugar[k] = LUGARES;
    for (int i = 0; i < inv.qtd; i++) {
        int c = chave(inv.cartas[i].carta);
        lugar[c] = (unsigned char)inv.cartas[i].lugar;
        trajeto[c] = (unsigned char)inv.cartas[i].trajeto;
    }
    if (s->iniciado) {
        for (int c = 0; c < 64 && n < SONS_POR_QUADRO; c++) {
            if (lugar[c] == LUGAR_MOVENDO && s->lugarAntes[c] != LUGAR_MOVENDO && desliza((Trajeto)trajeto[c]))
                saida[n++] = SOM_CARTA_DESLIZA;
            if (lugar[c] == LUGAR_MESA && s->lugarAntes[c] == LUGAR_MOVENDO && s->trajetoAntes[c] == TRAJETO_VOO &&
                n < SONS_POR_QUADRO)
                saida[n++] = SOM_CARTA_POUSA;
            /* a vira encosta no monte: o quadro em que ela deixa de andar */
            if (lugar[c] == LUGAR_VIRA && s->lugarAntes[c] == LUGAR_MOVENDO && s->trajetoAntes[c] == TRAJETO_VIRA_SAI &&
                n < SONS_POR_QUADRO)
                saida[n++] = SOM_VIRA_POUSA;
        }
        /* a mao sobe: na vez e na resposta, quando a primeira carta vira; so
           se quem esta na camera tem cartas (quem ja jogou todas responde ao
           truco sem mao para levantar) */
        if ((p->estado == PARTIDA_VEZ_DO_JOGADOR || p->estado == PARTIDA_RESPOSTA) && n < SONS_POR_QUADRO &&
            partida_mao_visivel(p) >= 0 && p->mesa.jogadores[partida_mao_visivel(p)].qtdCartas > 0 &&
            cruzou(s, p, sons_partida_instante_sobe()))
            saida[n++] = SOM_CARTA_SOBE;
        if (p->estado == PARTIDA_RECOLHENDO) {
            if (s->estadoAntes != PARTIDA_RECOLHENDO && n < SONS_POR_QUADRO) saida[n++] = SOM_RECOLHER;
            if (cruzou(s, p, inventario_recolher_embaralhar_inicio(p)) && n < SONS_POR_QUADRO) saida[n++] = SOM_EMBARALHAR;
        }
        /* o ponto: quando o "+N" aparece na placa do fim da mao (no empate
           ninguem pontua e nao ha "+N") */
        if (p->estado == PARTIDA_FIM_MAO && p->pontosDaMao > 0 &&
            (p->duplaVencedoraMao == 0 || p->duplaVencedoraMao == 1) && cruzou(s, p, ANIMA_FIM_MAO_MAIS0) &&
            n < SONS_POR_QUADRO)
            saida[n++] = SOM_PONTO;
        /* o grito: na BATIDA do letreiro (o fim da entrada) */
        if (p->estado == PARTIDA_ANUNCIO_PEDIDO && cruzou(s, p, ANIMA_GRITO_ENTRADA) && n < SONS_POR_QUADRO) {
            int v = p->mao.aposta.pedido;
            saida[n++] = v >= 12 ? SOM_DOZE : (v >= 6 ? SOM_SEIS : SOM_TRUCO);
        }
    }
    for (int c = 0; c < 64; c++) {
        s->lugarAntes[c] = lugar[c];
        s->trajetoAntes[c] = trajeto[c];
    }
    s->iniciado = 1;
    s->estadoAntes = p->estado;
    s->tempoAntes = p->tempoNoEstado;
    return n;
}
