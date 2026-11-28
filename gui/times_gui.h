#ifndef TIMES_GUI_H
#define TIMES_GUI_H

/*
 * times_gui.h - o TIME de cada freguês, para o MURAL pintar a linha dele na
 * cor do time (SEM raylib: o teste roda sem janela).
 *
 * A caderneta (src/caderneta.c, dos colegas) nao guarda o time e src/ nao
 * muda: o time fica num arquivo SO DA INTERFACE, ao lado do caderneta.txt
 * (times_gui.txt), uma linha por nome: "0|Nome" (time azul, assentos 0 e
 * 2) ou "1|Nome" (vermelho, 1 e 3). Vale o ULTIMO time em que o nome
 * jogou; e gravado no fim de cada partida, junto com a caderneta. Arquivo
 * ausente ou estragado nao quebra nada: as linhas estragadas sao puladas e,
 * sem arquivo, o mural fica com as linhas neutras.
 *
 * Tambem guarda, so enquanto o jogo esta aberto, os quatro da ULTIMA
 * partida jogada nesta sessao (o destaque do MURAL). Abrir o jogo do zero:
 * ninguem em destaque.
 *
 * Fechado (conferencias e testes de partida), registrar nao faz nada:
 * nenhuma partida de conferencia deixa time nem destaque.
 */

/* Le o arquivo (pode nao existir: comeca vazio) e passa a gravar nele.
   Zera o destaque da sessao. Devolve quantos nomes leu. */
int times_gui_abrir(const char *arquivo);
void times_gui_fechar(void);

/* O time do nome: 0 azul, 1 vermelho, -1 sem registro. */
int times_gui_time(const char *nome);

/* FIM DE PARTIDA: os quatro nomes, na ordem dos assentos (o time e
   assento % 2): o time de cada um passa a ser este, os quatro viram o
   destaque da sessao e o arquivo e regravado. Fechado, nao faz nada.
   Devolve 1 se gravou. */
int times_gui_registrar_partida(const char *const nomes[4]);

/* O DESTAQUE: 1 se o nome e de um dos quatro da ultima partida desta
   sessao (0 sem partida jogada desde que o jogo abriu). */
int times_gui_destacado(const char *nome);
int times_gui_tem_destaque(void);

/* Para a conferencia de leitura (com a caderneta de exemplo em memoria):
   poe um time e o destaque sem arquivo, e limpa tudo depois. */
void times_gui_definir(const char *nome, int time);
void times_gui_definir_destaque(const char *const nomes[4]);
void times_gui_limpar(void);

#endif
