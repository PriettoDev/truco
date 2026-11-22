#ifndef LEITURA_H
#define LEITURA_H

/*
 * leitura.h - conferencia da REGRA DE LEITURA (tema.h), ao abrir o jogo:
 * desenha cada tela fora da janela, com nomes de 14 letras, e confere cada
 * texto que passou pelo ui.c: nenhum menor que TEMA_TEXTO_MIN px e todos
 * com contraste de pelo menos TEMA_CONTRASTE_MIN contra o que esta atras
 * (o fundo e medido na propria tela desenhada sem os textos), e nenhum
 * desbotado (texto meio transparente com a tela parada). Botao
 * desligado (cinza de proposito) nao entra no contraste.
 *
 * Fora da regra, por serem arte provisoria e nao texto: as letras do
 * retrato provisorio (sao o lugar da foto), as faces das cartas e o
 * marcador de imagem faltando.
 */
int conferir_leitura(void);

#endif
