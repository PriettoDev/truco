#ifndef CADERNETA_GUI_H
#define CADERNETA_GUI_H

/*
 * caderneta_gui.h - a caderneta do bar (src/caderneta.h, dos colegas) na
 * interface, SEM raylib (o teste roda sem janela).
 *
 * So chama as funcoes publicas da caderneta, nos mesmos pontos e do mesmo
 * jeito que o main.c final dos colegas (as linhas estao citadas em
 * caderneta_gui.c). A ordem do mural (mas ganhas, crescente) e so de
 * exibicao: a caderneta continua em ordem alfabetica na arvore e no arquivo.
 *
 * Ha uma caderneta em uso por vez (ou nenhuma). Sem caderneta, tudo aqui
 * vira "nao faz nada": as conferencias e o teste de 200 partidas jogam sem
 * gravar no arquivo de ninguem.
 */
#include "caderneta.h"
#include "mesa.h"
#include "mao.h"
#include "historico.h"

typedef enum {
    CADGUI_FECHADA,    /* nenhuma em uso (conferencias, teste) */
    CADGUI_ABERTA,
    CADGUI_ILEGIVEL    /* o arquivo existe e esta estragado: nao e regravado */
} EstadoCaderneta;

/* Abre (caderneta_inicializar) o arquivo e passa a usa-la. Se o arquivo
   existir e estiver estragado, fica ILEGIVEL e nada e gravado por cima (os
   dados dos fregueses nao se perdem). Devolve 1 se abriu. */
int cadgui_abrir(const char *arquivo);
/* Fecha a que cadgui_abrir abriu (caderneta_destruir). */
void cadgui_fechar(void);
/* Usa uma caderneta montada por fora (a conferencia de leitura, com uma em
   memoria e sem arquivo), ou NULL para nenhuma. Devolve a que estava. */
Caderneta *cadgui_usar(Caderneta *c);
EstadoCaderneta cadgui_estado(void);
/* Muda a cada gravacao: quem guarda uma copia (o mural) sabe quando refazer. */
unsigned cadgui_versao(void);

/* MENU: 1 = freguês da casa (em *f, se nao for NULL, as contas dele),
   0 = nome novo, -1 = sem caderneta, -2 = nome que a caderneta recusa
   (com |: nunca entraria). So consulta (caderneta_buscar). */
int cadgui_consultar(const char *nome, FreguesAVL *f);

/* Cadastro de um jogador da partida (main.c 153-163): ja e freguês, fica
   como esta; se nao, entra zerado (caderneta_adicionar, que ja grava).
   Devolve 1 novo, 0 ja era, -1 sem caderneta ou recusado (nome com | ou
   tab, que o arquivo nao aceita). */
int cadgui_registrar_nome(const char *nome);

/* FIM DE CADA MAO (main.c 547-589, registrarEstatisticasMao): maos
   ganhas, trucos pedidos e corridas da mao que acabou, lidos do historico,
   e, na mao que fecha a partida, uma partida jogada para cada um; tudo
   somado com um caderneta_aplicar. Chamar depois de somar os pontos e
   ANTES de mesa.numeroDaRodada passar (o historico e filtrado pelo numero
   da mao). */
int cadgui_registrar_mao(const Mesa *mesa, const tp_listad *historico, const Mao *mao);

/* MURAL: os fregueses (arvore_avl_em_ordem) em ordem CRESCENTE de maos
   ganhas; no empate, a ordem alfabetica da arvore (a ordem do
   ranking_exibir_mural de src/ranking.c). Devolve quantos copiou
   (no maximo max). */
int cadgui_mural(FreguesAVL *saida, int max);

#endif
