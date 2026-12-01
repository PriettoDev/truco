/*
 * teste_sons.c - cada evento chama o som certo, UMA vez (sons_partida.c,
 * sem raylib). Joga partidas inteiras pelo caminho do jogo (jogo_atualizar
 * a 60 quadros por segundo, com pedidos de truco) e conta, de um lado, o
 * que aconteceu na partida (contado pelos estados e pelas cartas) e, do
 * outro, os sons que sons_partida_quadro pediu. Tem de bater exatamente:
 *   deslize  = 13 por distribuicao (12 cartas e a vira) + 1 por jogada
 *              + as cartas que voltam ao monte no fim de cada rodada;
 *   pouso    = 1 por jogada;   vira = 1 por distribuicao (ao encostar);
 *   ponto    = 1 por "+N" que aparece na placa do fim da mao
 *              (ANIMA_FIM_MAO_MAIS0; no empate nao ha "+N");   mao subindo = 1 por vez e por resposta
 *              de quem tem cartas na mao;
 *   recolher = embaralhar = 1 por fim de mao;
 *   truco / seis / doze = 1 por anuncio do nivel;   vitoria = 1 por partida.
 * E nenhum som (fora o deslize, uma carta cada) duas vezes no mesmo quadro.
 * A carta sob o mouse e a musica do fim de partida sao conferidas a parte,
 * com roteiros (o mouse indo e vindo; o MURAL do menu, que nao a toca, e a
 * tela de fim com a vitoria tocando e depois sem ela).
 * Sai com 1 se algo falhar.
 */
#include <stdio.h>
#include <stdlib.h>
#include "../sons_partida.h"
#include "../jogo.h"
#include "../anima.h"

#define DT (1.0f / 60.0f)
#define PARTIDAS 12

static int falhas;

/* os nomes para o relatorio (o som.c, com raylib, fica fora do teste) */
static const char *const NOME[SOM_TOTAL] = {
    "clique", "deslize", "pouso", "mao subindo", "carta sob o mouse", "vira", "recolher", "embaralhar", "ponto",
    "truco", "seis", "doze", "vitoria",
};

static void conferir(const char *nome, int esperado, int tocou) {
    if (esperado != tocou) {
        printf("FALHOU: %s: esperado %d, tocou %d\n", nome, esperado, tocou);
        falhas++;
    }
}

/* A carta sob o mouse: um roteiro de quadros (a carta sob o mouse em cada
   um) e quantos sons devem sair. */
static void roteiro_mouse(const char *nome, const int *cartas, int quadros, float dt, int esperado) {
    SonsPartida s;
    int tocou = 0;
    sons_partida_reiniciar(&s);
    for (int i = 0; i < quadros; i++) tocou += sons_partida_mouse(&s, cartas[i], dt);
    conferir(nome, esperado, tocou);
}

static void conferir_mouse(void) {
    int parado[60], tres[6] = { 0, 1, 2, 2, 2, 2 }, ida[180];
    for (int i = 0; i < 60; i++) parado[i] = (i < 10) ? -1 : 1;
    /* entra numa carta e fica: um som so */
    roteiro_mouse("mouse parado numa carta", parado, 60, DT, 1);
    /* passa pelas tres em 3 quadros (0,05 s): so a primeira soa */
    roteiro_mouse("mouse passando rapido pelas tres", tres, 6, DT, 1);
    /* vai devagar (0,5 s em cada), sai e volta: cinco entradas, cinco sons */
    for (int i = 0; i < 180; i++) {
        int k = i / 30;   /* 0, 1, 2, fora, 2, 1 */
        ida[i] = (k == 3) ? -1 : (k < 3 ? k : 6 - k);
    }
    roteiro_mouse("mouse indo devagar, saindo e voltando", ida, 180, DT, 5);
}

/* A MUSICA DO FIM DE PARTIDA: o MURAL do menu aberto e fechado pelo jogo
   nao a toca; na tela de fim ela comeca so quando o som da vitoria acaba,
   uma vez, segue com a tela aberta e sai uma vez quando a tela fecha.
   Duas partidas seguidas. */
static void conferir_musica_fim(void) {
    static PartidaGui partida;
    static Jogo jogo;
    SonsPartida s;
    int comecou = 0, saiu = 0, antesDaVitoria = 0;
    sons_partida_reiniciar(&s);
    jogo_iniciar(&jogo, &partida);
    jogo_soltar_entrada(&jogo, 0);
    jogo_abrir_mural(&jogo);
    for (int q = 0; q < 90; q++) {   /* o MURAL do menu: nada */
        int m = sons_partida_musica_fim(&s, jogo.tela == JOGO_FIM, 0);
        comecou += (m > 0);
        saiu += (m < 0);
    }
    conferir("musica do fim no MURAL do menu", 0, comecou + saiu);
    for (int vez = 0; vez < 2; vez++) {
        /* tela de fim: 2,8 s de vitoria tocando, depois 5 s sem ela */
        for (int q = 0; q < 470; q++) {
            int m = sons_partida_musica_fim(&s, 1, q < 168);
            if (m > 0 && q < 168) antesDaVitoria++;
            comecou += (m > 0);
            saiu += (m < 0);
        }
        for (int q = 0; q < 60; q++) {   /* de volta ao menu (ou revanche) */
            int m = sons_partida_musica_fim(&s, 0, 0);
            comecou += (m > 0);
            saiu += (m < 0);
        }
    }
    conferir("musica do fim comecando antes da vitoria acabar", 0, antesDaVitoria);
    conferir("musica do fim comecando", 2, comecou);
    conferir("musica do fim saindo", 2, saiu);
}

int main(void) {
    static PartidaGui partida;
    static Jogo jogo;
    int total[SOM_TOTAL] = { 0 }, totalEsperado[SOM_TOTAL] = { 0 };

    for (int k = 0; k < PARTIDAS; k++) {
        SonsPartida sons;
        int tocou[SOM_TOTAL] = { 0 };
        float tempoAntes = 0.0f;
        int fimMao = 0, esperaFim = 0, dist = 0, jogadas = 0, voltas = 0, vezes = 0, recolhe = 0, anuncio[3] = { 0 }, fim = 0;
        EstadoPartida antes = (EstadoPartida)-1;
        int voltandoAntes = 0, telaAntes = -1;

        srand(1000u + (unsigned)k);
        sons_partida_reiniciar(&sons);
        jogo_iniciar(&jogo, &partida);
        jogo_jogar(&jogo);
        jogo_soltar_entrada(&jogo, 0);
        jogo_pular_abertura(&jogo);

        for (int passo = 0; passo < 2000000 && !(jogo.tela == JOGO_FIM && passo > 0 && telaAntes == JOGO_FIM); passo++) {
            SomId lista[SONS_POR_QUADRO];
            int n, vistos[SOM_TOTAL] = { 0 };
            telaAntes = jogo.tela;
            jogo_atualizar(&jogo, DT);

            /* o que aconteceu (pelos estados e pelas cartas) */
            if (jogo.tela == JOGO_PARTIDA && partida.estado != antes) {
                if (partida.estado == PARTIDA_DISTRIBUINDO) dist++;
                if (partida.estado == PARTIDA_CARTA_VOANDO) jogadas++;
                /* a mao so sobe se quem esta na camera tem cartas (quem ja
                   jogou todas responde ao truco sem mao para levantar) */
                if ((partida.estado == PARTIDA_VEZ_DO_JOGADOR || partida.estado == PARTIDA_RESPOSTA) &&
                    partida_mao_visivel(&partida) >= 0 && partida.mesa.jogadores[partida_mao_visivel(&partida)].qtdCartas > 0)
                    vezes++;
                if (partida.estado == PARTIDA_RECOLHENDO) recolhe++;
                if (partida.estado == PARTIDA_FIM_MAO) esperaFim = rand() % 2;   /* metade espera a ficha */
                if (partida.estado == PARTIDA_ANUNCIO_PEDIDO) {
                    int v = partida.mao.aposta.pedido;
                    anuncio[v >= 12 ? 2 : (v >= 6 ? 1 : 0)]++;
                }
            }
            /* o "+N" apareceu neste quadro */
            if (jogo.tela == JOGO_PARTIDA && partida.estado == PARTIDA_FIM_MAO && partida.tempoNoEstado >= ANIMA_FIM_MAO_MAIS0 &&
                (antes != PARTIDA_FIM_MAO || tempoAntes < ANIMA_FIM_MAO_MAIS0) && partida.pontosDaMao > 0 &&
                (partida.duplaVencedoraMao == 0 || partida.duplaVencedoraMao == 1))
                fimMao++;
            tempoAntes = partida.tempoNoEstado;
            if (jogo.tela == JOGO_PARTIDA && partida.qtdRodadaVoltando > 0 && voltandoAntes == 0)
                voltas += partida.qtdRodadaVoltando;
            voltandoAntes = (jogo.tela == JOGO_PARTIDA) ? partida.qtdRodadaVoltando : 0;
            if (jogo.tela == JOGO_FIM && telaAntes != JOGO_FIM) fim++;
            antes = partida.estado;

            /* os sons pedidos neste quadro */
            n = sons_partida_quadro(&sons, &jogo, &partida, lista);
            for (int i = 0; i < n; i++) {
                tocou[lista[i]]++;
                if (lista[i] != SOM_CARTA_DESLIZA && vistos[lista[i]]++) {
                    printf("FALHOU: %s duas vezes no mesmo quadro\n", NOME[lista[i]]);
                    falhas++;
                }
            }

            /* jogar como uma pessoa: espera a trava (a mao subir, o borrao
               sumir), confirma as coberturas e o fim da mao, pede truco de
               vez em quando e responde aceitando ou correndo */
            if (jogo.tela != JOGO_PARTIDA || partida.tempoNoEstado < partida_trava(&partida)) continue;
            switch (partida.estado) {
            case PARTIDA_VEZ_DO_JOGADOR:
                if (partida_pode_pedir(&partida, NULL) && rand() % 4 == 0) partida_pedir_truco(&partida);
                else partida_jogar_carta(&partida, 0);
                break;
            case PARTIDA_RESPOSTA:
                if (rand() % 3 == 0 && partida_responder(&partida, RESPOSTA_AUMENTAR)) break;
                if (rand() % 4 == 0) partida_responder(&partida, RESPOSTA_CORRER);
                else partida_responder(&partida, RESPOSTA_ACEITAR);
                break;
            case PARTIDA_FIM_MAO:
                /* metade adianta com o clique, metade espera a placa sumir sozinha */
                if (!esperaFim) partida_confirmar(&partida);
                break;
            case PARTIDA_COBERTURA:
            case PARTIDA_COBERTURA_RESPOSTA:
                partida_confirmar(&partida);
                break;
            default:
                break;
            }
        }
        /* o ultimo quadro, ja na tela de fim (a vitoria) */
        {
            SomId lista[SONS_POR_QUADRO];
            int n = sons_partida_quadro(&sons, &jogo, &partida, lista);
            for (int i = 0; i < n; i++) tocou[lista[i]]++;
            if (jogo.tela == JOGO_FIM && fim == 0) fim = 1;
        }

        {
            int esperado[SOM_TOTAL] = { 0 };
            esperado[SOM_CARTA_DESLIZA] = 13 * dist + jogadas + voltas;
            esperado[SOM_CARTA_POUSA] = jogadas;
            esperado[SOM_CARTA_SOBE] = vezes;
            esperado[SOM_VIRA_POUSA] = dist;
            esperado[SOM_PONTO] = fimMao;
            esperado[SOM_RECOLHER] = recolhe;
            esperado[SOM_EMBARALHAR] = recolhe;
            esperado[SOM_TRUCO] = anuncio[0];
            esperado[SOM_SEIS] = anuncio[1];
            esperado[SOM_DOZE] = anuncio[2];
            esperado[SOM_VITORIA] = fim;
            for (int i = 0; i < SOM_TOTAL; i++) {
                char nome[64];
                /* o clique e dos botoes (ui.c); a carta sob o mouse tem o roteiro dela */
                if (i == SOM_CLIQUE || i == SOM_CARTA_MOUSE) continue;
                snprintf(nome, sizeof nome, "partida %d, %s", k + 1, NOME[i]);
                conferir(nome, esperado[i], tocou[i]);
                total[i] += tocou[i];
                totalEsperado[i] += esperado[i];
            }
        }
    }
    printf("SONS: %d partidas: deslize %d, pouso %d, vira %d, mao subindo %d, recolher %d, embaralhar %d, "
           "ponto %d, truco %d, seis %d, doze %d, vitoria %d (esperado igual em cada som)\n",
           PARTIDAS, total[SOM_CARTA_DESLIZA], total[SOM_CARTA_POUSA], total[SOM_VIRA_POUSA], total[SOM_CARTA_SOBE],
           total[SOM_RECOLHER], total[SOM_EMBARALHAR], total[SOM_PONTO], total[SOM_TRUCO], total[SOM_SEIS],
           total[SOM_DOZE], total[SOM_VITORIA]);
    conferir_mouse();
    conferir_musica_fim();
    printf("SONS: carta sob o mouse e musica do fim de partida conferidas por roteiro\n");
    if (falhas) {
        printf("FALHOU: %d diferencas\n", falhas);
        return 1;
    }
    printf("TUDO CERTO\n");
    return 0;
}
