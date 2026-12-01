# Recursos do Truco no Bar do Pato

O jogo procura cada arquivo pelo nome exato abaixo e o terminal avisa
quando um falta. Basta salvar o arquivo com o nome certo para ele aparecer
no jogo. Todas as imagens são opcionais: sem o arquivo, o jogo desenha um
substituto em código. Os nomes ficam também em `gui/tema.h`. Referências
para pintar (molde do tampo, mesa em perspectiva, objetos a 29°) estão em
`gabarito/` (veja o LEIAME de lá).

## Regra de leitura (vale para toda tela)
- Nenhum texto abaixo de 26 px na tela de 1920 x 1080.
- Todo texto com contraste de pelo menos 4,5:1 contra o que está atrás. O
  texto secundário é creme opaco, nunca cinza nem desbotado sobre escuro.
- Uma conferência (`gui/leitura.c`) desenha todas as telas ao abrir o jogo
  com nomes de 14 letras e acusa no terminal o que passar disso. Uma arte
  clara demais atrás de um texto aparece ali.

## Regras para toda arte
- PNG; no máximo 4096 px de lado (acima disso o arquivo é recusado e o
  terminal avisa).
- Nada de cigarro em nenhuma imagem (nem cinzeiro, bituca ou fumaça).
- Sem marca e sem texto em objetos e no tampo.
- O TAMPO gira com a câmera quando a vez passa: nada de sombra direcional,
  luz de um lado só ou perspectiva pintada.
- OBJETOS: sem sombra (o jogo desenha a sombra no tampo), sem marca, sem
  texto, vistos do ângulo de referência de 29° acima do horizonte, com luz
  de cima e da frente.
- O AMBIENTE fica parado e é FUNDO: o jogo o trata no carregamento
  (desfoque 0,5 px, saturação 82%, 15% mais escuro) e escurece uma faixa
  macia em volta da borda do tampo (a sombra da mesa). O conteúdo que
  importa fica nos cantos de cima, fora dos painéis do topo.

## Lista completa
| Arquivo | Tamanho | Fundo | O que é |
|---|---|---|---|
| `fundo/tampo_mesa.png` | 2048 x 2048 (aceita até 4096, sempre quadrada) | transparente fora do disco | O tampo VISTO DE CIMA, como um mapa: o disco ocupa o quadrado inteiro, o assento 0 fica embaixo e o 1 à direita. Pinte sobre `gabarito/tampo_molde.png`: zona central lisa (círculo de 42,5% do lado, 869 px em 2048), leques e objetos nos lugares marcados. Objetos CHATOS (bolacha de chope, tampinhas, marcas de copo, riscos) vão pintados aqui, fora da zona central: giram junto com a mesa. Com este arquivo o código NÃO desenha o anel da zona nem os 4 losangos (eles só existem na madeira provisória); a arte pode pintar um anel discreto de 869 px de diâmetro na borda da zona. A arte instalada (madeira caramelo, frestas suaves, sem marcas de copo: marcas pintadas não acompanham os objetos do jogo) sai de `gui/ferramentas/tampo.py`, que recorta o disco do original pela geometria (o original pode ter fundo preto e o disco quase encostando nas bordas; a máscara fica um pouco para dentro do disco pintado). Deixe uma margem de fundo em volta do disco no original: assim o recorte não apara o aro. |
| `fundo/ambiente.png` | 1920 x 1080 | opaco | O que fica em volta da mesa, parado: a sala de chão de ladrilhos com os móveis na parede do fundo. A mesa é desenhada por cima: o conteúdo vai na parte visível de `gabarito/ambiente_molde.png` (em cima e nos cantos de cima). Gerado por `gui/ferramentas/ambiente.py` do original (fora do repositório): recorte 16:9 sem distorcer, LANCZOS e `--descer 75` (a faixa de cima é a parede lisa estendida). |
| `fundo/ambiente_1.png`, `_2.png`, `_3.png` | 1920 x 1080 | opaco | OPCIONAIS: o ambiente visto de cada assento (o 0 usa `ambiente.png`; quem não tiver a sua também). Trocam no giro da troca de jogador, escondidas pelo borrão e pelo VEZ DE. Instaladas: `_1` (balcão e freezer), `_2` (a sinuca com as camisas, subindo 50 px) e `_3` (o canto do menu, subindo 110 px); o deslocamento de cada uma fica na tabela PAREDES de `gui/ferramentas/ambiente.py`, com a linha do piso perto da da parede 0. |
| `objetos/copo.png` | 622 x 1024 | transparente | Copo americano com cerveja (6,5 x 9 cm). Instalada a arte pintada (`gui/ferramentas/objetos.py`); sem ela, o sólido em código. |
| `objetos/petisqueira.png` | 1463 x 1024 | transparente | Tigela de amendoim (14 x 5 cm). Arte pintada instalada. |
| `objetos/garrafa.png` | 278 x 1024 | transparente | Garrafa de 600 ml, rótulo liso (7,5 x 29 cm). Arte pintada instalada. |
| `objetos/prato_limao.png` | 1782 x 1024 | transparente | Pratinho com gomos de limão (12 x 2 cm). Arte pintada instalada. As quatro: a parte opaca ocupa a ALTURA inteira (base na borda de baixo, como `gabarito/objeto_*.png`); a sombra no tampo é do jogo (não pinte sombra). |
| `retratos/p1.png` … `p4.png` | 512 x 512 | transparente | BUSTO de cada jogador, FIXO POR CADEIRA (o nome digitado muda, o rosto não). `pN` é o assento N-1 (p1 = assento 0, Seu Bigode, azul; p2 = assento 1, Dona Marlene, vermelho; p3 = assento 2, Tonhão, azul; p4 = assento 3, Kiko, vermelho). O jogo SEMPRE recorta num círculo inscrito no quadrado (o busto pode sair pela base e pelas laterais) sobre um fundo vinho em gradiente, com o anel do time. Gerados por `gui/ferramentas/retratos.py` dos originais: a cabeça inteira com o meio em x 256, do mesmo tamanho nos quatro (régua da cabeça mais um fator por personagem), a pelo menos 15 px do círculo, o busto preenchendo a base. Aparece no menu, na ordem da rodada, nos crachás, no VEZ DE, nas fichas do pedido e do VAR, no VAR e na abertura (não no MURAL, que lista nomes com as iniciais). Sem número nem nome na arte. |
| `menu/fundo.png` | 2112 x 1188 (10% maior que a tela) | opaco | O BAR atrás do menu: parede, prateleiras, balcão. O jogo o centraliza e o faz andar devagar até 80% da folga (no máximo 77 px para os lados e 43 px para cima e para baixo): a borda nunca aparece. O jogo desfoca de leve (1,5 px), tira 15% da saturação e escurece 12% uma vez ao abrir, para o fundo ficar atrás dos quadros: entregue a imagem nítida. Por cima, em código: a luz da lâmpada oscilando e poeira no ar, as duas discretas (o fundo já tem as dele), e um véu escuro embaixo. Escuro, sem texto e SEM CIGARRO. O logo (parte opaca) cobre de x ~627 a 1293 e de y ~8 a 284; as colunas dos times, de x 230 a 1690 e de y 300 a 870 (o jogo escurece a parede numa mancha macia atrás delas). |
| `abertura/fundo.png` | 2112 x 1188 (10% maior que a tela) | opaco | FUNDO da tela de VERSUS: a tela dividida em DIAGONAL, azul à esquerda e vermelho à direita (o corte vai de x 1010 no alto a x 910 embaixo, na tela de 1920 x 1080 centralizada). Anda em paralaxe devagar, no máximo 38 px para os lados e 22 px para cima e para baixo (metade da frente). Sem o arquivo, o jogo desenha as metades em degradê com listras. O raio no corte, os holofotes, o tremor e o clarão são do jogo. |
| `abertura/frente.png` | 2112 x 1188 | transparente | FRENTE da tela de VERSUS, por cima de tudo (fumaça, brasas, faíscas). Anda em paralaxe no sentido oposto ao fundo, no máximo 77 px e 43 px. Deixe livres o centro (o VS, em x 960, y 450) e a faixa de baixo (nomes, y 810 a 1030). Sem o arquivo: brasas subindo em código. |
| `abertura/vs.png` | 1024 x 768 | transparente | O "VS" pintado (com o balão) que cai e bate no centro (x 960, y 450): entra 3 vezes maior e assenta com 480 px de altura, na proporção da arte. Gerado por `gui/ferramentas/letreiros.py`. Sem o arquivo: um estouro dourado com "VS" escrito pelo jogo. |
| `abertura/avatar_p1.png` … `avatar_p4.png` | 512 x 768 | transparente | RESERVA (só sem as artes dos times): AVATAR de corpo de cada jogador, FIXO POR ASSENTO como o retrato (p1 = assento 0). Os pés na borda de baixo. Aparece com 300 x 450 na tela de VERSUS (assento 2 e 0 à esquerda, em x 300 e 640; assento 1 e 3 à direita, em x 1280 e 1620; pés em y 790), sob um holofote, entrando de fora da tela (só ali: o fim da partida não mostra mais os avatares). Depois de entrar, o avatar respira (estica 2% na vertical e balança de leve, preso pelos pés). Sem nome escrito (o jogo escreve o nome embaixo). |
| `ui/pato.png` | 512 x 512 | transparente | O MASCOTE avulso (o pato do logo, sozinho), para outras telas; NÃO aparece no menu (lá o pato vem dentro do logo). A base do corpo termina num esfumado macio; o resto do contorno limpo, sem franja nem pontos soltos. A luz vem pintada. |
| `ui/logo.png` | 1500 x 600 (5:2) | transparente | O LOGO com o pato integrado, no alto do menu (aparece com 710 x 284; o jogo o centraliza pela PARTE OPACA, não pela caixa da imagem, e o faz balançar 1 grau, devagar). A parte opaca vai até ~8 px acima das colunas dos times (y 292); não há frase embaixo. Recorte limpo: alfa 0 ou opaco, sem franja semitransparente nem pontos soltos (o jogo tira do alfa uma sombra macia embaixo; não pinte sombra solta em volta). Sem ele, o jogo escreve "TRUCO NO BAR DO PATO" em creme, com contorno escuro e sombra macia. |
| `ui/verso_carta.png` | 400 x 600 | transparente nos cantos | Só o verso (as faces são desenhadas pelo jogo): campo VINHO com losangos, a pegada de pato dourada e borda creme (trocou o verde). O contorno é o das faces (cantos de raio 6% da largura, 24 px) e o jogo desenha por cima o mesmo filete escuro fino delas. Gerado por `gui/ferramentas/verso.py` do original (fora do repositório): recorte pela geometria, a borda creme igual nos quatro lados. Carregado com mipmaps e filtro trilinear (grande na mão, pequeno nos leques de longe). |
| `ui/grito_truco.png`, `grito_seis.png`, `grito_doze.png` | 1440 x 793, 1600 x 900, 1800 x 1012 | transparente | O LETREIRO do pedido: a palavra com o balão de estouro atrás (gerado por `gui/ferramentas/letreiros.py` do original sobre verde). Nasce pequeno no crachá de quem pediu (ou na mão), voa até o centro da mesa e bate: a arte inteira com 1000, 1120 e 1250 px de largura, o centro da PALAVRA no centro da mesa projetado; os painéis do topo ficam livres (o nível que encostar desce o mínimo e perde a batida). Com eles, o estouro em código e o `grito_fundo.png` não são desenhados. Sem eles, o jogo escreve a palavra. |
| `ui/grito_fundo.png` | 1400 x 900 | transparente | Só sem os letreiros: o ESTOURO de quadrinho atrás da palavra do pedido (formato de explosão, mais largo que alto), centrado no meio da mesa (x 960, y 505): 600 x 385 no truco, 1,25 vez no seis e 1,5 vez no doze (900 x 577), sem subir até a linha do topo; gira devagar e pulsa atrás da palavra. O doze ganha dois anéis deitados na mesa (estouro duplo) e um clarão, desenhados em código. Sem o arquivo: duas estrelas irregulares vermelha e laranja. |
| `ui/time_azul.png`, `ui/time_vermelho.png` | 1672 x 941 | OPACA | Arte de cada time: a dupla num lado (azul à esquerda, olhando para a direita; vermelho à direita, olhando para a esquerda) e o resto só a cor do time. Instalada por `gui/ferramentas/times.py`. No PLACAR é o fundo de cada metade: a faixa das cabeças (y 15 a 700 da arte) presa na ponta de fora, os rostos acima da faixa do nome. Na tela de VERSUS, a arte inteira em cada metade, cortada pela diagonal. Sem os arquivos: escudo com estrela no placar e os avatares de corpo no VERSUS. |
| `ui/moldura_fina.png` | 480 x 480, 9 fatias (faixa 26, fatia 34) | transparente fora e no miolo | A moldura dos TRÊS PAINÉIS DO TOPO da partida (ordem da rodada, placar, cartas mais fortes): madeira caramelo, fio dourado e uma tachinha em cada canto; o canto da fatia tem a tachinha e a curva de dentro inteiras, os lados só a faixa reta. Na tela a madeira tem 16 px, sobre a lousa do jogo. Gerada por `gui/ferramentas/moldura.py` (recorte pelo preto de fora e de dentro, cor igualada ao `quadro.png`). Sem ela, a moldura em código. |
| `ui/quadro.png` | 480 x 480 (ou o dobro, 960), fatias de 88 (176) | cantos arredondados transparentes, o resto opaco | QUADRO DE BAR dos PAINÉIS GRANDES: colunas do menu, quadro do fim, MURAL, VAR e VEZ DE (campos, plaquinhas, abas e o topo da partida usam a moldura fina desenhada em código). Moldura na borda e lousa escura no meio, a beirada da moldura na beirada do arquivo (sem margem transparente). É esticado em 9 fatias: os quatro cantos de 88 x 88 nunca deformam, as bordas esticam só no comprimento e o meio estica nos dois sentidos (nada de desenho no meio que fique feio esticado; textura fina e uniforme). A fatia de 88 foi medida na arte aprovada: da beirada até a lousa cabem a moldura, os cantos arredondados, os pregos e a sombra da moldura na lousa; uma arte nova tem de caber na mesma fatia. Na tela, a borda aparece com 44 px e a lousa começa a ~40 px da beirada. Os painéis sobre o bar pintado (menu, fim, MURAL, VAR) precisam se separar da parede: perto da beirada (até 8 px para dentro) tem de haver um anel claro com contraste de pelo menos 3:1 contra o fundo ao lado: na arte aprovada, o filete dourado (a conferência mede; a provisória usa madeira caramelo com um fio dourado por fora). O texto por cima é escrito pelo jogo, em creme, com cara de giz: a lousa tem de ser escura (contraste de pelo menos 4,5:1 com o creme). |

### Objetos (opcionais)
Copo, petisqueira, garrafa e pratinho de limão são feitos EM CÓDIGO
(`gui/objetos_mesa.c`): cada um é um sólido projetado pela câmera, visto do
ângulo do próprio lugar e acompanhando o giro. Uma imagem pintada não gira
como o sólido, por isso nenhuma é pedida. Se um arquivo existir, o jogo o
desenha num quadrilátero que segue o eixo do objeto na tela (inclina com a
perspectiva). Pinte no tamanho e no ângulo de `gabarito/objeto_*.png`: a
base na borda de baixo e o topo na de cima. Tamanho no jogo: real em cm
(carta de 6,3 x 8,8 cm) vezes 0,60 (`OBJETOS_ESCALA`).

## Fontes (ui/)
- `fonte_titulo.ttf`, `fonte_texto.ttf`: precisam ter os acentos do
  português (á, ã, ç, ê, ó...) e — … “ ”.
- `fonte_naipes.ttf`: precisa ter os símbolos ♦ ♠ ♥ ♣ e a seta → (usada
  no "VALE 1 → 3?").
  Se uma fonte faltar, o jogo usa a fonte padrão da raylib.

Fontes provisórias (livres, licença ao lado de cada uma):
| Arquivo | Fonte | Licença | Origem |
|---|---|---|---|
| `fonte_titulo.ttf` | Lilita One Regular | `OFL_lilita_one.txt` | github.com/google/fonts, ofl/lilitaone |
| `fonte_texto.ttf` | Nunito SemiBold 3.601 (estática) | `OFL_nunito.txt` | github.com/google/fonts, commit 57661967, ofl/nunito |
| `fonte_naipes.ttf` | DejaVu Sans 2.37 | `LICENSE_dejavu.txt` | github.com/dejavu-fonts, release version_2_37 |

A Lilita One não tem ¯ (U+00AF) nem o espaço sem quebra (U+00A0); nenhum dos
dois é usado em português. O Nunito vem de um commit antigo porque hoje o
repositório só publica a versão variável, e a raylib não escolhe o peso de
fontes variáveis.

Para trocar uma fonte, confira antes se ela tem todos os caracteres que o
jogo usa (da raiz do repositório):

    python3 gui/ferramentas/conferir_fontes.py

O script lê o `.ttf` direto, sem instalar nada, e lista o que falta em cada
fonte. Sai com 0 se está tudo certo. Faltas já avaliadas e aceitas ficam na
lista `ACEITOS` do script.

## sons/
Todos OPCIONAIS: sem o arquivo (ou sem placa de som) o jogo fica em
silêncio, sem erro. OGG ou WAV, com o nome exato abaixo (o jogo procura
`.ogg` e depois `.wav`). Os arquivos do repositório são PREPARADOS por
`gui/ferramentas/sons.py` a partir dos originais, que ficam FORA do
repositório (`../truco_sons_originais/`): sem silêncio no começo, fade
curto no fim, nivelados (cartas, clique e música no mesmo nível, gritos um
pouco acima) e convertidos para OGG. O volume de cada grupo no jogo está em
`gui/tema.h` (`TEMA_SOM_*`); QUANDO cada um toca sai de
`gui/sons_partida.c`, pelos tempos do `anima.h`. A tecla M liga e desliga
tudo, inclusive a música.

| Arquivo | Volume | Quando toca |
|---|---|---|
| `sons/clique` | 0,20 | qualquer botão |
| `sons/carta_desliza_1` a `_3` | 0,20 | uma carta começa a andar (em rodízio): cada carta da distribuição, a vira saindo, a carta jogada saindo da mão, as cartas voltando ao monte no fim da rodada |
| `sons/carta_pousa_1`, `_2` | 0,20 | a carta jogada pousa (alternados, tom ±4%) |
| `sons/carta_pousa_1`, `_2` (de novo) | 0,18 | a vira encosta no monte, no fim da distribuição |
| `sons/carta_sobe` | 0,20 | a mão sobe da mesa (a primeira carta vira), só se quem está na câmera tem cartas |
| `sons/carta_mouse` | 0,12 | o mouse entra numa carta da mão, na vez, com a mão parada no alto: uma vez por carta, 0,08 s no mínimo entre dois |
| `sons/recolher` | 0,20 | o recolhimento do fim da mão começa (um só, não um por carta) |
| `sons/embaralhar` | 0,20 | o embaralhar do fim da mão |
| `sons/ponto` | 0,45 | o "+N" estala no medalhão do ponto da mão (no empate, nada) |
| `sons/truco`, `sons/seis`, `sons/doze` | 0,55 | o letreiro do pedido aparece (um por nível) |
| `sons/vitoria` | 0,50 | a tela de fim de partida |
| `sons/musica` | 0,22 | em laço do menu ao fim: entra em 2 s e cai à metade sob os gritos e a vitória |
| `sons/mural` | 0,22 | a música do FIM DE PARTIDA: começa quando o som da vitória termina, entra em 0,5 s, a música de fundo vai a 35% e toca com a tela de fim aberta; ao sair dela, ou no fim do arquivo, as duas cruzam de volta em 1,5 s (o MURAL do menu não toca música) |
