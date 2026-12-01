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

O jogo escurece o ambiente numa faixa macia de 70 px em volta da borda do
tampo (a sombra da mesa, de 35% até 0) e o trata no carregamento
(desfoque, saturação e brilho): não pinte sombra nem desfoque. Objetos
altos, como a garrafa, podem passar por cima da parte visível.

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

## telas/ (1920 x 1080): uma tela de cada, limpa e em molde
`make -C gui gabarito` desenha cada tela do jogo como ela está hoje (só com
os provisórios em código, nomes de 14 letras) e, ao lado, o MOLDE: a mesma
tela apagada, com a área de cada imagem num retângulo colorido e numerado
e a legenda (arquivo, tamanho do arquivo, fundo e tamanho na tela).

| Tela | Limpa | Molde |
|---|---|---|
| Menu | `telas/tela_menu.png` | `telas/molde_menu.png` |
| Abertura (VERSUS) | `telas/tela_abertura.png` | `telas/molde_abertura.png` |
| Partida (linha do topo, mesa, crachás) | `telas/tela_partida.png` | `telas/molde_partida.png` |
| Anúncio do truco (o doze, o maior) | `telas/tela_anuncio_doze.png` | `telas/molde_anuncio_doze.png` |
| Fim de partida | `telas/tela_fim.png` | `telas/molde_fim.png` |
| VAR | `telas/tela_var.png` | `telas/molde_var.png` |

## LISTA FINAL de imagens e sons
Todas opcionais: sem o arquivo, o jogo desenha o provisório em código no
mesmo lugar e tamanho. Regras de cada uma em `assets/LEIAME.md`.

| Arquivo | Tamanho | Fundo | Onde aparece |
|---|---|---|---|
| `fundo/tampo_mesa.png` | 2048 x 2048 | transparente fora do disco | o tampo da mesa, visto de cima, girando com a câmera (`tampo_molde.png`) |
| `fundo/ambiente.png` | 1920 x 1080 | opaco | em volta da mesa, parado (`ambiente_molde.png`; gui/ferramentas/ambiente.py) |
| `fundo/ambiente_1.png` … `_3.png` | 1920 x 1080 | opaco | opcionais: o ambiente de cada assento (sem eles, vale `ambiente.png`); instaladas as três |
| `ui/moldura_fina.png` | 480 x 480 (9 fatias, faixa 26, fatia 34) | transparente fora e no miolo | a moldura dos três painéis do topo da partida, com 16 px de madeira na tela (gui/ferramentas/moldura.py) |
| `objetos/copo.png`, `petisqueira.png`, `garrafa.png`, `prato_limao.png` | 622, 1463, 278 e 1782 x 1024 | transparente | os objetos da mesa: arte pintada instalada (gui/ferramentas/objetos.py), encaixada pela altura na silhueta de `objeto_*.png`; sem ela, o sólido em código |
| `retratos/p1.png` … `p4.png` | 512 x 512 | transparente | busto de cada cadeira, recortado em círculo sobre o fundo vinho (régua da cabeça com fator por personagem: gui/ferramentas/retratos.py): menu, ordem da rodada, crachás, troca, abertura, VAR (fichas da negociação) |
| `abertura/avatar_p1.png` … `avatar_p4.png` | 512 x 768 | transparente | reserva: corpo de cada assento na abertura (300 x 450), só sem as artes dos times |
| `abertura/fundo.png` | 2112 x 1188 | opaco | fundo da tela de VERSUS, com paralaxe |
| `abertura/frente.png` | 2112 x 1188 | transparente | frente da tela de VERSUS, com paralaxe |
| `abertura/vs.png` | 1024 x 768 | transparente | o VS pintado que cai no centro da abertura (480 de altura parado; letreiros.py) |
| `menu/fundo.png` | 2112 x 1188 | opaco | o bar atrás do menu, do fim e do VAR |
| `ui/logo.png` | 1500 x 600 (5:2) | transparente | logo do menu com o pato integrado (aparece com 710 x 284 no topo, centrado pela parte opaca, balançando 1 grau; recorte limpo, a sombra é do jogo) |
| `ui/pato.png` | 512 x 512 | transparente | mascote avulso para outras telas (não aparece no menu) |
| `ui/quadro.png` | 480 x 480 (9 fatias de 88) | cantos transparentes | moldura dos painéis grandes (colunas do menu, fim, MURAL, VAR, VEZ DE), com 44 px de borda na tela; campos, plaquinhas e o topo da partida usam a moldura em código |
| `ui/time_azul.png`, `ui/time_vermelho.png` | 1672 x 941 | opaca | arte de cada time: fundo de cada metade do placar (a faixa das cabeças) e cada metade da tela de VERSUS (gui/ferramentas/times.py) |
| `ui/grito_truco.png`, `grito_seis.png`, `grito_doze.png` | 1440 x 793, 1600 x 900, 1800 x 1012 | transparente | o letreiro do pedido com o balão (1000, 1120 e 1250 px na tela), voando de quem pediu até o centro da mesa (letreiros.py) |
| `ui/grito_fundo.png` | 1400 x 900 | transparente | só sem os letreiros: o estouro atrás da palavra do pedido (600 x 385; 1,25; 1,5 vez) |
| `ui/verso_carta.png` | 400 x 600 | transparente nos cantos | o verso das cartas (vinho), no contorno das faces (gui/ferramentas/verso.py) |
| `ui/fonte_titulo.ttf`, `fonte_texto.ttf`, `fonte_naipes.ttf` | — | — | as três fontes |

Feitos só em código, sem imagem (não entram na lista): os botões (cor
sólida), as dicas de tecla no lugar das frases de instrução (`ui_dica`:
só a tecla clara de 54 px, com sombra macia embaixo, sem contorno, sem
pílula e sem texto ao lado; dentro do botão quando há botão, como ENTER
no JOGAR e no REVANCHE, ESC no NÃO e no FECHAR, 1, 2 e 3 na resposta;
sozinha quando não há, como o ESPAÇO da VEZ DE e as setas do VAR), as
sombras macias e o halo dourado da resposta ao truco (`ui_sombra` e
`ui_brilho`), os anéis e o clarão do doze, as fichas dos lances
(`ficha.c`: no VAR e no alto da VEZ DE de quem responde), o selo e a
ficha VALE do VAR, as setas e os pontinhos, a tabela do MURAL
(ícones de iniciais, sem imagem) e o ícone de clique do mouse
(`ui_icone_clique`), ao lado do ESPAÇO na VEZ DE.

| Som (OGG ou WAV em `sons/`) | Quando toca |
|---|---|
| `clique` | qualquer botão |
| `carta_desliza_1` a `_3` | uma carta começa a andar (distribuir, a vira saindo, jogar, voltar ao monte) |
| `carta_pousa_1`, `_2` | a carta jogada pousa; mais baixo, a vira encostando no monte |
| `carta_sobe` | a mão sobe da mesa |
| `carta_mouse` | o mouse entra numa carta da mão |
| `recolher` | o recolhimento do fim da mão |
| `embaralhar` | o embaralhar do fim da mão |
| `ponto` | o "+N" aparece no medalhão do ponto da mão |
| `truco`, `seis`, `doze` | o anúncio de cada nível do pedido |
| `vitoria` | a tela de fim de partida |
| `musica` | o fundo, em laço, do menu ao fim |
| `mural` | a música do fim de partida, depois da vitória (não é laço) |

Volumes, momentos e o preparo: `assets/LEIAME.md`, seção `sons/`.
