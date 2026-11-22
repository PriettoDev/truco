#ifndef CENA_H
#define CENA_H

/*
 * cena.h - a mesa do quadro, montada a partir do inventario das 40 cartas.
 *
 * Quantas cartas ha em cada leque, quais jogadas estao na mesa, o tamanho
 * do monte, se a vira esta no lugar e as cartas em movimento (com a pose
 * de cada trajeto: distribuicao.c, recolhimento.c) saem TODOS do
 * inventario (inventario.h). Assim a mesa desenhada nunca tem uma carta a
 * mais ou a menos: o teste confere o inventario e a conferencia confere
 * que esta mesa bate com ele, quadro a quadro. O que e so enfeite (realce,
 * batidinha do pouso, destaque da vira) o main_gui.c poe depois.
 */
#include "partida_gui.h"
#include "inventario.h"
#include "cartas_mesa.h"

#define CENA_MAX_SOLTAS 24

void cena_montar_mesa(const PartidaGui *p, const Inventario *inv, MesaTela *m, CartaJogadaTela jogadas[TOTAL_CARTAS],
                      CartaSolta soltas[CENA_MAX_SOLTAS]);

/* Quantas cartas a mesa montada mostra, somando todos os lugares: leques
   (menos o de quem tem a mao fora dele), a mao dele, jogadas, cartas no
   ar, a carta em voo, a vira e o monte. Tem que dar 40. */
int cena_cartas_desenhadas(const PartidaGui *p, const MesaTela *m);

#endif
