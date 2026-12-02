# Ranking acumulado dos fregueses
Base: truco-develop (1).zip, commit 5b1d638e36350f3d235105db05665d77c104cc7f.

Alterados: src/ranking.c, src/ranking.h, src/main.c. Adicionado: test/testeRanking.c.
O mural percorre a AVL, copia os registros para um vetor dinamico, ordena por Bubble Sort e exibe todos os fregueses antes de liberar a caderneta. Empates preservam a ordem alfabetica. A busca AVL permanece O(log n); ordenacao O(n²).

## OnlineGDB
Importe somente todos os arquivos de src/ em um projeto C, substituindo main.c. Use Interactive Console e Run. Nao importe test/ junto ao jogo.

## Compilacao e teste local
Na raiz, em terminal Bash:
```
gcc -std=c11 -Wall -Wextra -Wpedantic src/*.c -o truco
./truco
gcc -std=c11 -Wall -Wextra -Wpedantic test/testeRanking.c src/ranking.c src/caderneta.c src/arvore_avl.c -o testeRanking
./testeRanking
```
Teste de ranking executado em Linux: caderneta vazia, seis fregueses, empate, recuperacao do arquivo e ordem crescente verificados. Compilacao do jogo sem avisos. Nao testado no OnlineGDB/Windows nem na interface grafica. Outras pendencias da terceira unidade nao foram alteradas.
