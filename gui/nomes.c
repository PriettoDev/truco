#include <stdio.h>
#include <string.h>
#include "nomes.h"
#include "jogador.h"

/* Se o Jogador.nome de src/ mudar de tamanho, isto nao compila: o limite
   de letras teria de ser revisto. */
typedef char nome_cabe_no_jogador[(sizeof(((Jogador *)0)->nome) == NOME_TAMANHO) ? 1 : -1];
typedef char letras_cabem[(NOME_LETRAS_MAX * 2 < NOME_TAMANHO) ? 1 : -1];

int nome_aceita(int codepoint) {
    return (codepoint >= 32 && codepoint <= 126) || (codepoint >= 0xA0 && codepoint <= 0xFF);
}

int nome_letras(const char *nome) {
    int n = 0;
    for (const unsigned char *p = (const unsigned char *)nome; *p; p++)
        if ((*p & 0xC0) != 0x80) n++;   /* bytes de continuacao nao sao letras novas */
    return n;
}

int nome_inserir(char nome[NOME_TAMANHO], int codepoint) {
    size_t n = strlen(nome);
    if (!nome_aceita(codepoint) || nome_letras(nome) >= NOME_LETRAS_MAX) return 0;
    if (codepoint < 0x80) {
        if (n + 1 >= NOME_TAMANHO) return 0;
        nome[n] = (char)codepoint;
        nome[n + 1] = '\0';
    } else {   /* Latin-1 em UTF-8: dois bytes */
        if (n + 2 >= NOME_TAMANHO) return 0;
        nome[n] = (char)(0xC0 | (codepoint >> 6));
        nome[n + 1] = (char)(0x80 | (codepoint & 0x3F));
        nome[n + 2] = '\0';
    }
    return 1;
}

int nome_apagar(char nome[NOME_TAMANHO]) {
    size_t n = strlen(nome);
    if (n == 0) return 0;
    /* volta ate o comeco da ultima letra (pula os bytes 10xxxxxx) */
    do n--; while (n > 0 && ((unsigned char)nome[n] & 0xC0) == 0x80);
    nome[n] = '\0';
    return 1;
}

void nome_arrumar(char nome[NOME_TAMANHO], const char *padrao) {
    size_t ini = 0, fim = strlen(nome);
    while (nome[ini] == ' ') ini++;
    while (fim > ini && nome[fim - 1] == ' ') fim--;
    if (fim == ini) {
        snprintf(nome, NOME_TAMANHO, "%s", padrao);
        return;
    }
    memmove(nome, nome + ini, fim - ini);
    nome[fim - ini] = '\0';
}
