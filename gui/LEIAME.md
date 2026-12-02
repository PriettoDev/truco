# Truco no Bar do Pato: interface gráfica

A versão gráfica (raylib) do truco do grupo. A entrega oficial do edital é
a versão de terminal (`src/`); a interface só lê o estado e chama as funções
dos módulos de `src/`, sem mudar nenhuma regra.

## Compilar e rodar

Tudo pelo `gui/Makefile`, da raiz do repositório:

| Comando | O que faz |
|---|---|
| `make -C gui` | compila o jogo gráfico em `output/truco_gui` |
| `make -C gui run` | compila e abre o jogo |
| `make -C gui terminal` | compila a versão de terminal em `output/truco` (não precisa da raylib), no Mac e no Windows |
| `make -C gui teste` | compila e roda os testes automáticos: partidas, caderneta e sons (não precisa da raylib nem de janela) |
| `make -C gui run-teste ARGS='--placar 11 11'` | o jogo com os atalhos de teste: começa em 11 x 11, para chegar logo ao fim de partida (só neste build) |
| `make -C gui gabarito` | gera o gabarito da arte em `assets/gabarito/` |
| `make -C gui windows` | do Mac, gera `output/windows/truco_gui.exe` e `truco.exe` (sem mexer no build do Mac) |
| `make -C gui pacote` | monta `output/TrucoNoBarDoPato/` (o `.exe`, `assets/`, `Jogar.bat` e `LEIAME.txt`) e o `.zip` dela |
| `make -C gui clean` | apaga os executáveis |

- **macOS:** `brew install raylib`. Feito isso, os comandos acima funcionam sem configuração.
- **Windows, a partir do Mac:** `brew install mingw-w64` e a raylib 6.2
  oficial para Windows em `terceiros/` (ignorada pelo git):
  `gh release download 6.2 -R raysan5/raylib -p 'raylib-6.2_win64_mingw-w64.zip'`
  e descompactar lá. O `.exe` é estático (não precisa de DLL ao lado) e
  abre sem o console; `make -C gui windows COM_CONSOLE=1` mostra o log.
- **Windows, num Windows:** compile no shell do MSYS2 ou do w64devkit, com a raylib em
  `C:/raylib/raylib`, ou indique outro lugar com
  `make RAYLIB_INC=... RAYLIB_LIB=...`. Com `make SEM_CONSOLE=1`, a janela
  preta do console não aparece.
- **Terminal:** é só `gcc` com os `.c` de `src/`, sem nenhuma biblioteca a mais.

## Teclas

| Onde | Tecla | Faz |
|---|---|---|
| Menu | TAB / Shift+TAB | próximo campo / campo anterior |
| Menu | setas, Home, End, Backspace, Delete | editam o nome (o clique também põe o cursor no meio) |
| Menu | ENTER | jogar |
| Abertura (VERSUS) | clique ou ESPAÇO | pula |
| Partida | clique na carta | joga a carta, na vez |
| Partida | ESPAÇO ou clique | passa as telas de troca (VEZ DE), adianta o ponto da mão (que também segue sozinho em 2,6 s), pula a distribuição, o recolher e a permanência do letreiro do pedido |
| Resposta ao truco | 1, 2, 3 | ACEITAR, PEDIR MAIS (quando dá), CORRER, na ordem dos botões |
| Partida | ESC | "Voltar ao menu?" (a partida para) |
| VAR | setas ← → e ESC | rodada anterior e próxima, fechar |
| Fim de partida | ENTER, TAB | revanche, trocar de aba |
| MURAL (menu e fim) | roda do mouse, ↑ ↓, Page Up/Down | rola a tabela dos fregueses |
| Janela MURAL DO BAR | ESC, FECHAR ou clique fora | fecha (o botão MURAL do menu abre; não tem tecla) |
| Sempre | M | liga e desliga o som (tudo, inclusive as músicas) |
| Sempre | F11 | maximiza e restaura a janela (no macOS, a tela cheia de verdade é o botão verde ou Ctrl+Cmd+F) |

Cada atalho aparece na tela só como a tecla desenhada (`ui_dica` em `ui.c`),
dentro do botão quando há botão. Onde um clique também continua (fim da
mão e VEZ DE), a tecla ESPAÇO vem com o ícone de clique ao lado
(`ui_icone_clique`). O TAB funciona sem ser anunciado.

## O que mudou de nome

| Antes | Agora | Onde |
|---|---|---|
| aba MURAL DO BAR, depois HISTÓRICO (fim de partida) | aba MURAL | `gui/tela_fim.c` (a tabela é `gui/tabela_fregueses.c`) |
| botão HISTÓRICO (tecla H) e janela HISTÓRICO + "Mural do Bar" | botão MURAL, sem tecla; janela "MURAL DO BAR", sem subtítulo | `gui/tela_menu.c`, `gui/tela_mural.c` |
| `gui/tela_historico.c/.h`, `historico_*` | `gui/tela_mural.c/.h`, `mural_*` | `gui/tela_mural.h` |
| `jogo_abrir_historico`, `jogo_fechar_historico`, `vendoHistorico`, `tempoHistorico` | `jogo_abrir_mural`, `jogo_fechar_mural`, `vendoMural`, `tempoMural` | `gui/jogo.h` |
| `MENU_HISTORICO`, `menu_area_historico`, `UI_COR_BOTAO_HISTORICO`, `ANIMA_HISTORICO_ENTRADA` | `MENU_MURAL`, `menu_area_mural`, `UI_COR_BOTAO_MURAL`, `ANIMA_MURAL_ENTRADA` | `gui/tela_menu.h`, `gui/ui.h`, `gui/anima.h` |
| `fim_historico_quantos`, `fim_rolar_historico` | `fim_mural_quantos`, `fim_rolar_mural` | `gui/tela_fim.h` |
| capturas `cap_44_fim_historico*`, `cap_45_historico*` | `cap_44_fim_mural*`, `cap_45_mural*` | `gui/ferramentas/captura_mesa.c` |
| CORRERAM DO TRUCO "X de Y" | só o número de vezes | `gui/tela_fim.c`, `estatisticas_texto_corridas` |
| "novo" / "freguês · N mãos" no menu | (saiu; só fica "nome não entra na caderneta") | `gui/tela_menu.c` |
| faixa "TIME AZUL" / "TIME VERMELHO", rótulo "Nome do time" e o campo separado | o cabeçalho com a arte do time; o próprio nome do time é o campo (com um lápis) | `gui/tela_menu.c` |
| o "x" entre as colunas do menu | o VS pintado (`abertura/vs.png`), pequeno | `gui/tela_menu.c` |
| "1 a 7 de 8" embaixo da tabela do MURAL | (saiu; a barra de rolagem fica) | `gui/tabela_fregueses.c` |

## O que os testes garantem

**`make -C gui teste`** (`gui/testes/teste_partida.c`, sem raylib) sai com
o código 1 se algo falhar. Ele confere:

- **200 partidas inteiras**, com truco, seis e doze aceitos, aumentados e
  corridos:
  - placar, rodadas, empates e parceiros com cartas iguais pelas regras de `src/`;
  - quem responde a cada pedido;
  - nenhuma falha das funções de `src/`.
- **Regra das 40 cartas:** em cada fatia de 0,05 s, cada carta está em
  exatamente um lugar (monte, leque, mão, mesa, vira ou em movimento).
  Nenhuma carta muda de lugar sem passar pelo movimento.
- **Privacidade:** a mão de alguém só aparece com a câmera parada no dono.
- **Travas e giros:** nenhum clique vale antes da hora, e cada troca de
  câmera gira pelo menor caminho.
- **Ponto da mão sem travar:** metade adiantados pelo clique (depois da
  trava), metade segue sozinho em 2,6 s (ou na trava, se a mão ainda
  baixa depois de uma corrida).
- **Anúncio do pedido em fases:** dura a soma das fases do nível; o clique
  na entrada e na batida não pula; na permanência pula direto para a
  saída, que ainda aparece inteira com o pulso do VALE (metade dos
  anúncios pulados, metade inteiros).
- **Histórico (VAR):** cada jogada e cada evento de aposta estão registrados
  como o `main.c` faz. O VAR passa por todas as rodadas, nos dois sentidos.
- **Estatísticas do fim:** mãos ganhas, pedidos e corridas batem com o histórico.
- **Telas:**
  - menu (nomes, cursor, TAB), ESC (não e sim), fim, revanche e menu principal;
  - o clique que abre uma tela não vale nos botões dela.
- **Botões:** todo botão que aparece aceso faz algo, e todo apagado não faz
  nada. O VAR abre na vez e na resposta.
- **Salvar e retomar entre mãos:** o estado do fim da mão recomeça a
  partida igual.

**Caderneta** (`gui/testes/teste_caderneta.c`, também no `make -C gui
teste`, com um arquivo só dele em `output/`, apagado no fim):

- sem caderneta (conferências e o teste de 200 partidas), nada é gravado;
- nome novo entra zerado e já vai para o arquivo; nome repetido fica como
  estava; nome com `|` é recusado sem estragar a mão dos outros;
- duas partidas seguidas (truco aceito, aumentado e corrido) somam, para
  cada um, mãos, pedidos, corridas e partidas, contados por fora;
- fechar e reabrir o arquivo devolve os mesmos números;
- a tabela do MURAL tem todos, em ordem crescente de mãos ganhas (empate:
  alfabética), a mesma do `ranking_exibir_mural` do terminal;
- arquivo estragado não abre, nada é gravado e ele fica intacto;
- **salvamento:** a interface grava o `partida.sav` (arquivo só do teste)
  na mesa inicial e no fim de cada mão, e o `carregarPartida` do terminal
  aceita cada gravação com o mesmo placar, a mesma próxima mão e os mesmos
  nomes; no fim, a partida fica "encerrada" (o terminal não oferece
  continuar); sem arquivo, nada é gravado.

**Sons** (`gui/testes/teste_sons.c`, também no `make -C gui teste`, sem
raylib: confere o `gui/sons_partida.c`, que decide QUANDO cada som toca):

- 12 partidas inteiras pelo caminho do jogo, a 60 quadros por segundo, com
  truco pedido, aumentado e corrido: cada som pedido bate exatamente com o
  que aconteceu (13 deslizes por distribuição, mais um por jogada e um por
  carta voltando ao monte; um pouso por jogada; a vira uma vez por
  distribuição; a mão subindo uma vez por vez e por resposta de quem tem
  cartas; recolher e embaralhar uma vez por fim de mão; o ponto uma vez
  por ficha que aparece, e quem confirma antes dela não a vê; cada grito no
  seu nível; a vitória uma vez por partida);
- nenhum som, fora o deslize (um por carta), duas vezes no mesmo quadro;
- a carta sob o mouse por roteiro: parado numa carta, um som; passando
  pelas três em 0,05 s, um; indo devagar, saindo e voltando, um por
  entrada;
- a música do fim de partida: o MURAL do menu não a toca; na tela de
  fim ela começa uma vez, só depois que o som da vitória acaba, e sai uma
  vez quando a tela fecha (duas partidas seguidas).

A caderneta do jogo é `caderneta.txt`, **ao lado do executável**
(`output/` no Mac, `jogo/` no pacote do Windows), e o time de cada
freguês (para a cor da linha no MURAL) fica em `times_gui.txt`, no mesmo
lugar. A partida é gravada em `partida.sav`, também ali, pelo módulo de
salvamento dos colegas, nos mesmos momentos do terminal (mesa inicial,
fim de cada mão e fim da partida). A interface só grava: para continuar
uma partida interrompida, rode o terminal (`truco`) nessa mesma pasta e
escolha "1 - Continuar". Nenhum desses arquivos vai para o pacote; o
`caderneta.txt` e o `partida.sav` da raiz do repositório são dos
colegas, e a interface nunca os usa.

O mesmo teste confere o `times_gui` (arquivo só dele, apagado no fim): os
quatro de uma partida ficam no time do assento e em destaque; fechar e
abrir de novo mantém as cores e zera o destaque; vale o último time;
arquivo estragado só aproveita as linhas boas; sem arquivo, tudo neutro;
fechado, nada é gravado. E o teste de partidas confere que o retrato é da
cadeira: com os quatro nomes trocados de lugar, cada assento continua com
o mesmo retrato.

**Conferências ao abrir o jogo** (`conferencia.c` e `leitura.c`; o
resultado sai no log com o prefixo `CONFERENCIA:`):

| Conferência | O que garante |
|---|---|
| áreas | nada da interface cobre a mão, a vira, o monte, as jogadas, os leques ou os crachás, nos 4 assentos e com 16 sorteios do monte; os objetos não cobrem o que importa |
| 40 cartas na tela | duas partidas jogadas a 60 quadros por segundo, com 40 cartas desenhadas em todo quadro |
| continuidade | nenhuma carta anda mais de 180 px nem gira mais de 30° de um quadro para o outro |
| voo, mão e recolher | a carta jogada começa e termina exatamente onde deve (0 px); a mão nunca passa do tamanho dela |
| leitura | todo texto das telas da conferência (26 hoje, inclusive o menu com 14 W em todos os nomes) tem pelo menos 26 px e contraste de 4,5:1 contra o fundo real; a borda de fora de cada painel sobre o bar (menu, fim, MURAL, VAR; o anel mais claro dos 8 px de dentro: o fio do código ou o filete da arte) tem pelo menos 3:1 contra o fundo logo ao lado, nos quatro lados |
| quadros | nenhum texto ou elemento (botão, tecla, dica, retrato, carta, ficha) sai do quadro em que está |

**Roteiro de capturas:** `sh gui/ferramentas/captura_mesa.sh <pasta>` joga
uma partida fixa e tira as capturas da revisão visual (veja
`gui/ferramentas/LEIAME.md`).

## O que ainda espera alguém

| O quê | Onde entra | Depende de |
|---|---|---|
| Contar as mãos e a partida na caderneta | `gui/caderneta_gui.c`, `cadgui_registrar_mao` (TEMPORARIO, cópia do `registrarEstatisticasMao`, static no `main.c` 547-589) | uma função pública da caderneta que receba o histórico |
| Validar o nome antes de cadastrar | `gui/caderneta_gui.c`, `nome_aceito` (TEMPORARIO, cópia do `nome_valido`, static no `caderneta.c` 35-44) | uma função pública da caderneta |
| Estatísticas do fim e MURAL | `gui/estatisticas.c` e `cadgui_mural` calculam na interface | `src/estatisticas.c` e `src/ranking.c` só imprimem; uma versão que devolva os números |
| Continuar uma partida salva pela interface | hoje só pelo terminal (a interface só grava o `partida.sav`) | decisão do grupo (não há tela de continuar) |
| Imagens | lista final em `assets/gabarito/LEIAME.md`: tampo, ambiente, retratos, avatares, logo, pato, quadro, grito, verso | arte (sem elas, o jogo desenha o substituto em código no mesmo lugar) |
| Sons | instalados (`assets/sons/`, lista em `assets/LEIAME.md`); faltam conferir num Windows de verdade | o teste no Windows |

## Créditos

- **Artes** (fundos, tampo, objetos, retratos, artes dos times, letreiros,
  quadro, molduras, verso das cartas): criadas por Breno com geração de
  imagem no ChatGPT e ampliação no Magnific. Os originais ficam fora do
  repositório; o que está em `assets/` sai deles pelos scripts de
  `gui/ferramentas/` (veja `assets/LEIAME.md`).
- **Personagens e logo:** originais do projeto (Seu Bigode, Dona Marlene,
  Tonhão, Kiko e o pato do bar).
- **Sons:** de biblioteca licenciada (Envato), preparados pelo
  `gui/ferramentas/sons.py` (corte do silêncio e nivelamento); os
  originais ficam fora do repositório.
- **Fontes:** Lilita One e Nunito (SIL Open Font License) e DejaVu, com as
  licenças no repositório (`assets/ui/OFL_lilita_one.txt`,
  `assets/ui/OFL_nunito.txt`, `assets/ui/LICENSE_dejavu.txt`).
- **Biblioteca gráfica:** raylib 6.2 (licença zlib/libpng).
