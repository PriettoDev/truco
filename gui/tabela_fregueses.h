#ifndef TABELA_FREGUESES_H
#define TABELA_FREGUESES_H

/*
 * tabela_fregueses.h - a tabela do MURAL (os fregueses da caderneta),
 * a MESMA na janela do menu e na aba da tela de fim.
 *
 * Uma linha por freguês, em ordem CRESCENTE de maos ganhas (o enunciado;
 * no empate, alfabetica): o circulo com as duas iniciais, o nome,
 * PARTIDAS, MAOS GANHAS, TRUCOS PEDIDOS e CORREU. Cada linha na cor do
 * ULTIMO time em que aquele freguês jogou (times_gui.c, que sobrevive ao
 * jogo fechar); sem time registrado, a linha neutra (zebra). Depois de uma
 * partida nesta sessao, os quatro dela ficam em DESTAQUE (a cor do time
 * viva, com contorno claro e texto creme cheio) e os outros com time
 * ficam apagados; sem partida desde que o jogo abriu, todas no tom normal
 * do time (tema.h, TEMA_MURAL_*). Cabecalho fixo, rolagem de linha
 * inteira (nada fica cortado na borda: a conferencia de quadros continua
 * valendo), com roda do mouse, setas e Page Up/Down, barra e rodape "1 a 6
 * de 12" quando nao cabe tudo.
 *
 * A copia da caderneta (cadgui_mural) e uma so para as duas telas e so e
 * refeita quando a caderneta grava (cadgui_versao).
 */
#include "raylib.h"

typedef struct {
    int rolagem;    /* a primeira linha mostrada */
    int focar;      /* pedido de rolar ate os destacados (feito no desenho) */
} TabelaFregueses;

/* Quantos fregueses ha na caderneta em uso. */
int tabela_fregueses_quantos(void);
/* Quantas linhas cabem na area (cabecalho e rodape fora). */
int tabela_fregueses_linhas(Rectangle area);
/* Volta ao topo e pede, no proximo desenho, a rolagem ate os quatro da
   ultima partida (se o primeiro deles estiver fora da janela). */
void tabela_fregueses_abrir(TabelaFregueses *t);
/* Rola n linhas (negativo sobe); a rolagem de quem joga cancela o focar. */
void tabela_fregueses_rolar(TabelaFregueses *t, Rectangle area, int passo);
/* Roda do mouse (com o mouse sobre a area), setas e Page Up/Down. */
void tabela_fregueses_atualizar(TabelaFregueses *t, Rectangle area, Vector2 mouse);
/* A tabela inteira, ou a mensagem quando nao ha o que mostrar. alfa: a
   tabela toda; tempo: segundos desde que ela apareceu (as linhas entram
   uma a uma). */
void tabela_fregueses_desenhar(TabelaFregueses *t, Rectangle area, float alfa, float tempo);

#endif
