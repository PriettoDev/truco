#ifndef SOM_H
#define SOM_H

/*
 * som.h - os sons do jogo, cada um um arquivo OPCIONAL em assets/sons/
 * (nome.wav ou nome.ogg). Sem o arquivo, ou sem placa de som, fica em
 * silencio, sem erro. Tecla M liga e desliga. Nada aqui muda regra.
 */
typedef enum {
    SOM_CARTA_DESLIZA,   /* uma carta sai voando (distribuir, recolher, jogar) */
    SOM_CARTA_POUSA,     /* uma carta jogada pousa na mesa */
    SOM_EMBARALHAR,      /* o embaralhar do fim da mao */
    SOM_TRUCO,           /* os tres gritos, um por nivel */
    SOM_SEIS,
    SOM_DOZE,
    SOM_CLIQUE,          /* qualquer botao */
    SOM_VITORIA,         /* fim de partida */
    SOM_TOTAL
} SomId;

void som_iniciar(void);     /* depois do InitWindow */
void som_encerrar(void);
void som_tocar(SomId id);   /* nada acontece sem o arquivo ou com o som desligado */
void som_alternar_mudo(void);
int som_mudo(void);
const char *som_nome(SomId id);   /* "carta_desliza"... (gabarito e LEIAME) */

#endif
