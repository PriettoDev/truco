#ifndef TEMA_H
#define TEMA_H

/*
 * tema.h - o estilo do jogo num lugar so: cores, tamanhos e o nome de cada
 * imagem. Trocar o visual (outra madeira, outras cores de dupla, outra arte)
 * e mexer aqui, sem cacar numeros dentro das funcoes.
 *
 * Toda imagem listada aqui e opcional: sem o arquivo, quem desenha usa um
 * substituto procedural (feito em codigo). O tamanho em pixels de cada uma
 * esta ao lado do nome e em assets/LEIAME.md.
 */
#include "raylib.h"

/* ---------------------------------------------------------------- duplas */

/* TIME AZUL = assentos 0 e 2 (dupla interna 0); TIME VERMELHO = assentos
   1 e 3 (dupla interna 1). Menu, abertura, placar, retratos e aneis usam
   estas cores. */
#define TEMA_COR_DUPLA_A ((Color){  64, 150, 214, 255 })   /* azul */
#define TEMA_COR_DUPLA_B ((Color){ 214,  64,  58, 255 })   /* vermelho (time vermelho) */

/* ---------------------------------------------------------------- textos */

#define TEMA_COR_TEXTO    ((Color){ 245, 236, 214, 255 })
/* REGRA DE LEITURA (conferida em leitura.c): nenhum texto abaixo de
   TEMA_TEXTO_MIN px na tela de 1920x1080, e todo texto com contraste de
   pelo menos TEMA_CONTRASTE_MIN contra o que esta atras dele. O texto
   secundario e este creme, opaco: nunca o texto principal desbotado (cinza
   sobre escuro some no projetor). */
#define TEMA_COR_TEXTO_2  ((Color){ 226, 210, 178, 255 })
#ifndef TEMA_TEXTO_MIN   /* -DTEMA_TEXTO_MIN=30 mostra a conferencia acusando */
#define TEMA_TEXTO_MIN     26.0f
#endif
#define TEMA_CONTRASTE_MIN 4.5f
/* Os times escritos sobre fundo escuro (lousa, paineis): o tom claro de
   cada cor, que passa no contraste; a cor cheia fica para faixas, aneis e
   bolinhas. */
#define TEMA_COR_TEXTO_A  ((Color){ 110, 182, 240, 255 })
#define TEMA_COR_TEXTO_B  ((Color){ 255, 136, 124, 255 })
#define TEMA_COR_MOLDURA  ((Color){ 214, 170,  80, 255 })   /* dourado */
/* O contorno dos titulos soltos sobre a arte (ui_titulo_contornado): quase
   preto, puxado para o marrom do bar, para nao parecer recortado. */
#define TEMA_COR_CONTORNO ((Color){  28,  16,  10, 255 })
#define TEMA_TITULO_CONTORNO 6.0f
#define TEMA_COR_PAINEL   ((Color){  18,  14,  12, 225 })

/* --------------------------------------------------- sombras e brilhos */

/* SOMBRA MACIA das pecas de interface (ui_sombra, ui.c): so para baixo
   (a luz vem de cima, nada para o lado), espalhando e esmaecendo ate zero.
   Tres pesos: a tecla e a mais leve (e pequena e fica dentro de botoes e
   paineis), as pecas medias (botoes, campos, crachas, fichas, abas,
   plaquinhas e os paineis do topo) e os paineis grandes, que descolam
   mais do fundo. As sombras de contato das cartas e dos objetos da mesa
   sao outra coisa e ficam no cartas_mesa.c e no objetos_mesa.c. */
#define TEMA_SOMBRA_TECLA_DY       4.0f
#define TEMA_SOMBRA_TECLA_ESPALHA 10.0f
#define TEMA_SOMBRA_TECLA_OPAC     0.25f
#define TEMA_SOMBRA_PECA_DY        5.0f
#define TEMA_SOMBRA_PECA_ESPALHA  12.0f
#define TEMA_SOMBRA_PECA_OPAC      0.30f
#define TEMA_SOMBRA_PAINEL_DY      6.0f
#define TEMA_SOMBRA_PAINEL_ESPALHA 14.0f
/* Os PAINEIS SOBRE CENARIO (o bar pintado atras: colunas do menu, quadro
   do fim, janela do MURAL e o VAR) precisam descolar de uma parede cheia
   de detalhe: sombra maior e mais forte, so neles, e uma mancha macia que
   escurece o cenario atras (sem borda visivel). */
#define TEMA_SOMBRA_CENARIO_DY      10.0f
#define TEMA_SOMBRA_CENARIO_ESPALHA 28.0f
#define TEMA_SOMBRA_CENARIO_OPAC     0.55f
#define TEMA_CENARIO_MANCHA_OPAC     0.30f   /* o quanto o cenario escurece atras dos quadros */
#define TEMA_CENARIO_MANCHA_ESPALHA 140.0f   /* a largura do degrade da mancha */
#define TEMA_CENARIO_CONTRASTE_MIN   3.0f    /* borda do painel x fundo ao lado (leitura.c) */
#define TEMA_SOMBRA_PAINEL_OPAC    0.35f
#define TEMA_SOMBRA_PAINEL_ALTURA 300.0f   /* quadro a partir desta altura = painel grande */

/* HALO da resposta ao truco (ui_brilho, mistura aditiva: ilumina a
   madeira em vez de escurecer). Respira entre o minimo e o maximo; no
   PEDIR TRUCO disponivel o mesmo halo, mais fraco. */
#define TEMA_HALO_COR           ((Color){ 255, 214, 130, 255 })   /* dourado claro */
#define TEMA_HALO_ESPALHA       30.0f
#define TEMA_HALO_MIN           0.20f
#define TEMA_HALO_MAX           0.45f
#define TEMA_HALO_PEDIR_MIN     0.08f
#define TEMA_HALO_PEDIR_MAX     0.20f

/* ---------------------------------------------------------- mesa e fundo */

#define TEMA_FUNDO_ESCURO   ((Color){  20,  13,  10, 255 })   /* cantos do boteco */
#define TEMA_FUNDO_LUZ      ((Color){ 110,  66,  34, 255 })   /* chao sob a luz */
#define TEMA_MADEIRA_CENTRO ((Color){ 196, 132,  76, 255 })   /* tampo sob a luz */
#define TEMA_MADEIRA_BORDA  ((Color){ 112,  64,  34, 255 })   /* tampo na beirada */
#define TEMA_MADEIRA_VEIO   ((Color){  80,  44,  22,  60 })   /* veios e emendas */
#define TEMA_MADEIRA_LATERAL ((Color){ 62,  34,  18, 255 })   /* espessura do tampo */
#define TEMA_MADEIRA_FRISO  ((Color){ 232, 176, 110, 110 })   /* luz na quina */

/* ---------------------------------------------------------------- imagens */

/* Caminhos relativos a assets/. Mesma ordem do enum RecursoId (recursos.h). */
#define TEMA_IMG_TAMPO        "fundo/tampo_mesa.png"      /* 2048 x 2048 (ate 4096), vista de cima */
#define TEMA_IMG_AMBIENTE     "fundo/ambiente.png"        /* 1920 x 1080, parado */
/* Opcionais, uma por assento (o 0 usa ambiente.png): sem o arquivo, o
   assento usa ambiente.png. As quatro formam um PANORAMA em volta da mesa
   (fundo_mesa.c): o fundo desliza com o mesmo angulo que gira a mesa. */
#define TEMA_IMG_AMBIENTE_1   "fundo/ambiente_1.png"      /* 1920 x 1080, assento 1 */
#define TEMA_IMG_AMBIENTE_2   "fundo/ambiente_2.png"      /* 1920 x 1080, assento 2 */
#define TEMA_IMG_AMBIENTE_3   "fundo/ambiente_3.png"      /* 1920 x 1080, assento 3 */
/* Na troca, a imagem nova entra por cima da antiga neste trecho do giro
   (fracao do caminho): no meio, quando o borrao ja esta inteiro. */
/* O AMBIENTE e fundo: tratado uma vez no carregamento, como o do menu
   (recurso_textura_tratada): desfoque leve, menos saturado e mais escuro,
   para o bar ficar ATRAS da mesa. */
#ifndef TEMA_AMBIENTE_DESFOQUE
#define TEMA_AMBIENTE_DESFOQUE   0.5f   /* meio pixel: ampliacao 2x (recursos.c); escolha de 28/11/2026 */
#endif
#ifndef TEMA_AMBIENTE_SATURACAO
#define TEMA_AMBIENTE_SATURACAO  0.82f   /* engradados nao competem com a mesa */
#endif
#ifndef TEMA_AMBIENTE_ESCURECE
#define TEMA_AMBIENTE_ESCURECE   0.15f
#endif
/* SOMBRA DA MESA no chao: o ambiente escurece numa faixa macia que
   acompanha a borda do tampo (em pixels da tela, para fora), de FORCA de
   preto junto a mesa ate 0. Desenhada antes do tampo e muito antes de
   cracha e HUD, que nunca escurecem. FORCA 0 desliga. */
#ifndef TEMA_SOMBRA_MESA_LARGURA
#define TEMA_SOMBRA_MESA_LARGURA 70.0f
#endif
#ifndef TEMA_SOMBRA_MESA_FORCA
#define TEMA_SOMBRA_MESA_FORCA   0.35f
#endif
/* SOMBRAS DOS OBJETOS no tampo (objetos_mesa.c), em marrom-escuro quente
   (sombra sobre madeira caramelo nao e preta), as duas com QUEDA SUAVE
   (sem degrau nem anel: 1 - smoothstep do centro ate o raio final). A de
   CONTATO, cheia no centro do pe ate zero a CONTATO_FIM vezes o raio do
   pe; a MACIA, maior e clara, ate MACIA_RAIO vezes o pe, empurrada
   DESLOCA raios para fora (longe da lampada do centro). Escolha de
   28/11/2026: a de contato com borda quase seca, nos objetos de pe
   estreito, parecia um buraco na madeira. FATOR por objeto multiplica as
   duas forcas: copo e garrafa (altos, a sombra aparece inteira) 0,8; o
   prato compensa a mudanca para ficar igual na tela. */
#define TEMA_SOMBRA_OBJ_COR           ((Color){ 46, 26, 12, 255 })
#define TEMA_SOMBRA_OBJ_CONTATO_ALFA  0.40f
#define TEMA_SOMBRA_OBJ_CONTATO_FIM   1.45f
#define TEMA_SOMBRA_OBJ_MACIA_ALFA    0.26f
#define TEMA_SOMBRA_OBJ_MACIA_RAIO    2.30f
#define TEMA_SOMBRA_OBJ_MACIA_DESLOCA 0.35f
#define TEMA_SOMBRA_OBJ_FATOR_COPO        0.80f
#define TEMA_SOMBRA_OBJ_FATOR_PETISQUEIRA 1.00f
#define TEMA_SOMBRA_OBJ_FATOR_GARRAFA     0.80f
#ifndef TEMA_SOMBRA_OBJ_FATOR_PRATO
#define TEMA_SOMBRA_OBJ_FATOR_PRATO       1.70f   /* medido: o mesmo escurecimento de antes em volta do prato */
#endif
/* O AMBIENTE GIRA COM A MESA (escolha de 28/11/2026, no lugar da troca
   por transparencia): um PANORAMA de 4 paredes, uma a cada 90 graus na
   ordem dos assentos; 90 graus de giro deslocam o fundo exatamente uma
   largura de tela, para o mesmo lado em que o fundo da mesa anda. Na
   EMENDA de duas paredes vizinhas, uma faixa de EMENDA px em que uma se
   dissolve na outra (cada uma completada pelo espelho da propria
   beirada: nada esticado, nenhum buraco); parado num assento, a parede
   dele ocupa a tela inteira. Em movimento, um BORRAO horizontal so no
   ambiente (copias deslocadas, ate ARRASTO px) e um ESCURECIMENTO (ate
   GIRO_ESCURECE), os dois pela velocidade do giro (cheios a partir de
   VEL_CHEIA graus/s). Com EMENDA, ARRASTO e GIRO_ESCURECE em 0, um
   deslize limpo. */
#ifndef TEMA_AMBIENTE_EMENDA
#define TEMA_AMBIENTE_EMENDA        240.0f
#endif
#ifndef TEMA_AMBIENTE_ARRASTO
#define TEMA_AMBIENTE_ARRASTO        90.0f
#endif
#ifndef TEMA_AMBIENTE_GIRO_ESCURECE
#define TEMA_AMBIENTE_GIRO_ESCURECE   0.20f
#endif
#define TEMA_AMBIENTE_ARRASTO_COPIAS 7
#define TEMA_AMBIENTE_VEL_CHEIA     140.0f
/* O MURAL na cor do time (times_gui.c guarda o ultimo time de cada nome),
   derivada do azul #2B6A9E e do vermelho #A82C28 dos times. NORMAL quando
   nenhuma partida foi jogada desde que o jogo abriu; depois de uma, os
   quatro dela ficam VIVOS (mais saturado, com um contorno claro do mesmo
   tom e o texto em creme cheio) e os outros com time ficam APAGADOS (mais
   escuros e menos saturados, texto em TEMA_COR_TEXTO_2). Os vivos ficam no
   limite do contraste com o creme (4,5:1, a regra de leitura): o tom ganha
   saturacao mais do que brilho; o que salta aos olhos e o apagado escuro e
   o contorno. Sem time registrado: a linha neutra de antes. */
#define TEMA_MURAL_AZUL             ((Color){ 0x2B, 0x6A, 0x9E, 255 })
#define TEMA_MURAL_VERMELHO         ((Color){ 0xA8, 0x2C, 0x28, 255 })
#define TEMA_MURAL_AZUL_VIVO        ((Color){ 0x1D, 0x68, 0xBA, 255 })
#define TEMA_MURAL_VERMELHO_VIVO    ((Color){ 0xC8, 0x28, 0x1F, 255 })
#define TEMA_MURAL_AZUL_CONTORNO    ((Color){ 0x7D, 0xB8, 0xEE, 255 })
#define TEMA_MURAL_VERMELHO_CONTORNO ((Color){ 0xF0, 0x84, 0x7A, 255 })
#define TEMA_MURAL_AZUL_APAGADO     ((Color){ 0x23, 0x36, 0x46, 255 })
#define TEMA_MURAL_VERMELHO_APAGADO ((Color){ 0x48, 0x26, 0x24, 255 })
/* O PERDEDOR no placar final da tela de fim: um tom proprio, a meio
   caminho entre o apagado do MURAL e a cor normal do time (o apagado
   puro virava quase preto e o time deixava de ser reconhecivel); ainda
   claramente azul ou vermelho, so menos vivo que o vencedor. */
/* O rotulo pequeno em cima do nome nas placas dos times ("RODADA"): um
   dourado claro, que passa 4,5:1 sobre o azul e o vermelho vivos. */
#define TEMA_COR_ROTULO_PLACA       ((Color){ 255, 228, 156, 255 })
#define TEMA_PLACAR_AZUL_PERDEU     ((Color){ 0x27, 0x50, 0x72, 255 })
#define TEMA_PLACAR_VERMELHO_PERDEU ((Color){ 0x78, 0x29, 0x26, 255 })
/* O FUNDO DO RETRATO (atras do busto, dentro do circulo): o MESMO
   gradiente radial discreto em todas as telas, mais claro atras da cabeca
   (o centro um pouco acima do meio) e escuro na borda, para o cabelo da
   Marlene, os cachos do Kiko e a barba do Tonhao nao sumirem num fundo
   quase preto. VINHO (escolha de 28/11/2026, entre vinho, petroleo e
   cafe), pouco saturado. */
#define TEMA_RETRATO_FUNDO_CENTRO ((Color){ 0x6B, 0x32, 0x38, 255 })   /* #6B3238 */
#define TEMA_RETRATO_FUNDO_BORDA  ((Color){ 0x2A, 0x12, 0x16, 255 })   /* #2A1216 */
#define TEMA_RETRATO_LUZ_Y   -0.18f   /* o ponto mais claro, em raios, acima do centro */
#define TEMA_IMG_RETRATO_1    "retratos/p1.png"           /*  512 x 512, fixo por assento (p1 = assento 0) */
#define TEMA_IMG_RETRATO_2    "retratos/p2.png"
#define TEMA_IMG_RETRATO_3    "retratos/p3.png"
#define TEMA_IMG_RETRATO_4    "retratos/p4.png"
#define TEMA_IMG_LOGO         "ui/logo.png"               /* 1500 x 600 (5:2, com o pato) */
#define TEMA_IMG_VERSO        "ui/verso_carta.png"        /*  400 x 600, cantos do raio das faces  */
/* SOM (som.c): volumes de cada grupo (nenhum som pode estourar nem
   assustar; os arquivos ja vem nivelados por gui/ferramentas/sons.py, a
   musica no MESMO nivel das cartas: os numeros comparam direto e a musica
   fica acima, as cartas nunca a cobrem).
   A MUSICA toca em laco do menu ao fim da partida: entra em
   MUSICA_ENTRADA s e, enquanto toca um grito (truco, seis, doze) ou a
   vitoria, cai para MUSICA_ABAIXA do volume, voltando em ~MUSICA_SUAVE s.
   O pouso varia o tom em +-POUSO_TOM. A carta sob o mouse (MOUSE) toca uma
   vez ao entrar na carta (o intervalo minimo esta no anima.h). A
   MUSICA DO FIM DE PARTIDA (o arquivo mural.ogg, por isso o nome MURAL_*)
   entra em MURAL_ENTRADA s quando o som da vitoria acaba, a de fundo
   abaixando para MURAL_FUNDO; ao sair da tela de fim (ou nos ultimos
   MURAL_SAIDA s do arquivo) as duas cruzam de volta em MURAL_SAIDA s. */
#define TEMA_SOM_GERAL           1.00f
#define TEMA_SOM_MUSICA          0.22f
#define TEMA_SOM_CARTAS          0.20f   /* cartas, embaralhar e clique */
#define TEMA_SOM_MOUSE           0.12f   /* a carta da mao sob o mouse */
#define TEMA_SOM_VIRA            0.18f   /* a vira encostando no monte */
#define TEMA_SOM_GRITOS          0.55f
#define TEMA_SOM_PONTO           0.45f   /* o ponto no fim da mao */
#define TEMA_SOM_VITORIA         0.50f
#define TEMA_SOM_MURAL           0.22f   /* a musica do fim de partida, no nivel da de fundo */
#define TEMA_SOM_MUSICA_ENTRADA  2.0f
#define TEMA_SOM_MUSICA_ABAIXA   0.5f
#define TEMA_SOM_MUSICA_SUAVE    0.35f
#define TEMA_SOM_POUSO_TOM       0.04f
#define TEMA_SOM_MURAL_ENTRADA   0.5f
#define TEMA_SOM_MURAL_SAIDA     1.5f
#define TEMA_SOM_MURAL_FUNDO     0.35f
/* OS LETREIROS (gui/ferramentas/letreiros.py): cada arte ja traz o balao
   de estouro atras da palavra, na proporcao dela (o jogo le da textura).
   Na tela (escolha de 28/11/2026): a ARTE INTEIRA assentada com L px de
   largura (TRUCO < SEIS < DOZE), e a batida passa *_BATIDA vez disso. O
   CENTRO DA PALAVRA (CX, CY: fracao da arte, medida da primeira a ultima
   letra; a coroa e os raios do doze deslocam a caixa) cai no CENTRO DA
   MESA na tela (o centro do tampo projetado pela camera, y ~505; nao muda
   com o assento). PARADA (com a respiracao e o balanco da permanencia,
   anima.h) a arte nunca sobe alem de y 184 (os paineis do topo ficam
   livres) e NAO encolhe: o nivel que encostar desce so o minimo
   necessario (telas_partida.c, alvo_do_letreiro). So a BATIDA, por um
   instante, pode passar por cima dos paineis. Com a arte, o estouro em codigo e o
   grito_fundo.png nao sao desenhados. Os arquivos tem a largura do maior
   uso vezes ~1,3 (a janela no Retina tem ~1,8 vez a tela logica). */
#define TEMA_IMG_GRITO_TRUCO  "ui/grito_truco.png"        /* 1440 x 793, transparente */
#define TEMA_IMG_GRITO_SEIS   "ui/grito_seis.png"         /* 1600 x 900 */
#define TEMA_IMG_GRITO_DOZE   "ui/grito_doze.png"         /* 1800 x 1012 */
#define TEMA_GRITO_TRUCO_L   1000.0f
#define TEMA_GRITO_SEIS_L    1120.0f
#define TEMA_GRITO_DOZE_L    1250.0f
#define TEMA_COR_CLARAO_DOZE    ((Color){ 0xFF, 0xE9, 0xB0, 255 })   /* o clarao da batida do doze (forca 45%, NIVEIS) */
#define TEMA_GRITO_TRUCO_BATIDA 1.12f   /* o quanto passa na batida (so ela cobre o topo) */
#define TEMA_GRITO_SEIS_BATIDA  1.10f
#define TEMA_GRITO_DOZE_BATIDA  1.12f
#define TEMA_GRITO_TRUCO_CX     0.498f
#define TEMA_GRITO_TRUCO_CY     0.475f
#define TEMA_GRITO_SEIS_CX      0.503f
#define TEMA_GRITO_SEIS_CY      0.530f
#define TEMA_GRITO_DOZE_CX      0.503f
#define TEMA_GRITO_DOZE_CY      0.550f
#define TEMA_IMG_GRITO_FUNDO  "ui/grito_fundo.png"        /* 1400 x 900, estouro atras da palavra (so sem os letreiros) */
/* Quadro de bar (placar, guia das cartas e paineis das telas): esticado em
   9 fatias, os cantos de TEMA_QUADRO_FATIA px nunca deformam. Moldura de
   madeira na borda, lousa no meio. */
#define TEMA_IMG_QUADRO       "ui/quadro.png"             /*  480 x 480, fatias de 88 */
/* MOLDURA FINA dos tres paineis do topo da partida (gui/ferramentas/
   moldura.py): madeira caramelo, fio dourado e uma tachinha em cada canto,
   miolo transparente. FAIXA e a espessura da madeira na imagem (do lado de
   fora ao buraco) e FATIA o canto das 9 fatias (a tachinha e a curva de
   dentro inteiras; os lados sao so a faixa reta). Na tela a faixa tem a
   espessura da moldura em codigo de hoje (TOPO_BORDA): a area util dos
   paineis nao muda. Sem o arquivo, vale a moldura em codigo. */
#define TEMA_IMG_MOLDURA_FINA "ui/moldura_fina.png"       /*  480 x 480, 9 fatias */
#define TEMA_MOLDURA_FINA_LADO   480
#define TEMA_MOLDURA_FINA_FAIXA   26
#define TEMA_MOLDURA_FINA_FATIA   34
/* O provisorio em codigo (quadro de todas as pecas pequenas e, sem a arte,
   dos paineis grandes): 384 px com fatias de 64. */
#define TEMA_QUADRO_LADO   384
#define TEMA_QUADRO_FATIA   64
/* A ARTE (ui/quadro.png), so nos paineis grandes: a fatia saiu da medida
   da imagem, nao de um numero fixo. Da beirada ate a lousa sao 742 a 811
   px dos 4910 do recorte, mais ~50 px da sombra da moldura na lousa; os
   cantos arredondados e os pregos ficam dentro disso. 88 de 480 (18,3%)
   pega tudo com folga. Na tela a borda tem 44 px (a fatia pela metade) e
   a lousa comeca a ~40 px da beirada. */
#define TEMA_QUADRO_ARTE_LADO   480
#define TEMA_QUADRO_ARTE_FATIA   88
/* ARTE DE CADA TIME (gui/ferramentas/times.py): opaca, 1672 x 941, a dupla
   num lado (azul a esquerda, vermelho a direita) e o resto so a cor do
   time. No PLACAR, cada metade mostra a FAIXA das duas cabecas inteiras
   (y de FAIXA_Y0 a FAIXA_Y1 na arte), presa na ponta de fora, ate onde os
   rostos (olhos, nariz, boca e bigode; o mais baixo e o bigode do Seu
   Bigode, y ~450) ficam ACIMA da faixa do nome na base da metade: ombros
   e peito ficam atras do nome. A mesma faixa nas duas artes: as cabecas
   saem do mesmo tamanho dos dois lados. Na ABERTURA, a arte inteira em
   cada metade do VERSUS. Em x, a dupla ocupa DUPLA_L px a partir da ponta
   de fora. */
#define TEMA_IMG_TIME_AZUL     "ui/time_azul.png"         /* 1672 x 941, opaca */
#define TEMA_TIME_ARTE_L   1672.0f
#define TEMA_TIME_ARTE_A    941.0f
#define TEMA_TIME_FAIXA_Y0   15.0f
#define TEMA_TIME_FAIXA_Y1  700.0f
#define TEMA_TIME_ROSTO_Y   450.0f   /* o ponto mais baixo dos rostos na arte */
#define TEMA_TIME_DUPLA_L   985.0f
/* Menu: o fundo do bar com 10% de folga (2112 x 1188, centralizado) para
   andar devagar sem a borda aparecer, e o mascote. */
#define TEMA_IMG_MENU_FUNDO    "menu/fundo.png"           /* 2112 x 1188 */
#define TEMA_MENU_FUNDO_L      2112
#define TEMA_MENU_FUNDO_A      1188
/* PROFUNDIDADE: o fundo pintado e tratado UMA vez no carregamento (bar.c)
   para ficar atras dos quadros, do logo e dos textos, que seguem nitidos:
   desfoque (o raio do ImageBlurGaussian da raylib, em px da imagem, que
   aparece 1:1 na tela; 0 desliga),
   saturacao (1 = a do arquivo) e escurecimento (0 = nada). O arquivo nao
   muda. Valem para todas as telas com o bar (menu, fim, MURAL, VAR). */
#ifndef TEMA_FUNDO_DESFOQUE
#define TEMA_FUNDO_DESFOQUE    1.5f   /* aceita meio pixel: ver bar.c (escolha de 28/11/2026) */
#endif
#ifndef TEMA_FUNDO_SATURACAO
#define TEMA_FUNDO_SATURACAO   0.85f
#endif
#ifndef TEMA_FUNDO_ESCURECE
#define TEMA_FUNDO_ESCURECE    0.12f
#endif
#define TEMA_IMG_PATO          "ui/pato.png"              /*  512 x 512  */
/* Abertura (tela de VERSUS): fundo e frente com a mesma folga de 10% do
   menu, o VS e um avatar de corpo por assento (fixo, como o retrato). */
#define TEMA_IMG_ABERTURA_FUNDO  "abertura/fundo.png"     /* 2112 x 1188, opaco */
#define TEMA_IMG_ABERTURA_FRENTE "abertura/frente.png"    /* 2112 x 1188, transparente */
#define TEMA_IMG_ABERTURA_VS     "abertura/vs.png"        /* 1024 x 768, transparente (letreiros.py); 480 de altura parado */
#define TEMA_IMG_AVATAR_1        "abertura/avatar_p1.png" /*  512 x 768, transparente */
#define TEMA_IMG_AVATAR_2        "abertura/avatar_p2.png"
#define TEMA_IMG_AVATAR_3        "abertura/avatar_p3.png"
#define TEMA_IMG_AVATAR_4        "abertura/avatar_p4.png"
#define TEMA_ABERTURA_L 2112
#define TEMA_ABERTURA_A 1188
#define TEMA_IMG_TIME_VERMELHO "ui/time_vermelho.png"     /* 1672 x 941, opaca */
/* Objetos da mesa: OPCIONAIS (a versao final e o solido em codigo de
   objetos_mesa.c, que acompanha o giro). Se existirem: vistos a 29 graus
   de elevacao, base na borda de baixo, fundo transparente, 1024 px de
   altura (referencias em assets/gabarito/objeto_*.png). */
#define TEMA_IMG_OBJ_COPO        "objetos/copo.png"         /*  622 x 1024 */
#define TEMA_IMG_OBJ_PETISQUEIRA "objetos/petisqueira.png"  /* 1463 x 1024 */
#define TEMA_IMG_OBJ_GARRAFA     "objetos/garrafa.png"      /*  278 x 1024 */
#define TEMA_IMG_OBJ_LIMAO       "objetos/prato_limao.png"  /* 1782 x 1024 */

#define TEMA_FONTE_TITULO "ui/fonte_titulo.ttf"
#define TEMA_FONTE_TEXTO  "ui/fonte_texto.ttf"
#define TEMA_FONTE_NAIPES "ui/fonte_naipes.ttf"

/* Cor da dupla de um assento (0 a 3). */
static inline Color tema_cor_da_dupla(int assento) {
    return (assento % 2 == 0) ? TEMA_COR_DUPLA_A : TEMA_COR_DUPLA_B;
}

/* O nome do time ou do jogador escrito sobre fundo escuro. */
static inline Color tema_cor_texto_da_dupla(int dupla) {
    return (dupla % 2 == 0) ? TEMA_COR_TEXTO_A : TEMA_COR_TEXTO_B;
}

#endif
