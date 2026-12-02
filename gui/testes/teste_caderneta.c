/*
 * teste_caderneta.c - a caderneta do bar (src/caderneta.h) na interface,
 * pelo caderneta_gui.c e pela partida_gui.c, sem janela.
 *
 * Usa um arquivo SO DO TESTE (o caminho vem na linha de comando; o Makefile
 * passa output/teste_caderneta.txt), apagado no comeco e no fim: nunca a
 * caderneta.txt de quem joga. Confere:
 *  - sem caderneta (como no teste de 200 partidas e nas conferencias), nada
 *    e consultado nem gravado;
 *  - nome novo entra zerado e ja vai para o arquivo; nome repetido continua
 *    como estava; nome que o arquivo nao aceita (com |) e recusado sem
 *    estragar a mao dos outros, e o menu sabe disso antes (-2);
 *  - uma partida inteira (com truco aceito e corrido) soma, para cada um, as
 *    maos ganhas pela dupla, os pedidos e as corridas que ele fez (contados
 *    aqui, por fora, a cada mao) e uma partida jogada;
 *  - gravar e reler: fechar e abrir o arquivo devolve os mesmos numeros;
 *  - a segunda partida (revanche, na mesma caderneta) soma por cima;
 *  - o mural tem todos os fregueses, em ordem crescente de maos ganhas e,
 *    no empate, alfabetica;
 *  - arquivo estragado: nao abre, nada e gravado e ele fica intacto;
 *  - SALVAMENTO (src/salvamento.h, dos colegas): a interface grava a
 *    partida (o arquivo do teste, ao lado da caderneta) e o que ela grava
 *    o carregarPartida do terminal aceita: a mesa inicial, o fim de cada
 *    mao (mesmo placar, mesma proxima mao, mesmos nomes) e, no fim, a
 *    partida "encerrada" (que o terminal nao oferece continuar). Sem
 *    arquivo, nada e gravado.
 *
 * Rodar: make -C gui teste (sai com codigo 1 se algo falhar).
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "partida_gui.h"
#include "caderneta_gui.h"
#include "times_gui.h"
#include "salvamento.h"

static int erros = 0, conferidos = 0;
#define CONFERE(cond, ...) do { conferidos++; if (!(cond)) { erros++; if (erros <= 20) { printf("ERRO: "); printf(__VA_ARGS__); printf("\n"); } } } while (0)

static const char *JOGADORES[NUM_JOGADORES] = { "Seu Bigode", "Dona Marlene", "Tonhão", "Kiko" };

/* O que cada jogador deve ter somado, contado por fora a cada mao. */
typedef struct {
    unsigned long long partidas, maos, trucos, correu;
} Contas;
static Contas esperado[NUM_JOGADORES];

/* O partida.sav do teste (vazio = a partida nao grava) e quantos fins de
   mao o carregarPartida aceitou. */
static char arqSav[300];
static int savesConferidos;

/* O arquivo que a interface acabou de gravar, lido pelo modulo do terminal
   (carregarPartida): tem que devolver a mesma mesa. */
static void conferir_salvamento(const PartidaGui *p, const char *quando) {
    Mesa lida;
    tp_listad *var = NULL;
    int ok = carregarPartida(arqSav, &lida, &var);
    CONFERE(ok, "%s: o terminal nao aceitou o arquivo da interface", quando);
    if (ok) {
        int nomes = 1;
        for (int s = 0; s < NUM_JOGADORES; s++) nomes &= strcmp(lida.jogadores[s].nome, p->mesa.jogadores[s].nome) == 0;
        CONFERE(nomes && lida.pontosDupla1 == p->mesa.pontosDupla1 && lida.pontosDupla2 == p->mesa.pontosDupla2 &&
                    lida.numeroDaRodada == p->mesa.numeroDaRodada,
                "%s: o arquivo tem %d x %d na mao %d; a interface, %d x %d na mao %d", quando, lida.pontosDupla1,
                lida.pontosDupla2, lida.numeroDaRodada, p->mesa.pontosDupla1, p->mesa.pontosDupla2, p->mesa.numeroDaRodada);
        savesConferidos++;
    }
    destruirHistorico(var);
}

static void definir_nomes(void) {
    char times[2][NOME_TAMANHO] = { "Time Azul", "Time Vermelho" }, jogadores[NUM_JOGADORES][NOME_TAMANHO];
    for (int s = 0; s < NUM_JOGADORES; s++) snprintf(jogadores[s], NOME_TAMANHO, "%s", JOGADORES[s]);
    partida_definir_nomes((const char (*)[NOME_TAMANHO])times, (const char (*)[NOME_TAMANHO])jogadores);
}

/* Joga uma partida inteira direto na partida_gui (ja iniciada): pede truco
   de vez em quando e responde alternando aceitar, correr e aumentar.
   Conta, a cada evento e a cada fim de mao, o que a caderneta deve somar. */
static void jogar_partida(PartidaGui *p) {
    unsigned visto = p->contadorEventos;
    int estadoAntes = p->estado, resposta = 0;
    for (int passo = 0; passo < 400000 && p->estado != PARTIDA_FIM_PARTIDA; passo++) {
        partida_atualizar(p, 0.05f);
        if (p->contadorEventos != visto) {
            visto = p->contadorEventos;
            /* PEDIU e AUMENTOU sao pedidos (truco, seis, doze) de quem fez */
            if (p->ultimoEvento.tipo == EVENTO_PEDIU || p->ultimoEvento.tipo == EVENTO_AUMENTOU)
                esperado[p->ultimoEvento.assento].trucos++;
            if (p->ultimoEvento.tipo == EVENTO_CORREU) esperado[p->ultimoEvento.assento].correu++;
        }
        if ((int)p->estado != estadoAntes) {
            estadoAntes = p->estado;
            /* a mao acabou: os dois da dupla vencedora ganham uma mao */
            if (p->estado == PARTIDA_FIM_MAO && (p->duplaVencedoraMao == 0 || p->duplaVencedoraMao == 1)) {
                esperado[p->duplaVencedoraMao].maos++;
                esperado[p->duplaVencedoraMao + 2].maos++;
            }
            /* o fim de cada mao (menos a ultima, que ja sai "encerrada")
               foi gravado e o terminal aceita */
            if (p->estado == PARTIDA_FIM_MAO && arqSav[0] && p->duplaVencedoraPartida < 0 &&
                p->mesa.pontosDupla1 < PONTOS_PARA_VENCER && p->mesa.pontosDupla2 < PONTOS_PARA_VENCER)
                conferir_salvamento(p, "fim da mao");
        }
        if (p->tempoNoEstado < partida_trava(p)) continue;
        if (p->estado == PARTIDA_VEZ_DO_JOGADOR) {
            if (rand() % 6 == 0 && partida_pode_pedir(p, NULL) && partida_pedir_truco(p)) continue;
            partida_jogar_carta(p, 0);
        } else if (p->estado == PARTIDA_RESPOSTA) {
            RespostaTruco r = (RespostaTruco)(resposta++ % 3);
            if (r == RESPOSTA_AUMENTAR && !partida_pode_pedir(p, NULL)) r = RESPOSTA_ACEITAR;
            partida_responder(p, r);
        } else {
            partida_confirmar(p);
        }
    }
    CONFERE(p->estado == PARTIDA_FIM_PARTIDA, "a partida nao chegou ao fim");
    for (int s = 0; s < NUM_JOGADORES; s++) esperado[s].partidas++;
}

static void conferir_contas(const char *quando) {
    for (int s = 0; s < NUM_JOGADORES; s++) {
        FreguesAVL f;
        int achou = cadgui_consultar(JOGADORES[s], &f);
        CONFERE(achou == 1, "%s: %s nao esta na caderneta", quando, JOGADORES[s]);
        if (achou != 1) continue;
        CONFERE(f.partidas_jogadas == esperado[s].partidas && f.maos_ganhas == esperado[s].maos &&
                    f.trucos_pedidos == esperado[s].trucos && f.vezes_correu == esperado[s].correu,
                "%s: %s tem %llu partidas, %llu maos, %llu pedidos, %llu corridas; esperado %llu, %llu, %llu, %llu",
                quando, JOGADORES[s], f.partidas_jogadas, f.maos_ganhas, f.trucos_pedidos, f.vezes_correu,
                esperado[s].partidas, esperado[s].maos, esperado[s].trucos, esperado[s].correu);
    }
}

static int existe(const char *arquivo) {
    FILE *f = fopen(arquivo, "r");
    if (f) fclose(f);
    return f != NULL;
}

static void conferir_mural(int quantos) {
    static FreguesAVL m[64];
    int n = cadgui_mural(m, 64);
    CONFERE(n == quantos, "mural com %d fregueses, esperado %d", n, quantos);
    for (int i = 1; i < n; i++) {
        int ordem = m[i - 1].maos_ganhas < m[i].maos_ganhas ||
                    (m[i - 1].maos_ganhas == m[i].maos_ganhas && strcmp(m[i - 1].nome, m[i].nome) < 0);
        CONFERE(ordem, "mural fora de ordem: %s (%llu) antes de %s (%llu)", m[i - 1].nome, m[i - 1].maos_ganhas,
                m[i].nome, m[i].maos_ganhas);
    }
    for (int s = 0; s < NUM_JOGADORES; s++) {
        int achou = 0;
        for (int i = 0; i < n; i++) achou |= strcmp(m[i].nome, JOGADORES[s]) == 0;
        CONFERE(achou, "mural sem %s", JOGADORES[s]);
    }
}

int main(int argc, char **argv) {
    static PartidaGui partida;
    const char *arquivo = argc > 1 ? argv[1] : "teste_caderneta.txt";
    char estragado[300], lido[256], arqTimes[300];
    const char *trocadosFechado[4] = { "A", "B", "C", "D" };
    FreguesAVL f;
    int maosPrimeira[NUM_JOGADORES];
    srand(4242);
    /* o arquivo de quem joga se chama caderneta.txt: o teste nunca usa esse */
    CONFERE(strstr(arquivo, "teste") != NULL, "o arquivo do teste precisa ser so do teste: %s", arquivo);
    remove(arquivo);
    /* o arquivo dos times do teste, ao lado (como o times_gui.txt do jogo) */
    snprintf(arqTimes, sizeof arqTimes, "%s.times", arquivo);
    remove(arqTimes);
    CONFERE(times_gui_abrir(arqTimes) == 0 && !times_gui_tem_destaque(), "times: arquivo novo, vazio e sem destaque");

    /* SEM CADERNETA: nada e consultado nem gravado */
    CONFERE(cadgui_estado() == CADGUI_FECHADA, "a caderneta comeca fechada");
    CONFERE(cadgui_consultar("Kiko", NULL) == -1 && cadgui_registrar_nome("Kiko") == -1, "sem caderneta, nada muda");

    /* ARQUIVO QUE NAO EXISTE: caderneta vazia (main.c 569) */
    CONFERE(cadgui_abrir(arquivo) == 1 && cadgui_estado() == CADGUI_ABERTA, "abrir %s (ainda nao existe)", arquivo);
    CONFERE(cadgui_mural(&f, 1) == 0, "caderneta nova vazia");

    /* NOME NOVO: entra zerado e ja grava */
    CONFERE(cadgui_consultar("Seu Bigode", NULL) == 0, "Seu Bigode ainda e novo");
    CONFERE(cadgui_registrar_nome("Seu Bigode") == 1, "Seu Bigode entra");
    CONFERE(cadgui_consultar("Seu Bigode", &f) == 1 && f.partidas_jogadas == 0 && f.maos_ganhas == 0 &&
                f.trucos_pedidos == 0 && f.vezes_correu == 0, "Seu Bigode entra zerado");
    CONFERE(existe(arquivo), "o nome novo ja foi gravado no arquivo");
    /* NOME REPETIDO: continua como estava */
    CONFERE(cadgui_registrar_nome("Seu Bigode") == 0, "Seu Bigode repetido nao entra de novo");
    /* dois fregueses que nao jogam: o empate do mural e alfabetico */
    CONFERE(cadgui_registrar_nome("Zeca") == 1 && cadgui_registrar_nome("Ana") == 1, "Zeca e Ana entram");
    /* NOME RECUSADO pelo arquivo (o | separa as colunas) */
    CONFERE(cadgui_consultar("Bar|ra", NULL) == -2, "o menu avisa que o nome com | nao entra");
    CONFERE(cadgui_registrar_nome("Bar|ra") == -1 && cadgui_consultar("Bar|ra", NULL) == -2, "nome com | recusado");
    CONFERE(cadgui_consultar("Kiko", NULL) == 0, "nome sem | continua novo");

    /* PRIMEIRA PARTIDA: o menu manda os nomes e a partida_iniciar cadastra
       (Seu Bigode ja era; os outros tres entram zerados) */
    definir_nomes();
    /* o partida.sav do teste, ao lado da caderneta do teste */
    snprintf(arqSav, sizeof arqSav, "%s.sav", arquivo);
    remove(arqSav);
    partida_arquivo_salvamento(arqSav);
    partida_iniciar(&partida);
    for (int s = 0; s < NUM_JOGADORES; s++)
        CONFERE(cadgui_consultar(JOGADORES[s], NULL) == 1, "%s cadastrado no comeco da partida", JOGADORES[s]);
    /* main.c 693: a mesa inicial ja esta gravada, em andamento, 0 x 0 */
    CONFERE(salvamento_disponivel(arqSav), "a mesa inicial foi gravada (%s)", arqSav);
    conferir_salvamento(&partida, "mesa inicial");
    jogar_partida(&partida);
    /* main.c 717-719: a ultima mao grava a partida "encerrada": o terminal
       nao oferece continuar (e o carregarPartida recusa) */
    CONFERE(existe(arqSav) && !salvamento_disponivel(arqSav), "a partida acabou: o arquivo esta encerrado");
    {
        Mesa lida;
        tp_listad *var = NULL;
        CONFERE(!carregarPartida(arqSav, &lida, &var), "partida encerrada nao se carrega");
        destruirHistorico(var);
    }
    CONFERE(savesConferidos >= 3, "o terminal aceitou so %d gravacoes da interface", savesConferidos);
    conferir_contas("primeira partida");
    for (int s = 0; s < NUM_JOGADORES; s++) maosPrimeira[s] = (int)esperado[s].maos;
    /* O TIME DE CADA UM (times_gui, o arquivo so da interface): gravado no
       fim da partida, junto com a caderneta; os quatro em destaque */
    for (int s = 0; s < NUM_JOGADORES; s++) {
        CONFERE(times_gui_time(JOGADORES[s]) == s % 2, "%s no time %d", JOGADORES[s], s % 2);
        CONFERE(times_gui_destacado(JOGADORES[s]), "%s em destaque depois da partida", JOGADORES[s]);
    }
    CONFERE(times_gui_time("Zeca") == -1 && !times_gui_destacado("Zeca"), "Zeca nao jogou: sem time e sem destaque");
    CONFERE(existe(arqTimes), "o arquivo dos times foi gravado");
    CONFERE(esperado[0].maos + esperado[1].maos > 0, "a partida teve maos ganhas");
    CONFERE(esperado[0].trucos + esperado[1].trucos + esperado[2].trucos + esperado[3].trucos > 0, "a partida teve truco");
    CONFERE(esperado[0].correu + esperado[1].correu + esperado[2].correu + esperado[3].correu > 0, "alguem correu");
    conferir_mural(6);

    /* GRAVAR E RELER: fecha, abre o mesmo arquivo e os numeros continuam */
    cadgui_fechar();
    CONFERE(cadgui_estado() == CADGUI_FECHADA, "fechada");
    CONFERE(cadgui_abrir(arquivo) == 1, "reabrir %s", arquivo);
    conferir_contas("depois de reler o arquivo");
    CONFERE(cadgui_consultar("Zeca", &f) == 1 && f.maos_ganhas == 0, "Zeca continua, zerado");
    /* FECHAR E ABRIR O JOGO: as cores continuam, o destaque nao (sessao nova) */
    times_gui_fechar();
    CONFERE(times_gui_abrir(arqTimes) == NUM_JOGADORES, "o arquivo dos times relido (%s)", arqTimes);
    for (int s = 0; s < NUM_JOGADORES; s++)
        CONFERE(times_gui_time(JOGADORES[s]) == s % 2, "%s continua no time %d depois de reabrir", JOGADORES[s], s % 2);
    CONFERE(!times_gui_tem_destaque() && !times_gui_destacado("Kiko"), "jogo aberto do zero: ninguem em destaque");

    /* SEGUNDA PARTIDA (revanche: o clique no fim comeca outra com os mesmos
       nomes): soma por cima, na mesma caderneta */
    partida_atualizar(&partida, 1.0f);   /* passa a trava da tela do fim */
    CONFERE(partida_confirmar(&partida) == 1, "revanche");
    jogar_partida(&partida);
    conferir_contas("segunda partida");
    for (int s = 0; s < NUM_JOGADORES; s++)
        CONFERE(esperado[s].maos > (unsigned long long)maosPrimeira[s] || esperado[s ^ 1].maos > 0,
                "a segunda partida somou maos (%s)", JOGADORES[s]);
    CONFERE(cadgui_consultar("Kiko", &f) == 1 && f.partidas_jogadas == 2, "duas partidas para Kiko");
    conferir_mural(6);
    {
        FreguesAVL m[8];
        int n = cadgui_mural(m, 8);
        CONFERE(n >= 2 && strcmp(m[0].nome, "Ana") == 0 && strcmp(m[1].nome, "Zeca") == 0,
                "Ana e Zeca (0 maos) abrem o mural, nessa ordem");
    }
    cadgui_fechar();

    /* ARQUIVO ESTRAGADO: nao abre, nada e gravado, ele fica como estava */
    snprintf(estragado, sizeof estragado, "%s.estragado", arquivo);
    {
        FILE *a = fopen(estragado, "w");
        if (a) {
            fputs("# CADERNETA_TRUCO_BAR_DO_PATO\nisto nao e uma linha valida\n", a);
            fclose(a);
        }
    }
    CONFERE(cadgui_abrir(estragado) == 0 && cadgui_estado() == CADGUI_ILEGIVEL, "arquivo estragado nao abre");
    CONFERE(cadgui_registrar_nome("Kiko") == -1, "com o arquivo estragado, nada e gravado");
    /* SEM ARQUIVO DE SALVAMENTO (testes e conferencias): nada e gravado */
    partida_arquivo_salvamento(NULL);
    remove(arqSav);
    partida_iniciar(&partida);   /* uma partida sem caderneta: nao grava */
    CONFERE(!existe(arqSav), "sem arquivo de salvamento, a partida nao grava");
    {
        FILE *a = fopen(estragado, "r");
        lido[0] = '\0';
        if (a) {
            size_t n = fread(lido, 1, sizeof lido - 1, a);
            lido[n] = '\0';
            fclose(a);
        }
    }
    CONFERE(strcmp(lido, "# CADERNETA_TRUCO_BAR_DO_PATO\nisto nao e uma linha valida\n") == 0,
            "o arquivo estragado ficou intacto");
    cadgui_fechar();
    partida_encerrar(&partida);
    remove(estragado);
    remove(arquivo);

    /* VALE O ULTIMO TIME: os mesmos nomes em outras cadeiras */
    {
        const char *trocados[4] = { "Kiko", "Seu Bigode", "Dona Marlene", "Tonhão" };
        CONFERE(times_gui_registrar_partida(trocados) == 1, "registrar a partida com os nomes trocados");
        times_gui_fechar();
        times_gui_abrir(arqTimes);
        CONFERE(times_gui_time("Kiko") == 0 && times_gui_time("Seu Bigode") == 1 && times_gui_time("Dona Marlene") == 0 &&
                    times_gui_time("Tonhão") == 1, "vale o ultimo time de cada nome");
    }
    /* ARQUIVO DOS TIMES ESTRAGADO: as linhas ruins sao puladas, nada quebra;
       AUSENTE: tudo neutro */
    {
        FILE *a = fopen(arqTimes, "w");
        if (a) {
            fputs("lixo sem formato\n2|Time que nao existe\n0|\n|Kiko\n1|Ana\n\x01\x02\x03\n", a);
            for (int i = 0; i < 300; i++) fputc('x', a);   /* uma linha comprida demais */
            fputs("\n0|Zeca", a);   /* a ultima linha sem quebra */
            fclose(a);
        }
        times_gui_fechar();
        CONFERE(times_gui_abrir(arqTimes) == 2, "do arquivo estragado so as 2 linhas boas");
        CONFERE(times_gui_time("Ana") == 1 && times_gui_time("Zeca") == 0 && times_gui_time("Kiko") == -1,
                "as linhas boas valem, as ruins nao");
        times_gui_fechar();
        remove(arqTimes);
        CONFERE(times_gui_abrir(arqTimes) == 0 && times_gui_time("Ana") == -1, "sem o arquivo: todos neutros");
        times_gui_fechar();
        CONFERE(times_gui_registrar_partida(trocadosFechado) == 0, "fechado, registrar nao grava");
        CONFERE(!existe(arqTimes), "fechado, nenhum arquivo dos times");
    }
    remove(arqTimes);

    printf("Teste da caderneta (arquivo %s, apagado no fim)\n", arquivo);
    printf("  conferencias               : %d\n", conferidos);
    printf("  partida.sav aceitos        : %d (mesa inicial e fins de mao)\n", savesConferidos);
    for (int s = 0; s < NUM_JOGADORES; s++)
        printf("  %-14s             : %llu partidas, %llu maos, %llu pedidos, %llu corridas\n", JOGADORES[s],
               esperado[s].partidas, esperado[s].maos, esperado[s].trucos, esperado[s].correu);
    printf("  erros do teste             : %d\n", erros);
    printf(erros == 0 ? "TUDO CERTO\n" : "FALHOU\n");
    return erros == 0 ? 0 : 1;
}
