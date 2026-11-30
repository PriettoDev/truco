#ifndef ANIMA_H
#define ANIMA_H

/*
 * anima.h - curvas de animacao, num lugar so. Todas recebem t de 0 a 1
 * (fora disso, prendem nas pontas) e devolvem a fracao do caminho. O tempo
 * e sempre o real (segundos somados no laco ou tempoNoEstado da partida):
 * nada depende de quadros por segundo.
 */
#include <math.h>

/* ------------------------------------------------------------------
 * TEMPOS (segundos), todos aqui para calibrar sem cacar numero no codigo.
 * A partida (partida_gui.h) usa os de ritmo; a tela, os outros. Nada aqui
 * muda regra.
 * ------------------------------------------------------------------ */

/* Carta jogada: um objeto so, da mao ate a mesa (cartas_mesa_voo_*). */
#define ANIMA_VOO_CARTA          0.50f   /* duracao do voo (estado CARTA_VOANDO) */
#define ANIMA_VOO_DEITA_INICIO   0.30f   /* fracao do caminho em que comeca a deitar */
#define ANIMA_VOO_ARCO           0.035f  /* altura do arco (mundo) */
#define ANIMA_POUSO              1.0f    /* mesa a mostra depois que a carta parou */

/* Abertura "time contra time" (jogo.c), pulavel com um clique. */
#define ANIMA_ABERTURA           3.6f    /* a tela de VERSUS inteira (tela_abertura.c), pulavel */
/* Os tempos dentro dela, em segundos desde o comeco: */
#define ANIMA_ABERTURA_LADOS     0.45f   /* as duas metades (azul e vermelha) entram pelos lados */
#define ANIMA_ABERTURA_AVATAR0   0.15f   /* o primeiro avatar comeca a entrar */
#define ANIMA_ABERTURA_AVATAR    0.55f   /* cada avatar entra de fora da tela */
#define ANIMA_ABERTURA_AVATAR_ATRASO 0.12f   /* entre um avatar e o seguinte do mesmo time */
#define ANIMA_ABERTURA_VS        0.85f   /* o VS comeca a cair (grande, em cima da tela) */
#define ANIMA_ABERTURA_VS_QUEDA  0.25f   /* ... e bate em VS + QUEDA */
#define ANIMA_ABERTURA_TREMOR    0.40f   /* tremor depois da batida */
#define ANIMA_ABERTURA_TREMOR_PX 22.0f
#define ANIMA_ABERTURA_CLARAO    0.30f   /* clarao branco na batida */
#define ANIMA_ABERTURA_NOMES     1.20f   /* nomes entram depois da batida */
#define ANIMA_ABERTURA_NOMES_DUR 0.35f
#define ANIMA_ABERTURA_CORTE     0.25f   /* escurece no fim e corta para a distribuicao */
#define ANIMA_ABERTURA_PARALAXE  9.0f    /* periodo da deriva lenta das camadas */
/* Depois de entrar, cada avatar respira: escala vertical de ~2% e um
   balanco leve, cada um num ritmo (periodo base + passo por avatar). */
#define ANIMA_ABERTURA_RESPIRA       1.9f
#define ANIMA_ABERTURA_RESPIRA_PASSO 0.23f
#define ANIMA_ABERTURA_RESPIRA_ESCALA 0.02f
#define ANIMA_ABERTURA_ARTE_RESPIRA   0.010f   /* com as artes dos times: a arte inteira, 1% */
#define ANIMA_ABERTURA_BALANCO_GRAUS 1.2f

/* Anuncio do pedido de truco (telas_partida.c), EM FASES (o estado
   PARTIDA_ANUNCIO_PEDIDO dura a soma delas; partida_gui.c):
   ENTRADA  a palavra nasce pequena no cracha de quem pediu (ou na mao) e
            voa crescendo ate o centro;
   BATIDA   passa do tamanho e assenta, com o tremor curto da tela (o
            som do grito dispara aqui; so nesta fase o letreiro pode passar
            por cima dos paineis do topo);
   FICA     o letreiro respira (escala +-RESPIRA, balanco de BALANCO graus)
            com os efeitos do nivel; tempo por nivel. Clique ou ESPACO aqui
            pula direto para a SAIDA (partida_pular_animacao);
   SAIDA    encolhe e some em direcao ao VALE do placar;
   VALE     o VALE da um pulso quando o letreiro chega (o valor novo
            assenta); so depois vem a cobertura de quem responde.
   A escalada (tamanho, tremor, halo, particulas, cartas voando, onda de
   choque, confete, clarao) fica na tabela NIVEIS de telas_partida.c. */
#define ANIMA_GRITO_ENTRADA      0.30f
#define ANIMA_GRITO_BATIDA       0.20f
#define ANIMA_GRITO_FICA_TRUCO   1.40f
#define ANIMA_GRITO_FICA_SEIS    1.70f
#define ANIMA_GRITO_FICA_DOZE    2.20f
#define ANIMA_GRITO_SAIDA        0.25f
#define ANIMA_GRITO_VALE         0.30f   /* o pulso do VALE */
#define ANIMA_GRITO_RESPIRA      0.02f   /* +-2% de escala na permanencia */
#define ANIMA_GRITO_RESPIRA_T    1.60f   /* periodo da respiracao */
#define ANIMA_GRITO_BALANCO      1.0f    /* graus */
#define ANIMA_GRITO_BALANCO_T    2.30f   /* periodo do balanco */
#define ANIMA_GRITO_BRILHO       0.70f   /* o brilho varre a palavra uma vez, no comeco da permanencia */
#define ANIMA_GRITO_BRILHO0      0.10f
#define ANIMA_GRITO_HALO_T       1.80f   /* o halo atras do letreiro pulsa devagar */
#define ANIMA_GRITO_ONDA         0.45f   /* a onda de choque da batida abre e some */
#define ANIMA_PEDIDO_TAM_INICIO  0.22f   /* a palavra nasce com 22% do tamanho */
#define ANIMA_PEDIDO_PISCA       0.24f   /* periodo do cracha de quem pediu piscando */
#define ANIMA_PEDIDO_GIRO        0.35f   /* giro do estouro, em radianos por segundo (devagar) */
#define ANIMA_PEDIDO_PULSO       0.50f   /* periodo do estouro pulsando atras da palavra */

/* A permanencia do nivel (3 = truco, 6 = seis, 12 = doze) e o instante,
   desde o comeco do anuncio, em que a saida comeca sem pulo. */
static inline float anima_grito_fica(int valor) {
    return valor >= 12 ? ANIMA_GRITO_FICA_DOZE : (valor >= 6 ? ANIMA_GRITO_FICA_SEIS : ANIMA_GRITO_FICA_TRUCO);
}
static inline float anima_grito_saida_natural(int valor) {
    return ANIMA_GRITO_ENTRADA + ANIMA_GRITO_BATIDA + anima_grito_fica(valor);
}

/* Troca de jogador: o borrao entra e sai (main_gui.c). */
#define ANIMA_BORRAR             0.30f
#define ANIMA_DESBORRAR          0.25f

/* Mao de quem joga: as mesmas cartas do leque deitado, que levantam ate a
   mao (em pe, de frente para a camera) e baixam de volta ao leque. */
/* LEVANTAR em dois tempos. O leque de quem ve fica quase todo abaixo da
   tela e projeta o dobro da carta da mao: primeiro as cartas ARRASTAM
   deitadas (todas juntas) ate uma fileira a vista no pe da tela, uma
   embaixo do lugar dela na mao, ja do tamanho dela; depois cada uma VIRA
   pelo eixo horizontal e sobe ate a mao, sem nunca passar do tamanho
   final (o que confundia: a carta vinha para a camera e crescia). */
#define ANIMA_MAO_ARRASTA        0.35f   /* do leque ate a fileira */
#define ANIMA_MAO_VIRA           0.40f   /* cada carta, da fileira ate a mao */
#define ANIMA_MAO_ATRASO_VIRA    0.12f   /* entre uma carta e a seguinte, ao virar */
#define ANIMA_MAO_BAIXA          0.50f   /* cada carta, da mao ate o leque */
#define ANIMA_MAO_ATRASO         0.10f   /* entre uma carta e a seguinte, ao baixar */
#define ANIMA_MAO_ESPERA_BAIXAR  0.15f   /* depois do pouso, antes de baixar */
/* O levantar so comeca quando o borrao sumiu de todo, e mais uma pausa. */
#define ANIMA_MAO_PAUSA_LEVANTAR 0.10f
#define ANIMA_MAO_INICIO_LEVANTAR (ANIMA_DESBORRAR + ANIMA_MAO_PAUSA_LEVANTAR)
/* Forma do movimento (fracoes do tempo de cada carta): */
#define ANIMA_MAO_ASSENTA        0.03f   /* virar: chega passando 3% do ponto e volta */
#define ANIMA_MAO_ABRE           0.40f   /* baixar: as cartas se fecham nos primeiros 40% */
#define ANIMA_MAO_INCLINA_GRAUS  3.0f    /* baixar: inclinacao lateral sorteada (zera nas pontas) */
#define ANIMA_MAO_DESLIZA        0.20f   /* baixar: fracao final deslizando no tampo */

/* Distribuicao da mao nova (estado DISTRIBUINDO, distribuicao.c): uma
   carta de cada vez, como alguem dando as cartas. */
#define ANIMA_DIST_PRIMEIRA       0.05f   /* a primeira carta sai */
#define ANIMA_DIST_INTERVALO      0.22f   /* entre uma carta e a seguinte */
#define ANIMA_DIST_INTERVALO_VARIA 0.03f  /* +- sorteado por carta */
#define ANIMA_DIST_VOO            0.45f   /* voo de cada carta */
#define ANIMA_DIST_NO_AR          2       /* no maximo tantas cartas no ar */
#define ANIMA_DIST_ESCORREGA      0.22f   /* fracao final do voo deslizando no tampo */
#define ANIMA_DIST_PAUSA          0.30f   /* depois da ultima carta, antes da vira */
#define ANIMA_DIST_VIRA           0.90f   /* vira: levanta, mostra a face, pousa */
/* A ultima carta pousa ate 3,05 s (a sequencia sai de ANIMA_DIST_PRIMEIRA,
   do intervalo e do limite de cartas no ar); a vira comeca depois da
   pausa e o estado acaba logo depois dela pousar. */
#define ANIMA_DIST_ULTIMA_POUSA   3.05f
#define ANIMA_DIST_VIRA_INICIO    (ANIMA_DIST_ULTIMA_POUSA + ANIMA_DIST_PAUSA)
#define ANIMA_DIST_VIRA_POUSA     (ANIMA_DIST_VIRA_INICIO + ANIMA_DIST_VIRA)
#define ANIMA_DISTRIBUICAO        (ANIMA_DIST_VIRA_POUSA + 0.05f)   /* 4,30 s */
/* Fim de uma rodada quando a mao continua (inventario.c): a vencedora
   fica em destaque e depois as quatro viram de costas e deslizam para
   dentro do monte, por baixo da vira, uma depois da outra a partir da
   vencedora. Comeca na apuracao e pode seguir por baixo da cobertura. */
#define ANIMA_FIM_RODADA_DESTAQUE  0.90f
#define ANIMA_FIM_RODADA_INTERVALO 0.12f
#define ANIMA_FIM_RODADA_VOO       0.35f
#define ANIMA_FIM_RODADA_ARCO      0.015f  /* o pouco que levanta para virar (mundo) */
/* Voltando ao monte (fim da rodada e recolher), a carta desliza quase
   encostada no tampo e vira de costas com uma virada BAIXA: a largura
   estreita e troca de lado, e a carta inclina no maximo esta fracao de uma
   virada de verdade (~6 graus: mais que isso, de lado ela passaria de
   1,15 vez o tamanho deitada). A conferencia
   garante: o centro nunca acima de ANIMA_VOLTA_ALTURA_MAX_CM e a carta na
   tela nunca maior que ANIMA_VOLTA_TAMANHO_MAX vezes ela deitada ali. */
#define ANIMA_VIRADA_BAIXA         0.10f
#define ANIMA_RECOLHER_VIRA_ARCO   0.015f  /* a vira voltando ao monte (mundo) */
#define ANIMA_VOLTA_ALTURA_MAX_CM  4.0f
#define ANIMA_VOLTA_TAMANHO_MAX    1.15f
#define ANIMA_FIM_RODADA (ANIMA_FIM_RODADA_DESTAQUE + 3 * ANIMA_FIM_RODADA_INTERVALO + ANIMA_FIM_RODADA_VOO)

/* Fim da mao (estado RECOLHENDO, recolhimento.c): as cartas voltam ao
   monte em sequencia visivel (primeiro as da ultima rodada, depois as dos
   leques a partir de quem abriu), a vira levanta, vira de costas e entra
   no monte, e ele e embaralhado. A duracao depende de quantas voltam
   (inventario_tempo_recolher): de ~1,9 s a ~2,9 s, pulavel. */
#define ANIMA_RECOLHER_INTERVALO  0.08f   /* entre uma carta e a seguinte */
#define ANIMA_RECOLHER_VOO        0.35f   /* voo de cada carta ate o monte */
#define ANIMA_RECOLHER_ARCO       0.025f  /* altura do arco (mundo), +- ANIMA_RECOLHER_ARCO_VARIA: rente ao tampo */
#define ANIMA_RECOLHER_ARCO_VARIA 0.25f
#define ANIMA_RECOLHER_DESVIO     0.03f   /* o caminho abre para um lado, sorteado (mundo) */
#define ANIMA_RECOLHER_VIRA       0.40f   /* a vira: levanta, vira de costas e entra */
/* Embaralhar em tres batidas, curto e chamativo: */
#define ANIMA_EMBARALHAR_CORTAR   0.25f   /* o monte se divide em duas metades lado a lado */
#define ANIMA_EMBARALHAR_CASCATA  0.70f   /* inclinam e as cartas caem intercaladas no meio */
#define ANIMA_EMBARALHAR_BATER    0.35f   /* a pilha se ajeita com um pulinho e assenta */
#define ANIMA_EMBARALHAR_GIRAR    0.30f   /* e gira ate quem abre a mao nova, como quem passa o baralho */
#define ANIMA_EMBARALHAR (ANIMA_EMBARALHAR_CORTAR + ANIMA_EMBARALHAR_CASCATA + ANIMA_EMBARALHAR_BATER + \
                          ANIMA_EMBARALHAR_GIRAR)
#define ANIMA_EMBARALHAR_FOLGA    0.016f  /* vao entre a metade e o meio (mundo) */
#define ANIMA_EMBARALHAR_INCLINA  14.0f   /* graus que as metades inclinam uma para a outra */
#define ANIMA_EMBARALHAR_QUEDAS   13      /* cartas caindo na cascata, alternando os lados */
#define ANIMA_EMBARALHAR_QUEDA    0.15f   /* cada uma */
#define ANIMA_EMBARALHAR_PULO     0.012f  /* altura do pulinho (mundo) */

/* HUD acompanhando a mesa: o painel das cartas mais fortes vira (de costas
   quando a vira entra no monte, de face quando ela pousa) e as bolinhas
   das rodadas apagam quando o recolher comeca. */
#define ANIMA_HUD_VIRAR           0.25f
#define ANIMA_HUD_APAGAR          0.30f
#define ANIMA_HUD_ORDEM           0.25f   /* o destaque da ORDEM DA RODADA desliza para quem joga agora */
#define ANIMA_HUD_RESPIRA         2.6f    /* periodo do brilho que respira (destaque e arte dos times) */
#define ANIMA_HUD_PULSO           0.8f    /* periodo do VALE pulsando no pedido */
#define ANIMA_TECLA_RESPIRA       1.6f    /* periodo do icone de tecla respirando (ui_tecla) */

/* Menu: o fundo anda devagar dentro da folga (periodos diferentes em x e y,
   para o caminho nao se repetir logo). */
#define MENU_FUNDO_PERIODO_X     47.0f
#define MENU_FUNDO_PERIODO_Y     61.0f
/* O logo do menu balanca de leve (o balanco que era do pato): 1 grau para
   cada lado, devagar. */
#define ANIMA_LOGO_GRAUS          1.0f
#define ANIMA_LOGO_PERIODO        7.0f

/* Fim de partida: a tela entra por cima da mesa e as partes chegam em
   sequencia (segundos desde o comeco da tela de fim). */
#define ANIMA_FIM_ENTRADA         0.40f   /* o bar cobre a mesa */
/* MURAL no menu: a janela sobe um pouco e cresce de 94% enquanto o
   menu borra e escurece atras (curta: e uma consulta, nao uma tela). */
#define ANIMA_MENU_JOGAR_PULSO 2.40f   /* o brilho do JOGAR no menu pulsa devagar */
#define ANIMA_MURAL_ENTRADA   0.28f
/* "Voltar ao menu?" (ESC na partida): o jogo borra e escurece por tras e o
   quadro entra crescendo de 94%, como o MURAL. */
#define ANIMA_SAIDA_ENTRADA   0.25f

/* PONTO DA MAO (telas_fim_mao, estado FIM_MAO): o jogo borra e o painel
   entra (ENTRA); o "+N" estala no medalhao (MAIS0, o ponto.wav toca); em
   SOLTA uma copia dele voa (VOO) ate os pontos do time no placar, que
   somam e pulsam (PULSO); a dica ESPACO acende em DICA0. O estado segue
   sozinho em DURA (ESPACO ou clique adiantam, depois da trava) e a SAIDA,
   no comeco do estado seguinte, fecha o painel e desfaz o borrao a
   partir de como estava. */
#define ANIMA_FIM_MAO_ENTRA     0.25f
#define ANIMA_FIM_MAO_MAIS0     0.25f   /* o "+N" aparece (e o ponto.wav toca) */
#define ANIMA_FIM_MAO_MAIS_DUR  0.25f
#define ANIMA_FIM_MAO_SOLTA     1.30f   /* a copia do "+N" sai do medalhao */
#define ANIMA_FIM_MAO_VOO       0.50f   /* ate os pontos do placar */
#define ANIMA_FIM_MAO_PULSO     0.40f   /* os pontos do placar somam e pulsam */
#define ANIMA_FIM_MAO_DICA0     0.60f
#define ANIMA_FIM_MAO_DURA      2.60f   /* segue sozinho: tempo para ler, sem travar */
#define ANIMA_FIM_MAO_SAIDA     0.25f
/* quando o "+N" chega ao placar */
#define ANIMA_FIM_MAO_CHEGA     (ANIMA_FIM_MAO_SOLTA + ANIMA_FIM_MAO_VOO)
/* PLAQUINHA DA RODADA: entra crescendo de 85% com alfa e, no fim da
   apuracao, sai do mesmo jeito ao contrario. */
#define ANIMA_PLACA_ENTRA         0.25f
#define ANIMA_PLACA_SAI           0.20f
#define ANIMA_PLACA_DE            0.85f
#define ANIMA_FIM_TITULO          0.40f   /* a frase de vitoria acende (o nome do time cai no lugar) ... */
#define ANIMA_FIM_TITULO_DUR      0.30f
#define ANIMA_FIM_QUADRO          0.70f   /* o quadro sobe */
#define ANIMA_FIM_QUADRO_DUR      0.35f
#define ANIMA_FIM_LINHA0          1.05f   /* a primeira linha das estatisticas ... */
#define ANIMA_FIM_LINHA_PASSO     0.18f   /* ... e uma a cada passo */
#define ANIMA_FIM_LINHA_DUR       0.25f
#define ANIMA_FIM_CONTA           0.60f   /* os numeros contam de zero ate o valor */

/* Variacao por carta, sorteada pelo numero da mao (a mesma mao repete): */
#define ANIMA_DIST_ARCO           0.07f   /* altura do arco (mundo), +- ANIMA_DIST_ARCO_VARIA */
#define ANIMA_DIST_ARCO_VARIA     0.20f
#define ANIMA_DIST_ALTURA_VIRA    0.09f   /* quanto a vira sobe para girar */
/* Onde cada carta do leque fica (vale a mao inteira, nao so o voo): o
   leque termina levemente desalinhado, como cartas largadas por alguem. */
#define ANIMA_LEQUE_DESALINHO_CM  0.6f    /* +- no ponto de pouso */
#define ANIMA_LEQUE_DESALINHO_GIRO 5.0f   /* +- graus no giro final */

/* Prende t em 0..1. */
static inline float anima_prender(float t) { return t < 0.0f ? 0.0f : (t > 1.0f ? 1.0f : t); }

/* Fracao de um trecho: 0 antes de 'inicio', 1 depois de inicio + duracao. */
static inline float anima_trecho(float t, float inicio, float duracao) {
    return duracao > 0.0f ? anima_prender((t - inicio) / duracao) : (t >= inicio ? 1.0f : 0.0f);
}

/* Sai e chega devagar (smoothstep). */
static inline float anima_suave(float t) {
    t = anima_prender(t);
    return t * t * (3.0f - 2.0f * t);
}

/* Sai e chega devagar com o meio rapido (cubica): giro de camera, carta
   que muda de lugar. */
static inline float anima_entra_e_sai(float t) {
    t = anima_prender(t);
    return t < 0.5f ? 4.0f * t * t * t : 1.0f - powf(-2.0f * t + 2.0f, 3.0f) * 0.5f;
}

/* Sai rapido e chega devagar: algo jogado que freia no destino. */
static inline float anima_freia(float t) {
    t = 1.0f - anima_prender(t);
    return 1.0f - t * t * t;
}

/* Passa um pouco do fim e volta (easeOutBack): o estouro da vira. */
static inline float anima_com_folga(float t) {
    const float c1 = 1.70158f, c3 = c1 + 1.0f;
    float u = anima_prender(t) - 1.0f;
    return 1.0f + c3 * u * u * u + c1 * u * u;
}

static inline float anima_mistura(float a, float b, float t) { return a + (b - a) * t; }

/* Mistura de angulos (graus) pelo menor caminho. */
static inline float anima_mistura_angulo(float a, float b, float t) {
    float d = fmodf(b - a, 360.0f);
    if (d > 180.0f) d -= 360.0f;
    if (d < -180.0f) d += 360.0f;
    return a + d * t;
}

/* SOM da carta sob o mouse: no minimo este intervalo entre dois (passar
   rapido pelas tres cartas nao metralha; sons_partida.c). */
#define ANIMA_SOM_MOUSE_INTERVALO 0.08f

#endif
