# Gabarito da arte

Referências para quem pinta (ou gera) as imagens do jogo. Tudo aqui sai da
mesma geometria do jogo: se a câmera, um lugar da mesa ou um objeto mudar,
gere de novo (da raiz do repositório):

    make -C gui gabarito

Estas imagens NÃO são carregadas pelo jogo. As imagens de verdade e os
nomes que o jogo procura estão em `assets/LEIAME.md`.

## tampo_molde.png (2048 x 2048)
O tampo visto exatamente de cima, no mesmo mapa da `fundo/tampo_mesa.png`:
o disco ocupa o quadrado inteiro, o assento 0 fica embaixo e o assento 1 à
direita. Pinte o tampo por cima deste molde.

| Cor | Área | O que fazer |
|---|---|---|
| verde | livre | Madeira com detalhes pintados: veios, riscos, manchas, bolacha de chope, tampinhas, marcas de copo. |
| cinza | borda (de 1,00 a 1,06 do raio) | Madeira da borda, sem detalhe. |
| vermelho | zona central (869 px de diâmetro) | Lisa: só cartas jogadas, monte e vira passam por aqui. |
| rosa claro | lugar das cartas jogadas | Dentro da zona; só para saber onde as cartas caem. |
| azul | leques (3 cartas deitadas de cada jogador) | Não pintar nada que chame atenção embaixo. |
| laranja | base dos objetos (copo, petisqueira, garrafa, prato de limão) | O jogo desenha o objeto aqui. |
| laranja claro | sombra do objeto | O jogo desenha a sombra; não pinte sombra no tampo. |

Os cantos fora do disco são transparentes na imagem de verdade; no molde
eles guardam a legenda.

Anel e losangos: sem `fundo/tampo_mesa.png`, o jogo pinta na madeira um
anel duplo na borda da zona e 4 losangos nas direções dos assentos. Com o
tampo pintado, o código NÃO desenha nem um nem outro: a arte pode pintar um
anel discreto na borda da zona (869 px de diâmetro, centrado), se quiser.

## ambiente_molde.png (1920 x 1080)
A tela inteira com o que o ambiente (`fundo/ambiente.png`) mostra de
verdade. A mesa é redonda e a câmera só gira em volta do centro, então a
parte coberta é a mesma nos 4 assentos.

| Cor | Área | O que fazer |
|---|---|---|
| azul claro | visível | Todo o conteúdo do ambiente (chão, paredes, cantos do boteco) vai aqui. |
| cinza escuro | coberta pelo tampo e pela lateral da mesa | Nunca aparece: pode ficar só na cor do fundo. |
| laranja | placar e painel das cartas mais fortes (HUD) | Ficam por cima do ambiente: nada importante embaixo deles. |

A sombra da mesa no chão (o jogo escurece por cima do ambiente) fica
inteira atrás do tampo nesta câmera. Objetos altos, como a garrafa, podem
passar por cima da parte visível.

## mesa_assento0.png a mesa_assento3.png (1920 x 1080)
A mesa como cada jogador a vê, com o tampo e o ambiente que estão no jogo
agora (desenhados em código enquanto não há arte), sem nada em cima: sem
cartas, sem objetos, sem HUD e sem painéis. Servem para ver como o tampo
pintado vai aparecer na perspectiva de cada lugar.

## mesa_assento0_cartas.png a mesa_assento3_cartas.png (1920 x 1080)
A mesma vista com leques, monte, vira, uma carta jogada de cada jogador e
os objetos, nas camadas do jogo. Ainda sem a mão de quem vê, sem HUD e sem
painéis.

## objeto_copo.png, objeto_petisqueira.png, objeto_garrafa.png, objeto_limao.png (1024 px de altura)
Cada objeto sozinho, como o jogo o desenha, visto de 29° acima do
horizonte (o ângulo de referência), sem perspectiva, com a luz de cima e
da frente (a lâmpada sobre o centro da mesa, entre quem olha e o objeto).
Fundo transparente, a base encostando na borda de baixo, o topo na de
cima, sem sombra. São as referências de ângulo e proporção para o gerador
de imagens; a largura de cada arquivo é a proporção certa:

| Arquivo | Tamanho | Objeto (tamanho real) |
|---|---|---|
| `objeto_copo.png` | 622 x 1024 | Copo americano com cerveja e colarinho (6,5 x 9 cm) |
| `objeto_petisqueira.png` | 1463 x 1024 | Tigela de barro com amendoim (14 x 5 cm) |
| `objeto_garrafa.png` | 278 x 1024 | Garrafa de 600 ml, rótulo liso (7,5 x 29 cm) |
| `objeto_limao.png` | 1782 x 1024 | Pratinho branco com 4 gomos de limão (12 x 2 cm) |
