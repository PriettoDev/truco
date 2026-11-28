#include "times_gui.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define TIMES_NOME 30      /* = sizeof(Jogador.nome) */
#define TIMES_LINHA 128

typedef struct {
    char nome[TIMES_NOME];
    int time;
} RegistroTime;

static RegistroTime *registros;
static int qtd, capacidade;
static char caminho[1024];
static int aberto;
static char destaque[4][TIMES_NOME];
static int temDestaque;

static RegistroTime *achar(const char *nome) {
    for (int i = 0; i < qtd; i++)
        if (strcmp(registros[i].nome, nome) == 0) return &registros[i];
    return NULL;
}

/* Poe ou troca o time de um nome (vale o ultimo). Nome vazio, comprido
   demais ou com quebra de linha nao entra (nao caberia numa linha). */
static void por(const char *nome, int time) {
    RegistroTime *r;
    if (nome == NULL || nome[0] == '\0' || strlen(nome) >= TIMES_NOME || strpbrk(nome, "\r\n")) return;
    if (time != 0 && time != 1) return;
    r = achar(nome);
    if (r == NULL) {
        if (qtd == capacidade) {
            int nova = capacidade ? capacidade * 2 : 64;
            RegistroTime *maior = realloc(registros, (size_t)nova * sizeof *registros);
            if (maior == NULL) return;   /* sem memoria: so nao guarda */
            registros = maior;
            capacidade = nova;
        }
        r = &registros[qtd++];
        snprintf(r->nome, sizeof r->nome, "%s", nome);
    }
    r->time = time;
}

void times_gui_limpar(void) {
    free(registros);
    registros = NULL;
    qtd = capacidade = 0;
    temDestaque = 0;
}

int times_gui_abrir(const char *arquivo) {
    FILE *f;
    char linha[TIMES_LINHA];
    times_gui_fechar();
    snprintf(caminho, sizeof caminho, "%s", arquivo);
    aberto = 1;
    f = fopen(arquivo, "r");
    if (f == NULL) return 0;   /* ainda nao existe: comeca vazio */
    while (fgets(linha, sizeof linha, f)) {
        size_t n = strlen(linha);
        /* linha comprida demais (estragada): descarta o resto dela */
        if (n == sizeof linha - 1 && linha[n - 1] != '\n') {
            int c;
            while ((c = fgetc(f)) != EOF && c != '\n') { }
            continue;
        }
        while (n > 0 && (linha[n - 1] == '\n' || linha[n - 1] == '\r')) linha[--n] = '\0';
        /* "0|Nome" ou "1|Nome"; qualquer outra coisa e pulada */
        if (n < 3 || (linha[0] != '0' && linha[0] != '1') || linha[1] != '|') continue;
        por(linha + 2, linha[0] - '0');
    }
    fclose(f);
    return qtd;
}

void times_gui_fechar(void) {
    times_gui_limpar();
    aberto = 0;
    caminho[0] = '\0';
}

int times_gui_time(const char *nome) {
    const RegistroTime *r = nome ? achar(nome) : NULL;
    return r ? r->time : -1;
}

/* Grava num arquivo temporario e troca: se o jogo cair no meio, o arquivo
   antigo continua inteiro. */
static int gravar(void) {
    char temp[1040];
    FILE *f;
    snprintf(temp, sizeof temp, "%s.tmp", caminho);
    f = fopen(temp, "w");
    if (f == NULL) return 0;
    for (int i = 0; i < qtd; i++) fprintf(f, "%d|%s\n", registros[i].time, registros[i].nome);
    if (fclose(f) != 0) {
        remove(temp);
        return 0;
    }
    remove(caminho);   /* no Windows o rename nao sobrescreve */
    if (rename(temp, caminho) != 0) {
        remove(temp);
        return 0;
    }
    return 1;
}

void times_gui_definir_destaque(const char *const nomes[4]) {
    for (int s = 0; s < 4; s++) snprintf(destaque[s], TIMES_NOME, "%s", nomes[s] ? nomes[s] : "");
    temDestaque = 1;
}

int times_gui_registrar_partida(const char *const nomes[4]) {
    if (!aberto) return 0;
    for (int s = 0; s < 4; s++) por(nomes[s], s % 2);
    times_gui_definir_destaque(nomes);
    if (!gravar()) {
        fprintf(stderr, "TIMES: nao foi possivel gravar %s (o mural segue sem a cor nova)\n", caminho);
        return 0;
    }
    return 1;
}

void times_gui_definir(const char *nome, int time) {
    por(nome, time);
}

int times_gui_destacado(const char *nome) {
    if (!temDestaque || nome == NULL) return 0;
    for (int s = 0; s < 4; s++)
        if (destaque[s][0] && strcmp(destaque[s], nome) == 0) return 1;
    return 0;
}

int times_gui_tem_destaque(void) {
    return temDestaque;
}
