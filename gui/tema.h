#ifndef TEMA_H
#define TEMA_H

/*
 * tema.h - o estilo do jogo num lugar so: cores, tamanhos e o nome de cada
 * imagem. Trocar o visual (outra madeira, outras cores de dupla, outra arte)
 * e mexer aqui, sem cacar numeros dentro das funcoes.
 *
 * Toda imagem listada aqui e opcional: sem o arquivo, quem desenha usa um
 * substituto procedural (feito em codigo). O tamanho em pixels de cada uma
 * esta ao lado do nome e em assets/LEIAME.md.
 */
#include "raylib.h"

/* ---------------------------------------------------------------- duplas */

/* Dupla A = assentos 0 e 2 (dupla interna 0); dupla B = assentos 1 e 3
   (dupla interna 1). Placar, retratos e aneis usam estas cores. */
#define TEMA_COR_DUPLA_A ((Color){  64, 150, 214, 255 })   /* azul */
#define TEMA_COR_DUPLA_B ((Color){ 226, 100,  64, 255 })   /* laranja */

/* ---------------------------------------------------------------- textos */

#define TEMA_COR_TEXTO    ((Color){ 245, 236, 214, 255 })
#define TEMA_COR_MOLDURA  ((Color){ 214, 170,  80, 255 })   /* dourado */
#define TEMA_COR_PAINEL   ((Color){  18,  14,  12, 225 })

/* ---------------------------------------------------------- mesa e fundo */

#define TEMA_FUNDO_ESCURO   ((Color){  20,  13,  10, 255 })   /* cantos do boteco */
#define TEMA_FUNDO_LUZ      ((Color){ 110,  66,  34, 255 })   /* chao sob a luz */
#define TEMA_MADEIRA_CENTRO ((Color){ 196, 132,  76, 255 })   /* tampo sob a luz */
#define TEMA_MADEIRA_BORDA  ((Color){ 112,  64,  34, 255 })   /* tampo na beirada */
#define TEMA_MADEIRA_VEIO   ((Color){  80,  44,  22,  60 })   /* veios e emendas */
#define TEMA_MADEIRA_LATERAL ((Color){ 62,  34,  18, 255 })   /* espessura do tampo */
#define TEMA_MADEIRA_FRISO  ((Color){ 232, 176, 110, 110 })   /* luz na quina */

/* ---------------------------------------------------------------- imagens */

/* Caminhos relativos a assets/. Mesma ordem do enum RecursoId (recursos.h). */
#define TEMA_IMG_TAMPO        "fundo/tampo_mesa.png"      /* 2048 x 2048 (ate 4096), vista de cima */
#define TEMA_IMG_AMBIENTE     "fundo/ambiente.png"        /* 1920 x 1080, parado */
#define TEMA_IMG_RETRATO_1    "retratos/p1_neutro.png"    /*  256 x 256  */
#define TEMA_IMG_RETRATO_2    "retratos/p2_neutro.png"
#define TEMA_IMG_RETRATO_3    "retratos/p3_neutro.png"
#define TEMA_IMG_RETRATO_4    "retratos/p4_neutro.png"
#define TEMA_IMG_LOGO         "ui/logo.png"               /* 1200 x 400  */
#define TEMA_IMG_VERSO        "ui/verso_carta.png"        /*  200 x 300  */
#define TEMA_IMG_GRITO_TRUCO  "ui/grito_truco.png"        /* 1000 x 360  */
#define TEMA_IMG_GRITO_SEIS   "ui/grito_seis.png"
#define TEMA_IMG_GRITO_NOVE   "ui/grito_nove.png"
#define TEMA_IMG_GRITO_DOZE   "ui/grito_doze.png"
/* Objetos da mesa: OPCIONAIS (a versao final e o solido em codigo de
   objetos_mesa.c, que acompanha o giro). Se existirem: vistos a 29 graus
   de elevacao, base na borda de baixo, fundo transparente, 1024 px de
   altura (referencias em assets/gabarito/objeto_*.png). */
#define TEMA_IMG_OBJ_COPO        "objetos/copo.png"         /*  622 x 1024 */
#define TEMA_IMG_OBJ_PETISQUEIRA "objetos/petisqueira.png"  /* 1463 x 1024 */
#define TEMA_IMG_OBJ_GARRAFA     "objetos/garrafa.png"      /*  278 x 1024 */
#define TEMA_IMG_OBJ_LIMAO       "objetos/prato_limao.png"  /* 1782 x 1024 */

#define TEMA_FONTE_TITULO "ui/fonte_titulo.ttf"
#define TEMA_FONTE_TEXTO  "ui/fonte_texto.ttf"
#define TEMA_FONTE_NAIPES "ui/fonte_naipes.ttf"

/* Cor da dupla de um assento (0 a 3). */
static inline Color tema_cor_da_dupla(int assento) {
    return (assento % 2 == 0) ? TEMA_COR_DUPLA_A : TEMA_COR_DUPLA_B;
}

#endif
