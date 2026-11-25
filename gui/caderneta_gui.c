#include "caderneta_gui.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* A caderneta que cadgui_abrir abriu e a que esta em uso (pode ser outra:
   cadgui_usar). Estado e versao vao junto, para a tela saber o que dizer. */
static Caderneta propria;
static int propriaAberta;
static Caderneta *atual;
static EstadoCaderneta estado = CADGUI_FECHADA;
static unsigned versao;

int cadgui_abrir(const char *arquivo) {
    cadgui_fechar();
    /* main.c 569-572: o arquivo que nao existe vira uma caderneta vazia; o
       que existe e nao se le e erro. La o programa para; aqui o jogo segue
       sem caderneta, e o arquivo estragado fica intocado. */
    if (!caderneta_inicializar(&propria, arquivo)) {
        estado = CADGUI_ILEGIVEL;
        atual = NULL;
        fprintf(stderr, "CADERNETA: %s esta invalido ou nao pode ser lido; o jogo segue sem gravar\n", arquivo);
        return 0;
    }
    propriaAberta = 1;
    atual = &propria;
    estado = CADGUI_ABERTA;
    versao++;
    return 1;
}

void cadgui_fechar(void) {
    if (propriaAberta) caderneta_destruir(&propria);   /* main.c 621 */
    if (atual == &propria) atual = NULL;
    propriaAberta = 0;
    if (atual == NULL) estado = CADGUI_FECHADA;
    versao++;
}

Caderneta *cadgui_usar(Caderneta *c) {
    Caderneta *antes = atual;
    atual = c;
    estado = c ? CADGUI_ABERTA : CADGUI_FECHADA;
    versao++;
    return antes;
}

EstadoCaderneta cadgui_estado(void) { return estado; }
unsigned cadgui_versao(void) { return versao; }

/* TEMPORARIO: substituir por uma funcao publica da caderneta (algo como
   int caderneta_nome_valido(const char *nome)). Copia do nome_valido
   (static) de src/caderneta.c 32-40: de 1 a 29 bytes, sem tab, quebra de
   linha nem |, que separam as colunas do arquivo. Do menu so o | chega
   (nomes.c recusa os controles e corta em 14 letras). */
static int nome_aceito(const char *nome) {
    size_t tamanho;
    if (nome == NULL) return 0;
    tamanho = strlen(nome);
    if (tamanho == 0 || tamanho >= CADERNETA_NOME_MAX) return 0;
    return strpbrk(nome, "\t\r\n|") == NULL;
}

int cadgui_consultar(const char *nome, FreguesAVL *f) {
    const FreguesAVL *achado;
    if (atual == NULL) return -1;
    if (!nome_aceito(nome)) return -2;
    achado = caderneta_buscar(atual, nome);
    if (achado == NULL) return 0;
    if (f) *f = *achado;
    return 1;
}

int cadgui_registrar_nome(const char *nome) {
    int inserido;
    if (atual == NULL) return -1;
    /* main.c 153-163: busca; se nao achou, adiciona zerado (e ja grava) */
    if (caderneta_buscar(atual, nome) != NULL) return 0;
    inserido = caderneta_adicionar(atual, nome);
    if (inserido != 1) {
        fprintf(stderr, "CADERNETA: nao foi possivel cadastrar \"%s\"\n", nome);
        return -1;
    }
    versao++;
    return 1;
}

int cadgui_registrar_mao(const Mesa *mesa, const tp_listad *historico, const Mao *mao) {
    CadernetaDelta deltas[NUM_JOGADORES] = { { 0 } };
    unsigned long long trucos[NUM_JOGADORES] = { 0 }, corridas[NUM_JOGADORES] = { 0 };
    size_t n = 0;
    if (atual == NULL || mesa == NULL || historico == NULL || mao == NULL) return 0;

    /* TEMPORARIO: substituir pela funcao publica da caderneta (algo como
       int caderneta_registrar_mao(Caderneta *, const Mesa *, const
       tp_listad *, const Mao *)). Copia do registrarEstatisticasMao
       (static) do main.c da progresso-salvo, linhas 470-508.
       main.c 475-499: os eventos das
       rodadas DESTA mao no historico; pedidos (truco, seis, doze) e
       corridas contam para quem fez (indiceJogador e o assento). */
    for (const tp_no *no = historico->ini; no != NULL; no = no->prox) {
        const RegistroRodada *registro = &no->info;
        if (registro->numeroMao != mesa->numeroDaRodada) continue;
        for (int i = 0; i < registro->qtdEventos; i++) {
            const EventoAposta *evento = &registro->eventos[i];
            int jogador = evento->indiceJogador;
            if (jogador < 0 || jogador >= NUM_JOGADORES) return 0;
            if (evento->tipo == VAR_PEDIU_TRUCO || evento->tipo == VAR_PEDIU_SEIS || evento->tipo == VAR_PEDIU_DOZE)
                trucos[jogador]++;
            else if (evento->tipo == VAR_CORREU)
                corridas[jogador]++;
        }
    }
    /* main.c 501-507: uma mao ganha para os dois da dupla vencedora
       (dupla_vencedora e 0/1; Jogador.dupla e 1/2). Diferente do main.c, so
       entra quem esta na caderneta: um nome que ela recusou (com | ou tab)
       faria o caderneta_aplicar recusar a mao dos quatro. */
    for (int i = 0; i < NUM_JOGADORES; i++) {
        if (caderneta_buscar(atual, mesa->jogadores[i].nome) == NULL) continue;
        deltas[n].nome = mesa->jogadores[i].nome;
        deltas[n].maos_ganhas = mao->dupla_vencedora == mesa->jogadores[i].dupla - 1 ? 1 : 0;
        deltas[n].trucos_pedidos = trucos[i];
        deltas[n].vezes_correu = corridas[i];
        n++;
    }
    if (n == 0) return 0;
    if (!caderneta_aplicar(atual, deltas, n)) {
        fprintf(stderr, "CADERNETA: erro ao gravar as estatisticas da mao\n");
        return 0;
    }
    versao++;
    return 1;
}

int cadgui_registrar_partida(const Mesa *mesa) {
    CadernetaDelta deltas[NUM_JOGADORES] = { { 0 } };
    size_t n = 0;
    if (atual == NULL || mesa == NULL) return 0;
    /* main.c 600-610: partidas_jogadas = 1 para cada um, numa gravacao so */
    for (int i = 0; i < NUM_JOGADORES; i++) {
        if (caderneta_buscar(atual, mesa->jogadores[i].nome) == NULL) continue;
        deltas[n].nome = mesa->jogadores[i].nome;
        deltas[n].partidas_jogadas = 1;
        n++;
    }
    if (n == 0) return 0;
    if (!caderneta_aplicar(atual, deltas, n)) {
        fprintf(stderr, "CADERNETA: erro ao salvar o total de partidas\n");
        return 0;
    }
    versao++;
    return 1;
}

/* ------------------------------------------------------------- mural */

typedef struct {
    FreguesAVL *saida;
    int max, n;
} Coleta;

static void coletar(const FreguesAVL *f, void *contexto) {
    Coleta *c = contexto;
    if (c->n < c->max) c->saida[c->n++] = *f;
}

/* Crescente de maos ganhas; no empate, pelo nome (a mesma ordem em que a
   arvore entrega, ja que o qsort nao e estavel). */
static int comparar(const void *a, const void *b) {
    const FreguesAVL *x = a, *y = b;
    if (x->maos_ganhas != y->maos_ganhas) return x->maos_ganhas < y->maos_ganhas ? -1 : 1;
    return strcmp(x->nome, y->nome);
}

int cadgui_mural(FreguesAVL *saida, int max) {
    Coleta c = { saida, max, 0 };
    if (atual == NULL || atual->raiz == NULL || saida == NULL || max <= 0) return 0;
    arvore_avl_em_ordem(atual->raiz, coletar, &c);
    qsort(saida, (size_t)c.n, sizeof saida[0], comparar);
    return c.n;
}
