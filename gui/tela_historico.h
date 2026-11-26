#ifndef TELA_HISTORICO_H
#define TELA_HISTORICO_H

/*
 * tela_historico.h - a janela HISTORICO, por cima do menu: o quadro de
 * bar centralizado com o titulo, "Mural do Bar" e a tabela dos fregueses
 * da caderneta (tabela_fregueses.c, a mesma da tela de fim). Fecha com
 * ESC, com o FECHAR e com um clique fora dela. O borrao do menu atras e do
 * main_gui.c (a raylib nao aninha texturas de desenho).
 */
#include "jogo.h"
#include "raylib.h"

Rectangle historico_area_janela(void);
Rectangle historico_area_fechar(void);
Rectangle historico_area_tabela(void);

/* Le mouse e teclado com a janela aberta; fecha pelo jogo.c (a entrada
   fica presa). Devolve 1 se fechou. */
int historico_atualizar(Jogo *j, Vector2 mouse, float dt);
/* A janela (o veu escuro e o borrao ficam com quem chama). Na entrada,
   alfa e escala seguem jogo.tempoHistorico. */
void historico_desenhar(const Jogo *j);
/* Quanto a janela ja entrou (0 a 1): o borrao e o veu acompanham. */
float historico_entrada(const Jogo *j);

#endif
