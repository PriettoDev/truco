/*
 * partida_gui.c - maquina de estados da partida no modo passa a vez.
 *
 * Reproduz o fluxo do src/main.c (as linhas citadas sao dele), chamando os
 * mesmos modulos, mas sem ler o teclado: quem joga avisa pela tela com
 * partida_confirmar e partida_jogar_carta, e o tempo passa com
 * partida_atualizar. Nada de raylib aqui, para o teste rodar sem janela.
 *
 *            +-------------+
 *            | INICIO_MAO  |  embaralha, distribui, vira (automatico)
 *            +------+------+
 *                   v
 *            +--------------+
 *            | DISTRIBUINDO |  2,2 s (clique pula)
 *            +------+-------+
 *                   v
 *            +-------------+  clique/ESPACO
 *   +------->|  COBERTURA  |----------------+   (so depois do giro: 1,0/1,4 s)
 *   |        +-------------+                v
 *   |                              +----------------+
 *   |                              | VEZ_DO_JOGADOR |
 *   |                              +-------+--------+
 *   |                                      | clicou numa carta
 *   |                                      v
 *   |                              +----------------+
 *   |                              |  CARTA_VOANDO  |  0,35 s
 *   |                              +-------+--------+
 *   |   faltam cartas na rodada    +-------v--------+
 *   +------------------------------|     POUSO      |  1,0 s (mesa a mostra)
 *   |                              +-------+--------+
 *   |                                      | 4 cartas na mesa
 *   |   a mao continua             +-------v--------+
 *   +------------------------------|    APURANDO    |  1,5 s
 *                                  +-------+--------+
 *                                          | mao terminou
 *                                  +-------v--------+  1,6 s sozinho (clique adianta)
 *        RECOLHENDO <--------------|    FIM_MAO     |-----------+
 *        1,2 s (clique pula),      +----------------+           | uma dupla fez 12
 *        depois INICIO_MAO         (ninguem chegou a 12)        |
 *                                                               v
 *                                  +----------------+  clique   +-------------+
 *                                  |  nova partida  |<----------| FIM_PARTIDA |
 *                                  +----------------+           +-------------+
 *
 * Truco (sai de VEZ_DO_JOGADOR, antes de jogar a carta):
 *
 *   VEZ_DO_JOGADOR --pedir--> +----------------+
 *         ^                   | ANUNCIO_PEDIDO |  em fases, 2,45 a 3,25 s (anima.h)
 *         |                   +-------+--------+
 *         |                           v
 *         |  clique           +--------------------+
 *     COBERTURA <---+         | COBERTURA_RESPOSTA |  passa para quem responde
 *   (de quem esta   |         +---------+----------+
 *    na vez)        |                   v clique
 *                   | aceitar   +----------+  pedir mais   ANUNCIO_PEDIDO
 *                   +-----------| RESPOSTA |-------------> (responde o proximo
 *                               +----+-----+                depois de quem pediu)
 *                                    | correr
 *                                    v
 *                                 FIM_MAO  (a dupla que pediu leva o valor
 *                                           confirmado antes do pedido)
 *
 * Cliques e ESPACO sao ignorados em CARTA_VOANDO, POUSO e APURANDO. Em
 * DISTRIBUINDO e RECOLHENDO eles so pulam a animacao, e na permanencia do
 * ANUNCIO_PEDIDO pulam para a saida dele (partida_pular_animacao), nunca
 * confirmam a tela seguinte.
 * Nas telas que esperam clique (as coberturas, RESPOSTA e FIM_PARTIDA;
 * FIM_MAO acaba sozinho, mas o clique adianta) e na escolha da carta, o clique so vale depois de
 * PARTIDA_TEMPO_TRAVA, para um clique duplo nao passar direto pela tela
 * seguinte.
 */
#include <stdio.h>

#include "partida_gui.h"
#include "pontuacao.h"       /* somar a mao e ver o fim da partida (src/, dos colegas) */
#include "salvamento.h"      /* gravar a partida em disco (src/, dos colegas) */
#include "caderneta_gui.h"   /* a caderneta do bar (src/caderneta.h) */
#include "times_gui.h"       /* o time de cada freguês, para o MURAL */
#include "inventario.h"   /* o ritmo do recolhimento depende de quantas cartas voltam */

/* Assento 0 a 3. Os pares (0 e 2) sao a dupla interna 0. */
/* Nomes padrao (CLAUDE.md); o menu troca pelos digitados
   (partida_definir_nomes), que valem a partir da proxima partida. */
static const char *const NOMES_PADRAO[NUM_JOGADORES] = { "Seu Bigode", "Dona Marlene", "Tonhão", "Kiko" };
static const char *const TIMES_PADRAO[2] = { "Time Azul", "Time Vermelho" };
static char NOMES[NUM_JOGADORES][NOME_TAMANHO] = { "Seu Bigode", "Dona Marlene", "Tonhão", "Kiko" };
static char TIMES[2][NOME_TAMANHO] = { "Time Azul", "Time Vermelho" };

/* Toda funcao de src/ que pode falhar passa por aqui: o jogo segue, mas o
   aviso no terminal e o contador mostram que algo saiu da regra. */
static void falhou(PartidaGui *p, const char *oque) {
    fprintf(stderr, "PARTIDA: falhou %s (estado %d)\n", oque, (int)p->estado);
    p->falhas++;
}

/* Guarda de quem era a camera antes e quanto o giro ate a nova vai
   durar: e a trava das coberturas (o convite acende quando a camera
   chega). assentoDaVez pode ter mudado antes desta chamada (chamar_proximo),
   por isso o "de" e o que ficou guardado na troca anterior. */
static void mudar_estado(PartidaGui *p, EstadoPartida novo) {
    EstadoPartida velho = p->estado;
    int de = p->vistoAnterior;
    /* A mao que estava no alto (na vez, no voo ou na resposta) e a de quem
       a camera mostrava. */
    int noAlto = (velho == PARTIDA_VEZ_DO_JOGADOR || velho == PARTIDA_CARTA_VOANDO || velho == PARTIDA_RESPOSTA)
                     ? de : -1;
    p->estado = novo;
    p->tempoNoEstado = 0.0f;
    p->vistoAnterior = partida_assento_visto(p);
    p->vistoDe = de;
    p->tempoGiro = partida_tempo_giro(de, p->vistoAnterior);
    p->maoBaixando = -1;
    p->maoBaixaInicio = p->maoBaixaFim = p->atrasoGiro = 0.0f;
    /* Saiu da vez ou da resposta: a mao baixa ao leque aqui (no pouso, um
       pouco depois de a carta parar). Se a camera vai para outro assento,
       o giro espera a mao baixar: nenhuma face com a camera longe do dono. */
    if (noAlto >= 0 && novo != PARTIDA_VEZ_DO_JOGADOR && novo != PARTIDA_CARTA_VOANDO && novo != PARTIDA_RESPOSTA) {
        int qtd = p->mesa.jogadores[noAlto].qtdCartas;
        if (qtd > 0) {
            p->maoBaixando = noAlto;
            p->maoBaixaInicio = (novo == PARTIDA_POUSO) ? ANIMA_MAO_ESPERA_BAIXAR : 0.0f;
            p->maoBaixaFim = p->maoBaixaInicio + partida_tempo_mao(qtd, 0);
            if (p->vistoAnterior != noAlto) p->atrasoGiro = p->maoBaixaFim;
        }
    }
}

int partida_quem_abre_a_proxima(const PartidaGui *p) {
    /* A copia da Mesa guarda ponteiros para os jogadores da original, mas
       iniciarNovaRodada so le os jogadores e gira a fila da copia. */
    Mesa copia = p->mesa;
    int abre = iniciarNovaRodada(&copia);
    return abre >= 0 ? abre : 0;
}

float partida_tempo_recolher(const PartidaGui *p) {
    return inventario_tempo_recolher(p);
}

float partida_tempo_mao(int qtd, int levantar) {
    if (qtd <= 0) return 0.0f;
    /* O levantar espera o borrao sumir (e uma pausa) antes da 1a carta. */
    if (levantar)
        return ANIMA_MAO_INICIO_LEVANTAR + ANIMA_MAO_ARRASTA + ANIMA_MAO_VIRA + ANIMA_MAO_ATRASO_VIRA * (float)(qtd - 1);
    return ANIMA_MAO_BAIXA + ANIMA_MAO_ATRASO * (float)(qtd - 1);
}

int partida_assento_da_camera(const PartidaGui *p) {
    if (p->tempoNoEstado < p->atrasoGiro) return p->vistoDe;
    if (p->tempoNoEstado < p->atrasoGiro + p->tempoGiro) return -1;
    return partida_assento_visto(p);
}

float partida_tempo_giro(int de, int para) {
    int passos = ((para - de) % 4 + 4) % 4;   /* 1 e 3 = 90 graus (menor caminho) */
    if (passos == 0) return 0.0f;
    return passos == 2 ? PARTIDA_TEMPO_GIRO_180 : PARTIDA_TEMPO_GIRO_90;
}

float partida_trava(const PartidaGui *p) {
    float t = PARTIDA_TEMPO_TRAVA, minimo = PARTIDA_TEMPO_TRAVA;
    if (p->estado == PARTIDA_COBERTURA || p->estado == PARTIDA_COBERTURA_RESPOSTA)
        t = p->atrasoGiro + p->tempoGiro;
    else if (p->estado == PARTIDA_VEZ_DO_JOGADOR)
        t = partida_tempo_mao(p->mesa.jogadores[p->assentoDaVez].qtdCartas, 1);
    else if (p->estado == PARTIDA_RESPOSTA)
        t = partida_tempo_mao(p->mesa.jogadores[p->assentoResponde].qtdCartas, 1);
    else
        t = p->atrasoGiro;   /* fim da mao depois de uma corrida: a mao baixa antes */
    return t > minimo ? t : minimo;
}

const char *partida_nome(int assento) {
    if (assento < 0 || assento >= NUM_JOGADORES) return "?";
    return NOMES[assento];
}

const char *partida_nome_do_time(int dupla) {
    if (dupla < 0 || dupla > 1) return "?";
    return TIMES[dupla];
}

const char *partida_nome_padrao(int assento) {
    return (assento >= 0 && assento < NUM_JOGADORES) ? NOMES_PADRAO[assento] : "?";
}

const char *partida_time_padrao(int dupla) {
    return (dupla == 0 || dupla == 1) ? TIMES_PADRAO[dupla] : "?";
}

void partida_definir_nomes(const char times[2][NOME_TAMANHO], const char jogadores[NUM_JOGADORES][NOME_TAMANHO]) {
    for (int d = 0; d < 2; d++) snprintf(TIMES[d], NOME_TAMANHO, "%s", times[d]);
    for (int s = 0; s < NUM_JOGADORES; s++) snprintf(NOMES[s], NOME_TAMANHO, "%s", jogadores[s]);
}

/* ----------------------------------------------------------- salvamento */

/* O partida.sav ao lado do executavel; vazio = nao grava (testes e
   conferencias, que jogam partidas inteiras sem tocar no arquivo de quem
   joga). Fica aqui, e nao na PartidaGui, porque vale para todas as
   partidas da sessao, como a caderneta. */
static char arquivoSalvamento[512];

void partida_arquivo_salvamento(const char *caminho) {
    snprintf(arquivoSalvamento, sizeof arquivoSalvamento, "%s", caminho ? caminho : "");
}

/* salvarPartida (src/salvamento.c) grava a Mesa e o VAR num temporario e
   troca pelo arquivo; "em andamento" ou "encerrada" vem do proprio
   historico (partidaEncerrada). Falhar nao para o jogo: so avisa, como o
   jogo segue sem caderneta quando ela nao abre. */
static void salvar_partida(PartidaGui *p) {
    if (arquivoSalvamento[0] == '\0' || p->historico == NULL) return;
    if (!salvarPartida(arquivoSalvamento, &p->mesa, p->historico))
        fprintf(stderr, "SALVAMENTO: nao foi possivel gravar %s\n", arquivoSalvamento);
}

int partida_pontos(const PartidaGui *p, int dupla) {
    /* pontosDupla1 e a dupla interna 0 (assentos 0 e 2), como no pontuacao.c. */
    return dupla == 0 ? p->mesa.pontosDupla1 : p->mesa.pontosDupla2;
}

/* ------------------------------------------------------------ preparacao */

/* main.c 113-117 e 147-148: fila vazia, mao 1, ninguem abriu ainda e placar
   zerado; os jogadores entram na fila na ordem dos assentos. */
static void preparar_mesa(PartidaGui *p) {
    inicializarMesa(&p->mesa.ordem);
    p->mesa.numeroDaRodada = 1;
    p->mesa.inicioDaRodada = -1;
    p->mesa.pontosDupla1 = 0;
    p->mesa.pontosDupla2 = 0;

    for (int i = 0; i < NUM_JOGADORES; i++) {
        char nome[30];
        /* jogador_criar pede char[] (nao const): copia o nome antes. A
           precisao limita a copia: o gcc do MinGW nao ve que NOMES[i] cabe
           e avisaria de truncamento */
        snprintf(nome, sizeof(nome), "%.*s", (int)sizeof(nome) - 1, NOMES[i]);
        /* main.c 153-163 (progresso-salvo): cada nome na caderneta, antes
           de criar o jogador; o novo entra zerado, o antigo fica como esta.
           Sem caderneta (teste, conferencias), nao faz nada. */
        cadgui_registrar_nome(nome);
        p->mesa.jogadores[i] = jogador_criar(nome, i % 2 + 1, i);
        if (!inserirMesa(&p->mesa.ordem, &p->mesa.jogadores[i])) falhou(p, "inserirMesa");
    }
}

void partida_iniciar(PartidaGui *p) {
    /* O contador sobrevive a partida nova: quem guardou o ultimo valor
       visto nao pode confundir o primeiro evento novo com um antigo. */
    unsigned contador = p->contadorEventos;
    int visto = p->vistoAnterior;   /* a camera continua onde estava: o giro sai dali */

    /* main.c 535: o historico da partida anterior (se houver) e liberado. */
    if (p->historico) destruirHistorico(p->historico);
    /* Zera por atribuicao de um literal (nao e copia de outra partida). */
    *p = (PartidaGui){ 0 };
    /* main.c 494-499: um historico novo por partida, ainda nao encerrado. */
    p->historico = inicializarHistorico();
    if (p->historico == NULL) falhou(p, "inicializarHistorico");
    else p->historico->partidaEncerrada = 0;
    p->contadorEventos = contador;
    p->vistoAnterior = visto;
    p->assentoPediu = p->assentoResponde = p->assentoCorreu = -1;
    p->destaque[0] = p->destaque[1] = -1;
    p->resultadoRodada = INDEFINIDO;
    p->duplaVencedoraMao = MAO_SEM_VENCEDOR;
    p->duplaVencedoraPartida = -1;
    preparar_mesa(p);
    /* main.c 690-698: a mesa nova e gravada antes da primeira mao (e troca
       o arquivo de uma partida anterior). */
    salvar_partida(p);
    mudar_estado(p, PARTIDA_INICIO_MAO);
}

/* main.c 160-187 (distribuirCartas): baralho novo embaralhado, 3 cartas
   seguidas para cada um na ordem da fila (comecando por quem abre) e so
   depois a vira. A fila e copiada para a ordem real nao mudar. */
static void distribuir(PartidaGui *p) {
    Ordem ordem = p->mesa.ordem;
    Jogador *jogador;
    Carta c1, c2, c3;

    inicializaBaralho(&p->baralho);
    criaBaralho(&p->baralho);
    embaralhaBaralho(&p->baralho);

    while (removerMesa(&ordem, &jogador)) {
        if (!retiraCarta(&p->baralho, &c1) || !retiraCarta(&p->baralho, &c2) ||
            !retiraCarta(&p->baralho, &c3)) {
            falhou(p, "retiraCarta");
            return;
        }
        jogador_distribuir_cartas(jogador, c1, c2, c3);
    }
    if (!retiraCarta(&p->baralho, &p->mesa.vira)) falhou(p, "retiraCarta (vira)");
    p->manilha = manilha_da_vira(p->mesa.vira);
}

/* ------------------------------------------------------------- rodadas */

/* main.c 373: o proximo da copia da fila e quem joga agora. */
static void chamar_proximo(PartidaGui *p) {
    Jogador *jogador;
    if (!removerMesa(&p->fila, &jogador)) {
        falhou(p, "removerMesa (fila da rodada)");
        return;
    }
    p->assentoDaVez = jogador_assento(jogador);
    mudar_estado(p, PARTIDA_COBERTURA);
}

/* main.c 361: cada rodada consome uma copia nova de mesa.ordem. */
static void comecar_rodada(PartidaGui *p) {
    /* main.c 364: o registro da rodada nasce com a mao, o numero da rodada
       (1 a 3), a vira e o valor da mao naquele momento. */
    p->registro = criarRegistroRodada(p->mesa.numeroDaRodada, p->mao.rodada_atual + 1, p->mesa.vira,
                                      p->mao.aposta.valor);
    p->fila = p->mesa.ordem;
    p->qtdNaMesa = 0;
    p->qtdRodadaVoltando = 0;
    p->destaque[0] = p->destaque[1] = -1;
    p->resultadoRodada = INDEFINIDO;
    chamar_proximo(p);
}

/* main.c 450-458 (jogarMao): iniciarNovaRodada decide quem abre (assento 0
   na primeira mao, depois o proximo da roda), distribui e inicia a Mao. */
static void comecar_mao(PartidaGui *p) {
    int abre = iniciarNovaRodada(&p->mesa);
    if (abre < 0) {
        falhou(p, "iniciarNovaRodada");
        abre = 0;
    }
    distribuir(p);
    mao_iniciar(&p->mao, p->manilha, abre);
    /* As jogadas da mao anterior ja voltaram ao monte (RECOLHENDO) e estao
       no baralho novo: nao podem continuar na mesa (regra das 40 cartas,
       inventario.h). */
    p->qtdNaMesa = 0;
    p->destaque[0] = p->destaque[1] = -1;
    p->duplaVencedoraMao = MAO_SEM_VENCEDOR;
    p->pontosDaMao = 0;
    p->assentoPediu = p->assentoResponde = p->assentoCorreu = -1;
    /* As cartas ja estao nas maos: a distribuicao na tela e so ritmo. A
       camera fica com quem estava; o giro ate quem abre vem na cobertura. */
    mudar_estado(p, PARTIDA_DISTRIBUINDO);
}

static int indice_na_mesa(const PartidaGui *p, int assento) {
    for (int i = 0; i < p->qtdNaMesa; i++) {
        if (p->naMesa[i].assento == assento) return i;
    }
    return -1;
}

/* Quais cartas acender. Na vitoria, a do jogador_vencedor que o proprio
   modulo apontou. No empate, a melhor de CADA dupla com a mesma regra da
   fase 1 do rodada_apurar (carta_comparar > 0 estrito: entre cartas iguais
   da mesma dupla fica a que foi jogada primeiro). Parceiros com cartas
   iguais nao sao empate: o empate so existe entre as duplas. */
static void marcar_destaque(PartidaGui *p, const Rodada *r) {
    p->destaque[0] = p->destaque[1] = -1;

    if (r->dupla_vencedora == 0 || r->dupla_vencedora == 1) {
        p->destaque[0] = indice_na_mesa(p, r->jogador_vencedor);
    } else if (r->dupla_vencedora == EMPATE) {
        int melhor[2] = { -1, -1 };
        for (int i = 0; i < r->qtd; i++) {
            int d = r->jogadas[i].dupla;
            if (melhor[d] == -1 ||
                carta_comparar(r->jogadas[i].carta, r->jogadas[melhor[d]].carta, p->mao.manilha) > 0) {
                melhor[d] = i;
            }
        }
        for (int d = 0; d < 2; d++) {
            if (melhor[d] >= 0) p->destaque[d] = indice_na_mesa(p, r->jogadas[melhor[d]].jogador);
        }
    }
    if (p->destaque[0] < 0) falhou(p, "achar a carta vencedora na mesa");
}

/* main.c 427: a rodada (apurada ou interrompida por corrida) entra no VAR. */
static void guardar_rodada(PartidaGui *p) {
    if (p->historico && !adicionarRodadaHistorico(p->historico, p->registro)) falhou(p, "adicionarRodadaHistorico");
}

/* main.c 218-230 (registrarEvento): o evento de aposta com a dupla 1/2 do
   Jogador e os valores antes e depois. */
static void registrar_aposta(PartidaGui *p, TipoEventoAposta tipo, int assento, int anterior, int pedido) {
    EventoAposta evento;
    evento.tipo = tipo;
    evento.indiceJogador = assento;
    evento.dupla = p->mesa.jogadores[assento].dupla;
    evento.valorAnterior = anterior;
    evento.valorSolicitado = pedido;
    if (!registrarAposta(&p->registro, evento)) falhou(p, "registrarAposta");
}

static TipoEventoAposta tipo_do_pedido(int pedido) {
    /* main.c 319-320 e 276: 3 truco, 6 seis, o resto doze */
    return pedido == 3 ? VAR_PEDIU_TRUCO : pedido == 6 ? VAR_PEDIU_SEIS : VAR_PEDIU_DOZE;
}

/* main.c 418: apura a rodada que acabou de completar. */
static void apurar(PartidaGui *p) {
    int n = p->mao.rodada_atual;
    if (!mao_apurar_rodada(&p->mao)) {
        falhou(p, "mao_apurar_rodada");
        return;
    }
    p->resultadoRodada = p->mao.resultados[n];
    marcar_destaque(p, &p->mao.rodadas[n]);
    /* main.c 412-415 e 427: o resultado vai para o registro (0 empate,
       1/2 dupla) e a rodada entra no historico. */
    p->registro.duplaVencedora = p->mao.resultados[n] == EMPATE ? 0 : p->mao.resultados[n] + 1;
    p->registro.valorMao = p->mao.aposta.valor;
    guardar_rodada(p);
    /* A mao continua: as cartas desta rodada voltam ao monte (a vencedora
       primeiro), mesmo depois de naMesa ser limpa para a rodada nova. */
    p->qtdRodadaVoltando = 0;
    if (!mao_terminou(&p->mao) && p->qtdNaMesa > 0) {
        int v = p->destaque[0] >= 0 ? p->destaque[0] : 0;
        for (int k = 0; k < p->qtdNaMesa; k++) p->rodadaVoltando[k] = p->naMesa[(v + k) % p->qtdNaMesa];
        p->qtdRodadaVoltando = p->qtdNaMesa;
        p->tempoRodadaVoltando = 0.0f;
    }
    mudar_estado(p, PARTIDA_APURANDO);
}

/* main.c 591-633 (jogarMao, depois das rodadas): guarda o resultado para
   a tela, soma (pontuacao_somar_mao, o modulo dos colegas), registra a mao
   na caderneta, passa o numero da mao e grava a partida. */
static void encerrar_mao(PartidaGui *p) {
    p->duplaVencedoraMao = p->mao.dupla_vencedora;
    p->pontosDaMao = p->mao.pontos_ganhos;
    pontuacao_somar_mao(&p->mesa, &p->mao);   /* main.c 618 */
    /* main.c 619: a mao vai para a caderneta logo depois de somar e ANTES
       do numero da mao passar (os eventos sao lidos do historico pelo
       numero desta mao). Na ultima mao, a partida jogada entra junto
       (main.c 582), numa gravacao so. */
    cadgui_registrar_mao(&p->mesa, p->historico, &p->mao);
    if (pontuacao_partida_terminou(&p->mesa)) {
        const char *nomes[4];
        /* junto com a caderneta: o time de cada um (assento % 2) para o
           MURAL, e os quatro viram o destaque desta sessao. Aqui, e nao no
           clique do fim da mao, para valer mesmo se a janela fechar. */
        for (int s = 0; s < 4; s++) nomes[s] = p->mesa.jogadores[s].nome;
        times_gui_registrar_partida(nomes);
    }
    p->mesa.numeroDaRodada++;   /* main.c 624 */
    /* SALVAMENTO A PROVA DE FALHA, main.c 626: a mao acabou, o placar e a
       caderneta ja foram gravados. */
    salvar_partida(p);
    /* main.c 717-719: se a partida acabou, o VAR e marcado "encerrada" e
       gravado de novo. Aqui, logo depois, e nao na saida do fim da mao,
       para o arquivo ja estar encerrado mesmo se a janela fechar no meio. */
    if (pontuacao_partida_terminou(&p->mesa) && p->historico) {
        finalizarPartidaHistorico(p->historico);
        salvar_partida(p);
    }
    mudar_estado(p, PARTIDA_FIM_MAO);
}

/* ----------------------------------------------------------------- truco */

static void registrar_evento(PartidaGui *p, TipoEvento tipo, int assento, int valor) {
    p->ultimoEvento.tipo = tipo;
    p->ultimoEvento.assento = assento;
    p->ultimoEvento.valor = valor;
    p->contadorEventos++;
}

/* Quem pode pedir agora: na vez, quem joga; na resposta, quem responde. */
static int assento_que_pediria(const PartidaGui *p) {
    if (p->estado == PARTIDA_VEZ_DO_JOGADOR) return p->assentoDaVez;
    if (p->estado == PARTIDA_RESPOSTA) return p->assentoResponde;
    return -1;
}

int partida_pode_pedir(const PartidaGui *p, int *proximo) {
    int assento = assento_que_pediria(p);
    Mao copia;

    if (proximo) *proximo = 0;
    if (assento < 0) return 0;
    /* A Mao nao tem ponteiros: a copia e independente e o modulo decide
       sozinho (valor maximo, mesma dupla duas vezes, quem pode aumentar). */
    copia = p->mao;
    if (!mao_pedir(&copia, assento % 2)) return 0;
    if (proximo) *proximo = copia.aposta.pedido;
    return 1;
}

int partida_proximo_valor(const PartidaGui *p) {
    /* Pergunta ao modulo pelas duas duplas, cada uma numa copia. */
    for (int dupla = 0; dupla < 2; dupla++) {
        Mao copia = p->mao;
        if (mao_pedir(&copia, dupla)) return copia.aposta.pedido;
    }
    return 0;
}

void partida_nome_do_valor(int valor, char *saida, int tamanho) {
    const char *nome = NULL;
    if (valor == 3) nome = "TRUCO";
    if (valor == 6) nome = "SEIS";
    if (valor == 12) nome = "DOZE";
    if (nome) snprintf(saida, (size_t)tamanho, "%s", nome);
    else snprintf(saida, (size_t)tamanho, "%d", valor);
}

/* O pedido saiu de "quem": no passa a vez responde o proximo na ordem de
   jogo, que e sempre da outra dupla (CLAUDE.md). O main.c (235-246) deixa
   a dupla escolher quem fala; aqui nao ha como perguntar sem mostrar as
   cartas, entao a regra e fixa. Mesma regra quando quem responde aumenta. */
static void anunciar_pedido(PartidaGui *p, int quem) {
    p->assentoPediu = quem;
    p->assentoResponde = (quem + 1) % NUM_JOGADORES;
    p->anuncioSaida = -1.0f;   /* no tempo natural do nivel */
    mudar_estado(p, PARTIDA_ANUNCIO_PEDIDO);
}

int partida_pedir_truco(PartidaGui *p) {
    int assento = p->assentoDaVez;

    if (p->estado != PARTIDA_VEZ_DO_JOGADOR || p->tempoNoEstado < partida_trava(p)) return 0;
    int anterior = p->mao.aposta.valor;
    /* main.c 318: o modulo recusa pedido fora da regra; nao e falha. */
    if (!mao_pedir(&p->mao, assento % 2)) return 0;
    registrar_aposta(p, tipo_do_pedido(p->mao.aposta.pedido), assento, anterior, p->mao.aposta.pedido);   /* main.c 319-321 */
    registrar_evento(p, EVENTO_PEDIU, assento, p->mao.aposta.pedido);
    anunciar_pedido(p, assento);
    return 1;
}

int partida_responder(PartidaGui *p, RespostaTruco resposta) {
    int assento = p->assentoResponde;
    int dupla = assento % 2;
    int anterior = p->mao.aposta.valor, pedido = p->mao.aposta.pedido;

    if (p->estado != PARTIDA_RESPOSTA || p->tempoNoEstado < partida_trava(p)) return 0;

    switch (resposta) {
    case RESPOSTA_ACEITAR:
        /* main.c 263-268: a mao passa a valer o pedido e a vez volta para
           quem estava jogando, que ainda nao jogou a carta (main.c 386-404). */
        if (!mao_aceitar(&p->mao, dupla)) return 0;
        registrar_aposta(p, VAR_ACEITOU, assento, anterior, pedido);   /* main.c 264-265 */
        registrar_evento(p, EVENTO_ACEITOU, assento, p->mao.aposta.valor);
        mudar_estado(p, PARTIDA_COBERTURA);
        return 1;
    case RESPOSTA_AUMENTAR:
        /* main.c 270-281: o aumento confirma o pedido anterior (aposta.c
           39-40) e agora a outra dupla responde. */
        if (!mao_pedir(&p->mao, dupla)) return 0;
        /* main.c 275-278: no aumento, o "valor anterior" e o pedido que foi
           confirmado */
        registrar_aposta(p, tipo_do_pedido(p->mao.aposta.pedido), assento, pedido, p->mao.aposta.pedido);
        registrar_evento(p, EVENTO_AUMENTOU, assento, p->mao.aposta.pedido);
        anunciar_pedido(p, assento);
        return 1;
    case RESPOSTA_CORRER:
        /* main.c 284-290 e 403: a mao acaba na hora; a dupla que pediu leva
           o valor confirmado antes do pedido recusado (aposta.c 67-68). */
        if (!mao_correr(&p->mao, dupla)) return 0;
        registrar_aposta(p, VAR_CORREU, assento, anterior, pedido);   /* main.c 285-286 */
        registrar_evento(p, EVENTO_CORREU, assento, p->mao.pontos_ganhos);
        p->assentoCorreu = assento;
        /* main.c 406-409 e 427: a rodada interrompida entra no VAR com a
           dupla que levou a mao e os pontos dela */
        p->registro.duplaVencedora = p->mao.dupla_vencedora + 1;
        p->registro.encerradaPorCorrida = 1;
        p->registro.valorMao = p->mao.pontos_ganhos;
        guardar_rodada(p);
        encerrar_mao(p);
        return 1;
    }
    return 0;
}

/* ------------------------------------------------------ entradas da tela */

int partida_jogar_carta(PartidaGui *p, int pos) {
    Jogador *jogador;
    Carta carta, removida;
    int assento = p->assentoDaVez;

    if (p->estado != PARTIDA_VEZ_DO_JOGADOR || p->tempoNoEstado < partida_trava(p)) return 0;
    jogador = &p->mesa.jogadores[assento];
    if (pos < 0 || pos >= jogador->qtdCartas) return 0;

    /* main.c 347-350: registra na rodada ANTES de tirar da mao, para nao
       perder a carta se a regra recusar. A dupla interna e assento % 2. */
    carta = jogador->mao[pos];
    if (!mao_jogar(&p->mao, carta, assento, assento % 2)) {
        falhou(p, "mao_jogar");
        return 0;
    }
    if (!jogador_jogar_carta(jogador, pos, &removida)) {
        falhou(p, "jogador_jogar_carta");
        return 0;
    }
    if (!registrarJogada(&p->registro, assento, removida)) falhou(p, "registrarJogada");   /* main.c 350 */
    p->naMesa[p->qtdNaMesa].carta = removida;
    p->naMesa[p->qtdNaMesa].assento = assento;
    p->naMesa[p->qtdNaMesa].posicaoNaMao = pos;
    p->qtdNaMesa++;
    mudar_estado(p, PARTIDA_CARTA_VOANDO);
    return 1;
}

/* O fim da mao acaba sozinho (ANIMA_FIM_MAO_DURA) ou pelo clique: main.c
   509-510, a partida acaba quando uma dupla chega a 12; senao as cartas
   voltam ao monte e vem a mao seguinte. */
static void sair_do_fim_mao(PartidaGui *p) {
    if (pontuacao_partida_terminou(&p->mesa)) {
        /* pontuacao_dupla_vencedora devolve 1/2; aqui a dupla interna 0/1.
           O VAR ja foi encerrado e gravado no encerrar_mao. */
        p->duplaVencedoraPartida = pontuacao_dupla_vencedora(&p->mesa) - 1;
        mudar_estado(p, PARTIDA_FIM_PARTIDA);
    } else {
        mudar_estado(p, PARTIDA_RECOLHENDO);   /* as cartas voltam ao monte */
    }
}

int partida_confirmar(PartidaGui *p) {
    /* Trava: nas telas que esperam clique, o primeiro 0,3 s nao conta; nas
       coberturas, o giro inteiro da camera. */
    if (p->tempoNoEstado < partida_trava(p)) return 0;

    switch (p->estado) {
    case PARTIDA_COBERTURA:
        mudar_estado(p, PARTIDA_VEZ_DO_JOGADOR);
        return 1;
    case PARTIDA_COBERTURA_RESPOSTA:
        mudar_estado(p, PARTIDA_RESPOSTA);
        return 1;
    case PARTIDA_FIM_MAO:
        sair_do_fim_mao(p);   /* o clique adianta a placa */
        return 1;
    case PARTIDA_FIM_PARTIDA:
        partida_iniciar(p);
        return 1;
    default:
        /* VEZ_DO_JOGADOR espera uma carta e RESPOSTA um botao, nao um
           clique solto; CARTA_VOANDO, POUSO, APURANDO e ANUNCIO_PEDIDO ignoram
           de proposito. */
        return 0;
    }
}

float partida_anuncio_saida(const PartidaGui *p) {
    return p->anuncioSaida >= 0.0f ? p->anuncioSaida : anima_grito_saida_natural(p->mao.aposta.pedido);
}

float partida_tempo_anuncio(const PartidaGui *p) {
    return partida_anuncio_saida(p) + ANIMA_GRITO_SAIDA + ANIMA_GRITO_VALE;
}

int partida_pular_animacao(PartidaGui *p) {
    if (p->estado == PARTIDA_ANUNCIO_PEDIDO) {
        /* so na permanencia: a entrada e a batida (com o som) sempre
           aparecem inteiras, e a saida ja esta indo */
        if (p->tempoNoEstado < ANIMA_GRITO_ENTRADA + ANIMA_GRITO_BATIDA || p->tempoNoEstado >= partida_anuncio_saida(p))
            return 0;
        p->anuncioSaida = p->tempoNoEstado;
        return 1;
    }
    if (p->estado == PARTIDA_DISTRIBUINDO) {
        comecar_rodada(p);
        return 1;
    }
    if (p->estado == PARTIDA_RECOLHENDO) {
        comecar_mao(p);
        return 1;
    }
    return 0;
}

/* ------------------------------------------------------------- o tempo */

void partida_atualizar(PartidaGui *p, float dt) {
    p->tempoNoEstado += dt;
    if (p->qtdRodadaVoltando > 0) {
        p->tempoRodadaVoltando += dt;
        if (p->tempoRodadaVoltando >= ANIMA_FIM_RODADA) p->qtdRodadaVoltando = 0;   /* todas no monte */
    }

    switch (p->estado) {
    case PARTIDA_INICIO_MAO:
        comecar_mao(p);
        break;
    case PARTIDA_DISTRIBUINDO:
        if (p->tempoNoEstado >= PARTIDA_TEMPO_DISTRIBUICAO) comecar_rodada(p);
        break;
    case PARTIDA_RECOLHENDO:
        /* Direto para a mao nova, sem o quadro de INICIO_MAO (tela preta):
           o ultimo quadro do embaralhar e o primeiro da distribuicao
           mostram o monte na mesma pose. */
        if (p->tempoNoEstado >= partida_tempo_recolher(p)) comecar_mao(p);
        break;
    case PARTIDA_CARTA_VOANDO:
        if (p->tempoNoEstado >= PARTIDA_TEMPO_VOO) mudar_estado(p, PARTIDA_POUSO);
        break;
    case PARTIDA_POUSO:
        /* Pausa so de ritmo: nada muda na mesa nem no modulo. */
        if (p->tempoNoEstado < PARTIDA_TEMPO_POUSO) break;
        /* main.c 369: a rodada segue ate as 4 cartas estarem na mesa. */
        if (rodada_completa(&p->mao.rodadas[p->mao.rodada_atual])) apurar(p);
        else chamar_proximo(p);
        break;
    case PARTIDA_ANUNCIO_PEDIDO:
        if (p->tempoNoEstado >= partida_tempo_anuncio(p)) mudar_estado(p, PARTIDA_COBERTURA_RESPOSTA);
        break;
    case PARTIDA_FIM_MAO:
        /* a placa some sozinha e a mao seguinte comeca (ritmo, nao regra);
           depois de uma corrida, so quando a mao ja baixou (a trava) */
        if (p->tempoNoEstado >= ANIMA_FIM_MAO_DURA && p->tempoNoEstado >= partida_trava(p)) sair_do_fim_mao(p);
        break;
    case PARTIDA_APURANDO:
        if (p->tempoNoEstado < PARTIDA_TEMPO_APURACAO) break;
        if (mao_terminou(&p->mao)) {
            encerrar_mao(p);   /* main.c 460: a mao acabou */
        } else {
            /* main.c 434: quem venceu abre a proxima rodada; no empate,
               mao.jogador_abre nao muda (mao.c) e abre quem abriu esta. */
            if (!definirPrimeiroDaMao(&p->mesa, p->mao.jogador_abre)) falhou(p, "definirPrimeiroDaMao");
            comecar_rodada(p);
        }
        break;
    default:
        /* Os outros estados so mudam por clique ou carta. */
        break;
    }
}

/* ------------------------------------------------------------ consultas */

int partida_assento_visto(const PartidaGui *p) {
    /* No anuncio a camera e de quem pediu; na cobertura da resposta e na
       resposta, de quem responde. Fora do truco, assentoDaVez so muda
       quando o proximo e chamado: em APURANDO e nas telas de fim a camera
       fica com o ultimo que jogou. */
    if (p->estado == PARTIDA_ANUNCIO_PEDIDO) return p->assentoPediu;
    if (p->estado == PARTIDA_COBERTURA_RESPOSTA || p->estado == PARTIDA_RESPOSTA) return p->assentoResponde;
    return p->assentoDaVez;
}

int partida_mao_visivel(const PartidaGui *p) {
    /* Privacidade: so quem esta na vez ve a propria mao, e quem responde ao
       truco ve a dele para decidir. Depois, a face ainda aparece enquanto a
       mao baixa ao leque (com a camera parada no dono: o giro espera), e
       so. No resto do anuncio, nas coberturas, na apuracao e nas telas de
       fim todos olham a tela, entao ninguem ve. */
    if (p->estado == PARTIDA_VEZ_DO_JOGADOR || p->estado == PARTIDA_CARTA_VOANDO) return p->assentoDaVez;
    if (p->estado == PARTIDA_RESPOSTA) return p->assentoResponde;
    if (p->maoBaixando >= 0 && p->tempoNoEstado < p->maoBaixaFim) return p->maoBaixando;
    return -1;
}

/* ------------------------------------------------------- salvar e retomar */

int partida_estado_salvavel(const PartidaGui *p, EstadoPartidaSalvo *e) {
    if (p->estado != PARTIDA_FIM_MAO && p->estado != PARTIDA_RECOLHENDO && p->estado != PARTIDA_FIM_PARTIDA)
        return 0;
    /* a precisao, como em preparar_mesa: so para o gcc ver que cabe */
    for (int d = 0; d < 2; d++) snprintf(e->times[d], NOME_TAMANHO, "%.*s", NOME_TAMANHO - 1, TIMES[d]);
    for (int s = 0; s < NUM_JOGADORES; s++) snprintf(e->jogadores[s], NOME_TAMANHO, "%s", p->mesa.jogadores[s].nome);
    e->pontos[0] = p->mesa.pontosDupla1;
    e->pontos[1] = p->mesa.pontosDupla2;
    e->numeroDaMao = p->mesa.numeroDaRodada;   /* encerrar_mao ja passou para a proxima */
    e->abreProxima = partida_quem_abre_a_proxima(p);
    return 1;
}

void partida_iniciar_de(PartidaGui *p, const EstadoPartidaSalvo *e) {
    partida_definir_nomes(e->times, e->jogadores);
    partida_iniciar(p);
    p->mesa.pontosDupla1 = e->pontos[0];
    p->mesa.pontosDupla2 = e->pontos[1];
    p->mesa.numeroDaRodada = e->numeroDaMao;
    /* iniciarNovaRodada (mesa.c 93-99) volta a quem abriu a anterior e passa
       um passo: para a proxima abrir com abreProxima, "quem abriu a
       anterior" e o assento antes dele na roda. */
    p->mesa.inicioDaRodada = (e->abreProxima + NUM_JOGADORES - 1) % NUM_JOGADORES;
}

void partida_encerrar(PartidaGui *p) {
    if (p->historico) p->historico = destruirHistorico(p->historico);   /* main.c 535 */
}

/* ------------------------------------------------- ordem da rodada */

int partida_ordem_da_rodada(const PartidaGui *p, int saida[4]) {
    Ordem copia = p->mesa.ordem;   /* a fila de verdade nao muda: so le */
    Jogador *jogador;
    int n = 0;
    while (n < 4 && removerMesa(&copia, &jogador)) saida[n++] = jogador_assento(jogador);
    return n;
}

int partida_ja_jogou(const PartidaGui *p, int assento) {
    for (int i = 0; i < p->qtdNaMesa; i++)
        if (p->naMesa[i].assento == assento) return 1;
    return 0;
}

int partida_pontos_se_correr(const PartidaGui *p) {
    Mao copia = p->mao;   /* a mao de verdade nao muda: so pergunta */
    if (p->estado != PARTIDA_RESPOSTA && p->estado != PARTIDA_COBERTURA_RESPOSTA) return 0;
    if (!mao_correr(&copia, p->assentoResponde % 2)) return 0;
    return copia.pontos_ganhos;
}
