#include <stdio.h>
#include <stddef.h>   /* NULL */
#include "estatisticas.h"

/* Quem levou a mao, a partir das rodadas dela no historico. Corrida: a
   dupla registrada na rodada interrompida (duplaVencedora 1/2). Senao, a
   regra do mao.c (mao_apurar_rodada) vista pelas rodadas: quem fez mais
   rodadas; empatados nisso, quem venceu a primeira que nao empatou; sem
   nenhuma, a mao empatou (-1). */
static int dupla_da_mao(const tp_no *ini, int numeroMao, int *valor) {
    int vitorias[2] = { 0, 0 }, primeira = -1, dupla = -1;
    *valor = 0;
    for (const tp_no *no = ini; no != NULL; no = avancarVar(no)) {
        const RegistroRodada *r = &no->info;
        if (r->numeroMao != numeroMao) continue;
        *valor = r->valorMao;   /* o da ultima rodada: o que a mao valeu */
        if (r->encerradaPorCorrida) return r->duplaVencedora - 1;   /* historico usa 1/2 */
        if (r->duplaVencedora == 1 || r->duplaVencedora == 2) {
            int d = r->duplaVencedora - 1;
            vitorias[d]++;
            if (primeira < 0) primeira = d;
        }
    }
    if (vitorias[0] != vitorias[1]) dupla = vitorias[0] > vitorias[1] ? 0 : 1;
    else dupla = primeira;
    return dupla;
}

void estatisticas_calcular(const tp_listad *historico, EstatisticasPartida *e) {
    const tp_no *ini = obterPrimeiraRodadaVar(historico);
    int ultimaMao = -1;
    *e = (EstatisticasPartida){ 0 };
    e->dupla = -1;
    for (const tp_no *no = ini; no != NULL; no = avancarVar(no)) {
        const RegistroRodada *r = &no->info;
        /* Os eventos de aposta da rodada, em ordem. Um pedido fica PENDENTE
           ate alguem responder: quem aceita, corre ou pede mais (o aumento
           e um pedido feito com outro pendente) respondeu a ele. O pedido
           nunca atravessa a rodada: a resposta vem antes da carta. */
        int pendente = 0;
        for (int k = 0; k < r->qtdEventos; k++) {
            const EventoAposta *ev = &r->eventos[k];
            int s = ev->indiceJogador, valido = s >= 0 && s < 4;
            int pedido = ev->tipo == VAR_PEDIU_TRUCO || ev->tipo == VAR_PEDIU_SEIS || ev->tipo == VAR_PEDIU_DOZE;
            if (pendente && valido) e->respondeu[s]++;
            if (ev->tipo == VAR_CORREU && valido) e->corridas[s]++;
            if (pedido) e->pedidos++;
            if (pedido && valido) e->pedidosTime[s % 2]++;
            pendente = pedido;
        }
        if (r->numeroMao != ultimaMao) {   /* cada mao uma vez */
            int valor, dupla = dupla_da_mao(no, r->numeroMao, &valor);
            ultimaMao = r->numeroMao;
            if (dupla == 0 || dupla == 1) {
                e->maosGanhas[dupla]++;
                if (valor > e->maiorMao[dupla]) e->maiorMao[dupla] = valor;
            }
            if (dupla >= 0 && valor > e->valor) {
                e->valor = valor;
                e->numeroMao = r->numeroMao;
                e->dupla = dupla;
            }
        }
    }
    /* o time e a soma dos seus dois jogadores (assentos s e s + 2) */
    for (int s = 0; s < 4; s++) {
        e->corridasTime[s % 2] += e->corridas[s];
        e->respondeuTime[s % 2] += e->respondeu[s];
    }
}

void estatisticas_texto_corridas(int corridas, char *saida, int tamanho) {
    snprintf(saida, (size_t)tamanho, "%d", corridas);
}
