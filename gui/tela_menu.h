#ifndef TELA_MENU_H
#define TELA_MENU_H

/*
 * tela_menu.h - o MENU PRINCIPAL: duas colunas, TIME AZUL (assentos 0 e 2)
 * e TIME VERMELHO (assentos 1 e 3), cada uma com o nome do time e os dois
 * jogadores, em campos de texto ja preenchidos (clique, digitar, apagar,
 * TAB e Shift+TAB; ENTER joga); botoes JOGAR e SAIR. Le o mouse e o
 * teclado e edita pelo jogo.c; feito com as pecas de ui.h.
 */
#include "jogo.h"
#include "raylib.h"

typedef enum { MENU_NADA, MENU_JOGAR, MENU_SAIR } AcaoMenu;

AcaoMenu menu_atualizar(Jogo *j, Vector2 mouse, float dt);
void menu_desenhar(const Jogo *j);

/* Onde fica cada campo (para a conferencia de sobreposicao). */
Rectangle menu_area_campo(int campo);
Rectangle menu_area_jogar(void);
Rectangle menu_area_sair(void);

#endif
