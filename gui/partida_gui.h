#ifndef PARTIDA_GUI_H
#define PARTIDA_GUI_H

/*
 * partida_gui.h - estado da partida no modo passa a vez, separado do desenho.
 *
 * Aqui nao entra raylib: so os modulos de src/ e a maquina de estados. Assim
 * a partida inteira pode ser testada sem abrir janela, e a tela so le o
 * estado e avisa o que o jogador fez (confirmar ou jogar uma carta).
 * O diagrama dos estados esta no topo de partida_gui.c.
 */
#include "mesa.h"
#include "baralho.h"
#include "mao.h"
#include "anima.h"   /* os tempos de ritmo ficam la, com os da tela */
#include "nomes.h"   /* NOME_TAMANHO: os nomes digitados no menu */
#include "historico.h"   /* o VAR: a partida e registrada como no main.c */

/* Tempos em segundos. O voo e a apuracao sao do estado, e nao so da
   animacao, porque ate eles acabarem nenhum clique pode ser aceito. */
#define PARTIDA_TEMPO_VOO      ANIMA_VOO_CARTA
#define PARTIDA_TEMPO_APURACAO 1.5f
#define PARTIDA_TEMPO_TRAVA    0.3f   /* clique duplo nao atravessa a tela */
/* Depois do pouso, a mesa fica a mostra por um tempo antes da proxima tela
   (ou da apuracao): todos veem a carta assentar. E ritmo, nao regra. */
#define PARTIDA_TEMPO_POUSO    ANIMA_POUSO
/* Troca de jogador: a camera gira em volta da mesa ate o assento de quem
   vai jogar, com duracao proporcional ao angulo (o menor caminho: 90 ou
   180 graus). A trava do clique das duas coberturas acompanha o giro: o
   convite so acende quando a camera chega. E ritmo, nao regra. */
#define PARTIDA_TEMPO_GIRO_90  1.0f
#define PARTIDA_TEMPO_GIRO_180 1.4f
/* Mao nova: as cartas saem do monte uma a uma ate os leques e a vira
   levanta, gira e pousa (DISTRIBUINDO). As cartas ja estao nas maos (e o
   baralho ja foi feito) antes da animacao: e ritmo, nao regra. Um clique
   pula a animacao e nao conta como confirmacao. */
#define PARTIDA_TEMPO_DISTRIBUICAO ANIMA_DISTRIBUICAO
/* Fim da mao: as cartas voltam ao monte e ele e embaralhado (RECOLHENDO,
   tambem pulavel). Nao acontece no fim da partida. A duracao depende de
   quantas cartas voltam: partida_tempo_recolher. */

typedef enum {
    PARTIDA_INICIO_MAO,
    PARTIDA_COBERTURA,
    PARTIDA_VEZ_DO_JOGADOR,
    PARTIDA_CARTA_VOANDO,
    PARTIDA_APURANDO,
    PARTIDA_FIM_MAO,
    PARTIDA_FIM_PARTIDA,
    /* Truco (no fim para os numeros dos estados antigos nao mudarem). */
    PARTIDA_ANUNCIO_PEDIDO,      /* "TRUCO!" com o nome de quem pediu */
    PARTIDA_COBERTURA_RESPOSTA,  /* passa o computador para quem responde */
    PARTIDA_RESPOSTA,            /* aceitar, correr ou pedir mais */
    PARTIDA_POUSO,               /* carta pousou: pausa com a mesa a mostra */
    PARTIDA_DISTRIBUINDO,        /* cartas saindo do monte, vira aparecendo */
    PARTIDA_RECOLHENDO           /* cartas voltando ao monte, embaralhar */
} EstadoPartida;

typedef enum { RESPOSTA_ACEITAR, RESPOSTA_CORRER, RESPOSTA_AUMENTAR } RespostaTruco;

/* Ultimo acontecimento da negociacao, para quem vem depois (animacao dos
   personagens, sons e VAR) reagir sem a partida conhecer nenhum deles.
   valor: em PEDIU e AUMENTOU, o valor pedido; em ACEITOU, o valor que a
   mao passou a valer; em CORREU, os pontos que a outra dupla levou. */
typedef enum {
    EVENTO_NENHUM, EVENTO_PEDIU, EVENTO_ACEITOU, EVENTO_CORREU, EVENTO_AUMENTOU
} TipoEvento;

typedef struct {
    TipoEvento tipo;
    int assento;   /* quem fez */
    int valor;
} EventoPartida;

/* Carta ja jogada nesta rodada. Guarda o assento para a tela saber de que
   lado da mesa ela fica (gira junto com a camera) e a posicao que ocupava
   na mao, de onde o voo comeca. */
typedef struct {
    Carta carta;
    int assento;
    int posicaoNaMao;
} CartaNaMesa;

/* ATENCAO: nunca copie um PartidaGui por valor. mesa.ordem guarda ponteiros
   para mesa.jogadores; numa copia eles continuariam apontando para o
   original. Use sempre por ponteiro e reinicie no mesmo lugar. */
typedef struct {
    Mesa mesa;               /* jogadores, ordem de jogo, vira e placar */
    Baralho baralho;         /* embaralhado de novo a cada mao */
    Mao mao;                 /* mao atual: rodadas, aposta e manilha */
    Valor manilha;
    Ordem fila;              /* copia de mesa.ordem consumida na rodada */

    CartaNaMesa naMesa[TOTAL_CARTAS];
    int qtdNaMesa;

    /* Apuracao da ultima rodada: indices em naMesa das cartas destacadas
       (-1 = nenhuma) e o resultado (0, 1 ou EMPATE). Na vitoria so destaque[0]
       e usado; no empate, a melhor carta de cada dupla. */
    int destaque[2];
    int resultadoRodada;

    /* Fim de rodada (ritmo, nao regra): as cartas da rodada que acabou, na
       ordem em que voltam ao monte (a partir da vencedora), e o tempo desde
       a apuracao (ANIMA_FIM_RODADA_*). Seguem a mostra depois que naMesa e
       limpa para a rodada nova. So quando a mao continua: as da ultima
       rodada voltam no recolhimento. qtd 0 = nada voltando. */
    CartaNaMesa rodadaVoltando[TOTAL_CARTAS];
    int qtdRodadaVoltando;
    float tempoRodadaVoltando;

    int assentoDaVez;        /* quem joga; nas telas de fim, o ultimo que jogou */
    int duplaVencedoraMao;   /* 0, 1 ou MAO_EMPATE, valido em FIM_MAO */
    int pontosDaMao;
    int duplaVencedoraPartida;   /* 0 ou 1, valido em FIM_PARTIDA */

    /* Truco: quem fez o ultimo pedido e quem responde agora (o proximo na
       ordem de jogo depois dele, sempre da outra dupla). A vez de jogar
       continua com assentoDaVez durante toda a negociacao (main.c 386-404). */
    int assentoPediu;
    int assentoResponde;
    int assentoCorreu;       /* -1, ou quem correu (a mao acabou por corrida) */

    /* Le-se comparando contadorEventos com o ultimo valor visto: muda a
       cada evento e nunca volta a zero, nem numa partida nova. */
    EventoPartida ultimoEvento;
    unsigned contadorEventos;

    EstadoPartida estado;
    float tempoNoEstado;
    /* De quem era a camera antes desta tela e quanto dura o giro ate a de
       agora (0 se e a mesma): a trava das coberturas. */
    int vistoAnterior;
    float tempoGiro;
    /* Mao baixando ao leque neste estado (ritmo, nao regra): de quem (-1 =
       nenhuma), quando comeca e quando acaba. Enquanto ela baixa a face
       ainda pode aparecer; se a camera vai para outro assento, o giro
       espera ela acabar (atrasoGiro). vistoDe: de quem era a camera. */
    int maoBaixando;
    float maoBaixaInicio, maoBaixaFim;
    float atrasoGiro;
    int vistoDe;
    /* ANUNCIO do pedido: quando a SAIDA comeca (desde o comeco do anuncio;
       < 0 = no tempo natural do nivel, anima_grito_saida_natural). O pulo
       na permanencia a traz para o quadro do clique. Ritmo, nao regra. */
    float anuncioSaida;
    int falhas;              /* quantas funcoes de src/ devolveram erro */

    /* HISTORICO (o VAR, src/historico.h), preenchido como o main.c faz:
       uma lista por partida (criada em partida_iniciar, destruida na
       proxima ou em partida_encerrar) e o registro da rodada em andamento,
       que entra na lista quando a rodada acaba (apurada ou corrida). Duplas
       do historico em 1/2 (CLAUDE.md). */
    tp_listad *historico;
    RegistroRodada registro;
} PartidaGui;

/* Estado de uma partida ENTRE duas maos: tudo o que e preciso para
   recomecar dali (preparo do salvamento a prova de falha; o modulo de
   gravar e ler e do grupo). Duplas na numeracao interna 0/1. */
typedef struct {
    char times[2][NOME_TAMANHO];
    char jogadores[NUM_JOGADORES][NOME_TAMANHO];
    int pontos[2];           /* placar de cada dupla interna */
    int numeroDaMao;         /* a proxima mao a ser jogada (mesa.numeroDaRodada) */
    int abreProxima;         /* assento de quem abre a proxima mao */
} EstadoPartidaSalvo;

/* Comeca uma partida nova do zero (placar 0 x 0). */
void partida_iniciar(PartidaGui *p);

/* Comeca a partir de um estado salvo entre maos: nomes, placar, numero da
   mao e quem abre a proxima (o --placar provisorio usa esta). */
void partida_iniciar_de(PartidaGui *p, const EstadoPartidaSalvo *e);

/* O estado no fim da mao (FIM_MAO, RECOLHENDO ou FIM_PARTIDA), para salvar.
   Devolve 0 fora do fim de mao (no meio dela o estado nao basta: ver o
   relatorio do salvamento). */
int partida_estado_salvavel(const PartidaGui *p, EstadoPartidaSalvo *e);

/* SALVAMENTO A PROVA DE FALHA (src/salvamento.h, dos colegas): o arquivo
   em que a partida e gravada (o partida.sav ao lado do executavel, junto
   com a caderneta), ou NULL para nao gravar (o padrao: testes e
   conferencias nunca gravam). A interface SO GRAVA, nos mesmos momentos do
   terminal (a mesa inicial, o fim de cada mao e o fim da partida, marcado
   "encerrada"); continuar uma partida salva e pelo terminal. */
void partida_arquivo_salvamento(const char *caminho);

/* Libera o historico (fim do programa; partida_iniciar ja libera o da
   partida anterior). */
void partida_encerrar(PartidaGui *p);

/* Avanca o tempo e as transicoes automaticas. Chamar uma vez por quadro. */
void partida_atualizar(PartidaGui *p, float dt);

/* Duracao do giro da camera de um assento para outro, pelo menor caminho:
   0 (mesmo assento), PARTIDA_TEMPO_GIRO_90 ou PARTIDA_TEMPO_GIRO_180. A
   tela usa a mesma conta para animar a camera. */
float partida_tempo_giro(int de, int para);

/* Trava de clique do estado atual, no minimo PARTIDA_TEMPO_TRAVA: nas
   coberturas, a espera da mao baixar mais o giro inteiro; na vez e na
   resposta, ate a ultima carta chegar na mao (partida_tempo_mao). */
float partida_trava(const PartidaGui *p);

/* ORDEM DA RODADA (painel do topo): os 4 assentos na ordem em que jogam
   nesta rodada, lidos da fila da mesa (mesa.ordem) numa copia, com
   removerMesa, como chamar_proximo faz (main.c 361 e 373). Devolve
   quantos leu (4, ou 0 com a fila vazia). */
int partida_ordem_da_rodada(const PartidaGui *p, int saida[4]);
/* O assento ja jogou carta nesta rodada (esta em naMesa). */
int partida_ja_jogou(const PartidaGui *p, int assento);

/* PAINEL DE DECISAO: quantos pontos a dupla que pediu leva se quem responde
   CORRER agora. Perguntado ao modulo numa copia da Mao (mao_correr), sem
   repetir a regra do aposta.c; 0 fora da resposta. */
int partida_pontos_se_correr(const PartidaGui *p);

/* Quanto a mao de qtd cartas leva para levantar (1) ou baixar (0). O
   levantar so comeca depois do borrao sumir (ANIMA_MAO_INICIO_LEVANTAR):
   todas arrastam juntas e depois cada uma vira ANIMA_MAO_ATRASO_VIRA
   depois da anterior; ao baixar, ANIMA_MAO_ATRASO entre elas. */
float partida_tempo_mao(int qtd, int levantar);

/* Quem vai abrir a proxima mao: pergunta ao modulo mesa (iniciarNovaRodada)
   numa copia da Mesa, sem mudar a de verdade. O embaralhar termina com o
   monte virado para ele (a distribuicao parte dali). */
int partida_quem_abre_a_proxima(const PartidaGui *p);

/* Quanto dura o RECOLHENDO desta mao (sequencia visivel, vira e embaralhar). */
float partida_tempo_recolher(const PartidaGui *p);

/* Onde a camera esta parada agora, ou -1 enquanto ela gira. Uma face de
   mao so pode aparecer com a camera parada no assento do dono (teste). */
int partida_assento_da_camera(const PartidaGui *p);

/* Clique ou ESPACO durante DISTRIBUINDO ou RECOLHENDO: pula o resto da
   animacao (vai para a cobertura, ou para a mao nova). Na PERMANENCIA do
   anuncio do pedido, pula para a saida dele (a entrada e a batida nao se
   pulam). Nao e confirmacao: a tela seguinte comeca do zero, com a trava
   dela. Devolve 1 se pulou. */
int partida_pular_animacao(PartidaGui *p);
/* O anuncio do pedido: quando a saida comeca e quanto o estado dura
   (saida, mais o pulso do VALE), em segundos desde o comeco dele. */
float partida_anuncio_saida(const PartidaGui *p);
float partida_tempo_anuncio(const PartidaGui *p);

/* Clique ou ESPACO. Devolve 1 se foi aceito (mudou de estado). */
int partida_confirmar(PartidaGui *p);

/* O jogador da vez joga a carta da posicao pos (0 a qtdCartas-1).
   Devolve 1 se a carta saiu da mao. */
int partida_jogar_carta(PartidaGui *p, int pos);

/* Quem esta na vez pede truco (ou seis, doze...). So em
   VEZ_DO_JOGADOR, antes de jogar a carta e depois da trava. Devolve 1 se
   o modulo aceitou o pedido. */
int partida_pedir_truco(PartidaGui *p);

/* Quem responde escolhe, em RESPOSTA e depois da trava. Devolve 1 se o
   modulo aceitou. */
int partida_responder(PartidaGui *p, RespostaTruco resposta);

/* O botao de pedir esta ativo agora? Pergunta ao proprio modulo, numa copia
   da Mao, em vez de repetir as regras do aposta.c. Em *proximo vai o valor
   que seria pedido (pode ser NULL). Vale para quem esta na vez (em
   VEZ_DO_JOGADOR) e para quem responde (em RESPOSTA, o "pedir mais"). */
int partida_pode_pedir(const PartidaGui *p, int *proximo);

/* Proximo valor que alguma dupla poderia pedir agora (0 = nenhum, a mao
   ja esta no maximo). So para o rotulo do botao desativado: "PEDIR SEIS"
   cinza mostra que o seis existe, mas nao e a sua vez de pedir. */
int partida_proximo_valor(const PartidaGui *p);

/* Nome do valor para botoes e anuncios: 3 TRUCO, 6 SEIS, 12 DOZE (o
   enunciado so tem esses tres pedidos; nao ha nove).
   Fora da tabela, o proprio numero ("15"), para a tela nao quebrar se a
   sequencia do aposta.c mudar. saida precisa de pelo menos 12 bytes. */
void partida_nome_do_valor(int valor, char *saida, int tamanho);

/* Consultas para a tela. */
int partida_assento_visto(const PartidaGui *p);   /* de quem e a camera */
int partida_mao_visivel(const PartidaGui *p);     /* assento cuja mao pode aparecer, ou -1 */
const char *partida_nome(int assento);
/* Nome do time da dupla interna (0 = azul, assentos 0 e 2; 1 = vermelho,
   assentos 1 e 3) e os nomes padrao do menu. */
const char *partida_nome_do_time(int dupla);
const char *partida_nome_padrao(int assento);
const char *partida_time_padrao(int dupla);
/* Os nomes digitados no menu (ja arrumados: nomes.h). Valem a partir do
   proximo partida_iniciar, que cria os Jogadores com eles. */
void partida_definir_nomes(const char times[2][NOME_TAMANHO], const char jogadores[NUM_JOGADORES][NOME_TAMANHO]);
int partida_pontos(const PartidaGui *p, int dupla); /* dupla interna 0/1 */

#endif
