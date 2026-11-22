#ifndef UI_H
#define UI_H

/*
 * ui.h - as pecas de interface, iguais em todas as telas (menu, abertura,
 * partida, fim): painel, titulo, texto, botao e campo de texto. Cores e
 * fontes do tema.h e de recursos.c: a identidade fica igual em todo lugar,
 * e mudar o estilo e mexer so aqui.
 */
#include "raylib.h"
#include "tema.h"

/* Botao com mola no destaque (cresce 5% e clareia com o mouse em cima),
   desligado em cinza. Guarde um UiBotao por botao, entre um quadro e
   outro: o destaque anda pelo tempo real. */
typedef struct {
    float destaque;   /* 0 normal, 1 com o mouse em cima */
} UiBotao;

#define UI_COR_BOTAO_JOGAR  ((Color){  46, 130,  70, 255 })
#define UI_COR_BOTAO_SAIR   ((Color){ 110,  84,  70, 255 })
#define UI_COR_DESLIGADO    ((Color){  92,  92,  92, 255 })

/* O fundo das telas cheias (menu, fim): o boteco no escuro e uma luz no
   meio, como a da mesa. alfa para entrar por cima da mesa. */
void ui_fundo(float alfa);
void ui_painel(Rectangle r);
/* O mesmo painel entrando ou saindo (alfa de 0 a 1). */
void ui_painel_ex(Rectangle r, float alfa);
/* Texto centralizado em cx, com o topo em y. */
void ui_titulo(const char *texto, float cx, float y, float tamanho, Color cor);
void ui_texto(const char *texto, float cx, float y, float tamanho, Color cor);
/* Como os de cima, mas a fonte diminui ate o texto caber na largura (nomes
   de ate 14 letras: nunca cortados nem com reticencias). */
void ui_titulo_que_cabe(const char *texto, float cx, float y, float tamanho, float largura, Color cor);
void ui_texto_que_cabe(const char *texto, float cx, float y, float tamanho, float largura, Color cor);

/* Anda o destaque e diz se o botao foi clicado neste quadro (ativo e com o
   mouse em cima). */
int ui_botao_atualizar(UiBotao *b, Rectangle r, int ativo, Vector2 mouse, int clique, float dt);
void ui_botao_desenhar(const UiBotao *b, Rectangle r, const char *rotulo, Color cor, float tamanhoTexto, int ativo);
int ui_sobre(Rectangle r, Vector2 mouse);

/* Campo de texto: rotulo pequeno em cima, caixa, texto e o cursor piscando
   na posicao 'cursor' (em bytes, nomes.h) quando esta em foco (tempo =
   segundos para o pisca). corFoco e a moldura quando em foco (a cor do
   time no menu). */
void ui_campo(Rectangle r, const char *rotulo, const char *texto, int foco, int cursor, float tempo, Color corFoco);
/* Antes de qual letra (0 = antes da primeira) cai um clique em x. */
int ui_campo_letra_no_x(Rectangle r, const char *texto, float x);

#endif
