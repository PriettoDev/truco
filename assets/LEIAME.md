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
- O AMBIENTE fica parado: escuro, para a mesa se destacar, e simétrico em
  volta do centro da mesa na tela (x 960, y 505).

## Lista completa
| Arquivo | Tamanho | Fundo | O que é |
|---|---|---|---|
| `fundo/tampo_mesa.png` | 2048 x 2048 (aceita até 4096, sempre quadrada) | transparente fora do disco | O tampo VISTO DE CIMA, como um mapa: o disco ocupa o quadrado inteiro, o assento 0 fica embaixo e o 1 à direita. Pinte sobre `gabarito/tampo_molde.png`: zona central lisa (círculo de 42,5% do lado, 869 px em 2048), leques e objetos nos lugares marcados. Objetos CHATOS (bolacha de chope, tampinhas, marcas de copo, riscos) vão pintados aqui, fora da zona central: giram junto com a mesa. Com este arquivo o código NÃO desenha o anel da zona nem os 4 losangos (eles só existem na madeira provisória); a arte pode pintar um anel discreto de 869 px de diâmetro na borda da zona. |
| `fundo/ambiente.png` | 1920 x 1080 | opaco | O que fica em volta da mesa (chão, cantos do boteco), parado. A mesa é desenhada por cima: o conteúdo vai na parte visível de `gabarito/ambiente_molde.png` (em cima e nos cantos de cima), igual nos 4 assentos. |
| `objetos/copo.png` | 622 x 1024 | transparente | OPCIONAL. Copo americano com cerveja (6,5 x 9 cm). |
| `objetos/petisqueira.png` | 1463 x 1024 | transparente | OPCIONAL. Tigela de amendoim (14 x 5 cm). |
| `objetos/garrafa.png` | 278 x 1024 | transparente | OPCIONAL. Garrafa de 600 ml, rótulo liso (7,5 x 29 cm). |
| `objetos/prato_limao.png` | 1782 x 1024 | transparente | OPCIONAL. Pratinho com gomos de limão (12 x 2 cm). |
| `retratos/p1.png` … `p4.png` | 256 x 256 | transparente | Rosto de cada jogador, recortado em círculo, FIXO POR ASSENTO (o nome digitado muda, o rosto não). `pN` é o assento N-1 (p1 = assento 0, time azul; p2 = assento 1, vermelho; p3 = assento 2, azul; p4 = assento 3, vermelho). Aparece ao lado do campo de cada jogador no menu, na ordem da rodada, nos crachás da mesa, nas telas de troca e no fim. Sem número nem nome na arte (o jogo escreve o nome). |
| `menu/fundo.png` | 2112 x 1188 (10% maior que a tela) | opaco | O BAR atrás do menu: parede, prateleiras, balcão. O jogo o centraliza e o faz andar devagar até 80% da folga (no máximo 77 px para os lados e 43 px para cima e para baixo): a borda nunca aparece. Por cima, em código: a luz da lâmpada oscilando, poeira no ar, um neon (copo de chope) que pisca de vez em quando e um véu escuro embaixo. Escuro, sem texto e SEM CIGARRO. As colunas dos times cobrem de x 230 a 1690 e de y 296 a 862. |
| `ui/pato.png` | 512 x 512 | transparente | O MASCOTE, no canto de baixo à esquerda do menu (aparece com 210 x 210, balançando de leve). |
| `ui/logo.png` | 1200 x 400 | transparente | Título no alto do menu (aparece com 750 x 250, centralizado em x 960, y 18 a 268). Sem ele, o jogo escreve "TRUCO NO BAR DO PATO". |
| `ui/verso_carta.png` | 200 x 300 | transparente nos cantos | Só o verso. As faces das cartas são desenhadas pelo jogo. |
| `ui/grito_truco.png`, `grito_seis.png`, `grito_doze.png` | 1000 x 360 | transparente | Letreiro do pedido. |
| `ui/time_azul.png`, `ui/time_vermelho.png` | 256 x 256 | transparente | Arte de cada time (escudo, mascote) nas pontas do placar, no topo ao centro. Aparece com cerca de 94 x 94 px, com um brilho na cor do time "respirando" atrás (feito pelo jogo). Sem o arquivo, um escudo redondo com uma estrela. |
| `ui/quadro.png` | 384 x 384 (ou o dobro, 768), fatias de 64 (128) | opaco | QUADRO DE BAR, a moldura única do jogo: placar, guia das cartas mais fortes e todos os painéis das telas. Madeira rústica na borda e lousa escura no meio. É esticado em 9 fatias: os quatro cantos de 64 x 64 nunca deformam, as bordas esticam só no comprimento e o meio estica nos dois sentidos (nada de desenho no meio que fique feio esticado; textura fina e uniforme). Na tela, a borda aparece com 20 a 22 px. O texto por cima é escrito pelo jogo, em creme, com cara de giz: a lousa tem de ser escura (contraste de pelo menos 4,5:1 com o creme). |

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

## audio/
Vazio por enquanto.
