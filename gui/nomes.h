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

/* Poe o caractere no fim do nome; 0 se nao coube ou nao e aceito. */
int nome_inserir(char nome[NOME_TAMANHO], int codepoint);

/* Tira a ultima letra inteira (os 2 bytes de um acento juntos); 0 se o
   nome ja estava vazio. */
int nome_apagar(char nome[NOME_TAMANHO]);

/* Quantas letras (nao bytes) o nome tem. */
int nome_letras(const char *nome);

/* Tira os espacos das pontas; vazio (ou so espacos) volta ao padrao. */
void nome_arrumar(char nome[NOME_TAMANHO], const char *padrao);

#endif
