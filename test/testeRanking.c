#include <assert.h>
#include <stdio.h>
#include "../src/ranking.h"

int main(void) {
    Caderneta c;
    const char *arquivo = "teste_ranking_temporario.txt";
    const char *nomes[] = {"Manu", "Pedro", "Lucas", "Breno", "Joao", "Ana"};
    unsigned long long vitorias[] = {9, 2, 7, 4, 12, 2};
    CadernetaDelta deltas[6] = {{0}};
    remove(arquivo);
    assert(caderneta_inicializar(&c, arquivo));
    ranking_exibir_mural(&c);
    for (int i = 0; i < 6; i++) {
        assert(caderneta_adicionar(&c, nomes[i]) == 1);
        deltas[i].nome = nomes[i];
        deltas[i].maos_ganhas = vitorias[i];
    }
    assert(caderneta_aplicar(&c, deltas, 4));
    assert(caderneta_aplicar(&c, deltas + 4, 2));
    caderneta_destruir(&c);
    assert(caderneta_inicializar(&c, arquivo));
    assert(c.quantidade == 6);
    ranking_exibir_mural(&c);
    assert(caderneta_buscar(&c, "Manu")->maos_ganhas == 9);
    caderneta_destruir(&c);
    remove(arquivo);
    return 0;
}
