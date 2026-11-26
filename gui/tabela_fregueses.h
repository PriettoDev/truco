#ifndef TABELA_FREGUESES_H
#define TABELA_FREGUESES_H

/*
 * tabela_fregueses.h - a tabela do HISTORICO (os fregueses da caderneta),
 * a MESMA na janela do menu e na aba da tela de fim.
 *
 * Uma linha por freguês, em ordem CRESCENTE de maos ganhas (o enunciado;
 * no empate, alfabetica): o icone (circulo com as duas iniciais, neutro, ou
 * na cor do time se o nome e de um dos 4 que estao na mesa), o nome,
 * PARTIDAS, MAOS GANHAS, TRUCOS PEDIDOS e CORREU. Cabecalho fixo, linhas
 * zebradas, rolagem de linha inteira (nada fica cortado na borda: a
 * conferencia de quadros continua valendo), com roda do mouse, setas e
 * Page Up/Down, barra e rodape "1 a 6 de 12" quando nao cabe tudo.
 *
 * A copia da caderneta (cadgui_mural) e uma so para as duas telas e so e
 * refeita quando a caderneta grava (cadgui_versao).
 */
#include "raylib.h"

typedef struct {
    int rolagem;    /* a primeira linha mostrada */
    int focar;      /* pedido de rolar ate os destacados (feito no desenho) */
} TabelaFregueses;

/* Os 4 nomes da mesa (o assento s, ou NULL): o icone e a faixa ficam na
   cor do time (s % 2). */
typedef struct {
    const char *nomes[4];
} DestaqueFregueses;

/* Quantos fregueses ha na caderneta em uso. */
int tabela_fregueses_quantos(void);
/* Quantas linhas cabem na area (cabecalho e rodape fora). */
int tabela_fregueses_linhas(Rectangle area);
/* Volta ao topo e pede a rolagem ate os destacados no proximo desenho. */
void tabela_fregueses_abrir(TabelaFregueses *t);
/* Rola n linhas (negativo sobe); a rolagem de quem joga cancela o focar. */
void tabela_fregueses_rolar(TabelaFregueses *t, Rectangle area, int passo);
/* Roda do mouse (com o mouse sobre a area), setas e Page Up/Down. */
void tabela_fregueses_atualizar(TabelaFregueses *t, Rectangle area, Vector2 mouse);
/* A tabela inteira, ou a mensagem quando nao ha o que mostrar. alfa: a
   tabela toda; tempo: segundos desde que ela apareceu (as linhas entram
   uma a uma). */
void tabela_fregueses_desenhar(TabelaFregueses *t, Rectangle area, const DestaqueFregueses *destaque, float alfa,
                               float tempo);

#endif
