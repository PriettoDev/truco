#ifndef SONS_PARTIDA_H
#define SONS_PARTIDA_H

/*
 * sons_partida.h - QUANDO cada som toca, tirado do que a tela mostra (sem
 * raylib: o teste confere que cada evento chama o som certo uma vez so).
 * Uma chamada por quadro, depois de a partida andar; devolve os sons que
 * comecam neste quadro. Os instantes vem do inventario (carta por carta)
 * e dos tempos do anima.h, nunca de um atraso fixo.
 */
#include "jogo.h"
#include "som.h"

#define SONS_POR_QUADRO 8

typedef struct {
    int iniciado;
    int telaAntes;
    EstadoPartida estadoAntes;
    float tempoAntes;
    unsigned char lugarAntes[64], trajetoAntes[64];   /* por carta (naipe * 16 + valor) */
    int mouseAntes;       /* a carta da mao sob o mouse no quadro anterior (-1: nenhuma) */
    float mouseDesde;     /* segundos desde o ultimo som da carta sob o mouse */
    int muralAntes;       /* a musica do fim de partida estava tocando no quadro anterior */
} SonsPartida;

void sons_partida_reiniciar(SonsPartida *s);
int sons_partida_quadro(SonsPartida *s, const Jogo *j, const PartidaGui *p, SomId saida[SONS_POR_QUADRO]);
/* A carta da mao sob o mouse (a posicao, ou -1): devolve 1 quando o som
   deve tocar. Uma vez por carta AO ENTRAR nela (parado em cima nao repete)
   e no minimo ANIMA_SOM_MOUSE_INTERVALO s entre dois (passar rapido pelas
   tres nao metralha: a que entra cedo demais fica sem som). */
int sons_partida_mouse(SonsPartida *s, int carta, float dt);
/* A MUSICA DO FIM DE PARTIDA (mural.ogg): comeca quando o som da vitoria
   termina e toca enquanto a tela de fim esta aberta (abas ESTATISTICAS e
   MURAL); o MURAL do menu nao a toca. telaFim: a tela de fim esta aberta;
   vitoriaTocando: o som da vitoria ainda soa. Devolve +1 quando ela deve
   comecar, -1 quando deve sair (a tela de fim fechou), 0 se nada mudou. */
int sons_partida_musica_fim(SonsPartida *s, int telaFim, int vitoriaTocando);
/* O instante (desde o comeco da vez ou da resposta) em que a mao comeca a
   subir da mesa: o fim do arrastar, quando a primeira carta vira. */
float sons_partida_instante_sobe(void);

#endif
