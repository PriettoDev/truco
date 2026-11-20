#ifndef OBJETOS_MESA_H
#define OBJETOS_MESA_H

/*
 * objetos_mesa.h - os objetos soltos em cima da mesa (copo, petisqueira,
 * garrafa, porta-guardanapos): dao vida ao boteco sem atrapalhar o jogo.
 *
 * Cada um esta preso ao tampo num slot de layout_mesa.h (nas diagonais,
 * entre a zona central e os leques): quando a camera gira, eles deslizam
 * em volta junto com a mesa. Sao desenhados de pe e de frente para a
 * camera (uma imagem plana, como um recorte de papelao), do mais longe para
 * o mais perto, com uma sombra de contato no tampo.
 *
 * Com a imagem (assets/objetos/, nomes e tamanhos em tema.h) ela e esticada
 * no tamanho do slot; sem ela, uma forma simples feita em codigo.
 */
#include "raylib.h"

#define OBJETOS_QTD 4

/* Depois das sombras do tampo e antes das cartas (a conferencia garante
   que nenhum objeto encosta numa carta, num leque, no HUD ou na mao). */
void objetos_mesa_desenhar(float giro);

/* Retangulo na tela do objeto i (0 a OBJETOS_QTD-1), para a conferencia. */
Rectangle objetos_mesa_area(int i, float giro);
const char *objetos_mesa_nome(int i);

#endif
