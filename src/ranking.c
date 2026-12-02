#include <stdio.h>
#include <stdlib.h>
#include "ranking.h"

// Vetor temporario: a AVL continua organizada pelo nome.
typedef struct {
    FreguesAVL *fregueses;
    size_t quantidade;
} Ranking;

// Copia cada registro durante o percurso em ordem da AVL.
static void copiar_fregues(const FreguesAVL *fregues, void *contexto) {
    Ranking *ranking = contexto;
    ranking->fregueses[ranking->quantidade++] = *fregues;
}

// Bubble Sort crescente. Empates preservam a ordem alfabetica da AVL.
static void ordenar_ranking(Ranking *ranking) {
    size_t n = ranking->quantidade;
    for (size_t i = 0; i < n; i++) {
        for (size_t j = 0; j + 1 < n - i; j++) {
            if (ranking->fregueses[j].maos_ganhas >
                ranking->fregueses[j + 1].maos_ganhas) {
                FreguesAVL aux = ranking->fregueses[j];
                ranking->fregueses[j] = ranking->fregueses[j + 1];
                ranking->fregueses[j + 1] = aux;
            }
        }
    }
}

void ranking_exibir_mural(const Caderneta *caderneta) {
    Ranking ranking = {0};
    printf("\n========== MURAL DO BAR ==========\n");
    if (caderneta == NULL || caderneta->quantidade == 0) {
        puts("Nenhum fregues cadastrado.");
        return;
    }
    ranking.fregueses = malloc(caderneta->quantidade * sizeof(FreguesAVL));
    if (ranking.fregueses == NULL) {
        puts("Erro ao alocar memoria.");
        return;
    }
    arvore_avl_em_ordem(caderneta->raiz, copiar_fregues, &ranking);
    ordenar_ranking(&ranking);
    for (size_t i = 0; i < ranking.quantidade; i++) {
        printf("%zu. %s - %llu mao(s) ganha(s)\n", i + 1,
               ranking.fregueses[i].nome, ranking.fregueses[i].maos_ganhas);
    }
    puts("==================================");
    free(ranking.fregueses);
}
