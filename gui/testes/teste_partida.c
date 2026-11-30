/*
 * teste_partida.c - teste automatico de partida_gui.c, sem janela.
 *
 * Joga 200 partidas escolhendo cartas ao acaso (semente fixa, para o
 * resultado ser sempre o mesmo) e confere que:
 *  - toda partida termina com uma dupla em 12;
 *  - nenhuma funcao de src/ falhou;
 *  - nenhuma carta se repete entre as 12 distribuidas e a vira, e as
 *    jogadas mais as que sobraram sao exatamente as distribuidas;
 *  - quem abre a mao gira 0, 1, 2, 3; o vencedor abre a rodada seguinte e,
 *    no empate, abre quem abriu; a ordem e anti-horaria;
 *  - a mao so aparece na propria vez e as travas de clique funcionam (nas
 *    coberturas, a trava e o giro da camera: 1,0 s para 90 graus, 1,4 s
 *    para 180);
 *  - o destaque da apuracao segue a regra do rodada_apurar;
 *  - truco pedido e respondido ao acaso: os valores seguem a sequencia do
 *    aposta.c, a mesma dupla nunca pede duas vezes seguidas, o botao so
 *    fica ativo quando o modulo aceitaria, quem responde e o proximo depois
 *    de quem fez o ultimo pedido, a corrida da o valor confirmado a dupla
 *    que pediu, quem estava na vez volta a jogar depois do aceite, nenhum
 *    placar passa de 12 e cada pedido/resposta gera um evento;
 *  - ninguem ve a mao fora da propria vez ou da propria resposta;
 *  - a distribuicao dura 2,2 s, o clique nela nao confirma nada e o pulo
 *    leva a cobertura com a trava zerada.
 * Tambem roda casos montados de empate, de parceiros com cartas iguais e
 * de truco (aceito, corrido, seis corrido, doze aceito, passar de 12...).
 *
 * Rodar: make -C gui teste (sai com codigo 1 se algo falhar).
 */
#include <stdio.h>
#include <stdlib.h>
#include <math.h>   /* fabsf */
#include "partida_gui.h"
#include "inventario.h"
#include "jogo.h"
#include "estatisticas.h"
#include "botoes_partida.h"
#include "retrato_assento.h"   /* o retrato e da cadeira */
#include <string.h>

static int erros = 0;
#define CONFERE(cond, ...) do { if (!(cond)) { erros++; if (erros <= 20) { printf("ERRO: "); printf(__VA_ARGS__); printf("\n"); } } } while (0)

static int mesma(Carta a, Carta b) { return a.naipe == b.naipe && a.valor == b.valor; }

/* Estatisticas */
static int totMaos, totRodadas, totEmpates, totParceirosIguais, totMaosEmpatadas, totTravas;
static int totPedidos, totAceites, totAumentos, totCorridas, totDozes, totBotaoRecusado;
static int totPulos, totInteiras, totRecolhePulos, totRecolheInteiros, totAnuncios, totPulosAnuncio;
static int totFimMaoAdiantado, totFimMaoSozinho;

/* Sequencia de valores esperada: a do aposta.c hoje (1, 3, 6, 12). E de
   proposito uma tabela do teste, e nao uma chamada ao modulo: se o time
   mudar o aposta.c, o teste avisa, e esta tabela e atualizada junto. */
static int proximo_esperado(int valor) {
    if (valor == 1) return 3;
    if (valor == 3) return 6;
    if (valor == 6) return 12;
    return 0;
}
static int valor_da_sequencia(int v) { return v == 1 || v == 3 || v == 6 || v == 12; }

/* Modelo do teste para a mao atual: o que a negociacao deveria estar. */
static int valorT, pedidoT, ultimaDuplaT, voltaPara, corridaNaMao;
static unsigned contadorT;

static void conferir_evento(const PartidaGui *p, TipoEvento tipo, int assento, int valor, const char *oque) {
    contadorT++;
    CONFERE(p->contadorEventos == contadorT, "%s: contador %u, esperado %u", oque, p->contadorEventos, contadorT);
    CONFERE(p->ultimoEvento.tipo == tipo && p->ultimoEvento.assento == assento && p->ultimoEvento.valor == valor,
            "%s: evento %d/%d/%d, esperado %d/%d/%d", oque, (int)p->ultimoEvento.tipo, p->ultimoEvento.assento,
            p->ultimoEvento.valor, (int)tipo, assento, valor);
}

/* Avanca ate sair do estado de espera, passando tempo pequeno. */
/* Passa o tempo em fatias de no maximo 0,05 s e confere a privacidade em
   cada uma: uma face de mao so aparece com a camera PARADA no assento do
   dono (nunca no giro, nunca de outro assento). */
static int totPrivacidade;
static void conferir_privacidade(const PartidaGui *p) {
    int v = partida_mao_visivel(p);
    if (v < 0) return;
    totPrivacidade++;
    CONFERE(partida_assento_da_camera(p) == v, "face da mao de %d com a camera em %d (estado %d, t %.2f)", v,
            partida_assento_da_camera(p), (int)p->estado, p->tempoNoEstado);
}
/* REGRA GERAL das 40 cartas (inventario.h): em toda fatia de tempo, cada
   carta esta em exatamente um lugar e a soma e 40. So nas 200 partidas
   naturais (os casos montados trocam cartas na mao de proposito). */
static int conferirInventario, totInventario, errosInventario;
/* Erros por estado da partida, com o primeiro exemplo de cada (o
   relatorio mostra onde a regra quebra, nao so que quebrou). */
static int errosPorEstado[32];
static char exemploPorEstado[32][200];
/* Nenhuma carta aparece nem desaparece: de uma fatia para a seguinte, uma
   carta so muda de lugar passando pelo movimento (MOVENDO), a nao ser
   entre o leque e a mao (o levantar e o baixar sao desenhados pela mao) ou
   quando o jogador pulou uma animacao (ou comecou uma partida nova). */
static Lugar lugarAntes[NUM_NAIPES][NUM_VALORES];
static int temLugarAntes, totSaltos;
static void esquecer_lugares(void) { temLugarAntes = 0; }
static void conferir_continuidade(const PartidaGui *p, const Inventario *inv) {
    for (int i = 0; i < inv->qtd; i++) {
        Carta c = inv->cartas[i].carta;
        Lugar antes = lugarAntes[c.naipe][c.valor], agora = inv->cartas[i].lugar;
        int leque_mao = (antes == LUGAR_LEQUE || antes == LUGAR_MAO) && (agora == LUGAR_LEQUE || agora == LUGAR_MAO);
        if (temLugarAntes && antes != agora && antes != LUGAR_MOVENDO && agora != LUGAR_MOVENDO && !leque_mao) {
            totSaltos++;
            CONFERE(0, "a carta %s%s pulou de lugar %d para %d sem movimento (estado %d, t %.2f)",
                    valor_texto(c.valor), naipe_texto(c.naipe), (int)antes, (int)agora, (int)p->estado,
                    p->tempoNoEstado);
        }
        lugarAntes[c.naipe][c.valor] = agora;
    }
    temLugarAntes = 1;
}
static void conferir_inventario(const PartidaGui *p) {
    static Inventario inv;
    char erro[160];
    if (!conferirInventario) return;
    totInventario++;
    inventario_montar(p, &inv);
    if (!inventario_conferir(&inv, erro, (int)sizeof erro)) {
        errosInventario++;
        if ((int)p->estado < 32) {
            if (errosPorEstado[p->estado]++ == 0)
                snprintf(exemploPorEstado[p->estado], sizeof exemploPorEstado[0], "%s (t %.2f)", erro,
                         p->tempoNoEstado);
        }
        if (errosInventario <= 3) CONFERE(0, "40 cartas: %s (estado %d, t %.2f, mao %d)", erro, (int)p->estado, p->tempoNoEstado,
                p->mesa.numeroDaRodada);
        esquecer_lugares();
    } else {
        conferir_continuidade(p, &inv);
    }
}
static void esperar(PartidaGui *p, float t) {
    EstadoPartida antes = p->estado;
    while (t > 1e-6f) {
        float passo = t > 0.05f ? 0.05f : t;
        partida_atualizar(p, passo);
        conferir_privacidade(p);
        conferir_inventario(p);
        t -= passo;
        /* Como num passo so: o tempo que sobra quando o estado muda nao
           entra no estado novo (o jogo tambem comeca cada estado do zero). */
        if (p->estado != antes) break;
    }
}

/* Ate a trava do estado atual passar (a mao terminou de subir, o giro
   acabou...). */
static void passar_trava(PartidaGui *p) {
    float falta = partida_trava(p) - p->tempoNoEstado + 0.01f;
    esperar(p, falta > 0.0f ? falta : 0.0f);
}

/* Depois de jogar a carta: o voo inteiro e a pausa do pouso. */
static void voar_e_pousar(PartidaGui *p) {
    esperar(p, PARTIDA_TEMPO_VOO + 0.01f);
    esperar(p, PARTIDA_TEMPO_POUSO + 0.01f);
}

/* Confere as regras de travamento e privacidade no estado atual. */
static void conferir_estado(PartidaGui *p) {
    EstadoPartida e = p->estado;
    int visivel = partida_mao_visivel(p);
    if (e == PARTIDA_VEZ_DO_JOGADOR || e == PARTIDA_CARTA_VOANDO || e == PARTIDA_POUSO)
        CONFERE(visivel == p->assentoDaVez, "mao deveria aparecer no estado %d", (int)e);
    else if (e == PARTIDA_RESPOSTA)
        CONFERE(visivel == p->assentoResponde, "na resposta so quem responde ve a mao (visivel %d)", visivel);
    else
        CONFERE(visivel == -1 || (visivel == p->maoBaixando && p->tempoNoEstado < p->maoBaixaFim),
                "mao visivel no estado %d fora da mao baixando", (int)e);
    conferir_privacidade(p);
    /* Em INICIO_MAO a Mao ainda nao foi iniciada (zerada na partida nova). */
    if (e != PARTIDA_INICIO_MAO)
        CONFERE(valor_da_sequencia(p->mao.aposta.valor), "valor %d fora da sequencia", p->mao.aposta.valor);
    CONFERE(p->mao.aposta.pedido == 0 || valor_da_sequencia(p->mao.aposta.pedido),
            "pedido %d fora da sequencia", p->mao.aposta.pedido);
    CONFERE(partida_pontos(p, 0) <= 12 && partida_pontos(p, 1) <= 12, "placar passou de 12: %d x %d",
            partida_pontos(p, 0), partida_pontos(p, 1));
    if (e == PARTIDA_CARTA_VOANDO || e == PARTIDA_POUSO || e == PARTIDA_APURANDO || e == PARTIDA_ANUNCIO_PEDIDO ||
        e == PARTIDA_DISTRIBUINDO || e == PARTIDA_RECOLHENDO) {
        int antes = p->estado;
        CONFERE(partida_confirmar(p) == 0 && (int)p->estado == antes, "clique aceito no estado %d", antes);
        totTravas++;
    }
}

/* Camera antes da tela atual (atualizada a cada passo do laco). */
static int vistoAntes;
static int totGiros90, totGiros180, totAtrasos;
/* Depois de um aceite, a cobertura espera a mao de quem respondeu baixar
   antes de girar: quanto, e de quem (-1 = nao veio de uma resposta). */
static float atrasoEsperado;

/* Na cobertura, a trava e o giro da camera: 1,0 s para 90 graus, 1,4 s
   para 180, 0,3 s sem giro. Antes dela o clique e ignorado; depois, vale. */
static void conferir_trava_do_giro(PartidaGui *p, const char *oque) {
    int passos = ((partida_assento_visto(p) - vistoAntes) % 4 + 4) % 4;
    float giro = passos == 0 ? 0.0f : (passos == 2 ? PARTIDA_TEMPO_GIRO_180 : PARTIDA_TEMPO_GIRO_90);
    float esperada = atrasoEsperado + giro < PARTIDA_TEMPO_TRAVA ? PARTIDA_TEMPO_TRAVA : atrasoEsperado + giro;
    CONFERE(p->atrasoGiro == atrasoEsperado, "%s: o giro espera %.2f s, esperado %.2f", oque, p->atrasoGiro,
            atrasoEsperado);
    if (atrasoEsperado > 0.0f) totAtrasos++;
    atrasoEsperado = 0.0f;
    if (passos == 2) totGiros180++;
    else if (passos != 0) totGiros90++;
    CONFERE(fabsf(partida_trava(p) - esperada) < 1e-5f, "%s: trava %.2f, esperada %.2f (camera de %d para %d)", oque,
            partida_trava(p), esperada, vistoAntes, partida_assento_visto(p));
    esperar(p, esperada - 0.05f);
    CONFERE(partida_confirmar(p) == 0, "%s aceitou clique antes do fim do giro", oque);
    esperar(p, 0.06f);
}

/* Confere o destaque logo que a apuracao comeca. */
static void conferir_apuracao(PartidaGui *p) {
    const Rodada *r = &p->mao.rodadas[p->mao.rodada_atual - 1];
    Valor m = p->mao.manilha;
    totRodadas++;
    CONFERE(p->resultadoRodada == r->dupla_vencedora, "resultado diferente do modulo");
    /* parceiros com cartas iguais (mesma forca) nesta rodada */
    for (int i = 0; i < 4; i++)
        for (int j = i + 1; j < 4; j++)
            if (r->jogadas[i].dupla == r->jogadas[j].dupla &&
                carta_comparar(r->jogadas[i].carta, r->jogadas[j].carta, m) == 0) totParceirosIguais++;

    if (r->dupla_vencedora == EMPATE) {
        totEmpates++;
        CONFERE(p->destaque[0] >= 0 && p->destaque[1] >= 0, "empate sem dois destaques");
        if (p->destaque[0] >= 0 && p->destaque[1] >= 0) {
            CartaNaMesa a = p->naMesa[p->destaque[0]], b = p->naMesa[p->destaque[1]];
            CONFERE(a.assento % 2 == 0 && b.assento % 2 == 1, "destaques do empate nao sao um de cada dupla");
            CONFERE(carta_comparar(a.carta, b.carta, m) == 0, "destaques do empate com forcas diferentes");
            for (int i = 0; i < p->qtdNaMesa; i++)
                CONFERE(carta_forca(p->naMesa[i].carta, m) <= carta_forca(a.carta, m), "carta mais forte que o destaque do empate");
        }
    } else {
        CONFERE(p->destaque[0] >= 0 && p->destaque[1] == -1, "vitoria com destaque errado");
        if (p->destaque[0] >= 0) {
            CartaNaMesa v = p->naMesa[p->destaque[0]];
            CONFERE(v.assento == r->jogador_vencedor, "destaque nao e do jogador vencedor");
            CONFERE(v.assento % 2 == r->dupla_vencedora, "destaque de outra dupla");
            for (int i = 0; i < p->qtdNaMesa; i++)
                if (p->naMesa[i].assento % 2 != v.assento % 2)
                    CONFERE(carta_comparar(v.carta, p->naMesa[i].carta, m) > 0, "vencedora nao vence o adversario");
        }
    }
}

/* ------------------------------------------------ o historico (VAR) */

/* O que o TESTE viu acontecer, por conta propria, para comparar com o que a
   partida registrou no historico: cada carta jogada e cada evento de aposta
   com a mao e a rodada em que aconteceu. */
typedef struct {
    int mao, rodada;
    int evento;          /* -1 = carta jogada; senao TipoEventoAposta */
    int assento;
    Carta carta;
} Lance;
static Lance lances[4096];
static EstatisticasPartida esperado;
static int totEstatisticas, totCorridasVistas;
static int qtdLances, totHistoricos, totLancesConferidos, totSemTruco, totOrdens;

static void anotar(int mao, int rodada, int evento, int assento, Carta carta) {
    if (qtdLances < (int)(sizeof lances / sizeof lances[0]))
        lances[qtdLances++] = (Lance){ mao, rodada, evento, assento, carta };
}

static int jogar_anotando(PartidaGui *p, int pos) {
    int mao = p->mesa.numeroDaRodada, rodada = p->mao.rodada_atual + 1, assento = p->assentoDaVez;
    if (!partida_jogar_carta(p, pos)) return 0;
    anotar(mao, rodada, -1, assento, p->naMesa[p->qtdNaMesa - 1].carta);
    return 1;
}

static int tipo_do_valor(int pedido) {
    return pedido == 3 ? VAR_PEDIU_TRUCO : pedido == 6 ? VAR_PEDIU_SEIS : VAR_PEDIU_DOZE;
}

static int pedir_anotando(PartidaGui *p) {
    int mao = p->mesa.numeroDaRodada, rodada = p->mao.rodada_atual + 1, assento = p->assentoDaVez;
    Carta nada = { 0, 0 };
    if (!partida_pedir_truco(p)) return 0;
    esperado.pedidos++;
    esperado.pedidosTime[assento % 2]++;
    anotar(mao, rodada, tipo_do_valor(p->mao.aposta.pedido), assento, nada);
    return 1;
}

static int responder_anotando(PartidaGui *p, RespostaTruco r) {
    int mao = p->mesa.numeroDaRodada, rodada = p->mao.rodada_atual + 1, assento = p->assentoResponde;
    Carta nada = { 0, 0 };
    if (!partida_responder(p, r)) return 0;
    esperado.respondeu[assento]++;
    if (r == RESPOSTA_AUMENTAR) {   /* o aumento e um pedido novo */
        esperado.pedidos++;
        esperado.pedidosTime[assento % 2]++;
    }
    anotar(mao, rodada, r == RESPOSTA_ACEITAR ? VAR_ACEITOU : r == RESPOSTA_CORRER ? VAR_CORREU
                                                                     : tipo_do_valor(p->mao.aposta.pedido),
           assento, nada);
    return 1;
}

/* O historico tem exatamente as rodadas, jogadas e eventos que o teste viu,
   na mesma ordem, e a partida foi finalizada nele. */
static void conferir_historico(const PartidaGui *p, int numero) {
    int usados = 0, rodadas = 0;
    CONFERE(p->historico != NULL && p->historico->partidaEncerrada, "partida %d: historico nao finalizado", numero);
    if (p->historico == NULL) return;
    for (const tp_no *no = obterPrimeiraRodadaVar(p->historico); no != NULL; no = avancarVar(no)) {
        const RegistroRodada *r = &no->info;
        int j = 0, e = 0;
        rodadas++;
        for (int i = 0; i < qtdLances; i++) {
            const Lance *l = &lances[i];
            if (l->mao != r->numeroMao || l->rodada != r->numeroRodada) continue;
            usados++;
            if (l->evento < 0) {
                CONFERE(j < r->qtdJogadas && r->indicesJogadores[j] == l->assento && mesma(r->cartas[j], l->carta),
                        "partida %d, mao %d rodada %d: jogada %d diferente no historico", numero, l->mao, l->rodada, j);
                j++;
            } else {
                CONFERE(e < r->qtdEventos && (int)r->eventos[e].tipo == l->evento &&
                            r->eventos[e].indiceJogador == l->assento &&
                            r->eventos[e].dupla == l->assento % 2 + 1,
                        "partida %d, mao %d rodada %d: evento %d diferente no historico", numero, l->mao, l->rodada, e);
                e++;
            }
        }
        CONFERE(j == r->qtdJogadas && e == r->qtdEventos, "partida %d, mao %d rodada %d: historico com %d jogadas e "
                "%d eventos, o teste viu %d e %d", numero, r->numeroMao, r->numeroRodada, r->qtdJogadas, r->qtdEventos,
                j, e);
    }
    CONFERE(usados == qtdLances, "partida %d: %d lances fora do historico", numero, qtdLances - usados);
    CONFERE(rodadas == p->historico->tamanho, "partida %d: tamanho do historico errado", numero);
    totHistoricos++;
    totLancesConferidos += usados;
}

/* Uma partida inteira com cartas ao acaso. Devolve 1 se terminou. */
static int jogar_partida(PartidaGui *p, int numero) {
    Carta dadas[13];       /* 12 distribuidas + vira */
    Carta jogadas[12];
    int qtdJogadas = 0, numMao = 0, abreEsperado = 0, abreRodada = -1;
    int passos = 0, maoContada = -1;

    partida_iniciar(p);
    esquecer_lugares();
    qtdLances = 0;
    esperado = (EstatisticasPartida){ 0 };
    esperado.dupla = -1;
    while (p->estado != PARTIDA_FIM_PARTIDA) {
        if (++passos > 100000) { CONFERE(0, "partida %d nao terminou", numero); return 0; }
        conferir_estado(p);
        if (p->estado != PARTIDA_COBERTURA && p->estado != PARTIDA_COBERTURA_RESPOSTA)
            vistoAntes = partida_assento_visto(p);

        if (p->estado == PARTIDA_DISTRIBUINDO && maoContada != p->mesa.numeroDaRodada) {
            /* acabou de distribuir: confere cartas repetidas e quem abre */
            maoContada = p->mesa.numeroDaRodada;
            numMao++;
            totMaos++;
            for (int s = 0; s < 4; s++) {
                CONFERE(p->mesa.jogadores[s].qtdCartas == 3, "jogador %d sem 3 cartas", s);
                for (int c = 0; c < 3; c++) dadas[s * 3 + c] = p->mesa.jogadores[s].mao[c];
            }
            dadas[12] = p->mesa.vira;
            for (int i = 0; i < 13; i++)
                for (int j = i + 1; j < 13; j++)
                    CONFERE(!mesma(dadas[i], dadas[j]), "carta repetida na mao %d da partida %d", numMao, numero);
            CONFERE(p->mao.jogador_abre == abreEsperado, "mao %d abriu com %d, esperado %d",
                    numMao, p->mao.jogador_abre, abreEsperado);
            CONFERE(p->estado == PARTIDA_DISTRIBUINDO, "mao nova sem distribuicao (estado %d)", (int)p->estado);
            CONFERE(p->mao.manilha == manilha_da_vira(p->mesa.vira), "manilha errada");
            abreRodada = abreEsperado;
            abreEsperado = (abreEsperado + 1) % 4;
            qtdJogadas = 0;
            valorT = 1; pedidoT = 0; ultimaDuplaT = -1; voltaPara = -1; corridaNaMao = 0;
            CONFERE(p->mao.aposta.valor == 1, "mao comecou valendo %d", p->mao.aposta.valor);
        }
        switch (p->estado) {
        case PARTIDA_INICIO_MAO:
            esperar(p, 0.016f);   /* so na primeira mao: as outras vem direto do recolher */
            break;
        case PARTIDA_DISTRIBUINDO:
            /* So ritmo: a camera fica com quem estava, o clique nao confirma
               nada e o pulo (uma mao sim, outra nao) leva a cobertura. */
            CONFERE(partida_assento_visto(p) == vistoAntes, "a camera mudou na distribuicao");
            esperar(p, 0.5f);
            CONFERE(partida_confirmar(p) == 0 && p->estado == PARTIDA_DISTRIBUINDO, "clique confirmou na distribuicao");
            if (numMao % 2 == 0) {
                CONFERE(partida_pular_animacao(p) == 1, "pulo da distribuicao recusado");
                esquecer_lugares();
                totPulos++;
            } else {
                esperar(p, PARTIDA_TEMPO_DISTRIBUICAO - 0.5f - 0.05f);
                CONFERE(p->estado == PARTIDA_DISTRIBUINDO, "distribuicao acabou antes de 2,2 s");
                esperar(p, 0.06f);
                totInteiras++;
            }
            CONFERE(p->estado == PARTIDA_COBERTURA && p->tempoNoEstado == 0.0f,
                    "depois da distribuicao: estado %d, tempo %.2f", (int)p->estado, p->tempoNoEstado);
            CONFERE(p->assentoDaVez == abreRodada, "primeiro da vez errado");
            CONFERE(partida_confirmar(p) == 0, "o pulo confirmou a cobertura");
            CONFERE(partida_pular_animacao(p) == 0, "pulo aceito fora da animacao");
            break;
        case PARTIDA_COBERTURA:
            conferir_trava_do_giro(p, "cobertura");
            CONFERE(partida_confirmar(p) == 1 && p->estado == PARTIDA_VEZ_DO_JOGADOR, "cobertura nao abriu");
            break;
        case PARTIDA_VEZ_DO_JOGADOR: {
            Jogador *j = &p->mesa.jogadores[p->assentoDaVez];
            int qtd = j->qtdCartas;
            int pos = rand() % qtd;
            Carta escolhida = j->mao[pos];
            {   /* o painel ORDEM DA RODADA: a fila da mesa, quem ja jogou e quem esta na vez */
                int ordem[4], n = partida_ordem_da_rodada(p, ordem), certo = (n == 4);
                for (int k = 0; certo && k < 4; k++)
                    certo = (k < p->qtdNaMesa) == partida_ja_jogou(p, ordem[k]) && (k != p->qtdNaMesa || ordem[k] == p->assentoDaVez);
                CONFERE(certo, "ordem da rodada %d %d %d %d nao bate com a vez de %d (%d na mesa)", ordem[0], ordem[1],
                        ordem[2], ordem[3], p->assentoDaVez, p->qtdNaMesa);
                totOrdens++;
            }
            if (p->qtdNaMesa == 0)
                CONFERE(p->assentoDaVez == abreRodada, "rodada aberta por %d, esperado %d", p->assentoDaVez, abreRodada);
            else
                CONFERE(p->assentoDaVez == (p->naMesa[p->qtdNaMesa - 1].assento + 1) % 4, "ordem anti-horaria quebrada");
            if (voltaPara >= 0) {
                /* acabou uma negociacao aceita: a vez e de quem estava jogando */
                CONFERE(p->assentoDaVez == voltaPara, "depois do aceite a vez foi para %d, esperado %d",
                        p->assentoDaVez, voltaPara);
                CONFERE(p->mao.aposta.valor == valorT, "mao vale %d depois do aceite, esperado %d",
                        p->mao.aposta.valor, valorT);
                voltaPara = -1;
            }
            {   /* botao de pedir: ativo exatamente quando a regra permite */
                int s = p->assentoDaVez, prox = -1;
                int pode = partida_pode_pedir(p, &prox);
                int esperado = (s % 2 != ultimaDuplaT) && proximo_esperado(valorT) != 0;
                CONFERE(pode == esperado, "botao de pedir %d, esperado %d (assento %d, valor %d, ultima dupla %d)",
                        pode, esperado, s, valorT, ultimaDuplaT);
                if (!pode) {
                    totBotaoRecusado++;
                    CONFERE(partida_pedir_truco(p) == 0, "pedido aceito com o botao desativado");
                }
                if (pode && esperado) {
                    CONFERE(prox == proximo_esperado(valorT), "botao pediria %d, esperado %d", prox, proximo_esperado(valorT));
                    if (rand() % 4 == 0) {
                        CONFERE(partida_pedir_truco(p) == 0, "pedido aceito antes da trava");
                        passar_trava(p);
                        CONFERE(pedir_anotando(p) == 1, "pedido valido recusado");
                        CONFERE(p->estado == PARTIDA_ANUNCIO_PEDIDO, "pedido nao foi para o anuncio");
                        conferir_evento(p, EVENTO_PEDIU, s, prox, "pedido");
                        CONFERE(p->assentoPediu == s && p->assentoResponde == (s + 1) % 4,
                                "pediu %d responde %d, esperado %d e %d", p->assentoPediu, p->assentoResponde, s, (s + 1) % 4);
                        pedidoT = prox;
                        ultimaDuplaT = s % 2;
                        voltaPara = s;
                        totPedidos++;
                        break;
                    }
                }
            }
            CONFERE(partida_jogar_carta(p, pos) == 0, "carta saiu antes da trava");
            CONFERE(partida_trava(p) == (partida_tempo_mao(qtd, 1) > PARTIDA_TEMPO_TRAVA ? partida_tempo_mao(qtd, 1)
                                                                                     : PARTIDA_TEMPO_TRAVA),
                    "a vez nao espera a mao subir (trava %.2f)", partida_trava(p));
            passar_trava(p);
            CONFERE(partida_jogar_carta(p, qtd) == 0, "posicao invalida aceita");
            CONFERE(jogar_anotando(p, pos) == 1, "carta valida recusada");
            CONFERE(j->qtdCartas == qtd - 1, "carta nao saiu da mao");
            CONFERE(mesma(p->naMesa[p->qtdNaMesa - 1].carta, escolhida), "carta na mesa diferente da escolhida");
            jogadas[qtdJogadas++] = escolhida;
            break;
        }
        case PARTIDA_CARTA_VOANDO: {
            int completa = (p->qtdNaMesa % 4) == 0;
            esperar(p, PARTIDA_TEMPO_VOO - 0.05f);
            CONFERE(p->estado == PARTIDA_CARTA_VOANDO, "voo acabou antes de %.2f s", PARTIDA_TEMPO_VOO);
            esperar(p, 0.06f);
            CONFERE(p->estado == PARTIDA_POUSO, "depois do voo deveria vir a pausa do pouso (estado %d)",
                    (int)p->estado);
            /* Na pausa nada muda: a mesa continua com as mesmas cartas e
               a apuracao so vem depois da pausa inteira, contada a partir
               de quando a carta parou. */
            esperar(p, PARTIDA_TEMPO_POUSO - 0.05f);
            CONFERE(p->estado == PARTIDA_POUSO, "pausa do pouso acabou antes de %.2f s", PARTIDA_TEMPO_POUSO);
            esperar(p, 0.06f);
            CONFERE(p->estado == (completa ? PARTIDA_APURANDO : PARTIDA_COBERTURA),
                    "depois da pausa veio o estado %d", (int)p->estado);
            if (p->estado == PARTIDA_APURANDO) conferir_apuracao(p);
            break;
        }
        case PARTIDA_APURANDO: {
            int resultado = p->resultadoRodada, abreAntes = abreRodada;
            int vencedor = p->mao.rodadas[p->mao.rodada_atual - 1].jogador_vencedor;
            esperar(p, 1.0f);
            CONFERE(p->estado == PARTIDA_APURANDO, "apuracao acabou antes de 1,5 s");
            esperar(p, 0.6f);
            if (p->estado == PARTIDA_COBERTURA) {
                /* vencedor abre; no empate abre quem abriu */
                abreRodada = (resultado == EMPATE) ? abreAntes : vencedor;
                CONFERE(p->qtdNaMesa == 0, "mesa nao foi limpa");
            }
            break;
        }
        case PARTIDA_ANUNCIO_PEDIDO:
            CONFERE(partida_assento_visto(p) == p->assentoPediu, "anuncio sem a camera de quem pediu");
        {
            /* em FASES (anima.h): a entrada e a batida nao se pulam; na
               permanencia o clique (ou ESPACO) pula direto para a saida,
               que ainda aparece inteira, com o pulso do VALE */
            int v = p->mao.aposta.pedido;
            float dura = anima_grito_saida_natural(v) + ANIMA_GRITO_SAIDA + ANIMA_GRITO_VALE;
            CONFERE(partida_tempo_anuncio(p) == dura, "anuncio do %d com %.2f s, e nao %.2f", v, partida_tempo_anuncio(p), dura);
            CONFERE(partida_pular_animacao(p) == 0, "pulo aceito na entrada do anuncio");
            esperar(p, ANIMA_GRITO_ENTRADA + 0.1f);
            CONFERE(partida_pular_animacao(p) == 0, "pulo aceito na batida do anuncio");
            esperar(p, ANIMA_GRITO_BATIDA);
            if (totAnuncios++ % 2) {
                float agora = p->tempoNoEstado;
                CONFERE(partida_pular_animacao(p) == 1 && partida_anuncio_saida(p) == agora, "pulo da permanencia recusado");
                CONFERE(partida_pular_animacao(p) == 0, "pulo aceito na saida do anuncio");
                esperar(p, ANIMA_GRITO_SAIDA + ANIMA_GRITO_VALE - 0.05f);
                CONFERE(p->estado == PARTIDA_ANUNCIO_PEDIDO, "o pulo cortou a saida do anuncio");
                totPulosAnuncio++;
            } else {
                esperar(p, dura - p->tempoNoEstado - 0.05f);
                CONFERE(p->estado == PARTIDA_ANUNCIO_PEDIDO, "anuncio do %d acabou antes de %.2f s", v, dura);
            }
            esperar(p, 0.1f);
            CONFERE(p->estado == PARTIDA_COBERTURA_RESPOSTA, "anuncio nao passou para a cobertura da resposta");
        }
            break;
        case PARTIDA_COBERTURA_RESPOSTA:
            CONFERE(partida_assento_visto(p) == p->assentoResponde, "cobertura sem a camera de quem responde");
            conferir_trava_do_giro(p, "cobertura da resposta");
            CONFERE(partida_confirmar(p) == 1 && p->estado == PARTIDA_RESPOSTA, "cobertura da resposta nao abriu");
            break;
        case PARTIDA_RESPOSTA: {
            int r = p->assentoResponde, pediu = p->assentoPediu, prox = -1, acao;
            int podeMais = partida_pode_pedir(p, &prox);
            CONFERE(r == (pediu + 1) % 4, "responde %d depois do pedido de %d", r, pediu);
            CONFERE(r % 2 != pediu % 2, "quem responde (%d) e da dupla de quem pediu (%d)", r, pediu);
            CONFERE(p->mao.aposta.pedido == pedidoT, "pedido pendente %d, esperado %d", p->mao.aposta.pedido, pedidoT);
            CONFERE(podeMais == (proximo_esperado(pedidoT) != 0), "pedir mais %d com pedido %d", podeMais, pedidoT);
            if (podeMais) CONFERE(prox == proximo_esperado(pedidoT), "pedir mais pediria %d", prox);
            CONFERE(partida_responder(p, RESPOSTA_ACEITAR) == 0, "resposta aceita antes da trava");
            passar_trava(p);

            acao = rand() % 10;   /* 0-5 aceita, 6-7 corre, 8-9 pede mais (se puder) */
            if (acao >= 8 && !podeMais) {
                CONFERE(partida_responder(p, RESPOSTA_AUMENTAR) == 0, "aumento alem do maximo aceito");
                acao = 0;
            }
            if (acao <= 5) {
                int qtdResp = p->mesa.jogadores[r].qtdCartas;
                CONFERE(responder_anotando(p, RESPOSTA_ACEITAR) == 1, "aceite recusado");
                atrasoEsperado = partida_tempo_mao(qtdResp, 0);
                valorT = pedidoT;
                pedidoT = 0;
                if (valorT == 12) totDozes++;
                conferir_evento(p, EVENTO_ACEITOU, r, valorT, "aceite");
                CONFERE(p->estado == PARTIDA_COBERTURA && p->assentoDaVez == voltaPara,
                        "depois do aceite: estado %d, vez %d, esperado cobertura de %d",
                        (int)p->estado, p->assentoDaVez, voltaPara);
                totAceites++;
            } else if (acao <= 7) {
                int d = pediu % 2, antes = partida_pontos(p, d), outra = partida_pontos(p, 1 - d);
                int prometido = partida_pontos_se_correr(p);   /* o que o painel de decisao mostra */
                int esperado = antes + valorT > 12 ? 12 : antes + valorT;
                CONFERE(responder_anotando(p, RESPOSTA_CORRER) == 1, "corrida recusada");
                conferir_evento(p, EVENTO_CORREU, r, valorT, "corrida");
                CONFERE(p->estado == PARTIDA_FIM_MAO, "corrida nao acabou a mao");
                CONFERE(p->duplaVencedoraMao == d, "corrida deu a mao a dupla %d, esperado %d", p->duplaVencedoraMao, d);
                CONFERE(p->pontosDaMao == valorT, "corrida valeu %d, esperado %d (valor confirmado)", p->pontosDaMao, valorT);
                CONFERE(partida_pontos(p, d) == esperado && partida_pontos(p, 1 - d) == outra,
                        "placar depois da corrida %d x %d", partida_pontos(p, 0), partida_pontos(p, 1));
                CONFERE(p->assentoCorreu == r, "assentoCorreu %d, esperado %d", p->assentoCorreu, r);
                CONFERE(prometido == p->pontosDaMao, "o painel prometia %d pontos ao correr, a corrida deu %d", prometido,
                        p->pontosDaMao);
                corridaNaMao = 1;
                pedidoT = 0;
                totCorridas++;
            } else {
                CONFERE(responder_anotando(p, RESPOSTA_AUMENTAR) == 1, "aumento valido recusado");
                valorT = pedidoT;          /* o aumento confirma o pedido anterior */
                pedidoT = prox;
                ultimaDuplaT = r % 2;
                conferir_evento(p, EVENTO_AUMENTOU, r, prox, "aumento");
                CONFERE(p->estado == PARTIDA_ANUNCIO_PEDIDO, "aumento nao foi para o anuncio");
                CONFERE(p->mao.aposta.valor == valorT, "aumento nao confirmou o valor anterior");
                totAumentos++;
            }
            break;
        }
        case PARTIDA_FIM_MAO: {
            /* o que a tela de fim vai mostrar, visto pelo teste: a mao mais
               cara (a primeira com o maior valor) e quem correu */
            if ((p->duplaVencedoraMao == 0 || p->duplaVencedoraMao == 1) && p->pontosDaMao > esperado.valor) {
                esperado.valor = p->pontosDaMao;
                esperado.numeroMao = p->mesa.numeroDaRodada - 1;   /* encerrar_mao ja passou para a proxima */
                esperado.dupla = p->duplaVencedoraMao;
            }
            if (p->assentoCorreu >= 0) esperado.corridas[p->assentoCorreu]++;
            if (p->duplaVencedoraMao == 0 || p->duplaVencedoraMao == 1) {
                int d = p->duplaVencedoraMao;
                esperado.maosGanhas[d]++;
                if (p->pontosDaMao > esperado.maiorMao[d]) esperado.maiorMao[d] = p->pontosDaMao;
            }
            /* jogadas + as que sobraram na mao = distribuidas */
            int total = qtdJogadas;
            Carta todas[12];
            for (int i = 0; i < qtdJogadas; i++) todas[i] = jogadas[i];
            for (int s = 0; s < 4; s++)
                for (int c = 0; c < p->mesa.jogadores[s].qtdCartas; c++) todas[total++] = p->mesa.jogadores[s].mao[c];
            CONFERE(total == 12, "faltam cartas no fim da mao (%d)", total);
            for (int i = 0; i < 12 && total == 12; i++) {
                int achou = 0;
                for (int k = 0; k < 12; k++) achou += mesma(dadas[i], todas[k]);
                CONFERE(achou == 1, "carta distribuida aparece %d vez(es) no fim da mao", achou);
            }
            if (corridaNaMao) {
                CONFERE(p->assentoCorreu >= 0, "mao corrida sem quem correu");
            } else if (p->duplaVencedoraMao == MAO_EMPATE) {
                totMaosEmpatadas++;
                CONFERE(p->pontosDaMao == 0, "mao empatada pontuou");
                CONFERE(p->assentoCorreu == -1, "mao jogada ate o fim com assentoCorreu");
            } else {
                CONFERE(p->pontosDaMao == valorT, "mao valeu %d, esperado %d (valor confirmado)", p->pontosDaMao, valorT);
                CONFERE(p->assentoCorreu == -1, "mao jogada ate o fim com assentoCorreu");
            }
            CONFERE(p->mesa.numeroDaRodada == numMao + 1, "numero da mao nao avancou");
            CONFERE(partida_confirmar(p) == 0, "fim da mao aceitou clique antes de 0,3 s");
            if (numMao % 2 == 0) {
                /* o clique (ou ESPACO) adianta, depois da trava */
                passar_trava(p);
                CONFERE(partida_confirmar(p) == 1, "fim da mao nao avancou");
                totFimMaoAdiantado++;
            } else {
                /* sem clique, a placa some sozinha em ANIMA_FIM_MAO_DURA (ou
                   na trava, se for maior: a mao baixando depois de uma corrida) */
                float dura = fmaxf(ANIMA_FIM_MAO_DURA, partida_trava(p));
                esperar(p, dura - p->tempoNoEstado - 0.05f);
                CONFERE(p->estado == PARTIDA_FIM_MAO, "fim da mao acabou antes de %.2f s", dura);
                esperar(p, 0.1f);
                CONFERE(p->estado != PARTIDA_FIM_MAO, "fim da mao nao acabou sozinho em %.2f s", dura);
                totFimMaoSozinho++;
            }
            if (p->estado != PARTIDA_FIM_PARTIDA)
                CONFERE(p->estado == PARTIDA_RECOLHENDO, "fim da mao foi para o estado %d, esperado recolher",
                        (int)p->estado);
            break;
        }
        case PARTIDA_RECOLHENDO: {
            /* So ritmo: o clique nao confirma nada e o pulo (uma mao sim,
               outra nao) leva a mao nova. */
            esperar(p, 0.3f);
            CONFERE(partida_confirmar(p) == 0 && p->estado == PARTIDA_RECOLHENDO, "clique confirmou no recolher");
            /* o embaralhar termina virado para quem abre a proxima (perguntado ao modulo numa copia) */
            CONFERE(partida_quem_abre_a_proxima(p) == abreEsperado, "proxima mao abriria com %d, esperado %d",
                    partida_quem_abre_a_proxima(p), abreEsperado);
            if (numMao % 2 == 1) {
                CONFERE(partida_pular_animacao(p) == 1, "pulo do recolher recusado");
                esquecer_lugares();
                totRecolhePulos++;
            } else {
                esperar(p, partida_tempo_recolher(p) - 0.3f - 0.05f);
                CONFERE(p->estado == PARTIDA_RECOLHENDO, "recolher acabou antes de %.1f s", partida_tempo_recolher(p));
                esperar(p, 0.06f);
                totRecolheInteiros++;
            }
            /* direto para a mao nova, sem o quadro preto de INICIO_MAO */
            CONFERE(p->estado == PARTIDA_DISTRIBUINDO, "depois do recolher veio o estado %d", (int)p->estado);
            break;
        }
        default:
            esperar(p, 0.016f);
            break;
        }
    }
    conferir_historico(p, numero);
    {   /* as estatisticas da tela de fim, calculadas do historico */
        EstatisticasPartida e;
        estatisticas_calcular(p->historico, &e);
        CONFERE(e.valor == esperado.valor && e.numeroMao == esperado.numeroMao && e.dupla == esperado.dupla,
                "partida %d: mao mais cara %d (mao %d, dupla %d), esperado %d (mao %d, dupla %d)", numero, e.valor,
                e.numeroMao, e.dupla, esperado.valor, esperado.numeroMao, esperado.dupla);
        for (int s = 0; s < 4; s++)
            CONFERE(e.corridas[s] == esperado.corridas[s], "partida %d: assento %d correu %d vezes, esperado %d", numero,
                    s, e.corridas[s], esperado.corridas[s]);
        for (int s = 0; s < 4; s++)
            CONFERE(e.respondeu[s] == esperado.respondeu[s] && e.corridas[s] <= e.respondeu[s],
                    "partida %d: assento %d respondeu %d pedidos (correu %d), esperado %d", numero, s, e.respondeu[s],
                    e.corridas[s], esperado.respondeu[s]);
        CONFERE(e.pedidos == esperado.pedidos, "partida %d: %d pedidos, esperado %d", numero, e.pedidos, esperado.pedidos);
        if (e.pedidos == 0) totSemTruco++;
        for (int d = 0; d < 2; d++) {   /* o frente a frente da tela de fim, por time */
            int corridas = esperado.corridas[d] + esperado.corridas[d + 2];
            int respostas = esperado.respondeu[d] + esperado.respondeu[d + 2];
            CONFERE(e.maosGanhas[d] == esperado.maosGanhas[d] && e.pedidosTime[d] == esperado.pedidosTime[d] &&
                        e.corridasTime[d] == corridas && e.respondeuTime[d] == respostas &&
                        e.maiorMao[d] == esperado.maiorMao[d],
                    "partida %d, time %d: maos %d/%d pedidos %d/%d correu %d de %d (%d de %d) maior %d/%d", numero, d,
                    e.maosGanhas[d], esperado.maosGanhas[d], e.pedidosTime[d], esperado.pedidosTime[d],
                    e.corridasTime[d], e.respondeuTime[d], corridas, respostas, e.maiorMao[d], esperado.maiorMao[d]);
        }
        totEstatisticas++;
        for (int s = 0; s < 4; s++) totCorridasVistas += e.corridas[s];
    }
    {
        int a = partida_pontos(p, 0), b = partida_pontos(p, 1), v = p->duplaVencedoraPartida;
        CONFERE((a == 12) != (b == 12), "placar final %d x %d", a, b);
        CONFERE(v >= 0 && partida_pontos(p, v) == 12, "vencedora %d com placar %d x %d", v, a, b);
    }
    return 1;
}

/* ---- casos montados: troca as cartas logo depois da distribuicao ---- */

/* Joga a rodada inteira com a 1a carta de cada um e devolve o estado da apuracao. */
static void jogar_rodada_montada(PartidaGui *p, Carta vira, const Carta porAssento[4], const char *nome,
                                 int resultadoEsperado, int dest0, int dest1) {
    partida_iniciar(p);
    partida_atualizar(p, 0.016f);              /* INICIO_MAO -> DISTRIBUINDO, assento 0 abre */
    partida_atualizar(p, PARTIDA_TEMPO_DISTRIBUICAO);   /* -> COBERTURA */
    p->mesa.vira = vira;
    p->manilha = manilha_da_vira(vira);
    p->mao.manilha = p->manilha;
    for (int s = 0; s < 4; s++) p->mesa.jogadores[s].mao[0] = porAssento[s];

    for (int k = 0; k < 4; k++) {
        partida_atualizar(p, partida_trava(p) + 0.01f);
        partida_confirmar(p);
        passar_trava(p);
        partida_jogar_carta(p, 0);
        voar_e_pousar(p);
    }
    CONFERE(p->estado == PARTIDA_APURANDO, "%s: nao chegou na apuracao", nome);
    CONFERE(p->resultadoRodada == resultadoEsperado, "%s: resultado %d, esperado %d", nome, p->resultadoRodada, resultadoEsperado);
    {
        int a0 = p->destaque[0] >= 0 ? p->naMesa[p->destaque[0]].assento : -1;
        int a1 = p->destaque[1] >= 0 ? p->naMesa[p->destaque[1]].assento : -1;
        CONFERE(a0 == dest0 && a1 == dest1, "%s: destaques nos assentos %d e %d, esperado %d e %d",
                nome, a0, a1, dest0, dest1);
        printf("  %-46s resultado %2d | destaque assentos %2d e %2d\n", nome, p->resultadoRodada, a0, a1);
    }
    CONFERE(p->falhas == 0, "%s: %d falhas", nome, p->falhas);
}

/* ---- casos montados de truco: sequencias fixas de pedidos e respostas ---- */

/* Do INICIO_MAO ate a vez do assento 0, depois da trava. */
static void ate_vez_do_assento0(PartidaGui *p, int pontos0, int pontos1) {
    partida_iniciar(p);
    p->mesa.pontosDupla1 = pontos0;
    p->mesa.pontosDupla2 = pontos1;
    partida_atualizar(p, 0.016f);                       /* -> DISTRIBUINDO */
    partida_atualizar(p, PARTIDA_TEMPO_DISTRIBUICAO);   /* -> COBERTURA */
    partida_atualizar(p, partida_trava(p) + 0.01f);
    partida_confirmar(p);
    passar_trava(p);
}

/* Passa o anuncio e a cobertura e responde. Devolve o que o modulo disse. */
static int responder(PartidaGui *p, RespostaTruco r) {
    partida_atualizar(p, partida_tempo_anuncio(p) + 0.01f);   /* o anuncio inteiro, sem pular */
    partida_atualizar(p, partida_trava(p) + 0.01f);
    partida_confirmar(p);
    passar_trava(p);
    return partida_responder(p, r);
}

static void caso_truco(const char *nome, int ok) {
    CONFERE(ok, "caso de truco: %s", nome);
    printf("  %-58s %s\n", nome, ok ? "ok" : "FALHOU");
}

static void casos_de_truco(PartidaGui *p) {
    char nome[16];
    int prox, ok;

    printf("Casos montados de truco:\n");

    ate_vez_do_assento0(p, 0, 0);
    ok = partida_pedir_truco(p) && responder(p, RESPOSTA_ACEITAR);
    ok = ok && p->mao.aposta.valor == 3 && p->estado == PARTIDA_COBERTURA && p->assentoDaVez == 0 &&
         p->ultimoEvento.tipo == EVENTO_ACEITOU && p->ultimoEvento.assento == 1;
    partida_atualizar(p, partida_trava(p) + 0.01f);
    partida_confirmar(p);
    passar_trava(p);
    ok = ok && p->estado == PARTIDA_VEZ_DO_JOGADOR && !partida_pode_pedir(p, NULL) && !partida_pedir_truco(p);
    caso_truco("truco aceito: vale 3, volta ao 0, dupla 0 nao pede de novo", ok);

    ate_vez_do_assento0(p, 0, 0);
    ok = partida_pedir_truco(p) && responder(p, RESPOSTA_CORRER);
    caso_truco("truco corrido: dupla 0 leva 1", ok && p->estado == PARTIDA_FIM_MAO &&
               p->duplaVencedoraMao == 0 && p->pontosDaMao == 1 && partida_pontos(p, 0) == 1 &&
               partida_pontos(p, 1) == 0 && p->assentoCorreu == 1);

    ate_vez_do_assento0(p, 0, 0);
    ok = partida_pedir_truco(p) && responder(p, RESPOSTA_AUMENTAR);
    ok = ok && p->assentoPediu == 1 && p->assentoResponde == 2 && p->mao.aposta.valor == 3 && p->mao.aposta.pedido == 6;
    ok = ok && responder(p, RESPOSTA_CORRER);
    caso_truco("seis em cima do truco, Tonhao corre: dupla 1 leva 3", ok &&
               p->duplaVencedoraMao == 1 && p->pontosDaMao == 3 && partida_pontos(p, 1) == 3 && p->assentoCorreu == 2);

    ate_vez_do_assento0(p, 0, 0);
    ok = partida_pedir_truco(p) && responder(p, RESPOSTA_AUMENTAR) && responder(p, RESPOSTA_AUMENTAR);
    ok = ok && p->assentoPediu == 2 && p->assentoResponde == 3 && p->mao.aposta.pedido == 12;
    /* na resposta ao doze nao ha "pedir mais" */
    partida_atualizar(p, partida_tempo_anuncio(p) + 0.01f);   /* o anuncio inteiro */
    partida_atualizar(p, partida_trava(p) + 0.01f);
    partida_confirmar(p);
    passar_trava(p);
    ok = ok && p->estado == PARTIDA_RESPOSTA && !partida_pode_pedir(p, NULL) &&
         !partida_responder(p, RESPOSTA_AUMENTAR) && partida_responder(p, RESPOSTA_ACEITAR);
    ok = ok && p->mao.aposta.valor == 12 && p->assentoDaVez == 0;
    caso_truco("truco, seis, doze aceito: vale 12 e volta ao 0", ok);

    partida_atualizar(p, partida_trava(p) + 0.01f);
    partida_confirmar(p);
    passar_trava(p);
    ok = p->estado == PARTIDA_VEZ_DO_JOGADOR && !partida_pode_pedir(p, &prox) && prox == 0 && !partida_pedir_truco(p);
    partida_jogar_carta(p, 0);                       /* o assento 1 (outra dupla) tambem nao passa de 12 */
    voar_e_pousar(p);
    partida_atualizar(p, partida_trava(p) + 0.01f);
    partida_confirmar(p);
    passar_trava(p);
    ok = ok && p->assentoDaVez == 1 && !partida_pode_pedir(p, NULL) && !partida_pedir_truco(p);
    caso_truco("depois do doze ninguem pede mais (nem a outra dupla)", ok);

    ate_vez_do_assento0(p, 11, 0);
    ok = partida_pedir_truco(p) && responder(p, RESPOSTA_AUMENTAR) && responder(p, RESPOSTA_AUMENTAR) &&
         responder(p, RESPOSTA_CORRER);
    caso_truco("11 x 0, doze corrido pela dupla 1: placar para em 12", ok &&
               p->pontosDaMao == 6 && partida_pontos(p, 0) == 12);

    ate_vez_do_assento0(p, 0, 0);
    ok = partida_pedir_truco(p) && responder(p, RESPOSTA_ACEITAR);
    partida_atualizar(p, partida_trava(p) + 0.01f);
    partida_confirmar(p);
    passar_trava(p);
    partida_jogar_carta(p, 0);
    voar_e_pousar(p);
    partida_atualizar(p, partida_trava(p) + 0.01f);
    partida_confirmar(p);
    passar_trava(p);
    ok = ok && p->assentoDaVez == 1 && partida_pode_pedir(p, &prox) && prox == 6 && partida_pedir_truco(p) &&
         p->assentoResponde == 2;
    caso_truco("depois do truco aceito, a outra dupla pede seis", ok);

    ok = 1;
    {
        /* o enunciado so tem truco, seis e doze: 9 nao tem nome */
        const int valores[] = { 3, 6, 9, 12, 15 };
        const char *nomes[] = { "TRUCO", "SEIS", "9", "DOZE", "15" };
        for (int i = 0; i < 5; i++) {
            partida_nome_do_valor(valores[i], nome, (int)sizeof nome);
            for (int c = 0; nome[c] || nomes[i][c]; c++) ok = ok && nome[c] == nomes[i][c];
        }
    }
    caso_truco("rotulos: 3 TRUCO, 6 SEIS, 12 DOZE, 9 e 15 -> numero", ok);
    CONFERE(p->falhas == 0, "casos de truco: %d falhas", p->falhas);
}

/* ------------------------------------------------- telas e nomes (jogo.c) */

static int totPartidasPeloJogo;

/* Joga a partida pelo jogo (como o main_gui: jogo_atualizar anda a partida)
   ate a tela de fim: sempre a primeira carta, sem truco, conferindo as 40
   cartas em cada fatia de 0,05 s. */
static void jogar_pelo_jogo(Jogo *j) {
    PartidaGui *p = j->partida;
    esquecer_lugares();
    for (int passo = 0; passo < 200000 && j->tela == JOGO_PARTIDA; passo++) {
        jogo_atualizar(j, 0.05f);
        conferir_inventario(p);
        if (j->tela != JOGO_PARTIDA || p->tempoNoEstado < partida_trava(p)) continue;
        if (p->estado == PARTIDA_VEZ_DO_JOGADOR) partida_jogar_carta(p, 0);
        else partida_confirmar(p);
    }
    totPartidasPeloJogo++;
}

/* REGRA: todo botao que aparece aceso faz algo, e o apagado nao faz nada.
   Joga uma partida pelo jogo e, a cada passo: o VAR aceso (na vez e na
   resposta) abre na hora, para a partida e e fechado; um dos outros botoes
   acesos (PEDIR, ACEITAR, PEDIR MAIS, CORRER) e apertado de vez em quando,
   sempre na resposta, e tem de mudar o estado ou soltar um evento; os
   apagados, apertados, nao mudam nada. Era o defeito: o VAR acendia na vez
   e o clique so era tratado na resposta. */
static int totApertados[BOTAO_QTD], totVarNaVez, totVarNaResposta, totApagadosConferidos;
static void jogar_apertando_botoes(Jogo *j) {
    PartidaGui *p = j->partida;
    unsigned sorteio = 7u;
    esquecer_lugares();
    for (int passo = 0; passo < 200000 && j->tela == JOGO_PARTIDA; passo++) {
        int aceso[BOTAO_QTD], candidatos[BOTAO_QTD], qtd = 0;
        jogo_atualizar(j, 0.05f);
        conferir_inventario(p);
        if (j->tela != JOGO_PARTIDA) break;
        botoes_acesos(j, aceso);
        if (p->estado != PARTIDA_VEZ_DO_JOGADOR && p->estado != PARTIDA_RESPOSTA)
            for (int b = 1; b < BOTAO_QTD; b++)
                CONFERE(!aceso[b], "botao %d aceso fora da vez e da resposta (estado %d)", b, (int)p->estado);
        /* os apagados nao fazem nada */
        for (int b = 1; b < BOTAO_QTD; b++) {
            unsigned antes = p->contadorEventos;
            EstadoPartida e = p->estado;
            if (aceso[b]) continue;
            CONFERE(!botoes_apertar(j, (BotaoPartida)b) && p->contadorEventos == antes && p->estado == e && !j->vendoVar,
                    "botao %d apagado fez algo no estado %d", b, (int)e);
            totApagadosConferidos++;
        }
        if (aceso[BOTAO_VAR]) {
            float t = p->tempoNoEstado;
            EstadoPartida e = p->estado;
            int aberto[BOTAO_QTD], algum = 0;
            CONFERE(botoes_apertar(j, BOTAO_VAR) && j->vendoVar, "o VAR aceso nao abriu (estado %d)", (int)e);
            jogo_atualizar(j, 0.5f);
            CONFERE(p->tempoNoEstado == t && p->estado == e, "a partida andou com o VAR aberto pelo botao");
            botoes_acesos(j, aberto);
            for (int b = 1; b < BOTAO_QTD; b++) algum |= aberto[b];
            CONFERE(!algum, "botao aceso por baixo do VAR aberto");
            jogo_fechar_var(j);
            if (e == PARTIDA_VEZ_DO_JOGADOR) totVarNaVez++;
            else totVarNaResposta++;
        }
        if (p->tempoNoEstado < partida_trava(p)) continue;
        for (int b = 1; b < BOTAO_QTD; b++)
            if (b != BOTAO_VAR && aceso[b]) candidatos[qtd++] = b;
        sorteio = sorteio * 1103515245u + 12345u;
        if (qtd > 0 && (p->estado == PARTIDA_RESPOSTA || (sorteio >> 16) % 4 == 0)) {
            int b = candidatos[(sorteio >> 8) % (unsigned)qtd];
            unsigned antes = p->contadorEventos;
            EstadoPartida e = p->estado;
            CONFERE(botoes_apertar(j, (BotaoPartida)b) && (p->contadorEventos != antes || p->estado != e),
                    "botao %d aceso nao fez nada no estado %d", b, (int)e);
            totApertados[b]++;
            continue;
        }
        if (p->estado == PARTIDA_VEZ_DO_JOGADOR) partida_jogar_carta(p, 0);
        else partida_confirmar(p);
    }
    totPartidasPeloJogo++;
}

/* REGRA: nenhum botao de uma tela nova aceita o clique que a abriu. Com a
   entrada presa (o clique ainda apertado), JOGAR, REVANCHE, MENU
   PRINCIPAL, SAIR e pular a abertura nao fazem nada; depois de soltar,
   voltam a valer. */
static int totCliquesPresos;
static void soltar(Jogo *j) {
    jogo_soltar_entrada(j, 1);   /* ainda apertado: continua preso */
    jogo_soltar_entrada(j, 0);
}
static void conferir_clique_preso(Jogo *j, TelaJogo tela, const char *quem) {
    TelaJogo antes = j->tela;
    int partidas = j->partidas;
    CONFERE(j->tela == tela && !jogo_aceita_entrada(j), "depois de %s a entrada nao ficou presa", quem);
    jogo_soltar_entrada(j, 1);   /* o mouse ainda esta apertado */
    jogo_jogar(j);
    jogo_revanche(j);
    jogo_menu_principal(j);
    jogo_sair(j);
    jogo_pular_abertura(j);
    CONFERE(j->tela == antes && j->partidas == partidas, "o clique de %s atravessou para a tela nova (tela %d -> %d)",
            quem, (int)antes, (int)j->tela);
    soltar(j);
    CONFERE(jogo_aceita_entrada(j), "a entrada nao soltou depois de %s", quem);
    totCliquesPresos++;
}

/* VAR: abrir na rodada mais recente, voltar ate a primeira e avancar ate a
   ultima pelo jogo, conferindo que passa por TODAS as rodadas do historico,
   na ordem (mao, rodada) e atravessando de uma mao para a outra, nos dois
   sentidos. */
static int totVarRodadas;
static void testar_var(Jogo *j) {
    const tp_listad *h = j->partida->historico;
    const tp_no *ordem[2048];
    int n = 0, pos, total, trocasDeMao = 0;
    for (const tp_no *no = obterPrimeiraRodadaVar(h); no && n < 2048; no = avancarVar(no)) ordem[n++] = no;
    CONFERE(jogo_abrir_var(j) && j->varAtual == ordem[n - 1], "o VAR nao abriu na rodada mais recente");
    jogo_var_posicao(j, &pos, &total);
    CONFERE(pos == n && total == h->tamanho && total == n, "VAR em %d de %d, esperado %d de %d", pos, total, n, n);
    for (int k = n - 1; k > 0; k--) {
        CONFERE(jogo_var_voltar(j) && j->varAtual == ordem[k - 1], "VAR voltando: rodada %d errada", k - 1);
    }
    CONFERE(jogo_var_voltar(j) == 0 && j->varAtual == ordem[0], "o VAR voltou alem da primeira rodada");
    for (int k = 1; k < n; k++) {
        const RegistroRodada *a = &ordem[k - 1]->info, *b = &ordem[k]->info;
        CONFERE(jogo_var_avancar(j) && j->varAtual == ordem[k], "VAR avancando: rodada %d errada", k);
        CONFERE(b->numeroMao > a->numeroMao || (b->numeroMao == a->numeroMao && b->numeroRodada == a->numeroRodada + 1),
                "VAR fora de ordem: mao %d rodada %d depois de mao %d rodada %d", b->numeroMao, b->numeroRodada,
                a->numeroMao, a->numeroRodada);
        trocasDeMao += (b->numeroMao != a->numeroMao);
    }
    CONFERE(jogo_var_avancar(j) == 0, "o VAR avancou alem da ultima rodada");
    CONFERE(trocasDeMao > 0, "o VAR nao atravessou nenhuma mao");
    jogo_fechar_var(j);
    CONFERE(!j->vendoVar, "o VAR nao fechou");
    totVarRodadas += 2 * n;
}

/* SALVAR E RETOMAR entre maos: joga algumas maos, pega o estado no fim da
   mao, comeca outra partida a partir dele e confere placar, numero da mao,
   quem abre e os nomes. Tambem no comeco (o --placar usa o mesmo caminho). */
static int totRetomadas;
static void testar_retomar(PartidaGui *p) {
    static Jogo j;
    for (int caso = 0; caso < 20; caso++) {
        EstadoPartidaSalvo e;
        int maos = 1 + caso % 6, achou = 0;
        jogo_iniciar(&j, p);
        snprintf(j.campo[CAMPO_TIME_AZUL], NOME_TAMANHO, "Azul %d", caso);
        snprintf(j.campo[CAMPO_ASSENTO_3], NOME_TAMANHO, "Kíko %d", caso);
        jogo_jogar(&j);
        soltar(&j);   /* o clique do JOGAR ja foi solto */
        jogo_pular_abertura(&j);
        /* joga ate o fim da mao numero 'maos' (ou ate a partida acabar) */
        for (int passo = 0; passo < 200000 && j.tela == JOGO_PARTIDA; passo++) {
            jogo_atualizar(&j, 0.05f);
            if (p->estado == PARTIDA_FIM_MAO && p->mesa.numeroDaRodada > maos) { achou = 1; break; }
            if (p->tempoNoEstado < partida_trava(p)) continue;
            if (p->estado == PARTIDA_VEZ_DO_JOGADOR) partida_jogar_carta(p, 0);
            else partida_confirmar(p);
        }
        if (!achou && p->estado == PARTIDA_FIM_PARTIDA) achou = 1;
        CONFERE(achou && partida_estado_salvavel(p, &e), "caso %d: sem estado no fim da mao", caso);
        if (!achou) continue;
        {
            int pontos0 = partida_pontos(p, 0), pontos1 = partida_pontos(p, 1), mao = p->mesa.numeroDaRodada;
            int abre = partida_quem_abre_a_proxima(p);
            CONFERE(e.pontos[0] == pontos0 && e.pontos[1] == pontos1 && e.numeroDaMao == mao && e.abreProxima == abre &&
                        strcmp(e.times[0], j.campo[CAMPO_TIME_AZUL]) == 0 && strcmp(e.jogadores[3], j.campo[CAMPO_ASSENTO_3]) == 0,
                    "caso %d: o estado salvo nao e o da partida", caso);
            if (e.pontos[0] >= PONTOS_PARA_VENCER || e.pontos[1] >= PONTOS_PARA_VENCER) continue;   /* acabou: nada a retomar */
            partida_iniciar_de(p, &e);
            CONFERE(partida_pontos(p, 0) == pontos0 && partida_pontos(p, 1) == pontos1 &&
                        p->mesa.numeroDaRodada == mao && partida_quem_abre_a_proxima(p) == abre &&
                        strcmp(p->mesa.jogadores[3].nome, e.jogadores[3]) == 0 &&
                        strcmp(partida_nome_do_time(0), e.times[0]) == 0,
                    "caso %d: retomado com outro placar, mao, quem abre ou nomes", caso);
            partida_atualizar(p, 0.016f);   /* INICIO_MAO -> distribui */
            CONFERE(p->mao.jogador_abre == abre && p->estado == PARTIDA_DISTRIBUINDO,
                    "caso %d: a mao retomada abriu com %d, esperado %d", caso, p->mao.jogador_abre, abre);
            totRetomadas++;
        }
    }
    printf("Salvar e retomar entre maos: %d retomadas conferidas  %s\n", totRetomadas, totRetomadas > 0 ? "ok" : "FALHOU");
    CONFERE(totRetomadas > 0, "nenhuma retomada conferida");
}

/* A taxa "correu X de Y" num historico montado a mao: um pedido, um
   aumento (que responde ao pedido) e uma corrida (que responde ao aumento);
   e uma partida sem nenhum pedido. */
static void testar_taxa_de_corrida(void) {
    tp_listad *h = inicializarHistorico();
    Carta vira = { 0, 0 };
    RegistroRodada r = criarRegistroRodada(1, 1, vira, 1);
    EstatisticasPartida e;
    adicionarRodadaHistorico(h, r);
    estatisticas_calcular(h, &e);
    CONFERE(e.pedidos == 0 && e.respondeu[0] + e.respondeu[1] + e.respondeu[2] + e.respondeu[3] == 0,
            "historico sem truco contou %d pedidos", e.pedidos);
    r = criarRegistroRodada(2, 1, vira, 1);
    registrarAposta(&r, (EventoAposta){ VAR_PEDIU_TRUCO, 0, 1, 1, 3 });
    registrarAposta(&r, (EventoAposta){ VAR_PEDIU_SEIS, 1, 2, 3, 6 });
    registrarAposta(&r, (EventoAposta){ VAR_CORREU, 2, 1, 3, 6 });
    r.duplaVencedora = 2;
    r.encerradaPorCorrida = 1;
    r.valorMao = 3;
    adicionarRodadaHistorico(h, r);
    r = criarRegistroRodada(3, 1, vira, 1);   /* outra mao: o 3 aceita o truco do 1 */
    registrarAposta(&r, (EventoAposta){ VAR_PEDIU_TRUCO, 1, 2, 1, 3 });
    registrarAposta(&r, (EventoAposta){ VAR_ACEITOU, 2, 1, 1, 3 });
    adicionarRodadaHistorico(h, r);
    estatisticas_calcular(h, &e);
    CONFERE(e.pedidos == 3, "taxa: %d pedidos, esperado 3", e.pedidos);
    CONFERE(e.respondeu[0] == 0 && e.respondeu[1] == 1 && e.respondeu[2] == 2 && e.respondeu[3] == 0,
            "taxa: respostas %d %d %d %d, esperado 0 1 2 0", e.respondeu[0], e.respondeu[1], e.respondeu[2],
            e.respondeu[3]);
    CONFERE(e.corridas[2] == 1 && e.corridas[0] + e.corridas[1] + e.corridas[3] == 0, "taxa: corridas erradas");
    CONFERE(e.pedidosTime[0] == 1 && e.pedidosTime[1] == 2 && e.respondeuTime[0] == 2 && e.respondeuTime[1] == 1 &&
                e.corridasTime[0] == 1 && e.corridasTime[1] == 0 && e.maosGanhas[1] == 1 && e.maiorMao[1] == 3,
            "frente a frente: pedidos %d x %d, correu %d de %d x %d de %d, maos %d x %d, maior %d x %d", e.pedidosTime[0],
            e.pedidosTime[1], e.corridasTime[0], e.respondeuTime[0], e.corridasTime[1], e.respondeuTime[1],
            e.maosGanhas[0], e.maosGanhas[1], e.maiorMao[0], e.maiorMao[1]);
    {   /* a linha CORRERAM DO TRUCO mostra so quantas vezes, sem o "de N" */
        char t0[16], t1[16];
        estatisticas_texto_corridas(e.corridasTime[0], t0, (int)sizeof t0);
        estatisticas_texto_corridas(e.corridasTime[1], t1, (int)sizeof t1);
        CONFERE(strcmp(t0, "1") == 0 && strcmp(t1, "0") == 0 && strstr(t0, "de") == NULL,
                "CORRERAM DO TRUCO: \"%s\" x \"%s\", esperado \"1\" x \"0\"", t0, t1);
    }
    destruirHistorico(h);
}

static void testar_nomes(void) {
    char n[NOME_TAMANHO] = "";
    int c;
    for (int i = 0; i < 20; i++) nome_inserir(n, 'a');
    CONFERE(nome_letras(n) == NOME_LETRAS_MAX && strlen(n) == NOME_LETRAS_MAX, "nome passou de %d letras: %d",
            NOME_LETRAS_MAX, nome_letras(n));
    n[0] = '\0';
    for (int i = 0; i < 20; i++) nome_inserir(n, 0xE3);   /* ã: 2 bytes cada */
    CONFERE(nome_letras(n) == NOME_LETRAS_MAX && strlen(n) == 2 * NOME_LETRAS_MAX && strlen(n) < sizeof n,
            "14 letras acentuadas nao cabem: %d letras, %d bytes", nome_letras(n), (int)strlen(n));
    snprintf(n, sizeof n, "Zé");
    CONFERE(nome_inserir(n, 0x1F600) == 0 && nome_inserir(n, 0x2192) == 0 && strcmp(n, "Zé") == 0,
            "emoji ou seta entrou no nome");
    CONFERE(nome_apagar(n) == 1 && strcmp(n, "Z") == 0, "apagar nao tirou o acento inteiro: \"%s\"", n);
    snprintf(n, sizeof n, "   ");
    nome_arrumar(n, "Kiko");
    CONFERE(strcmp(n, "Kiko") == 0, "nome so de espacos nao voltou ao padrao: \"%s\"", n);
    snprintf(n, sizeof n, "  Dona Bete ");
    nome_arrumar(n, "Kiko");
    CONFERE(strcmp(n, "Dona Bete") == 0, "espacos das pontas ficaram: \"%s\"", n);

    /* cursor no meio da palavra, com acentos dos dois lados */
    snprintf(n, sizeof n, "Jo");
    c = nome_byte_da_letra(n, 1);
    CONFERE(nome_inserir_em(n, &c, 0xE3) && strcmp(n, "Jão") == 0 && c == 3, "inserir no meio: \"%s\" cursor %d", n, c);
    CONFERE(nome_apagar_antes(n, &c) && strcmp(n, "Jo") == 0 && c == 1, "backspace no meio: \"%s\" cursor %d", n, c);
    snprintf(n, sizeof n, "Zé Ná");
    c = nome_byte_da_letra(n, 3);   /* antes do N */
    CONFERE(c == 4 && nome_letra_do_byte(n, c) == 3, "letra 3 de \"Zé Ná\" no byte %d", c);
    c = nome_cursor_andar(n, c, -2);
    CONFERE(c == 1, "duas letras para a esquerda pularam o acento errado (%d)", c);
    CONFERE(nome_apagar_depois(n, c) && strcmp(n, "Z Ná") == 0, "delete nao tirou o é inteiro: \"%s\"", n);
    CONFERE(nome_cursor_valido(n, 4) == 3, "cursor no meio do á nao foi consertado (%d)", nome_cursor_valido(n, 4));
    CONFERE(nome_cursor_andar(n, 0, -5) == 0 && nome_cursor_andar(n, 0, 99) == (int)strlen(n), "cursor passou das pontas");
    c = (int)strlen(n);
    CONFERE(nome_apagar_depois(n, c) == 0, "delete no fim apagou algo");
    c = 0;
    CONFERE(nome_apagar_antes(n, &c) == 0, "backspace no comeco apagou algo");
    /* cheio: 14 letras, inserir no meio e recusado e o cursor fica */
    for (n[0] = '\0'; nome_inserir(n, 0xE7); ) { }
    c = nome_byte_da_letra(n, 5);
    CONFERE(nome_inserir_em(n, &c, 'x') == 0 && c == 10 && nome_letras(n) == NOME_LETRAS_MAX, "nome cheio aceitou letra");
    for (int k = 0; k < 2000; k++) {   /* edicao aleatoria: o texto nunca fica com UTF-8 quebrado */
        int op = rand() % 4, ok = 1;
        if (op == 0) nome_inserir_em(n, &c, rand() % 2 ? 'a' + rand() % 26 : 0xC0 + rand() % 64);
        else if (op == 1) nome_apagar_antes(n, &c);
        else if (op == 2) nome_apagar_depois(n, c);
        else c = nome_cursor_andar(n, c, rand() % 5 - 2);
        for (int b = 0; n[b]; b++) {
            unsigned char x = (unsigned char)n[b];
            if (x >= 0xC0) ok = ok && ((unsigned char)n[b + 1] & 0xC0) == 0x80;
            if ((x & 0xC0) == 0x80) ok = ok && b > 0 && (unsigned char)n[b - 1] >= 0xC0;
        }
        CONFERE(ok && nome_letras(n) <= NOME_LETRAS_MAX && c == nome_cursor_valido(n, c),
                "edicao %d quebrou o UTF-8 ou o cursor (\"%s\", %d)", k, n, c);
        if (!ok) break;
    }
    testar_taxa_de_corrida();
}

/* O caminho inteiro: menu (editar nomes) -> abertura -> partida ate o fim
   -> fim -> jogar de novo -> menu com os mesmos nomes -> segunda partida do
   zero, ate o fim. */
/* MURAL no menu: aberto, o menu para (JOGAR e SAIR nao valem); o
   clique que abre nao fecha, e o que fecha fica preso (nao cai no menu). */
/* O RETRATO E DA CADEIRA: com os quatro nomes trocados de lugar (e depois
   com nomes de outras pessoas), cada campo do menu vai para o mesmo
   assento e o assento mostra sempre o mesmo retrato. A conta e a do jogo
   (recurso_retrato usa retrato_do_assento). */
static void testar_retrato_do_assento(PartidaGui *p) {
    static Jogo j;
    /* Azul/J1, Vermelho/J1, Azul/J2, Vermelho/J2 = assentos 0, 1, 2, 3 = p1 a p4 */
    const int campos[4] = { CAMPO_ASSENTO_0, CAMPO_ASSENTO_1, CAMPO_ASSENTO_2, CAMPO_ASSENTO_3 };
    const char *rodadas[3][4] = {
        { "Seu Bigode", "Dona Marlene", "Tonhão", "Kiko" },
        { "Kiko", "Tonhão", "Dona Marlene", "Seu Bigode" },   /* os quatro trocados */
        { "Zé", "Ana", "Bia", "Lu" },
    };
    int ok = 1;
    for (int r = 0; r < 3; r++) {
        jogo_iniciar(&j, p);
        for (int k = 0; k < 4; k++) snprintf(j.campo[campos[k]], NOME_TAMANHO, "%s", rodadas[r][k]);
        soltar(&j);
        jogo_jogar(&j);
        CONFERE(j.tela == JOGO_ABERTURA, "retrato: o JOGAR nao comecou a partida");
        for (int k = 0; k < 4; k++) {
            int s = jogo_assento_do_campo(campos[k]);
            if (s != k || strcmp(partida_nome(s), rodadas[r][k]) != 0 || retrato_do_assento(s) != k + 1) ok = 0;
            CONFERE(s == k, "retrato: o campo %d foi para o assento %d (esperado %d)", campos[k], s, k);
            CONFERE(strcmp(partida_nome(s), rodadas[r][k]) == 0, "retrato: o assento %d ficou com \"%s\"", s, partida_nome(s));
            CONFERE(retrato_do_assento(s) == k + 1, "retrato: o assento %d mostra p%d (esperado p%d)", s,
                    retrato_do_assento(s), k + 1);
        }
    }
    printf("Retrato da cadeira: 3 jogos de nomes (os quatro trocados e outros), p1 a p4 fixos  %s\n", ok ? "ok" : "FALHOU");
}

static int totMural;
static void testar_mural(PartidaGui *p) {
    static Jogo j;
    jogo_iniciar(&j, p);
    jogo_focar(&j, CAMPO_ASSENTO_1);
    CONFERE(jogo_abrir_mural(&j) == 1 && j.vendoMural && j.foco == -1, "mural nao abriu (ou ficou no campo)");
    CONFERE(jogo_fechar_mural(&j) == 0 && j.vendoMural, "o clique que abriu o mural fechou ele");
    soltar(&j);
    jogo_jogar(&j);
    jogo_sair(&j);
    CONFERE(j.tela == JOGO_MENU, "com o mural aberto, JOGAR ou SAIR valeu");
    jogo_atualizar(&j, 0.1f);
    CONFERE(j.tempoMural > 0.09f, "o tempo da entrada do mural nao andou");
    CONFERE(jogo_abrir_mural(&j) == 0, "mural abriu duas vezes");
    CONFERE(jogo_fechar_mural(&j) == 1 && !j.vendoMural, "mural nao fechou");
    jogo_jogar(&j);   /* o mesmo clique que fechou: preso */
    CONFERE(j.tela == JOGO_MENU, "o clique que fechou o mural caiu no JOGAR");
    soltar(&j);
    jogo_jogar(&j);
    CONFERE(j.tela == JOGO_ABERTURA, "depois de soltar, o JOGAR nao valeu");
    CONFERE(jogo_abrir_mural(&j) == 0, "mural abriu fora do menu");
    totMural++;
    printf("Mural no menu: abre, para o menu, o clique que fecha fica preso  %s\n", totMural ? "ok" : "FALHOU");
}

static void testar_jogo(PartidaGui *p) {
    static Jogo j;
    int ok;
    jogo_iniciar(&j, p);
    CONFERE(j.tela == JOGO_MENU && strcmp(j.campo[CAMPO_TIME_AZUL], "Time Azul") == 0 &&
            strcmp(j.campo[CAMPO_ASSENTO_1], "Dona Marlene") == 0, "menu nao comecou com os padroes");
    /* troca o jogador do assento 0 por "Zé" e esvazia o do assento 2 */
    jogo_focar(&j, CAMPO_ASSENTO_0);
    while (jogo_apagar(&j)) { }
    jogo_digitar(&j, 'Z');
    jogo_digitar(&j, 0xE9);
    jogo_proximo_campo(&j, 0);
    CONFERE(j.foco == CAMPO_ASSENTO_2, "TAB nao foi ao proximo campo (%d)", j.foco);
    while (jogo_apagar(&j)) { }
    jogo_proximo_campo(&j, 1);   /* Shift+TAB: volta, e o vazio volta ao padrao */
    CONFERE(j.foco == CAMPO_ASSENTO_0 && strcmp(j.campo[CAMPO_ASSENTO_2], "Tonhão") == 0,
            "campo vazio nao voltou ao padrao (\"%s\")", j.campo[CAMPO_ASSENTO_2]);
    jogo_focar(&j, CAMPO_TIME_VERMELHO);
    while (jogo_apagar(&j)) { }
    for (const char *c = "Os Ptos"; *c; c++) jogo_digitar(&j, *c);
    /* o cursor do menu: clique entre o P e o t, digita o a; Home, Delete,
       End, setas */
    jogo_clicar(&j, CAMPO_TIME_VERMELHO, 4);
    jogo_digitar(&j, 'a');
    CONFERE(strcmp(j.campo[CAMPO_TIME_VERMELHO], "Os Patos") == 0, "clique no meio nao inseriu ali: \"%s\"",
            j.campo[CAMPO_TIME_VERMELHO]);
    jogo_cursor_inicio(&j);
    jogo_apagar_frente(&j);
    jogo_digitar(&j, 'O');
    jogo_cursor_fim(&j);
    jogo_mover_cursor(&j, -1);
    jogo_apagar(&j);
    jogo_digitar(&j, 'o');
    jogo_mover_cursor(&j, 1);
    CONFERE(strcmp(j.campo[CAMPO_TIME_VERMELHO], "Os Patos") == 0 && j.cursor == 8,
            "Home/Delete/End/setas no menu: \"%s\" cursor %d", j.campo[CAMPO_TIME_VERMELHO], j.cursor);

    jogo_jogar(&j);
    CONFERE(j.tela == JOGO_ABERTURA, "JOGAR nao levou a abertura");
    CONFERE(strcmp(p->mesa.jogadores[0].nome, "Zé") == 0 && strcmp(partida_nome(0), "Zé") == 0 &&
            strcmp(partida_nome_do_time(1), "Os Patos") == 0, "os nomes nao chegaram a partida (\"%s\")",
            p->mesa.jogadores[0].nome);
    jogo_atualizar(&j, 0.016f);
    soltar(&j);   /* o clique do JOGAR ja foi solto */
    if (j.tela == JOGO_ABERTURA) jogo_pular_abertura(&j);
    CONFERE(j.tela == JOGO_PARTIDA, "a abertura nao levou a partida (tela %d)", (int)j.tela);

    /* ESC no meio da partida: o painel para tudo; Nao segue de onde estava;
       Sim volta ao menu com os nomes, e JOGAR comeca outra do zero */
    for (int k = 0; k < 200 && p->estado != PARTIDA_VEZ_DO_JOGADOR; k++) jogo_atualizar(&j, 0.05f);
    {
        float t = p->tempoNoEstado;
        EstadoPartida e = p->estado;
        jogo_perguntar_saida(&j);
        jogo_atualizar(&j, 1.0f);
        CONFERE(j.perguntandoSair && p->tempoNoEstado == t && p->estado == e, "a partida andou com o painel do ESC");
        jogo_responder_saida(&j, 0);
        CONFERE(j.tela == JOGO_PARTIDA && !j.perguntandoSair, "Nao no painel do ESC saiu da partida");
        jogo_atualizar(&j, 0.05f);
        CONFERE(p->tempoNoEstado > t, "a partida nao voltou a andar depois do Nao");
        jogo_perguntar_saida(&j);
        jogo_responder_saida(&j, 1);
        CONFERE(j.tela == JOGO_MENU && strcmp(j.campo[CAMPO_ASSENTO_0], "Zé") == 0, "Sim no painel do ESC nao voltou ao menu");
        conferir_clique_preso(&j, JOGO_MENU, "o SIM do ESC");
        jogo_jogar(&j);
        CONFERE(partida_pontos(p, 0) == 0 && partida_pontos(p, 1) == 0 && p->mesa.numeroDaRodada == 1,
                "depois do ESC a partida nova nao comecou do zero");
        soltar(&j);   /* o clique do JOGAR ja foi solto */
        jogo_pular_abertura(&j);
    }
    jogar_pelo_jogo(&j);
    ok = j.tela == JOGO_FIM && p->estado == PARTIDA_FIM_PARTIDA &&
         partida_pontos(p, p->duplaVencedoraPartida) == PONTOS_PARA_VENCER;
    CONFERE(ok, "a primeira partida nao chegou ao fim (tela %d, estado %d)", (int)j.tela, (int)p->estado);

    testar_var(&j);   /* o VAR pela tela de fim: a partida inteira */

    /* MENU PRINCIPAL: volta ao menu com os nomes, e o clique que o abriu
       nao joga (era o defeito: o JOGAR do menu fica quase no lugar do botao
       do fim) */
    soltar(&j);
    jogo_menu_principal(&j);
    CONFERE(j.tela == JOGO_MENU && strcmp(j.campo[CAMPO_ASSENTO_0], "Zé") == 0 &&
            strcmp(j.campo[CAMPO_TIME_VERMELHO], "Os Patos") == 0, "menu principal perdeu os nomes");
    conferir_clique_preso(&j, JOGO_MENU, "o MENU PRINCIPAL");
    jogo_focar(&j, CAMPO_ASSENTO_3);   /* agora da para trocar um nome */
    while (jogo_apagar(&j)) { }
    for (const char *c = "Lia"; *c; c++) jogo_digitar(&j, *c);
    jogo_jogar(&j);
    CONFERE(partida_pontos(p, 0) == 0 && partida_pontos(p, 1) == 0 && p->mesa.numeroDaRodada == 1 && j.partidas == 3 &&
                strcmp(partida_nome(3), "Lia") == 0,
            "a segunda partida nao comecou do zero com o nome novo (%d x %d, mao %d, \"%s\")", partida_pontos(p, 0),
            partida_pontos(p, 1), p->mesa.numeroDaRodada, partida_nome(3));
    conferir_clique_preso(&j, JOGO_ABERTURA, "o JOGAR");
    soltar(&j);   /* o clique do JOGAR ja foi solto */
    jogo_pular_abertura(&j);
    {   /* o VAR no meio da partida: a partida para enquanto ele esta aberto */
        for (int k = 0; k < 4000 && (p->estado != PARTIDA_VEZ_DO_JOGADOR || verificarHistoricoVazio(p->historico)); k++) {
            jogo_atualizar(&j, 0.05f);
            if (p->tempoNoEstado >= partida_trava(p)) {
                if (p->estado == PARTIDA_VEZ_DO_JOGADOR) partida_jogar_carta(p, 0);
                else partida_confirmar(p);
            }
        }
        {
            float t = p->tempoNoEstado;
            CONFERE(jogo_abrir_var(&j), "o VAR nao abriu na vez de jogar");
            jogo_atualizar(&j, 1.0f);
            CONFERE(p->tempoNoEstado == t, "a partida andou com o VAR aberto");
            jogo_fechar_var(&j);
        }
    }
    jogar_pelo_jogo(&j);
    CONFERE(j.tela == JOGO_FIM, "a segunda partida nao chegou ao fim (tela %d)", (int)j.tela);

    /* REVANCHE: os mesmos nomes, direto para a abertura e uma partida do zero */
    soltar(&j);
    jogo_revanche(&j);
    CONFERE(j.tela == JOGO_ABERTURA && j.partidas == 4 && partida_pontos(p, 0) == 0 && partida_pontos(p, 1) == 0 &&
                strcmp(partida_nome(3), "Lia") == 0 && strcmp(partida_nome_do_time(1), "Os Patos") == 0,
            "a revanche nao comecou do zero com os mesmos nomes (tela %d)", (int)j.tela);
    conferir_clique_preso(&j, JOGO_ABERTURA, "a REVANCHE");
    soltar(&j);   /* o clique do JOGAR ja foi solto */
    jogo_pular_abertura(&j);
    jogar_apertando_botoes(&j);   /* a revanche apertando todo botao aceso */
    CONFERE(j.tela == JOGO_FIM, "a revanche nao chegou ao fim (tela %d)", (int)j.tela);
    /* mais revanches ate cada botao ter sido apertado aceso (o sorteio do
       baralho decide quando cada pedido aparece) */
    for (int extra = 0; extra < 8 && !(totApertados[BOTAO_CORRER] && totApertados[BOTAO_AUMENTAR] &&
                                       totVarNaResposta && totApertados[BOTAO_ACEITAR]); extra++) {
        soltar(&j);
        jogo_revanche(&j);
        soltar(&j);
        jogo_pular_abertura(&j);
        jogar_apertando_botoes(&j);
        CONFERE(j.tela == JOGO_FIM, "a revanche %d nao chegou ao fim (tela %d)", extra + 2, (int)j.tela);
    }
    printf("Botoes acesos apertados: VAR %d na vez e %d na resposta | PEDIR %d | ACEITAR %d | PEDIR MAIS %d | "
           "CORRER %d | apagados conferidos %d\n", totVarNaVez, totVarNaResposta, totApertados[BOTAO_PEDIR],
           totApertados[BOTAO_ACEITAR], totApertados[BOTAO_AUMENTAR], totApertados[BOTAO_CORRER], totApagadosConferidos);
    CONFERE(totVarNaVez > 0 && totVarNaResposta > 0 && totApertados[BOTAO_PEDIR] > 0 && totApertados[BOTAO_ACEITAR] > 0 &&
                totApertados[BOTAO_AUMENTAR] > 0 && totApertados[BOTAO_CORRER] > 0,
            "faltou apertar algum botao aceso (VAR na vez %d, na resposta %d)", totVarNaVez, totVarNaResposta);
    soltar(&j);
    jogo_sair(&j);
    CONFERE(j.tela == JOGO_SAIR, "SAIR nao fechou o jogo");
    printf("Telas: menu -> partida -> ESC (nao, sim) -> menu -> partida -> fim -> menu principal -> outra partida -> fim "
           "-> revanche -> fim -> sair; clique preso conferido %d vezes  %s\n",
           totCliquesPresos, totPartidasPeloJogo >= 3 ? "ok" : "FALHOU");
}

int main(void) {
    static PartidaGui p;   /* static: nunca copiar, e a struct e grande */
    int falhasTotais = 0, terminaram = 0, vitorias[2] = { 0, 0 };
    Carta vira = { OUROS, QUATRO };   /* manilha = CINCO */

    srand(12345);
    conferirInventario = 1;
    for (int i = 0; i < 200; i++) {
        contadorT = p.contadorEventos;   /* o contador nunca volta a zero */
        terminaram += jogar_partida(&p, i);
        falhasTotais += p.falhas;
        if (p.duplaVencedoraPartida == 0 || p.duplaVencedoraPartida == 1) vitorias[p.duplaVencedoraPartida]++;
    }

    conferirInventario = 0;
    printf("Casos montados (vira 4 de ouros, manilha 5):\n");
    {   /* empate entre duplas: 3 x 3, os parceiros com 4 */
        Carta c[4] = { { ESPADAS, TRES }, { COPAS, TRES }, { PAUS, QUATRO }, { COPAS, QUATRO } };
        jogar_rodada_montada(&p, vira, c, "empate entre duplas (3 x 3)", EMPATE, 0, 1);
    }
    {   /* parceiros com cartas iguais: 3 e 3 contra 2 e 2 -> dupla 0 vence, fica o 1o 3 */
        Carta c[4] = { { ESPADAS, TRES }, { COPAS, DOIS }, { PAUS, TRES }, { OUROS, DOIS } };
        jogar_rodada_montada(&p, vira, c, "parceiros iguais (3 e 3 contra 2 e 2)", 0, 0, -1);
    }
    {   /* parceiros iguais dos dois lados e empate: destaca o 1o de cada dupla */
        Carta c[4] = { { ESPADAS, REI }, { COPAS, REI }, { PAUS, REI }, { OUROS, REI } };
        jogar_rodada_montada(&p, vira, c, "quatro reis (empate, 1o de cada dupla)", EMPATE, 0, 1);
    }
    {   /* manilha desempata pelo naipe: 5 de paus vence 5 de copas */
        Carta c[4] = { { COPAS, CINCO }, { PAUS, CINCO }, { ESPADAS, TRES }, { OUROS, TRES } };
        jogar_rodada_montada(&p, vira, c, "manilhas (5 de paus vence 5 de copas)", 1, 1, -1);
    }

    casos_de_truco(&p);
    testar_nomes();
    conferirInventario = 1;   /* as 40 cartas tambem nas partidas pelo jogo */
    testar_jogo(&p);
    testar_mural(&p);
    testar_retrato_do_assento(&p);
    conferirInventario = 0;
    testar_retomar(&p);
    partida_encerrar(&p);

    printf("\nRESUMO\n");
    printf("  partidas jogadas ate o fim : %d de 200\n", terminaram);
    printf("  vitorias por dupla interna : dupla 0 (Seu Bigode/Tonhão) %d | dupla 1 (Dona Marlene/Kiko) %d\n",
           vitorias[0], vitorias[1]);
    printf("  maos / rodadas             : %d / %d\n", totMaos, totRodadas);
    printf("  rodadas empatadas          : %d\n", totEmpates);
    printf("  parceiros com cartas iguais: %d\n", totParceirosIguais);
    printf("  maos empatadas (0 pontos)  : %d\n", totMaosEmpatadas);
    printf("  cliques bloqueados conferidos: %d\n", totTravas);
    printf("  giros da camera conferidos : %d de 90 graus | %d de 180 graus\n", totGiros90, totGiros180);
    printf("  distribuicoes              : %d puladas | %d inteiras\n", totPulos, totInteiras);
    printf("  recolhimentos              : %d pulados | %d inteiros\n", totRecolhePulos, totRecolheInteiros);
    printf("  anuncios do pedido         : %d pulados na permanencia | %d inteiros\n", totPulosAnuncio,
           totAnuncios - totPulosAnuncio);
    printf("  fins de mao                : %d adiantados pelo clique | %d sumiram sozinhos\n", totFimMaoAdiantado,
           totFimMaoSozinho);
    printf("  privacidade da mao conferida: %d vezes | giros que esperaram a mao baixar: %d\n", totPrivacidade,
           totAtrasos);
    printf("  truco: pedidos %d | aceites %d | aumentos %d | corridas %d | dozes aceitos %d\n",
           totPedidos, totAceites, totAumentos, totCorridas, totDozes);
    printf("  botao de pedir desativado conferido: %d vezes\n", totBotaoRecusado);
    printf("  40 cartas conferidas       : %d vezes | erradas: %d | saltos sem movimento: %d\n", totInventario,
           errosInventario, totSaltos);
    for (int e = 0; e < 32; e++)
        if (errosPorEstado[e]) printf("    estado %2d: %6d quadros errados, ex.: %s\n", e, errosPorEstado[e],
                                      exemploPorEstado[e]);
    printf("  historico conferido        : %d partidas | %d jogadas e eventos de aposta\n", totHistoricos,
           totLancesConferidos);
    printf("  ordem da rodada conferida  : %d vezes\n", totOrdens);
    printf("  VAR navegado               : %d rodadas (voltando e avancando)\n", totVarRodadas);
    printf("  estatisticas do fim        : %d partidas | %d corridas contadas | %d partidas sem truco\n", totEstatisticas,
           totCorridasVistas, totSemTruco);
    printf("  falhas de funcoes de src/  : %d\n", falhasTotais);
    printf("  erros do teste             : %d\n", erros);
    CONFERE(totEmpates > 0 && totParceirosIguais > 0, "faltou caso natural de empate ou parceiros iguais");
    CONFERE(totPulos > 0 && totInteiras > 0, "faltou distribuicao pulada ou inteira");
    CONFERE(totRecolhePulos > 0 && totRecolheInteiros > 0, "faltou recolhimento pulado ou inteiro");
    CONFERE(totPulosAnuncio > 0 && totAnuncios > totPulosAnuncio, "faltou anuncio pulado ou inteiro");
    CONFERE(totFimMaoAdiantado > 0 && totFimMaoSozinho > 0, "faltou fim de mao adiantado ou sozinho");
    CONFERE(totAceites > 0 && totAumentos > 0 && totCorridas > 0 && totDozes > 0 && totBotaoRecusado > 0,
            "faltou algum caso natural de truco");
    printf("%s\n", (erros == 0 && falhasTotais == 0 && terminaram == 200) ? "TUDO CERTO" : "FALHOU");
    return erros != 0 || falhasTotais != 0;
}
