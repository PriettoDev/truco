#ifndef NOMES_H
#define NOMES_H

/*
 * nomes.h - os nomes que o jogador digita no menu (times e jogadores).
 *
 * Sem raylib (o teste usa). O texto e UTF-8, mas so entram os caracteres
 * que as fontes do jogo tem (recursos.c: ASCII visivel e Latin-1, os
 * acentos do portugues): assim nenhum nome vira "?" na tela, e cada letra
 * ocupa no maximo 2 bytes. Com NOME_LETRAS_MAX letras, o nome mais longo
 * tem 28 bytes e cabe no Jogador.nome de 30 (src/jogador.h), sem mexer em
 * src/.
 */
#define NOME_LETRAS_MAX 14
#define NOME_TAMANHO    30   /* = sizeof(Jogador.nome): conferido em nomes.c */

/* O caractere (codepoint) pode entrar num nome? */
int nome_aceita(int codepoint);

/* CURSOR: posicao em BYTES dentro do nome (0 = antes da primeira letra,
   strlen = depois da ultima), sempre no comeco de uma letra: nunca entre os
   2 bytes de um acento (as funcoes abaixo so andam letra por letra e
   consertam um cursor que caia no meio). */
int nome_cursor_valido(const char *nome, int cursor);

/* Poe o caractere na posicao do cursor e anda o cursor para depois dele;
   0 se nao coube ou nao e aceito (o cursor fica onde estava). */
int nome_inserir_em(char nome[NOME_TAMANHO], int *cursor, int codepoint);
/* Backspace: tira a letra inteira ANTES do cursor (o cursor volta junto). */
int nome_apagar_antes(char nome[NOME_TAMANHO], int *cursor);
/* Delete: tira a letra inteira DEPOIS do cursor (o cursor fica). */
int nome_apagar_depois(char nome[NOME_TAMANHO], int cursor);
/* Anda o cursor 'letras' letras (negativo para a esquerda), sem passar das
   pontas. */
int nome_cursor_andar(const char *nome, int cursor, int letras);
/* Conversao entre letra (o que se ve) e byte (onde o cursor fica). */
int nome_byte_da_letra(const char *nome, int letra);
int nome_letra_do_byte(const char *nome, int byte);

/* Atalhos com o cursor no fim (o teste e o comeco do menu usam). */
int nome_inserir(char nome[NOME_TAMANHO], int codepoint);
int nome_apagar(char nome[NOME_TAMANHO]);

/* Quantas letras (nao bytes) o nome tem. */
int nome_letras(const char *nome);

/* Tira os espacos das pontas; vazio (ou so espacos) volta ao padrao. */
void nome_arrumar(char nome[NOME_TAMANHO], const char *padrao);

#endif
