#ifndef ANIMA_H
#define ANIMA_H

/*
 * anima.h - curvas de animacao, num lugar so. Todas recebem t de 0 a 1
 * (fora disso, prendem nas pontas) e devolvem a fracao do caminho. O tempo
 * e sempre o real (segundos somados no laco ou tempoNoEstado da partida):
 * nada depende de quadros por segundo.
 */
#include <math.h>

/* ------------------------------------------------------------------
 * TEMPOS (segundos), todos aqui para calibrar sem cacar numero no codigo.
 * A partida (partida_gui.h) usa os de ritmo; a tela, os outros. Nada aqui
 * muda regra.
 * ------------------------------------------------------------------ */

/* Carta jogada: um objeto so, da mao ate a mesa (cartas_mesa_voo_*). */
#define ANIMA_VOO_CARTA          0.50f   /* duracao do voo (estado CARTA_VOANDO) */
#define ANIMA_VOO_DEITA_INICIO   0.30f   /* fracao do caminho em que comeca a deitar */
#define ANIMA_VOO_ARCO           0.035f  /* altura do arco (mundo) */
#define ANIMA_POUSO              1.0f    /* mesa a mostra depois que a carta parou */

/* Prende t em 0..1. */
static inline float anima_prender(float t) { return t < 0.0f ? 0.0f : (t > 1.0f ? 1.0f : t); }

/* Fracao de um trecho: 0 antes de 'inicio', 1 depois de inicio + duracao. */
static inline float anima_trecho(float t, float inicio, float duracao) {
    return duracao > 0.0f ? anima_prender((t - inicio) / duracao) : (t >= inicio ? 1.0f : 0.0f);
}

/* Sai e chega devagar (smoothstep). */
static inline float anima_suave(float t) {
    t = anima_prender(t);
    return t * t * (3.0f - 2.0f * t);
}

/* Sai e chega devagar com o meio rapido (cubica): giro de camera, carta
   que muda de lugar. */
static inline float anima_entra_e_sai(float t) {
    t = anima_prender(t);
    return t < 0.5f ? 4.0f * t * t * t : 1.0f - powf(-2.0f * t + 2.0f, 3.0f) * 0.5f;
}

/* Sai rapido e chega devagar: algo jogado que freia no destino. */
static inline float anima_freia(float t) {
    t = 1.0f - anima_prender(t);
    return 1.0f - t * t * t;
}

/* Passa um pouco do fim e volta (easeOutBack): o estouro da vira. */
static inline float anima_com_folga(float t) {
    const float c1 = 1.70158f, c3 = c1 + 1.0f;
    float u = anima_prender(t) - 1.0f;
    return 1.0f + c3 * u * u * u + c1 * u * u;
}

static inline float anima_mistura(float a, float b, float t) { return a + (b - a) * t; }

/* Mistura de angulos (graus) pelo menor caminho. */
static inline float anima_mistura_angulo(float a, float b, float t) {
    float d = fmodf(b - a, 360.0f);
    if (d > 180.0f) d -= 360.0f;
    if (d < -180.0f) d += 360.0f;
    return a + d * t;
}

#endif
