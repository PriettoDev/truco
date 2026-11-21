# Recursos do Truco no Bar do Pato

O jogo procura cada arquivo pelo nome exato abaixo e o terminal avisa
quando um falta. Basta salvar o arquivo com o nome certo para ele aparecer
no jogo.

Regras: PNG com transparência; no máximo 4096 px de lado (acima disso o
arquivo é recusado e o terminal avisa).

Todas as imagens são opcionais: sem o arquivo, o jogo desenha um substituto
em código (mesa de madeira, retrato com a inicial, verso desenhado, letreiro
em texto). Os nomes e tamanhos ficam também em `gui/tema.h`.

## fundo/
| Arquivo | Tamanho | O que é |
|---|---|---|
| `tampo_mesa.png` | 2048 x 2048 (aceita até 4096 x 4096, sempre quadrada) | O tampo da mesa VISTO DE CIMA, como um mapa: o disco da mesa ocupa o quadrado inteiro (encostando nas 4 bordas) e fora dele é transparente. O assento 0 fica embaixo da imagem e o assento 1 à direita. O jogo projeta essa imagem pela câmera, então ela gira junto quando a vez passa: não pinte perspectiva, sombra de objetos nem luz que dependa de um lado. A zona central (só cartas) é o círculo de 42,5% do lado no meio (869 px em 2048). Objetos CHATOS que ficam deitados no tampo (bolacha de chope, tampinhas, marcas de copo, riscos) vão pintados NESTA imagem, fora da zona central: giram junto com a mesa. Objetos de pé (copo, garrafa...) são feitos em código (`objetos/` é opcional). |
| `ambiente.png` | 1920 x 1080 | O que fica em volta da mesa (chão, cantos do boteco), PARADO: não gira com a vez, então precisa ser simétrico em volta do centro da mesa (x 960, y 505) e escuro o bastante para a mesa se destacar. A mesa é desenhada por cima. |

## objetos/ (OPCIONAL, nenhuma imagem obrigatória)
Copo, petisqueira, garrafa e pratinho de limão ficam na mesa, presos ao
tampo nas 4 diagonais. A versão final deles é feita EM CÓDIGO
(`gui/objetos_mesa.c`): cada um é um sólido projetado pela câmera, visto do
ângulo do próprio lugar e acompanhando o giro, com luz da lâmpada em cima
do centro e sombra de contato. Uma imagem pintada não acompanha o giro, por
isso nenhuma é pedida. Se um arquivo existir com estes nomes, o jogo o
desenha num quadrilátero que segue o eixo do objeto na tela (base na borda
de baixo, fundo transparente, sem sombra): `copo.png`, `petisqueira.png`, `garrafa.png`,
`prato_limao.png`.

Tamanho: real em cm (carta de 6,3 x 8,8 cm), vezes 0,60 para os quatro
(`OBJETOS_ESCALA`), para serem um detalhe da mesa. Nenhuma arte do jogo
mostra cigarro (nada de cinzeiro, bituca ou fumaça).

## retratos/
| Arquivo | Tamanho | O que é |
|---|---|---|
| `p1_neutro.png` … `p4_neutro.png` | 256 x 256 | Rosto de cada jogador, recortado em círculo com fundo transparente. O retrato é do ASSENTO: `pN` é o assento N-1 (p1 = assento 0). Aparece no placar, nos crachás, na tela de preparo e nos troféus. |

## ui/
| Arquivo | Tamanho | O que é |
|---|---|---|
| `logo.png` | 1200 x 400 | Título na tela inicial. |
| `verso_carta.png` | 200 x 300 | Só o verso. As faces das cartas são desenhadas pelo jogo. |
| `grito_truco.png`, `grito_seis.png`, `grito_nove.png`, `grito_doze.png` | 1000 x 360 | Letreiro do pedido, com fundo transparente. |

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
