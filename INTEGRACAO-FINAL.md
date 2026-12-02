# Integracao da terceira unidade (terminal)

Base: truco-develop-ranking-validado.zip. Alterados src/main.c e src/estatisticas.c; demais modulos preservados.

- main usa o modulo pontuacao para somar, verificar fim e anunciar vencedor.
- Menu 6 consulta fregues pelo nome exato (AVL); menu 7 exibe mural acumulado. Mural tambem aparece na saida normal.
- Mesa inicial e maos concluidas sao checkpoints; ao retomar, a mao incompleta recomeca. VAR de mao incompleta nao e persistido.
- Total de partidas e atualizado junto com as estatisticas da ultima mao, evitando nova contagem na finalizacao normal.
- Taxa de corrida por partida inclui contrapropostas no denominador; nao e taxa historica acumulada.

## Executar
Na raiz: `gcc -std=c11 -Wall -Wextra -Wpedantic src/*.c -o truco` e `./truco` (Linux). No OnlineGDB importe apenas os arquivos .c e .h de src, selecione C e console interativo. No Windows com GCC, use `gcc -std=c11 -Wall -Wextra src/*.c -o truco.exe` e `./truco.exe` no PowerShell.

## Validacao
Compilacao Linux com -Werror. Partida 12 a 0 por corridas; consulta AVL; mural de oito fregueses; saida e retomada da mesa inicial; partida com contrapropostas e maos de seis pontos.

## Limites
Caderneta e partida sao gravadas separadamente: interrupcao entre gravacoes ainda pode causar divergencia ou duplicacao; nao ha transacao atomica conjunta. Arquivos de salvamento antigos podem ter semantica diferente de contagem de partidas; use uma pasta de teste limpa, sem apagar dados reais. Interface grafica, Windows, OnlineGDB e relatorio individual nao foram validados nesta etapa. Nao inclui merge das branches graficas.
