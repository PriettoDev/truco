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

static int continuacao(unsigned char b) {
    return (b & 0xC0) == 0x80;   /* 10xxxxxx: segundo byte de uma letra */
}

int nome_cursor_valido(const char *nome, int cursor) {
    int n = (int)strlen(nome);
    if (cursor < 0) return 0;
    if (cursor > n) return n;
    while (cursor > 0 && continuacao((unsigned char)nome[cursor])) cursor--;   /* no meio de um acento: volta */
    return cursor;
}

int nome_inserir_em(char nome[NOME_TAMANHO], int *cursor, int codepoint) {
    unsigned char bytes[2];
    int n = (int)strlen(nome), tam, c = nome_cursor_valido(nome, *cursor);
    if (!nome_aceita(codepoint) || nome_letras(nome) >= NOME_LETRAS_MAX) return 0;
    if (codepoint < 0x80) {
        bytes[0] = (unsigned char)codepoint;
        tam = 1;
    } else {   /* Latin-1 em UTF-8: dois bytes */
        bytes[0] = (unsigned char)(0xC0 | (codepoint >> 6));
        bytes[1] = (unsigned char)(0x80 | (codepoint & 0x3F));
        tam = 2;
    }
    if (n + tam >= NOME_TAMANHO) return 0;
    memmove(nome + c + tam, nome + c, (size_t)(n - c + 1));   /* abre espaco, com o '\0' junto */
    memcpy(nome + c, bytes, (size_t)tam);
    *cursor = c + tam;
    return 1;
}

int nome_apagar_antes(char nome[NOME_TAMANHO], int *cursor) {
    int c = nome_cursor_valido(nome, *cursor), ini;
    if (c == 0) return 0;
    ini = nome_cursor_andar(nome, c, -1);
    memmove(nome + ini, nome + c, strlen(nome + c) + 1);
    *cursor = ini;
    return 1;
}

int nome_apagar_depois(char nome[NOME_TAMANHO], int cursor) {
    int c = nome_cursor_valido(nome, cursor), fim = nome_cursor_andar(nome, c, 1);
    if (fim == c) return 0;
    memmove(nome + c, nome + fim, strlen(nome + fim) + 1);
    return 1;
}

int nome_cursor_andar(const char *nome, int cursor, int letras) {
    int n = (int)strlen(nome), c = nome_cursor_valido(nome, cursor);
    for (; letras > 0 && c < n; letras--)
        do c++; while (c < n && continuacao((unsigned char)nome[c]));
    for (; letras < 0 && c > 0; letras++)
        do c--; while (c > 0 && continuacao((unsigned char)nome[c]));
    return c;
}

int nome_byte_da_letra(const char *nome, int letra) {
    return nome_cursor_andar(nome, 0, letra < 0 ? 0 : letra);
}

int nome_letra_do_byte(const char *nome, int byte) {
    int c = nome_cursor_valido(nome, byte), letras = 0;
    for (int i = 0; i < c; i++)
        if (!continuacao((unsigned char)nome[i])) letras++;
    return letras;
}

int nome_inserir(char nome[NOME_TAMANHO], int codepoint) {
    int c = (int)strlen(nome);
    return nome_inserir_em(nome, &c, codepoint);
}

int nome_apagar(char nome[NOME_TAMANHO]) {
    int c = (int)strlen(nome);
    return nome_apagar_antes(nome, &c);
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
