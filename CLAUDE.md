Responda sempre em português do Brasil, em todas as mensagens, inclusive nas curtas e nos resumos.

# Truco no Bar do Pato — interface gráfica (raylib)

## Contexto
Trabalho da disciplina AED (SENAI CIMATEC), em C. Entrega em 29/11/2026.
A apresentação será provavelmente em Windows; o desenvolvimento é em macOS.

## Regras invioláveis
- NUNCA alterar os módulos de regra (carta, rodada, mao, aposta, jogador, mesa,
  historico, baralho) nem o main.c do terminal. A interface só lê o estado e
  chama funções existentes. Se faltar uma função, PARE e me avise.
- A versão de terminal deve continuar compilando: é a entrega oficial do edital.
- A branch base é develop (a main está desatualizada). O PR #32 (esta
  branch) já entrou na develop em 01/12/2026.
- Os módulos ficam em src/. A interface fica em gui/ e inclui os .h de ../src/.
  Recursos gráficos e de áudio ficam em assets/.
- Executáveis são gerados em output/ (já ignorado pelo .gitignore).
- ATENÇÃO à numeração das duplas: rodada, mao e aposta usam 0 e 1;
  Jogador.dupla e historico usam 1 e 2. Dentro da interface, use sempre
  assento % 2 para a dupla interna e +1 apenas para exibir na tela.
  - Terceira numeração: RegistroRodada.duplaVencedora (historico) usa -1 para
    indefinido, 0 para empate e 1/2 para as duplas; EventoAposta.dupla usa 1/2.
    Ao exibir ou registrar no VAR, converta explicitamente a partir de
    rodada/mao (0/1 e EMPATE = -1).
  - Nomes enganosos em Mesa: numeroDaRodada e inicioDaRodada se referem à MÃO,
    não à rodada.
- O fluxo da partida do main.c está em funções static que leem o teclado:
  não reaproveitar. O gui/partida_gui.c refaz o fluxo como máquina de
  estados (sem raylib, testável), chamando diretamente os módulos e citando
  as linhas do main.c que reproduz. O main_gui.c só lê mouse e teclado,
  avisa a partida e desenha o estado dela.
- Tudo compila sem avisos com gcc -Wall, em macOS e em Windows (MinGW).
- Comentários em português, explicando o PORQUÊ.
- Executar o comando direto; parar e esperar só quando o comando disser
  PARE, quando faltar um arquivo ou quando o pedido contrariar uma regra
  inviolável.
- Commits pequenos na branch integracao/caderneta (a
  feature/interface-grafica ficou para trás). Push proibido até liberação
  explícita.

### Auto mode (28/11/2026): valem em TODO comando
NUNCA, mesmo em auto mode:
- alterar src/, test/ ou o main.c do terminal (código dos colegas);
- git push, em qualquer branch; nada em main ou develop;
- git reset --hard, rebase, force, apagar branch ou stash de outra
  pessoa;
- rm -rf, ou apagar arquivos fora de output/ e do scratchpad;
- osascript, screencapture, System Events ou qualquer captura do
  sistema (só TakeScreenshot do jogo);
- matar processos pelo nome;
- instalar pacotes ou baixar coisas da internet sem perguntar;
- commitar originais grandes de arte, caderneta.txt, times_gui.txt ou
  arquivos de teste.

SEMPRE:
- fazer só o que o comando pede; ideia nova ou melhoria fora do pedido
  vira sugestão no relatório, não código;
- quando o comando disser PARE, parar de verdade, sem commit;
- terminar todo relatório com um bloco "RESUMO DE MUDANÇAS": a saída de
  git status --short, a lista de arquivos alterados com uma linha
  dizendo por quê, o hash do commit (se houve) e "src/ intocado: sim".

Se um comando contrariar uma dessas regras, não executar: avisar.

## Arquitetura da tela
- Resolução lógica 1920x1080, desenhada em RenderTexture e ajustada à janela.
- Layout de MESA com câmera fixa (referência: UNO), decisão definitiva: sem
  corpos, sem personagens em cena e sem painéis do bar. Os jogadores aparecem
  só como retrato pequeno; a vida do jogo vem das cartas e dos efeitos. A
  branch experimento/personagens-3d (modelos 3D) ficou só como cópia.
- Objetivo: template 100% em código. Toda imagem tem lugar, tamanho e nome
  definidos (gui/tema.h, assets/LEIAME.md) e um substituto procedural; sem
  nenhum arquivo de arte o jogo tem que ficar apresentável.
- gui/tema.h: cores, tamanhos e nomes de imagem num lugar só.
- gui/layout_mesa.h: câmera virtual e slots. O tampo é o plano Y = 0, raio 1,
  centro na origem; o assento s fica no ângulo s·90° (0 em +Z). A câmera só
  gira em volta do centro (giro = ângulo do assento de quem vê). Slots do
  assento (leque, carta jogada, crachá) e o centro (monte e vira, virados
  para quem abre) presos à mesa; só o rótulo VIRA e o HUD são da tela.
  Tudo que é desenhado na mesa sai daí.
- CÂMERA CONGELADA (aprovada em 20/11/2026; a arte do fundo é feita sobre
  ela): visão de quem está
  sentado, distância 1,20 do centro, altura 0,65, inclinação 30° abaixo do
  horizonte, campo de visão 46°. Na tela: borda de longe em y 234, centro em
  y 505, laterais em x 27 e 1893. Mudar CAMERA_* ou MESA_RAIO obriga a
  refazer o fundo e o gabarito.
- Zona central (raio 0,45): só vira, monte, cartas jogadas, efeitos e
  anúncios. TAMANHO PADRÃO das cartas da mesa (CARTA_PADRAO 0,81, 138 px
  de largura no centro): jogadas, monte, vira e leques têm EXATAMENTE o
  mesmo tamanho no mundo (escolha de 21/11/2026; o destaque da vira é só o
  brilho e a pulsada); a mão de quem joga (2D) continua a maior.
  TUDO PRESO AO TAMPO (escolha de 20/11/2026): no giro da câmera as cartas
  giram com a mesa, sem contra-rotação, e não mudam de tamanho (sem
  compensação de profundidade: de longe ficam menores, é a perspectiva
  real). Jogadas DEITADAS em CRUZ, todas a JOGADA_RAIO 0,31 do centro,
  orientadas para quem jogou (90°): ele lê de pé, o parceiro de cabeça para
  baixo, os adversários de lado e simétricos; pouso sorteado de -7° a +7°.
  Monte e vira deitados no centro, na mesma direção, orientados para quem
  ABRE a mão (cada um os vê de um ângulo); a vira em cima, CENTRALIZADA no
  monte, na mesma direção, girada 5° (VIRA_GIRO) para se destacar, sempre
  sobre a camada de cima (o monte cresce durante a mão). Monte "de desenho
  animado": camadas quase alinhadas com um degrau pequeno e regular
  para o lado (MONTE_DEGRAU, longe da jogada de quem abre) que mostra a
  espessura, desvio sorteado de no máximo 0,3 cm e 1,5° por camada e uma
  só carta levemente fora do bloco (até 3°), sorteado uma vez por mão; a
  altura acompanha as cartas que restam (uma camada a cada 3 cartas: 9
  com as 27 da mão, 13 com o baralho inteiro). A vira tem brilho
  dourado, rótulo "VIRA" (da tela, sempre de frente) logo abaixo da vira e
  do monte, estoura no início da mão e pulsa (0,4 s) no início de cada vez.
  Leques dos outros DEITADOS no tampo (escolha de 21/11/2026), de costas
  para cima, abertos como na mão (pivô do lado do dono, pontas para o
  centro), a 0,78 do centro (de 0,72 a 0,86 não tocam zona, objetos, HUD
  nem mão; geometria_mesa.py): mesma geometria das jogadas e dos objetos.
  A mão de quem joga é a única exceção (2D, na borda de baixo); na
  revelação ela sobe a partir do leque deitado, que some.
  CAMADAS, sem exceção: (a) tampo; (b) tudo o que está deitado (sombras,
  leques, monte, vira, jogadas); (c) objetos em pé, do mais longe para o
  mais perto; (d) mão de quem joga; (e) carta em voo (sai por cima da
  mão); (f) HUD.
  Sombras só de contato, pequenas e macias. A mão de quem joga fica inteira
  na tela (20 px de margem embaixo). LINHA DO TOPO (22/11/2026): três
  painéis no quadro de bar, 166 px de altura a partir de y 8 (hud.h):
  ORDEM DA RODADA à esquerda (os 4 retratos na ordem da fila da mesa,
  partida_ordem_da_rodada; quem jogou apagado com visto; destaque que
  desliza, anel dourado pulsando em quem responde um pedido), o PLACAR em
  faixa no meio (944 px, HUD_PLACAR_LARGURA, usando a folga até os
  vizinhos; com 780 o time de 14 W caía para 24 px. A ARTE DO TIME é o
  fundo de cada metade: a faixa das duas cabeças inteiras, presa na ponta
  de fora, com os rostos ACIMA da faixa do nome na base, 48 px,
  HUD_FAIXA_NOME, que a conferência mede; pontos sobre um degradê da
  ponta de dentro; sem estrela; VALE e as 3 bolinhas no meio; sem
  trilha) e o guia das CARTAS MAIS FORTES à direita
  (a vira e as 4 manilhas quase do tamanho dela, da mais forte para a
  mais fraca, sem selos). A ponta
  da garrafa fica atrás do placar nos assentos 0 e 1 (não há lugar no
  tampo para ela nos vãos); a conferência aceita só esse caso, até 45% da
  altura dela. O crachá da frente fica a pelo menos 16 px do placar.
  Botões embaixo à direita; na resposta ao truco, três botões maiores
  empilhados no lugar deles (hud.c).
- REGRA DAS 40 CARTAS (21/11/2026, vale para tudo): cada carta está sempre
  em exatamente um lugar (monte, leque, mão, mesa, vira ou em movimento
  entre dois). gui/inventario.c (sem raylib) monta, pela identidade, onde
  está cada carta a partir do estado e do tempo (o monte é o que sobrou no
  Baralho mais as rodadas já recolhidas, não "o que falta para 40");
  gui/cena.c monta a mesa desenhada a partir dele. O teste confere o
  inventário em toda fatia de 0,05 s (40 cartas, nenhuma repetida) e a
  conferência joga uma partida e confere que a mesa desenhada mostra 40.
- Fim de uma rodada quando a mão continua (partida.rodadaVoltando, só
  ritmo): a vencedora fica em destaque 0,9 s; depois as quatro, a partir
  dela, viram de costas e deslizam para dentro do monte, por baixo da vira
  (0,35 s cada, 0,12 s entre elas, ANIMA_FIM_RODADA_*); o monte cresce 4
  cartas. Começa na apuração e pode seguir por baixo da cobertura; como
  estão presas ao tampo, giram com ele. As da última rodada da mão voltam
  no recolhimento. O teste também confere que nenhuma carta muda de lugar
  sem passar pelo movimento (salvo leque e mão, e os pulos do jogador).
- CONTINUIDADE (22/11/2026): o último quadro de um estado e o primeiro do
  seguinte desenham todas as cartas na mesma pose. A conferência joga uma
  partida a 60 quadros por segundo e confere, objeto a objeto
  (cartas_mesa_objetos: cada carta pela identidade, cada camada do monte),
  que nada anda mais que 180 px (medidos em pixels do centro da mesa) nem
  gira mais que 30° de um quadro para o outro (o mais rápido que existe:
  150 px e 24,5°, a carta do leque de perto saindo no recolher). Monte e
  vira ficam virados para quem ABRIU a mão (mesa.inicioDaRodada,
  inventario_quem_abriu), nunca para mao.jogador_abre, que o módulo muda
  para quem venceu cada rodada. O recolher vai direto para a distribuição
  (sem o quadro preto de INICIO_MAO).
- VOLTANDO AO MONTE (fim da rodada, recolher e a vira): a carta desliza
  quase encostada no tampo e vira de costas com uma virada BAIXA (a
  largura estreita e troca de lado, inclinando só ~6°: CartaSolta
  .viradaBaixa); a conferência garante o centro a no máximo 4 cm do tampo
  e a carta na tela nunca maior que 1,15 vez ela deitada no mesmo ponto
  (ANIMA_VOLTA_*). As outras viradas (distribuição da vira) continuam de
  verdade.
- HUD acompanhando a mesa: o painel das cartas mais fortes vira de costas
  (virada curta de 0,25 s) quando a vira entra no monte no recolher e de
  face quando ela pousa na distribuição; as bolinhas das rodadas apagam
  suave (0,30 s) quando o recolher começa (ANIMA_HUD_*).
- Fim da mão (estado PARTIDA_RECOLHENDO, gui/recolhimento.c), depois do
  clique no fim da mão (não no fim da partida), em sequência visível: cada
  carta é um objeto só que sai exatamente da pose em que está e chega no
  topo do monte, por baixo da vira, uma a cada 0,08 s (voo de 0,35 s em
  arco, saindo rápido e freando, altura e lado do caminho sorteados pela
  mão): primeiro as da última rodada (viram de costas no ar), depois as dos
  leques, a partir de quem abriu, sempre a de cima. Por último a vira
  levanta, vira de costas e entra no MEIO do monte (0,40 s); o monte tem
  40. EMBARALHAR (1,3 s): CORTAR (0,25 s, as metades lado a lado, pelo eixo
  da carta que fica de lado na tela de quem vê), CASCATA (0,70 s, as
  metades inclinam uma para a outra e 13 camadas caem intercaladas no
  meio, alternando os lados), BATER (0,35 s, pulinho e assenta) e GIRAR
  (0,30 s, a pilha gira até quem abre a mão nova, perguntado ao módulo
  numa cópia da Mesa: partida_quem_abre_a_proxima), terminando EXATAMENTE
  no monte de onde a distribuição parte (direção, sorteio e altura). A duração depende de quantas cartas
  voltam (partida_tempo_recolher, ~1,9 a ~2,9 s). Clique ou ESPAÇO pula.
  A conferência mede 0 px na saída de cada carta. Tempos ANIMA_RECOLHER_*
  e ANIMA_EMBARALHAR_*. A semente da mesa no fim da mão é a da mão que
  acabou (inventario_semente): os leques não pulam.
- Voo da carta jogada (cartas_mesa_voo_*): UM objeto só, da mão até a
  mesa. Começa em pé, de frente para a câmera, exatamente no retângulo da
  carta na mão (posta em 3D a 0,55 do olho) e termina EXATAMENTE na pose da
  carta pousada (a conferência mede no máximo 1 px nos 4 cantos, no começo
  e no fim; a mão, no começo e no fim de levantar e baixar, também).
  Posição, inclinação, giro e tamanho mudam juntos, projetados
  pela câmera a cada quadro: sai rápido e chega freando, arco baixo,
  começa a deitar em 30% do caminho e acaba de deitar ao tocar a mesa, sem
  quique. 0,50 s (ANIMA_VOO_CARTA). Todos os tempos de animação ficam em
  gui/anima.h.
- Ritmo depois de jogar: o voo vai até o pouso; a carta dá uma batidinha
  (achata e volta) e um anel de luz se abre no tampo; depois o estado
  PARTIDA_POUSO deixa a mesa à mostra por 1,0 s (nada clicável, a mão de
  quem jogou visível e sem destaque) e só então entra a cobertura, em
  0,3 s (TELAS_TEMPO_ENTRADA), ou a apuração. É ritmo, não regra.
- Mão nova (estado PARTIDA_DISTRIBUINDO, 4,3 s, gui/distribuicao.c): a
  partida já deu as cartas; a mesa mostra uma carta de cada vez saindo de
  costas do topo do monte (a cada 0,22 s ±0,03, voo de 0,45 s, no máximo
  2 no ar), em 3 voltas de 4 a partir de quem abre: levanta um pouco, sai
  rápido e chega freando, desliza os últimos centímetros no tampo e gira
  no próprio plano até a orientação do dono. Variação sorteada pelo número
  da mão (arco ±20%, pouso ±0,6 cm, giro ±5°): o leque fica levemente
  desalinhado a mão inteira (a conferência testa 16 sorteios). 0,30 s
  depois da última, a vira levanta, gira mostrando a face e pousa no monte
  (0,90 s), com estouro e brilho. O painel das cartas mais fortes fica de
  costas até a vira pousar. A câmera fica com quem estava; o giro até quem
  abre vem na cobertura. Clique ou ESPAÇO pula (partida_pular_animacao) e
  não conta como confirmação. Tempos em gui/anima.h (ANIMA_DIST_*).
- Mão de quem joga (gui/main_gui.c desenhar_mao, poses em cartas_mesa):
  cada carta é UM objeto com três poses projetadas pela câmera: MESA
  (deitada de costas no leque de quem vê, com o desalinho; o leque fica
  quase todo abaixo da tela e projeta o dobro da carta da mão), FILEIRA
  (deitada de costas no pé da tela, embaixo do lugar dela na mão, com a
  largura dela na mão, lado a lado) e MÃO (em pé, de frente para a câmera,
  no retângulo da mão 2D). LEVANTAR (na vez e na resposta, depois do
  clique, só quando o borrão sumiu + 0,10 s), em dois tempos (escolha de
  21/11/2026): ARRASTAR (0,35 s, todas juntas) do leque até a fileira,
  deslizando deitadas, o desalinho se desfazendo e encolhendo até a
  largura da mão; VIRAR (0,40 s por carta, 0,12 s entre elas): cada uma
  gira pelo eixo horizontal pelo caminho curto (~120°, apoiada na borda de
  longe), vê-se o verso encurtando, o perfil e a face abrindo, e sobe até
  a mão, saindo e chegando devagar com assentamento leve. REGRA: no VIRAR
  nenhum quadro passa do retângulo final da carta na mão (largura e
  altura); no ARRASTAR a carta só encolhe (a conferência mede as duas
  coisas e a fileira sem encostar). O clique para jogar só vale quando a
  última chega (partida_trava).
  BAIXAR (depois da jogada, do pedido e da resposta): o espelho (inclina,
  desce em curva e desliza no tampo até parar), 0,50 s por carta, 0,15 s
  depois do pouso (termina dentro da pausa de 1 s). Parada no alto, a mão é
  o desenho 2D (nítido, com o destaque do mouse). Se a câmera vai para
  outro assento (depois de uma resposta), o giro espera a mão baixar
  (partida.atrasoGiro). Privacidade: a face só aparece quando
  partida_mao_visivel deixa, e o teste confere em fatias de 0,05 s que
  isso só acontece com a câmera parada no dono. Tempos ANIMA_MAO_*.
- Troca de jogador (giro visível, gui/main_gui.c + gui/borrao.c): depois
  que a mão baixa ao leque, na cobertura a cena borra (reduzida até 1/8 e
  ampliada, sem shader) e escurece de leve, e a câmera GIRA em volta do
  centro até o assento de quem vai jogar, pelo menor caminho, saindo e
  chegando devagar: 1,0 s para 90° e 1,4 s para 180° (partida_tempo_giro),
  em toda troca de câmera. Durante o giro os 4 leques ficam na mesa. "VEZ
  DE" (dourado, fonte de título), o retrato e o nome (maior ainda, o
  elemento mais forte) aparecem num painel já no começo; na vez de quem
  responde a um pedido, a ficha do pedido (ficha.c, a mesma do VAR) fica
  pequena no alto do painel. A trava do clique das coberturas é a espera
  da mão mais o giro (partida_trava), e a dica ESPAÇO acende e respira
  quando a câmera chega. No
  clique o borrão some e as cartas do leque levantam até a mão.
- Conferência (gui/conferencia.c, roda ao abrir o jogo): a zona é testada
  pelo contorno da elipse (o retângulo dela tem cantos vazios); nos 4
  assentos, com os 4 casos de quem abre e 16 sorteios do monte, nenhuma
  carta jogada (pouso em -7°, 0° e +7°) cobre a vira (já na pulsada), o
  monte, o rótulo, um leque ou outra jogada; a mão não cobre
  nada do centro; os leques cabem inteiros na tela; nenhuma jogada fica
  atrás de um objeto. Um objeto pode cobrir até 30% de uma carta de leque
  (oclusão certa), com a ponta de cada carta à vista para contar as
  cartas; nunca a zona, a mão, os botões, o placar, as cartas mais fortes
  nem sair da tela (a placa da rodada pode cobrir um objeto). As
  cartas são testadas como
  quadriláteros convexos (eixo separador), não pelos retângulos.
- VERSO DAS CARTAS (28/11/2026): ui/verso_carta.png, 400 x 600, VINHO
  (campo vinho com losangos, a pegada de pato dourada e borda creme; o
  verde anterior foi trocado), gerado por
  gui/ferramentas/verso.py (recorte pela geometria, o contorno EXATO das
  faces: cantos de raio 6% da largura, a borda creme igual nos quatro
  lados); o jogo desenha por cima o mesmo filete escuro fino das faces
  (desenho_carta_verso) e carrega com mipmaps e trilinear.
- gui/cartas_mesa.c: atlas (40 faces + verso, células 208x308 com 4 px de
  margem transparente) e cartas da mesa como quadriláteros do mundo
  desenhados em grade 3x4 (sem shader, a grade evita a dobra da textura na
  diagonal), do fundo para a frente. A mão de quem joga continua 2D.
- gui/fundo_mesa.c: o TAMPO é uma textura vista de cima
  (assets/fundo/tampo_mesa.png, 2048x2048, o disco ocupando o quadrado),
  projetada pela câmera numa grade 32x32: gira junto com a câmera. Sem o
  arquivo, o tampo de madeira é desenhado em código numa textura igual, uma
  vez, no início (fundo_mesa_iniciar); o anel da zona e os 4 losangos só
  existem nessa madeira provisória (com o arquivo, não são desenhados).
  ARTE DO TAMPO (28/11/2026): madeira caramelo pintada, tábuas com frestas
  suaves, sem marcas de copo, com um anel pintado de ~897 px (a zona é
  869: as jogadas ficam dentro dele nos 4 assentos). Gerada por
  gui/ferramentas/tampo.py do original (fora do repositório): o fundo
  preto sai pela GEOMETRIA (círculo ajustado a 720 pontos da borda, raio
  reduzido do pior desvio para dentro, 1 px de suavização), LANCZOS até
  2048. Carregada com mipmaps e filtro trilinear. O AMBIENTE em volta
  (assets/fundo/ambiente.png ou o degradê) fica parado; lateral e sombra no
  chão são simétricas e ficam em código. Os
  degradês usam triângulos com cor por vértice; ao desligar o descarte de
  faces, esvaziar o lote (rlDrawRenderBatchActive) antes de religar.
- AMBIENTE DA MESA (28/11/2026): fundo/ambiente.png, 1920 x 1080, a sala
  de chão de ladrilhos com os móveis encostados na parede do fundo
  (samambaias, engradados, violão, pandeiro na banqueta, rádio no
  aparador, cadeira), gerado por gui/ferramentas/ambiente.py do original
  (fora do repositório): recorte 16:9 sem distorcer, LANCZOS e DESCENDO
  75 px (--descer; a faixa de cima é a parede lisa espelhada, a emenda
  fica atrás dos painéis do topo), o que deixa uma faixa de ladrilho entre
  os móveis e a borda da mesa. É FUNDO: tratado uma vez no carregamento
  (recurso_textura_tratada, a mesma conta do menu): desfoque 0,5 px,
  saturação 82%, 15% mais escuro (TEMA_AMBIENTE_*). SOMBRA DA MESA: o
  ambiente escurece numa faixa macia de 70 px para fora da borda
  projetada do tampo, de 35% de preto até 0 (TEMA_SOMBRA_MESA_*), antes
  do tampo, nunca sobre crachás e HUD. UMA IMAGEM POR ASSENTO (opcional):
  fundo/ambiente_1.png a _3.png; sem a sua, o assento usa ambiente.png.
  Instaladas (28/11/2026): ambiente_1 (balcão e freezer, sem
  deslocamento), ambiente_2 (a sinuca com as camisas, SUBINDO 50 px: o
  piso de y 337 para 287) e ambiente_3 (o canto do menu, SUBINDO 110 px:
  o canto do piso de y 385 para 275). Cada parede tem o seu deslocamento na tabela PAREDES
  do ambiente.py (a referência é a linha do piso da parede 0, y ~242;
  negativo sobe, e a faixa de baixo é o chão escuro espelhado). O
  AMBIENTE GIRA COM A MESA (28/11/2026; substituiu a troca por
  transparência): as 4 paredes formam um PANORAMA, uma a cada 90 graus na
  ordem dos assentos, posto pelo MESMO ângulo que gira a mesa (90 graus =
  1920 px, com a mesma curva; do assento s para o s+1 o fundo anda para
  a direita, como o fundo da mesa; dá a volta: depois da 3 vem a 0).
  Parado, a parede do assento ocupa a tela inteira. Em movimento: EMENDA
  de até 240 px (cada parede completada pelo espelho da própria beirada,
  dissolvendo na vizinha: nada esticado, nenhum buraco), BORRÃO de
  movimento só no ambiente (7 cópias deslocadas somadas, até 90 px) e
  ESCURECIMENTO até 20%, os dois pela velocidade do giro
  (TEMA_AMBIENTE_EMENDA, _ARRASTO, _GIRO_ESCURECE; em zero, um deslize
  limpo). Depois das cópias, um retângulo que só escreve ALFA devolve o
  alfa cheio ao fundo (a cena vai para uma textura e as cópias meio
  transparentes a escureciam sobre o preto). Sem as paredes extras, o
  panorama repete o ambiente.png. O horizonte do chão pintado (y ~ -50 com os 75
  px) não é o da câmera (y -194): só aparecem duas cunhas de chão, e o
  desfoque disfarça.
- gui/objetos_mesa.c: copo, petisqueira, garrafa de 600 ml e pratinho de
  limão, todos redondos, presos ao tampo perto das diagonais (ângulo e raio
  de cada um em OBJETOS_SLOTS, layout_mesa.h; a petisqueira sai 16° da
  diagonal), FEITOS EM CÓDIGO: sólidos projetados ponto a ponto pela câmera
  (cada um visto do ângulo do próprio slot, inclusive no giro), luz de uma
  lâmpada sobre o centro, degradê de cilindro e brilho. Tamanho real em cm (pela carta de 6,3 cm) vezes OBJETOS_ESCALA
  0,60, igual para os quatro (escolha de 21/11/2026; o máximo que passa é
  0,69, gargalo a garrafa). ARTE PINTADA (28/11/2026): assets/objetos/
  (copo, petisqueira, garrafa, prato_limao), gerada por
  gui/ferramentas/objetos.py dos originais (fora do repositório): fundo
  tirado a partir das BORDAS (só o preto ligado à borda; o escuro de
  dentro fica), ilha principal, sem franja, encaixe pela ALTURA como a
  silhueta do gabarito; brilho e saturação 1,0 (parâmetros no script);
  mipmaps e trilinear. Com a imagem, o sólido não é desenhado: ela vai
  num quadrilátero no eixo projetado do objeto, do ponto mais baixo ao
  mais alto do CONTORNO projetado (imagem_no_eixo; cada anel com o seu
  raio, como o gabarito), na largura do objeto. SOMBRAS em marrom-escuro
  quente (TEMA_SOMBRA_OBJ_*), as duas com QUEDA SUAVE (1 - smoothstep, 12
  anéis, sem degrau nem anel; escolha de 28/11/2026: a de contato com
  borda quase seca parecia um buraco na madeira nos pés estreitos): a de
  CONTATO, 40%, cheia no centro do pé até zero a 1,45 vez o raio dele, e a
  MACIA, 26%, até 2,3 vezes o pé, empurrada para longe da lâmpada. Fator
  por objeto nas duas forças: copo e garrafa 0,8 (altos, a sombra aparece
  inteira), tigela 1,0, prato 1,70 (medido: o mesmo escurecimento de antes
  em volta dele). Com arte, o raio do pé é MEDIDO na própria arte
  (pe_da_arte).
  Objetos CHATOS (bolacha de chope, tampinhas, marcas de
  copo) não são objetos: fazem parte da textura do tampo. NADA DE CIGARRO
  em nenhuma arte (nem cinzeiro, nem bituca).
- Regras da etapa da mesa: nada de shader próprio; toda animação pelo tempo
  real; em partida_gui.c só entram eventos, os nomes dos jogadores e os
  estados de ritmo (POUSO, DISTRIBUINDO, RECOLHENDO), que não mudam regra.
- Modo "passa a vez": 4 jogadores humanos no mesmo computador. A câmera é de
  quem joga; os outros 3 aparecem à esquerda, à frente (parceiro) e à direita.
  Entre as vezes, a mão baixa ao leque, a mesa borra e gira até o próximo.
- Assentos (sentido anti-horário): vista do assento A: direita = (A+1)%4,
  frente = (A+2)%4 (parceiro), esquerda = (A+3)%4. O retrato do assento s é
  assets/retratos/p(s+1).png e o avatar de corpo abertura/avatar_p(s+1).png
  (fixos por assento); sem eles, círculo na cor da dupla com as duas
  primeiras letras do nome (sem número) e uma silhueta com a camisa do time.
- RETRATOS (28/11/2026): da CADEIRA, nunca do nome (Azul/J1 = assento 0 =
  p1 Seu Bigode, Vermelho/J1 = 1 = p2 Dona Marlene, Azul/J2 = 2 = p3
  Tonhão, Vermelho/J2 = 3 = p4 Kiko; a conta em gui/retrato_assento.h,
  conferida no teste com os nomes trocados). 512 x 512, gerados por
  gui/ferramentas/retratos.py dos originais (fora do repositório): limpeza
  padrão mais a franja ciano do contorno; RÉGUA DA CABEÇA INTEIRA (crânio,
  cabelo, lenço, boné, barba e orelhas; sem ombro, toalha, gola, brinco):
  meio horizontal em x 256, a maior medida e o topo iguais aos do Seu
  Bigode, e um FATOR por personagem para os rostos parecerem do mesmo
  tamanho (0,94 / 1,12 / 0,91 / 1,08), folga mínima de 15 px do círculo;
  se o original não chegar à base, desce até 12 px ou preenche com a cor
  média da roupa (nunca repete linha). No jogo, SEMPRE recortados num
  círculo (leque de triângulos, sem shader), sobre um gradiente radial
  VINHO (#6B3238 no centro, um pouco acima do meio, #2A1216 na borda,
  TEMA_RETRATO_FUNDO_*) igual em todas as telas, com o anel do time onde
  há anel; textura com mipmaps, trilinear e sem repetir na borda.
- Duplas na tela: dupla A = assentos 0 e 2 (interna 0), dupla B = 1 e 3
  (interna 1), com cores fixas em tema.h.
- Nomes padrão (gui/partida_gui.c): assento 0 Seu Bigode, 1 Dona
  Marlene, 2 Tonhão, 3 Kiko. Duplas: Seu Bigode e Tonhão (interna 0) x
  Dona Marlene e Kiko (interna 1).
- Recursos carregados por nome fixo em assets/. Se um arquivo não existir,
  usar o substituto procedural (ou, para quem ainda não tem um, um
  retângulo colorido com o nome dele), sem travar.
- Texturas com no máximo 4096 px de lado.
- Tela cheia: no macOS o F11 maximiza/restaura (a tela cheia da raylib perde o
  Retina); a tela cheia de verdade é o botão verde ou Ctrl+Cmd+F. PENDENTE:
  testar o F11 (ToggleBorderlessWindowed) e a tela cheia no Windows.
- Fora do escopo: online, chat, emotes, bots, carta escondida, cronômetro,
  mão de onze.

## Telas (jogo.c, sem raylib; uma tela_*.c para cada)
- MENU → ABERTURA → PARTIDA → FIM; do FIM: REVANCHE (mesmos nomes, direto
  para a abertura), MENU PRINCIPAL (trocar nomes), VAR e SAIR. ESC na
  partida abre "Voltar ao menu?" e pausa: o jogo inteiro borra (o
  borrão da troca de jogador) e escurece por trás, e o quadro de bar
  (ui/quadro.png) entra crescendo de 94% em 0,25 s (ANIMA_SAIDA_ENTRADA,
  Jogo.tempoSaida), com SIM e NÃO (a tecla ESC dentro) no padrão dos
  botões; nenhuma carta se lê pelo borrão.
- ENTRADA PRESA (22/11/2026): ao trocar de tela, o clique (ou ENTER/ESPAÇO)
  que trocou fica preso até ser solto; nenhum botão da tela nova o aceita
  (jogo_soltar_entrada, no teste). E todo quadro termina o desenho: um
  quadro sem EndDrawing não lê o mouse de novo (era o defeito do JOGAR DE
  NOVO caindo no JOGAR do menu).
- Peças únicas (ui.c): o QUADRO DE BAR em duas versões: a ARTE
  (ui/quadro.png, 480 x 480 em 9 fatias de 88, fatia medida na imagem;
  na tela, 44 px de borda e a lousa a 40 px da beirada) só nos PAINÉIS
  GRANDES (colunas do menu, fim, MURAL, VAR, VEZ DE, ponto da mão e ESC: ui_painel_cenario e
  ui_painel_arte; o conteúdo fica dentro da lousa e a conferência dos
  quadros mede assim); a MOLDURA FINA PINTADA (ui/moldura_fina.png, 480
  x 480 em 9 fatias: faixa de 26 e fatia de 34, a tachinha e a curva de
  dentro inteiras no canto; madeira no caramelo do quadro.png, fio e
  tachinhas dourados; gui/ferramentas/moldura.py) nos TRÊS PAINÉIS DO
  TOPO da partida (ui_quadro_fino, 28/11/2026): a madeira com 16 px, a
  espessura da moldura em código, sobre a lousa; a área útil não muda;
  também nas PLACAS DOS TIMES (fim da rodada e o VS:
  ui_quadro_fino_cor, com o fundo no tom do time no lugar da lousa); o
  QUADRO DE BAR também no ponto da mão e no "Voltar ao menu?" (ESC);
  e a moldura fina EM CÓDIGO (madeira e lousa, com um fio dourado de 2
  px na beirada, 1,5 nas finas, para combinar com o filete da arte) em
  todo o resto: campos, plaquinhas, a abertura e, sem
  o arquivo, o topo da partida; as abas já têm o contorno dourado; BOTÕES de cor
  sólida; a DICA DE TECLA (ui_dica: só a tecla de 54 px, clara, com a
  sombra embaixo, sem contorno, sem pílula e sem frase ao lado; dentro do
  botão quando há botão, com ui_botao_com_dica, sozinha quando não há) no
  lugar de toda frase de instrução, igual em todas as telas (JOGAR e
  REVANCHE com ENTER, NÃO do ESC e FECHAR com ESC; o
  ESPAÇO com o ÍCONE DE CLIQUE ao lado, ui_icone_clique, onde o clique
  também continua: VEZ DE; o TAB funciona no menu e no fim
  sem ser anunciado); a SOMBRA MACIA (ui_sombra:
  textura borrada gerada em código, em 9 fatias, só para baixo; pesos
  TEMA_SOMBRA_* em tema.h: tecla, peça e painel grande) em toda peça de
  interface, e o HALO (ui_brilho, a mesma textura em mistura aditiva,
  dourado claro) na resposta ao truco e no PEDIR TRUCO disponível; a FICHA de um lance (ficha.c); texto só por
  ui_escrever. REGRA DE LEITURA: nenhum texto abaixo de 26 px, contraste de
  pelo menos 4,5:1 contra o fundo real e nada desbotado (texto secundário
  em TEMA_COR_TEXTO_2; times em tema_cor_texto_da_dupla). gui/leitura.c
  desenha 18 telas com nomes de 14 letras ao abrir o jogo e acusa. A
  mesma conferência acusa todo texto ou elemento (botão, tecla, dica,
  retrato, carta, ficha) que encosta num quadro sem caber dentro dele.
- PAINÉIS SOBRE CENÁRIO (o bar pintado atrás: colunas do menu, quadro do
  fim, janela do MURAL e o VAR): ui_painel_cenario, com a sombra mais
  forte (10 px, 28 px, 55%, TEMA_SOMBRA_CENARIO_*) e a arte da moldura
  (sem ela, madeira caramelo perto de #B8743E com fio dourado de 2 px por
  fora e fio escuro por dentro); antes deles, ui_cenario_escurecer
  escurece o cenário 30% numa mancha macia, sem borda visível (uma só
  para as duas colunas do menu). A leitura mede a borda de fora (o anel
  de 1 px mais claro dos 8 px de dentro: o fio do código ou o filete
  dourado da arte, cuja faixa de fora é vinho escuro) contra o fundo real
  logo ao lado, nos quatro lados: pelo menos 3:1. Os painéis
  sobre a mesa continuam com o quadro escuro de sempre.
- BOTÕES DA PARTIDA (botoes_partida.c, sem raylib): o que acende e o que
  cada botão faz, num lugar só (o HUD só desenha). REGRA: todo botão que
  aparece aceso faz algo e o apagado não faz nada (o teste aperta todos);
  era o defeito do VAR, que acendia na vez e só era tratado na resposta.
- MENU (tela_menu.c): o bar (bar.c, menu/fundo.png com folga, andando
  devagar; PROFUNDIDADE: o fundo é tratado UMA vez no carregamento,
  desfoque de 1,5 px (ImageBlurGaussian da raylib, que só aceita raio
  inteiro: a imagem é ampliada 2x, desfocada com 3 e reduzida), saturação
  85% e 12% mais escuro, TEMA_FUNDO_* em tema.h (escolha de 28/11/2026;
  vale para menu, fim, MURAL e VAR; o arquivo não muda; logo, quadros e
  textos seguem nítidos); a luz oscilando e a poeira em código, discretas, sem letreiro
  nenhum: o fundo pintado já tem lâmpadas, feixes e poeira) e o logo.
  REDESENHO (29/11/2026): o CABEÇALHO de cada coluna (140 px) é a ARTE DO
  TIME nítida, do alto do arquivo até antes do braço do Seu Bigode
  (MENU_ARTE_*), com a dupla na ponta de DENTRO: as duplas se encaram por
  cima do JOGAR (nada espelhado; só a ordem das partes troca). A arte é
  MONTADA UMA VEZ numa imagem (arte_do_cabecalho): a dupla copiada pixel
  a pixel e a parte lisa esticada ao lado, onde a cor de cada linha
  desliza contínua até a do fundo junto da dupla (sem faixas, sem nada
  por cima dos personagens). O NOME DO TIME é o próprio campo, na parte
  lisa: fonte de título em creme, sombra curta, sobre um degradê escuro
  só sob o nome, com um lápis pequeno ao lado; em edição, fio dourado em
  volta e cursor piscando. JOGADORES: o retrato do assento (raio 52, anel
  do time), o rótulo "Jogador 1/2" discreto e o campo na moldura fina
  pintada com o lápis dentro; mouse em cima clareia de leve; em edição,
  fio dourado aceso e cursor. O texto de cada campo encolhe para caber
  (14 W: pelo menos 26 px; a leitura mede um menu com 14 W em todos) e o
  clique cai entre as letras pela mesma conta do desenho
  (texto_do_campo). Cursor de verdade (nomes.c, UTF-8); TAB, ENTER e
  digitação pelo jogo.c. O LOGO (ui/logo.png, 1500 x 600,
  5:2, o pato já integrado ao desenho) aparece com 710 x 284, posicionado
  pela PARTE OPACA (recurso_forma; centrada em x e no meio do espaço entre
  o alto da tela e 8 px acima das colunas), o maior que cabe mesmo nas
  pontas do balanço leve (1 grau, 7 s, ANIMA_LOGO_*, em volta do meio da
  parte opaca), com uma sombra macia na forma dele, tirada do alfa no
  carregamento (recurso_desenhar_sombra); sem ele, "TRUCO NO BAR DO PATO"
  em creme com contorno escuro de 6 px e sombra macia
  (ui_titulo_contornado), balançando igual. As colunas dos times (700 x
  570, a partir de y 300, com 120 px entre elas) e, no vão, o VS pintado
  (abertura/vs.png, 112 px) na altura das duplas; sem ele, o "x" creme
  contornado. BASE: o JOGAR maior (420 x 112) no centro exato, logo
  abaixo das colunas, verde sólido como os outros botões (sem moldura
  nem brilho em volta, 30/11/2026) e a tecla ENTER dentro; MURAL e SAIR
  menores (230 x 76), um de cada lado, no mesmo nível. O pato avulso (ui/pato.png) não aparece no menu: fica para
  outras telas. A conferência mede (JOGAR e a parte opaca do logo a até 2
  px do centro; o logo girado nas duas pontas do balanço dentro da tela e
  a pelo menos 8 px das colunas; MURAL e SAIR com a mesma altura e base;
  nada encosta nos times). O MURAL não mostra mais o "1 a 7 de 8" (no
  menu e na aba do fim): a barra de rolagem basta.
- ABERTURA (tela_abertura.c): VERSUS em diagonal com as ARTES DOS TIMES
  (ui/time_azul.png à esquerda, time_vermelho.png à direita, cada uma
  cobrindo a tela e recortada pela diagonal; 28/11/2026), cada arte
  entrando pelo seu lado e depois respirando (1%, ANIMA_ABERTURA_ARTE_
  RESPIRA), VS batendo com tremor e clarão, o nome de cada jogador
  embaixo do próprio rosto (chip escuro com o fio dourado de 2 px) e os
  times embaixo, cada um numa placa com a moldura fina pintada, o fundo no
  tom vivo do time e o nome em creme (29/11/2026); 3,6 s, pulável. O VS é o
  letreiro pintado (abertura/vs.png, letreiros.py), 480 px de altura
  parado, na proporção da arte. Sem as
  artes, a reserva antiga: fundo em degradê e os avatares de corpo
  (abertura/avatar_pN.png) entrando sob holofotes.
- TRUCO: anúncio com os LETREIROS PINTADOS (28/11/2026; ui/grito_truco,
  grito_seis, grito_doze.png, cada um já com o balão de estouro;
  gui/ferramentas/letreiros.py: chave de cor no verde, desmistura e
  despill, peças soltas mantidas). A arte inteira assentada com 1000,
  1120 e 1250 px (TEMA_GRITO_*_L), posta pelo CENTRO DA PALAVRA (medido
  na arte, TEMA_GRITO_*_CX/CY) no CENTRO DA MESA projetado pela câmera
  (y ~505). EM FASES (29/11/2026; ANIMA_GRITO_* em anima.h; o estado
  PARTIDA_ANUNCIO_PEDIDO dura a soma, partida_tempo_anuncio): ENTRADA
  (0,30 s) voa do crachá de quem pediu (ou da mão) até o centro,
  crescendo; BATIDA (0,20 s) passa do tamanho (TRUCO 1,12, SEIS 1,10,
  DOZE 1,12, TEMA_GRITO_*_BATIDA) e assenta, com tremor curto (4, 7 e 12
  px) e o SOM do grito; só nela o letreiro pode passar por cima dos
  painéis do topo; PERMANÊNCIA (TRUCO 1,4 s, SEIS 1,7, DOZE 2,2) respira
  (escala ±2%, balanço de 1°) e um brilho varre a palavra uma vez (fatias
  da arte somadas, sem shader). EFEITOS QUE SAEM DE TRÁS do letreiro
  (29/11/2026; nada de raios sólidos nem anéis finos, chapados ao lado da
  arte pintada; tabela NIVEIS): TRUCO só o HALO macio (ui_brilho aditivo,
  dourado, pulsando devagar) e algumas PARTÍCULAS de luz (pontos
  desfocados dourados e creme subindo devagar); SEIS mais partículas, a
  ONDA DE CHOQUE da batida (anel largo e difuso, deitado, que abre e some
  em 0,45 s) e 6 CARTAS do próprio baralho (versos e faces, do atlas:
  cartas_mesa_carta_2d) saindo do centro em leque, girando, crescendo um
  pouco, desacelerando e caindo sumindo; DOZE tudo isso com 12 cartas em
  duas levas, confete dourado caindo, clarão dourado claro na batida
  (#FFE9B0, até 45%) e vinheta nas beiradas. Tudo desenhado ANTES da
  palavra (nunca por cima dela) e nada acima de y 184. SAÍDA (0,25 s) encolhe
  e some em direção ao VALE do placar, que dá um PULSO (0,30 s,
  HudDados.valePulso) quando o letreiro chega; só então vem a cobertura
  de quem responde (e depois os botões). Clique ou ESPAÇO na permanência
  pulam direto para a saída (partida_pular_animacao; a entrada e a
  batida não se pulam). PARADO, no maior ponto da respiração e do
  balanço, o letreiro nunca passa de y 184 e não encolhe: o nível que
  encostar desce só o mínimo (alvo_do_letreiro; a conferência mede o
  topo parado e a batida inteira na tela). Sem os arquivos: o estouro em
  código (ou ui/grito_fundo.png) e a palavra em texto. O crachá de quem
  pediu pisca na cor do time.
  Resposta: três botões sólidos (ACEITAR, PEDIR MAIS, CORRER) com as
  teclas 1, 2, 3 dentro e só um halo dourado claro, aditivo, que respira
  de 20% a 45% em volta (sem moldura), e o VAR acima deles; nada escurece a tela.
  Aviso curto com o nome da manilha jogada (ZAP, COPAS, ESPADILHA, OUROS).
- A ARTE DO TIME NAS PLACAS (telas_partida.c, arte_do_time; 29/11/2026),
  regra das duas placas abaixo: a arte (ui/time_azul.png,
  time_vermelho.png) entra NÍTIDA, a 85%, cobrindo a placa inteira; a
  dupla fica numa ponta (azul à esquerda, vermelho à direita), com o rosto
  inteiro, ocupando no máximo 44% da largura, e a parte LISA da arte (só a
  cor do time) é esticada no resto (colunas vizinhas da mesma imagem: sem
  emenda). O TEXTO vai só na parte lisa, nunca sobre a dupla: fonte de
  título em creme, SEM contorno, só uma sombra macia e curta (2 px, 35%);
  a leitura vem de um degradê escuro do tom do time sob o texto (um só,
  nascendo junto da dupla). Sem time: a lousa.
- FIM DA RODADA (telas_resultado_rodada): na LATERAL ESQUERDA
  (TELAS_RESULTADO_RODADA, 560 x 190, embaixo à esquerda), fora do centro
  da mesa (nunca cobre o monte, a vira nem as jogadas; a conferência de
  sobreposição a testa com os leques, os crachás, o HUD e a mão; ela pode
  cobrir um objeto): moldura fina com o fundo no tom do time e a arte,
  "RODADA" pequeno em dourado claro (TEMA_COR_ROTULO_PLACA) e o nome
  grande embaixo, na parte lisa. Entra DESLIZANDO da esquerda (freando) e
  sai sozinha deslizando de volta, no fim da apuração (telas_placa_alfa,
  ANIMA_PLACA_*). Empate: a lousa com "EMPATE".
- PONTO DA MÃO (estado FIM_MAO, telas_fim_mao; 29/11/2026): um momento
  próprio, no padrão do MURAL. O jogo atrás BORRA e escurece (main_gui.c,
  alfa_do_borrao), com o PLACAR nítido por cima; no centro, o painel
  grande (TELAS_PONTO_PAINEL, 1100 x 520) no quadro de bar com a arte do
  time nítida na lousa e, na parte lisa: "PONTO PARA" pequeno em dourado
  claro, o nome do time grande e o "+N" bem grande em dourado num
  MEDALHÃO (disco escuro do tom do time com aro dourado); embaixo, a
  dica ESPAÇO com o ícone do clique. Empate: o mesmo painel em lousa com
  "MÃO EMPATADA". Tempos ANIMA_FIM_MAO_*: entra em 0,25 s (crescendo de
  94%); o "+N" estala no medalhão em 0,25 s (o ponto.wav toca); em 1,3 s
  uma cópia dele voa (0,5 s, em arco) até os pontos do time no placar
  (hud_ponto_dos_pontos), que só então SOMAM e PULSAM (0,4 s,
  HudDados.pontosPulso); a dica acende em 0,6 s. NÃO TRAVA: segue sozinho
  2,6 s depois de aparecer (depois de uma corrida, só quando a mão
  baixou); ESPAÇO ou clique adiantam, depois da trava (se antes da
  chegada, os pontos somam e pulsam no começo do estado seguinte). A
  SAÍDA (0,25 s, no começo do recolher ou do fim de partida) fecha o
  painel e desfaz o borrão a partir de como estava. Os BOTÕES DA MESA
  (PEDIR TRUCO, VAR) somem no ponto da mão e no fim de partida
  (HudDados.semBotoes; nem desenham nem aceitam clique): nunca aparecem
  junto com os do fim (REVANCHE, MENU PRINCIPAL...). A conferência mede o
  painel no centro da tela, o texto, o medalhão e a dica dentro da parte
  lisa (14 W, nos dois times e no empate) e o maior passo por quadro.
- Nomes que mudaram (HISTÓRICO -> MURAL etc.): tabela em
  gui/LEIAME.md, "O que mudou de nome".
- SOM (29/11/2026): arquivos opcionais em assets/sons/ (ogg, ou wav),
  PREPARADOS por gui/ferramentas/sons.py dos originais (fora do
  repositório, ../truco_sons_originais/): sem silêncio, nivelados (cartas,
  clique e música no mesmo nível, gritos acima). QUANDO cada um toca sai
  de gui/sons_partida.c (sem raylib, gui/testes/teste_sons.c), carta por
  carta pelo inventário e pelos tempos do anima.h, nunca atraso fixo;
  gui/som.c só toca. Volumes em tema.h (TEMA_SOM_*): música 0,22, cartas
  e clique 0,20 (nunca cobrem a música), carta sob o mouse 0,12, vira
  0,18, ponto 0,45, gritos 0,55, vitória 0,50, música do fim 0,22. Momentos:
  clique em todo botão; carta_desliza (3 variações) em cada carta que
  começa a andar (o recolhimento toca o recolher, uma vez); carta_pousa
  (2 alternadas, tom ±4%) no pouso da jogada e, mais baixo, quando a vira
  encosta no monte; carta_sobe quando a mão sobe (só com cartas);
  carta_mouse ao entrar numa carta da mão parada no alto (uma vez por
  carta, 0,08 s no mínimo, ANIMA_SOM_MOUSE_INTERVALO); embaralhar no
  embaralhar; ponto quando o "+N" aparece na placa do fim da mão
  (ANIMA_FIM_MAO_MAIS0; no empate, nada); truco/seis/doze
  quando o letreiro aparece; vitória ao entrar no fim. MÚSICA em laço do
  menu ao fim, entra em 2 s e cai à metade sob os gritos e a vitória. A
  MÚSICA DO FIM DE PARTIDA (mural.ogg; o MURAL do menu não toca música):
  começa quando o som da vitória termina (sons_partida_musica_fim,
  som_tocando), entrando em 0,5 s, com a de fundo a 35%, e toca com a
  tela de fim aberta (abas ESTATÍSTICAS e MURAL); ao sair da tela de fim,
  ou nos últimos 1,5 s do arquivo, as duas cruzam de volta em 1,5 s. M cala tudo (volume geral). Sem os
  arquivos, silêncio sem erro. Nada muda regra.
- FIM (tela_fim.c): o bar escurecido andando de lado; as laterais só com
  o fundo (os bonecos de pé saíram em 28/11/2026); no topo, a FRASE DE
  VITÓRIA em duas linhas centradas, as duas com contorno escuro e sombra
  macia (ui_titulo_contornado): o NOME DO TIME, grande (116 px), na cor
  dele, caindo no lugar, e "VENCEU O JOGO", creme, 58 px; nome largo
  encolhe até a largura do quadro (14 W: 106,6 px). A mancha que escurece
  a parede é desenhada ANTES do título (ela passa ~70 px do quadro e
  apagava a linha 2). No meio o quadro (centrado, x 330 a 1590, como os
  botões) e, no alto dele, o PLACAR FINAL na linguagem do placar da mesa:
  uma faixa só (84 px, na largura das linhas de estatística, moldura fina
  com o fio dourado e sombra macia), metade azul e metade vermelha; em
  cada uma o nome do time em creme na ponta de fora e os pontos em creme
  num encaixe mais escuro colado ao centro; no meio um "X" dourado. O
  VENCEDOR no tom vivo do time (o do MURAL), pontos de 60 px; o perdedor
  num tom próprio, menos vivo mas ainda azul ou vermelho
  (TEMA_PLACAR_*_PERDEU), pontos de 46 px. O nome encolhe na sua metade
  (14 W: ~32 px; a leitura confere a tela com 14 W nos dois times). As abas
  28 px abaixo da faixa (sem encostar), e as linhas 22 px abaixo delas. As abas (o TAB troca) ESTATÍSTICAS (frente
  a frente, do histórico: mãos ganhas, trucos pedidos, quantas vezes
  correram, maior mão; sem truco, só duas linhas e a nota) e MURAL (a
  tabela dos fregueses, a mesma do menu: tabela_fregueses.c, que abre já
  rolada até os jogadores da partida), as linhas com folga igual na
  altura; entrada em sequência com os números contando (ANIMA_FIM_*);
  REVANCHE com a dica ENTER.
- MURAL (tela_mural.c + tabela_fregueses.c): botão azul MURAL, sem tecla de
  atalho, ao lado do SAIR; a janela no quadro de bar entra curta
  (ANIMA_MURAL_ENTRADA) sobre o menu BORRADO (borrao.c) e escurecido;
  título "MURAL DO BAR", sem subtítulo; a tabela (o círculo com as duas
  iniciais em TODAS as linhas, sem retrato; cada linha na cor do ÚLTIMO time
  em que aquele freguês jogou, gravado em times_gui.txt; sem registro, a
  linha neutra; com o jogo recém-aberto, o tom normal do time; depois de
  uma partida, os quatro dela VIVOS (cor saturada, contorno claro, creme
  cheio) e os outros com time APAGADOS (escuros, TEMA_COR_TEXTO_2), e a
  lista rola até eles se estiverem fora; TEMA_MURAL_* em tema.h, a leitura
  mede os três tons nos dois times; nome,
  PARTIDAS, MÃOS GANHAS, TRUCOS PEDIDOS, CORREU; cabeçalho fixo, zebra,
  rolagem de linha inteira com roda, setas e PgUp/PgDn), crescente de
  mãos ganhas; vazia: "Nenhum freguês ainda. Jogue a primeira partida.".
  Fecha com ESC, FECHAR ou clique fora; o clique que fecha fica preso.
- VAR (tela_var.c): o histórico rodada por rodada com as funções de
  navegação de src/historico.h; abre na rodada mais recente, pelo botão VAR
  (na vez e na resposta) e pelo fim; a partida para enquanto está aberto.
  Cabeçalho em três blocos (o selo VAR, "MÃO N · RODADA N" grande, a vira
  com a plaquinha e a ficha VALE N igual à do placar) e uma linha fina; as 4 cartas com
  retrato e nome em cima, a vencedora com moldura e VENCEU, o resultado, a
  negociação como linha do tempo de fichas (até 8 numa linha), setas
  grandes nas laterais, pontinhos da posição e FECHAR.

## Gabarito da arte
- make -C gui gabarito (gui/ferramentas/gabarito.c) gera assets/gabarito/
  com a mesma geometria do jogo: tampo_molde.png (tampo visto de cima, com
  zona, leques, objetos e áreas livres), ambiente_molde.png (o que do
  ambiente fica visível, igual nos 4 assentos), mesa_assentoN.png e
  mesa_assentoN_cartas.png (perspectiva de cada assento, sem HUD) e
  objeto_*.png (cada objeto a 29° de elevação, 1024 px de altura, fundo
  transparente), e em telas/ cada tela limpa (tela_*.png) e o molde
  (molde_*.png: a área e o tamanho de cada imagem, numerados, com legenda).
  Explicação e a LISTA FINAL de imagens e sons em assets/gabarito/LEIAME.md;
  as regras da arte em assets/LEIAME.md. Mudou câmera, slot, objeto ou o
  lugar de uma imagem: gerar de novo.

## Testes
- Todo teste que valer a pena manter fica em gui/testes/, nunca só no
  scratchpad (que já foi apagado uma vez). O scratchpad serve só para
  capturas de tela e experimentos descartáveis.
- make -C gui teste compila sem raylib e roda o teste de 200 partidas
  (gui/testes/teste_partida.c); sai com código 1 se algo falhar. O que
  cada teste e cada conferência garante: gui/LEIAME.md.

## Conferência visual
- Ferramentas versionadas em gui/ferramentas/ (LEIAME.md): geometria_mesa.py
  (a câmera em Python, para buscar posições antes de mexer no C) e
  captura_mesa.c/.sh (roteiro de capturas que recorta o Retina e o
  letterbox). As imagens vão para o scratchpad.
- Para conferir a tela, use só TakeScreenshot de dentro de um programa do
  jogo, com os arquivos no scratchpad. NUNCA use screencapture, osascript ou
  qualquer captura do sistema.
- No Retina, o TakeScreenshot da raylib 6.2 salva a imagem com o dobro do
  tamanho e o conteúdo real no quadrante inferior esquerdo: recorte esse
  quadrante antes de olhar.

## Decisões de jogabilidade
- Valor da mão: a sequência vem do aposta.c (hoje 1, 3, 6, 12; sem o 9). O
  HUD só exibe aposta.valor e não assume valores fixos. Regra a confirmar
  com o time; não alterar src/ por conta disso.
- Pontuação: pelo módulo dos colegas (src/pontuacao.h): o encerrar_mao
  soma com pontuacao_somar_mao e o fim da partida vem de
  pontuacao_partida_terminou e pontuacao_dupla_vencedora (1/2, convertida
  para a dupla interna 0/1). A cópia do somarPontos saiu (01/12/2026).
- Truco no modo passa a vez: só quem está na vez pode pedir, antes de jogar
  a carta. Quem responde é o próximo jogador da dupla adversária na ordem de
  jogo: aparece a tela de passa a vez para ele, que escolhe aceitar, correr ou
  aumentar; depois o computador volta para quem pediu.
  - Quem responde é SEMPRE o próximo na ordem de jogo depois de quem fez o
    ÚLTIMO pedido: (assento + 1) % 4. Ex.: Seu Bigode (0) pede truco, Dona
    Marlene (1) pede seis, quem responde ao seis é Tonhão (2). Depois do
    aceite final, a vez volta para quem estava jogando (main.c 386-404).
    O main.c deixa a dupla escolher quem fala (235-246); aqui a regra é fixa.
  - O botão de pedir pergunta ao módulo (mao_pedir numa cópia da Mao), sem
    repetir as regras do aposta.c. Rótulos: 3 TRUCO, 6 SEIS, 12 DOZE (o enunciado não tem nove);
    fora da tabela, "PEDIR <valor>".
  - Telas do truco: anúncio (2,45 a 3,25 s em fases, ninguém vê mão), cobertura da resposta
    e resposta (só quem responde vê a própria mão; só os botões respondem,
    clique solto e ESPAÇO não). ACEITAR, PEDIR <próximo> e CORRER ficam na
    coluna da direita (x 1580), abaixo do leque da direita. A conferência
    de sobreposição checa os botões e os leques.
  - "VALE 1 → 3?" no HUD enquanto o pedido está pendente. A seta U+2192 não
    existe nas fontes de título e de texto (conferir_fontes.py): vem da
    fonte de naipes, e o trecho é desenhado em três pedaços.
  - Eventos da partida (ultimoEvento + contadorEventos, que nunca volta a
    zero) para animações e sons. O histórico (VAR) é preenchido pelas
    funções de src/historico.h como o main.c faz, e conferido no teste.

## Provisórios e o que espera os colegas
- O atalho --placar só existe no build de teste (-DMODO_TESTE):
  make -C gui run-teste ARGS='--placar 11 11'. O jogo de entrega
  (make -C gui, run) não tem o código.
- CÓDIGO FINAL DOS COLEGAS (01/12/2026): src/, test/ e docs/ vieram do zip
  "truco versão final - integrado" por cima da origin/develop, sem
  nenhuma alteração (commit de merge ff55705). A interface compila TODOS
  os módulos de src/ menos o main.c (wildcard no gui/Makefile).
- CADERNETA: gui/caderneta_gui.c (sem raylib) chama só as
  funções públicas de src/caderneta.h e arvore_avl.h, nos pontos do main.c
  final: nomes no partida_iniciar (configurarMesa), a mão no
  encerrar_mao depois de somar e antes de passar o número (main.c
  618-619); na mão que fecha a partida, a partida jogada entra na MESMA
  gravação (main.c 582, como o terminal; não há mais gravação separada no
  fim). O MURAL tem a ordem do ranking_exibir_mural (src/ranking.c):
  crescente de mãos ganhas, empate alfabético; o ranking só imprime, por
  isso a lista é montada na interface (cadgui_mural). O arquivo é
  caderneta.txt AO LADO do executável (aberto depois das conferências,
  que nunca gravam nele); estragado, o jogo segue sem gravar. Menu: só o
  aviso "nome não entra na caderneta" (nome com |), na linha do rótulo;
  quem é freguês aparece no MURAL. O TIME de cada freguês (a caderneta
  não guarda e src/ não muda): gui/times_gui.c (sem raylib) grava
  times_gui.txt AO LADO do executável, junto com a caderneta, no fim de
  cada partida ("0|Nome" ou "1|Nome", vale o último time; arquivo
  temporário e troca); ausente ou estragado, o MURAL fica neutro; fechado
  (conferências e testes), não grava. Também guarda, só na memória da
  sessão, os quatro da última partida (o destaque do MURAL). Nenhum desses
  arquivos vai para o git (.gitignore) nem para o pacote (o Makefile
  confere). TEMPORARIOS em
  caderneta_gui.c: a cópia do registrarEstatisticasMao (main.c 547-589,
  com a contagem de partidas) e a do nome_valido (caderneta.c 35-44), até
  as funções públicas. Estatísticas do fim (src/estatisticas.c) e ranking
  só imprimem no terminal: a tela do fim e o MURAL continuam calculados na
  interface (gui/estatisticas.c, cadgui_mural). Teste próprio:
  gui/testes/teste_caderneta.c (arquivo só dele em output/).
- SALVAMENTO A PROVA DE FALHA (src/salvamento.h, dos colegas): a
  interface SÓ GRAVA, nos mesmos momentos do terminal: a mesa inicial
  (partida_iniciar, main.c 693), o fim de cada mão (encerrar_mao, main.c
  626) e, na última, a partida "encerrada" (finalizarPartidaHistorico e
  salvarPartida de novo, main.c 717-719). O arquivo é o partida.sav AO
  LADO do executável (partida_arquivo_salvamento, ligado no main_gui
  depois das conferências; NULL nos testes e conferências, que não
  gravam). Continuar uma partida salva é pelo terminal (rodado na pasta do
  executável): nenhuma tela ou botão de continuar na interface. O teste da
  caderneta confere que o carregarPartida aceita cada gravação.
- caderneta.txt e partida.sav da RAIZ do repositório foram versionados
  pelos colegas: não apagar nem alterar; a interface e o pacote nunca os
  usam (grava ao lado do executável, em output/ ou jogo/).
- Os -D_commit=fsync -D_fileno=fileno saíram do gui/Makefile e do
  captura_mesa.sh: o caderneta.c final já usa fsync/fileno fora do
  Windows. make terminal compila no Mac e no Windows.
- Esperam arte: a lista final em
  assets/gabarito/LEIAME.md (os substitutos em código ficam até lá).
- Windows: make -C gui windows compila do Mac (mingw-w64 do Homebrew e a
  raylib 6.2 win64_mingw-w64 em terceiros/, ignorada pelo git), sem avisos;
  make -C gui pacote monta output/TrucoNoBarDoPato (jogo/, assets/,
  Jogar.bat, LEIAME.txt) e o .zip. Nunca rodou num Windows de verdade:
  janela, Retina/DPI, F11, fontes, sons (OGG) e o terminal ainda a conferir lá.
