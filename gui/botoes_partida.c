#include "botoes_partida.h"
#include "historico.h"

void botoes_acesos(const Jogo *j, int aceso[BOTAO_QTD]) {
    const PartidaGui *p = j->partida;
    int vez, resposta, travaPassou, proximo = 0;
    for (int i = 0; i < BOTAO_QTD; i++) aceso[i] = 0;
    if (!p || j->tela != JOGO_PARTIDA || j->vendoVar || j->perguntandoSair) return;
    vez = (p->estado == PARTIDA_VEZ_DO_JOGADOR);
    resposta = (p->estado == PARTIDA_RESPOSTA);
    travaPassou = p->tempoNoEstado >= partida_trava(p);
    if (!(vez || resposta) || !travaPassou) return;
    /* o modulo decide se ainda da para pedir (numa copia da Mao) */
    aceso[BOTAO_PEDIR] = vez && partida_pode_pedir(p, &proximo);
    aceso[BOTAO_AUMENTAR] = resposta && partida_pode_pedir(p, &proximo);
    aceso[BOTAO_ACEITAR] = resposta;
    aceso[BOTAO_CORRER] = resposta;
    /* o VAR so mostra rodadas que ja terminaram: sem nenhuma, fica cinza */
    aceso[BOTAO_VAR] = p->historico && !verificarHistoricoVazio(p->historico);
}

int botoes_apertar(Jogo *j, BotaoPartida b) {
    int aceso[BOTAO_QTD];
    if (b <= BOTAO_NENHUM || b >= BOTAO_QTD) return 0;
    botoes_acesos(j, aceso);
    if (!aceso[b]) return 0;
    switch (b) {
    case BOTAO_PEDIR: return partida_pedir_truco(j->partida);
    case BOTAO_VAR: return jogo_abrir_var(j);
    case BOTAO_ACEITAR: return partida_responder(j->partida, RESPOSTA_ACEITAR);
    case BOTAO_AUMENTAR: return partida_responder(j->partida, RESPOSTA_AUMENTAR);
    case BOTAO_CORRER: return partida_responder(j->partida, RESPOSTA_CORRER);
    default: return 0;
    }
}
