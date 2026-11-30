/*
 * captura_mesa.c - roteiro de capturas da mesa (ferramenta, nao entra no jogo).
 *
 * Inclui o main_gui.c inteiro (com o main renomeado) e dirige a partida sem
 * mouse, tirando TakeScreenshot nos momentos que a revisao visual pede. As
 * imagens vao para a pasta onde o programa roda (use o scratchpad). Compilar
 * e rodar: sh gui/ferramentas/captura_mesa.sh <pasta> [-DCONSTANTE=valor ...]
 *
 * No Retina a imagem sai com o dobro do tamanho e a cena no quadrante de
 * baixo a esquerda (CLAUDE.md): o .sh recorta.
 */
#define main main_original
#include "../main_gui.c"
#undef main
#include "estatisticas.h"
#include "retrato.h"   /* os quatro retratos no tamanho do VEZ DE */

#ifndef CAPTURA_PREFIXO
#define CAPTURA_PREFIXO "cap"
#endif

static int outroVisto = -1;     /* >= 0: desenha a mesa como se fosse deste assento */
static int soCena = 0;          /* 1: so a cena, sem borrao e sem paineis (ver as camadas) */
static int ultimoEstado = -1;   /* como no jogo: o estado ANTES da entrada */
static const Vector2 LONGE = { -100, -100 };

static void desenhar_como(int visto) {
    static Inventario inv;
    static CartaSolta soltas[CENA_MAX_SOLTAS];
    CartaJogadaTela jogadas[TOTAL_CARTAS];
    MesaTela m;
    HudDados hud = dados_do_hud();
    float giro = layout_angulo_do_assento(visto);
    /* de outro assento, parado: o panorama vem do giro deste assento */
    fundo_mesa_definir_movimento(0.0f);
    fundo_mesa_desenhar(giro);           /* camadas como no main_gui.c */
    objetos_mesa_desenhar_sombras(giro);
    /* a mesma mesa do jogo (do inventario), so que de outro assento */
    inventario_montar(&partida, &inv);
    cena_montar_mesa(&partida, &inv, &m, jogadas, soltas);
    for (int i = 0; i < m.qtdJogadas; i++)
        jogadas[i].realce = jogadas[i].indice >= 0 ? realce_da_carta(jogadas[i].indice) : REALCE_NENHUM;
    m.intensidadeRealce = intensidade_do_realce();
    destaque_da_vira(&m);
    cartas_mesa_desenhar(&m, giro);
    objetos_mesa_desenhar(giro);
    {
        const char *nomes[4] = { partida_nome(0), partida_nome(1), partida_nome(2), partida_nome(3) };
        crachas_desenhar(giro, nomes);
    }
    hud_desenhar(&hud);
}

/* O mesmo quadro do laco do jogo (atualizar_tela + desenhar_quadro), sem
   ler mouse nem teclado. */
static void quadro(float dt, Vector2 mouse) {
    int antes = ultimoEstado;
    partida_atualizar(&partida, dt);
    atualizar_tela(antes, dt, mouse);
    ultimoEstado = partida.estado;
    /* o tremor do pedido, como no laco do jogo */
    tela_tremor(partida.estado == PARTIDA_ANUNCIO_PEDIDO
                    ? telas_tremor_do_pedido(partida.mao.aposta.pedido, partida.tempoNoEstado)
                    : (Vector2){ 0, 0 });
    if (outroVisto >= 0) {
        tela_comecar_desenho();
        desenhar_como(outroVisto);
        tela_terminar_desenho();
    } else if (soCena) {
        tela_comecar_desenho();
        desenhar_cena();
        tela_terminar_desenho();
    } else {
        desenhar_quadro();
    }
}

static void passar(float segundos, Vector2 mouse) {
    for (float t = 0; t < segundos; t += 1.0f / 60.0f) quadro(1.0f / 60.0f, mouse);
}

static void capturar(const char *nome, Vector2 mouse) {
    quadro(1.0f / 60.0f, mouse);
    quadro(0.0f, mouse);
    TakeScreenshot(TextFormat("%s_%s.png", CAPTURA_PREFIXO, nome));
}

/* Confirma as telas ate chegar a vez de alguem. */
static void abrir(void) {
    for (int i = 0; i < 600 && partida.estado != PARTIDA_VEZ_DO_JOGADOR; i++) {
        quadro(1.0f / 60.0f, LONGE);
        partida_confirmar(&partida);
    }
}

/* Joga a carta da posicao pos (com a trava da vez) e passa o voo. */
/* Como jogar(), mas para no meio do voo para capturar (fracoes do voo). */
static void jogar_capturando(int pos) {
    const CartaNaMesa *jogada;
    int qtd;
    Rectangle naMao;
    const float fracoes[3] = { 0.3f, 0.6f, 0.9f };
    float feito = 0.0f;
    passar(partida_trava(&partida) - partida.tempoNoEstado + 0.03f, LONGE);   /* a mao terminou de subir */
    qtd = partida.mesa.jogadores[partida.assentoDaVez].qtdCartas;
    naMao = desenho_mao_area_carta(pos, qtd);
    partida_jogar_carta(&partida, pos);
    jogada = &partida.naMesa[partida.qtdNaMesa - 1];
    cartas_mesa_voo_iniciar(jogada->carta, naMao, layout_angulo_do_assento(jogada->assento), jogada->assento,
                            cartas_mesa_pouso_padrao(jogada->carta, jogada->assento));
    desenho_mao_retirar(pos, qtd);
    for (int i = 0; i < 3; i++) {
        passar(fracoes[i] * PARTIDA_TEMPO_VOO - feito - 1.0f / 60.0f, LONGE);
        char nome[32];   /* TextFormat reaproveita a memoria: o nome se perderia */
        snprintf(nome, sizeof nome, "%d_voo_%02d", 18 + i, (int)(fracoes[i] * 100));
        capturar(nome, LONGE);
        feito = fracoes[i] * PARTIDA_TEMPO_VOO;
    }
    passar(PARTIDA_TEMPO_VOO - feito + 0.02f, LONGE);
    /* no pouso, as que sobraram baixam ao leque: 4 momentos */
    {
        const float ts[4] = { 0.25f, 0.40f, 0.55f, 0.72f };
        for (int k = 0; k < 4; k++) {
            char nome[32];
            passar(ts[k] - partida.tempoNoEstado - 1.0f / 60.0f, LONGE);
            snprintf(nome, sizeof nome, "24_baixar_%d", k);
            capturar(nome, LONGE);
        }
    }
}

static void jogar(int pos) {
    const CartaNaMesa *jogada;
    int qtd;
    Rectangle naMao;
    passar(partida_trava(&partida) - partida.tempoNoEstado + 0.03f, LONGE);   /* a mao terminou de subir */
    qtd = partida.mesa.jogadores[partida.assentoDaVez].qtdCartas;
    naMao = desenho_mao_area_carta(pos, qtd);
    if (!partida_jogar_carta(&partida, pos)) TraceLog(LOG_WARNING, "CAPTURA: jogada recusada");
    jogada = &partida.naMesa[partida.qtdNaMesa - 1];
    cartas_mesa_voo_iniciar(jogada->carta, naMao, layout_angulo_do_assento(jogada->assento), jogada->assento,
                            cartas_mesa_pouso_padrao(jogada->carta, jogada->assento));
    desenho_mao_retirar(pos, qtd);
    passar(PARTIDA_TEMPO_VOO + 0.02f, LONGE);
}

/* O GIRO de um assento para o outro, quadro a quadro: joga a carta da vez,
   espera o giro comecar e fotografa a cada 0,05 s ate ele parar, cada
   instante em duas versoes (como no jogo, com a cobertura e o VEZ DE; e so
   a cena, para ver o fundo girando com a mesa), sem o tempo andar entre
   as duas. */
static void fotografar_giro_ex(const char *prefixo, int jogarAntes) {
    int k = 0;
    if (jogarAntes) jogar(0);
    for (int i = 0; i < 600 && !(giroDuracao > 0.0f && giroTempo >= 0.0f); i++) quadro(1.0f / 60.0f, LONGE);
    while (k < 60) {
        int parado = (giroDuracao <= 0.0f);
        /* dois quadros antes de cada foto: o TakeScreenshot le o quadro
           anterior ao ultimo (como em capturar) */
        quadro(0.0f, LONGE);
        quadro(0.0f, LONGE);
        TakeScreenshot(TextFormat("%s_%s_jogo_%02d.png", CAPTURA_PREFIXO, prefixo, k));
        soCena = 1;
        quadro(0.0f, LONGE);
        quadro(0.0f, LONGE);
        TakeScreenshot(TextFormat("%s_%s_cena_%02d.png", CAPTURA_PREFIXO, prefixo, k));
        soCena = 0;
        k++;
        if (parado) break;
        passar(0.05f, LONGE);
    }
}

static void fotografar_giro(const char *prefixo) {
    fotografar_giro_ex(prefixo, 1);
}

/* Joga ate a vez do assento s com a rodada ainda no meio (o proximo e o
   s+1, nao o vencedor da rodada). */
static void ate_a_vez_de(int s) {
    for (int i = 0; i < 40 && !(partida.estado == PARTIDA_VEZ_DO_JOGADOR && partida.assentoDaVez == s && partida.qtdNaMesa < 3); i++) {
        if (partida.estado == PARTIDA_VEZ_DO_JOGADOR) jogar(0);
        abrir();
    }
}

/* Uma partida inteira jogada sozinha, sem tela (sempre a primeira carta),
   ate o fim. Com truco: pede quando pode (1 em 3) e responde ao acaso
   (aceita, corre ou aumenta), para as estatisticas terem o que mostrar. */
static void jogar_sozinho(int truco) {
    for (int passo = 0; passo < 400000 && partida.estado != PARTIDA_FIM_PARTIDA; passo++) {
        partida_atualizar(&partida, 0.05f);
        if (partida.tempoNoEstado < partida_trava(&partida)) continue;
        if (partida.estado == PARTIDA_VEZ_DO_JOGADOR) {
            if (truco && partida_pode_pedir(&partida, NULL) && rand() % 3 == 0) partida_pedir_truco(&partida);
            else partida_jogar_carta(&partida, 0);
        } else if (partida.estado == PARTIDA_RESPOSTA) {
            int r = rand() % 10;
            if (r < 5 || !partida_responder(&partida, r < 8 ? RESPOSTA_CORRER : RESPOSTA_AUMENTAR))
                partida_responder(&partida, RESPOSTA_ACEITAR);
        } else {
            partida_confirmar(&partida);
        }
    }
}

static void capturar_fim(const char *arquivo) {
    jogo.tela = JOGO_FIM;
    {   /* a entrada em sequencia: os avatares subindo e as linhas contando */
        const float ts[3] = { 0.62f, 1.00f, 1.40f };
        for (int k = 0; k < 3; k++) {
            jogo.tempo = ts[k];
            partida.tempoNoEstado = ts[k];
            for (int q = 0; q < 2; q++) {
                tela_comecar_desenho();
                fim_desenhar(&jogo);
                tela_terminar_desenho();
            }
            TakeScreenshot(TextFormat("%.*s_entrada_%d.png", (int)strlen(arquivo) - 4, arquivo, k));
        }
    }
    jogo.tempo = 3.0f;
    partida.tempoNoEstado = 1.0f;   /* botoes ja acesos */
    for (int k = 0; k < 2; k++) {
        tela_comecar_desenho();
        fim_desenhar(&jogo);
        tela_terminar_desenho();
    }
    TakeScreenshot(arquivo);
}

int main(void) {
    SetConfigFlags(FLAG_MSAA_4X_HINT | FLAG_WINDOW_HIGHDPI);
    InitWindow(1920, 1080, "captura");
    tela_iniciar();
    recursos_carregar();
    cartas_mesa_iniciar();
    fundo_mesa_iniciar();
    borrao_iniciar();
    bar_iniciar();
    conferir_posicoes();
    conferir_leitura();      /* regra de leitura: tamanho e contraste de todo texto */
    /* depois da conferencia (que devolve o sorteio ao relogio): sempre a
       mesma partida, capturas comparaveis */
    srand(7);
    {   /* A CADERNETA da captura, na pasta das capturas (nunca a do jogo):
           dois dos nomes padrao ja sao fregueses (na cor do time no
           MURAL) e mais seis de outras noites, para o historico ter mais linhas
           do que cabem. As partidas daqui gravam nela como no jogo. */
        static const char *const FREGUESES[] = { "Seu Bigode", "Tonhão", "Zé do Bandolim", "Aparecida Dias",
                                                 "Joãozinho Neto", "Raimundo Nonato", "Iracema Sousa", "Valdemar" };
        remove("captura_caderneta.txt");
        if (cadgui_abrir("captura_caderneta.txt")) {
            /* a caderneta aberta (cadgui_usar devolve a que estava; volta logo) */
            Caderneta *c = cadgui_usar(NULL);
            cadgui_usar(c);
            for (int i = 0; i < (int)(sizeof FREGUESES / sizeof FREGUESES[0]); i++) {
                CadernetaDelta d = { FREGUESES[i], 3u + (unsigned)i, 9u + (unsigned)((i * 13) % 40),
                                     (unsigned)(i * 3 % 11), (unsigned)(i % 4) };
                cadgui_registrar_nome(FREGUESES[i]);
                caderneta_aplicar(c, &d, 1);   /* as contas das outras noites */
            }
            cadgui_usar(c);   /* a versao muda: a tabela refaz a copia */
        }
        {   /* os TIMES de outras noites (times_gui, arquivo so da captura):
               azuis, vermelhos e dois sem time (Iracema e Valdemar, neutros).
               Aberto do zero, ninguem em destaque; as partidas daqui gravam
               nele como no jogo e os quatro delas ficam em destaque */
            FILE *t;
            remove("captura_times.txt");
            t = fopen("captura_times.txt", "w");
            if (t) {
                fputs("0|Seu Bigode\n0|Tonhão\n1|Zé do Bandolim\n0|Aparecida Dias\n1|Joãozinho Neto\n0|Raimundo Nonato\n", t);
                fclose(t);
            }
            times_gui_abrir("captura_times.txt");
        }
    }

    {   /* o menu: como abre, e editando o nome de um jogador */
        jogo_iniciar(&jogo, &partida);
        jogo.tempo = 3.3f;   /* o cursor visivel */
        tela_comecar_desenho();
        menu_desenhar(&jogo);
        tela_terminar_desenho();
        tela_comecar_desenho();
        menu_desenhar(&jogo);
        tela_terminar_desenho();
        TakeScreenshot(CAPTURA_PREFIXO "_30_menu.png");
        jogo_focar(&jogo, CAMPO_ASSENTO_1);
        while (jogo_apagar(&jogo)) { }
        for (const char *c = "Zé"; *c; ) {   /* UTF-8 -> codepoint, como a raylib entrega */
            int n = 0, cp = GetCodepoint(c, &n);
            jogo_digitar(&jogo, cp);
            c += n;
        }
        /* o cursor no meio: Home e "Seu " na frente, o cursor fica antes do Z */
        jogo_cursor_inicio(&jogo);
        for (const char *c = "Seu "; *c; c++) jogo_digitar(&jogo, *c);
        /* e um nome que a caderneta recusa (com |): o unico aviso do menu */
        snprintf(jogo.campo[CAMPO_ASSENTO_3], NOME_TAMANHO, "Ki|ko");
        jogo.tempo = 3.3f;   /* cursor aceso */
        for (int k = 0; k < 2; k++) {
            tela_comecar_desenho();
            menu_desenhar(&jogo);
            tela_terminar_desenho();
        }
        TakeScreenshot(CAPTURA_PREFIXO "_31_menu_editando.png");
        snprintf(jogo.campo[CAMPO_ASSENTO_3], NOME_TAMANHO, "Kiko");
        {   /* o NOME DO TIME em edicao (o proprio titulo e o campo), com o
               cursor no meio; e todos os campos com 14 W (o pior caso) */
            char guardado[JOGO_CAMPOS][NOME_TAMANHO];
            for (int c = 0; c < JOGO_CAMPOS; c++) snprintf(guardado[c], NOME_TAMANHO, "%s", jogo.campo[c]);
            jogo_focar(&jogo, CAMPO_TIME_VERMELHO);
            jogo_cursor_inicio(&jogo);
            for (int k = 0; k < 5; k++) jogo_mover_cursor(&jogo, 1);
            jogo.tempo = 3.3f;
            for (int k = 0; k < 2; k++) {
                tela_comecar_desenho();
                menu_desenhar(&jogo);
                tela_terminar_desenho();
            }
            TakeScreenshot(CAPTURA_PREFIXO "_31_menu_time_editando.png");
            jogo_focar(&jogo, -1);
            for (int c = 0; c < JOGO_CAMPOS; c++) snprintf(jogo.campo[c], NOME_TAMANHO, "WWWWWWWWWWWWWW");
            for (int k = 0; k < 2; k++) {
                tela_comecar_desenho();
                menu_desenhar(&jogo);
                tela_terminar_desenho();
            }
            TakeScreenshot(CAPTURA_PREFIXO "_31_menu_14w.png");
            for (int c = 0; c < JOGO_CAMPOS; c++) snprintf(jogo.campo[c], NOME_TAMANHO, "%s", guardado[c]);
        }
        jogo_focar(&jogo, -1);
        jogo_cursor_fim(&jogo);
        {   /* o MURAL por cima do menu, como no main_gui: o menu borrado
               atras, a janela entrando e parada; e a caderneta vazia */
            const float ts[3] = { 0.10f, 0.20f, 2.0f };
            const char *nomes[3] = { "_45_mural_entrada_0.png", "_45_mural_entrada_1.png", "_45_mural.png" };
            jogo.entradaPresa = 0;
            jogo_abrir_mural(&jogo);
            jogo.entradaPresa = 0;   /* o clique que abriu ja foi solto: o FECHAR aceso */
            for (int k = 0; k < 3; k++) {
                jogo.tempoMural = ts[k];
                for (int q = 0; q < 2; q++) {
                    float e = mural_entrada(&jogo);
                    borrao_comecar();
                    menu_desenhar(&jogo);
                    borrao_terminar();
                    tela_comecar_desenho();
                    if (e < 1.0f) menu_desenhar(&jogo);
                    borrao_desenhar(e);
                    DrawRectangle(0, 0, TELA_LARGURA, TELA_ALTURA, Fade(BLACK, 0.30f * e));
                    mural_desenhar(&jogo);
                    tela_terminar_desenho();
                }
                TakeScreenshot(TextFormat("%s%s", CAPTURA_PREFIXO, nomes[k]));
            }
            {
                Caderneta vazia = { 0 }, *antes;
                vazia.raiz = arvore_avl_criar();
                antes = cadgui_usar(&vazia);
                for (int q = 0; q < 2; q++) {
                    borrao_comecar();
                    menu_desenhar(&jogo);
                    borrao_terminar();
                    tela_comecar_desenho();
                    borrao_desenhar(1.0f);
                    DrawRectangle(0, 0, TELA_LARGURA, TELA_ALTURA, Fade(BLACK, 0.30f));
                    mural_desenhar(&jogo);
                    tela_terminar_desenho();
                }
                TakeScreenshot(CAPTURA_PREFIXO "_45_mural_vazio.png");
                cadgui_usar(antes);
                caderneta_destruir(&vazia);
            }
            jogo.vendoMural = 0;
            jogo.entradaPresa = 0;   /* nada apertado: as telas seguintes com os botoes acesos */
        }
    }
    {   /* nomes de 14 letras nos dois times e nos quatro jogadores: o pior
           caso do placar, dos crachas e das telas */
        const char times[2][NOME_TAMANHO] = { "Os Invencíveis", "Patos do Brejo" };
        const char jogadores[4][NOME_TAMANHO] = { "Maximiliano Jr", "Bernadete Lima", "Cristóvão Paes",
                                                  "Washington Sol" };
        partida_definir_nomes(times, jogadores);
    }
    {   /* a tela de VERSUS: entrada, queda do VS, batida, nomes e corte */
        const float ts[7] = { 0.30f, 0.62f, 1.00f, 1.12f, 1.30f, 2.60f, 3.50f };
        jogo.tela = JOGO_ABERTURA;
        for (int k = 0; k < 7; k++) {
            jogo.tempo = ts[k];
            for (int q = 0; q < 2; q++) {
                tela_comecar_desenho();
                abertura_desenhar(&jogo);
                tela_terminar_desenho();
            }
            TakeScreenshot(TextFormat("%s_36_abertura_%d_%.2f.png", CAPTURA_PREFIXO, k, ts[k]));
        }
        jogo.tela = JOGO_PARTIDA;
    }
    partida_iniciar(&partida);
    quadro(1.0f / 60.0f, LONGE);

    /* Distribuicao (o quadro acima ja passou a INICIO_MAO): cartas voando,
       leques quase cheios, a vira girando no ar e a vira pousada. */
    passar(0.60f, LONGE);
    capturar("14_dist_voando", LONGE);
    passar(1.60f, LONGE);
    capturar("15_dist_leques", LONGE);
    passar(1.65f, LONGE);
    capturar("16_dist_vira_girando", LONGE);
    passar(0.36f, LONGE);
    capturar("17_dist_vira_pousou", LONGE);
    abrir();   /* primeira vez da mao */
    {   /* o levantar, em 8 momentos (depois do borrao sumir): arrastando,
           na fileira e cada carta virando */
        const float ts[8] = { 0.45f, 0.58f, 0.71f, 0.78f, 0.86f, 0.96f, 1.10f, 1.24f };
        for (int k = 0; k < 8; k++) {
            char nome[32];
            passar(ts[k] - partida.tempoNoEstado - 1.0f / 60.0f, LONGE);
            snprintf(nome, sizeof nome, "23_levantar_%d", k);
            capturar(nome, LONGE);
        }
    }
    capturar("1_inicio_mao_vira", LONGE);

    passar(1.0f, LONGE);
    {   /* mouse em cima da carta da direita: levantada */
        Rectangle a = desenho_area_mao(3);
        Vector2 m = { a.x + a.width - 60, a.y + a.height - 40 };
        passar(0.6f, m);
        capturar("2_vez_mao_inteira", m);
    }

    jogar_capturando(0);
    /* A troca de jogador: mao virando no fim do pouso, cobertura entrando,
       meio do giro, camera chegando e a mao nova subindo depois do clique. */
    passar(PARTIDA_TEMPO_POUSO - 0.17f - partida.tempoNoEstado, LONGE);
    capturar("8_mao_no_leque", LONGE);
    passar(0.24f, LONGE);
    capturar("7_cobertura_entrando", LONGE);
    passar(0.36f, LONGE);
    capturar("9_giro_meio", LONGE);
    soCena = 1;
    capturar("12_giro_meio_camadas", LONGE);
    soCena = 0;
    passar(0.62f, LONGE);
    capturar("10_giro_chegou", LONGE);
    partida_confirmar(&partida);
    passar(0.12f, LONGE);
    capturar("11_mao_subindo", LONGE);
    jogar(0); abrir(); jogar(0); abrir(); jogar(0);
    passar(0.10f, LONGE);
    capturar("5_pouso_anel", LONGE);
    passar(0.6f, LONGE);
    capturar("3_quatro_jogadas", LONGE);
    passar(0.5f, LONGE);
    capturar("6_apuracao", LONGE);
    outroVisto = 0;
    capturar("13_assento0_quatro_jogadas", LONGE);
    /* O assento ao lado do 0 (o da direita): no fim da rodada a camera
       pode estar de novo no 0, e "o proximo de quem ve" daria a mesma vista. */
    outroVisto = 1;
    capturar("4_assento_ao_lado", LONGE);
    outroVisto = 2;
    capturar("13_assento2_quatro_jogadas", LONGE);
    outroVisto = 3;
    capturar("13_assento3_quatro_jogadas", LONGE);
    outroVisto = -1;

    /* Fim da rodada: a vencedora em destaque e as quatro voltando ao monte
       por baixo da vira (so a cena, sem o aviso por cima, e uma com ele). */
    {
        const float ts[6] = { 0.80f, 0.98f, 1.12f, 1.26f, 1.42f, 1.65f };
        for (int k = 0; k < 6; k++) {
            char nome[32];
            while (partida.qtdRodadaVoltando > 0 && partida.tempoRodadaVoltando < ts[k] - 1.0f / 60.0f)
                quadro(1.0f / 60.0f, LONGE);
            soCena = 1;
            snprintf(nome, sizeof nome, "27_fim_rodada_%d", k);
            capturar(nome, LONGE);
            soCena = 0;
            if (k == 2) capturar("27_fim_rodada_com_aviso", LONGE);
        }
    }

    {   /* um pedido de truco subindo ate o doze: o anuncio de cada nivel
           (estouro e palavra), a VEZ DE de quem responde e os botoes da
           resposta de cada degrau */
        static const char *const NIVEL[3] = { "truco", "seis", "doze" };
        for (int i = 0; i < 600 && partida.estado != PARTIDA_VEZ_DO_JOGADOR; i++) {
            quadro(1.0f / 60.0f, LONGE);
            partida_confirmar(&partida);
        }
        passar(partida_trava(&partida) - partida.tempoNoEstado + 0.03f, LONGE);
        if (partida_pedir_truco(&partida)) {
            for (int nivel = 0; nivel < 3; nivel++) {
                char nome[48];
                /* a SEQUENCIA do anuncio inteiro, um quadro a cada 0,15 s
                   (a prancha): entrada, batida, permanencia, saida e o
                   pulso do VALE */
                for (int k = 0; partida.estado == PARTIDA_ANUNCIO_PEDIDO && k < 40; k++) {
                    snprintf(nome, sizeof nome, "37_anuncio_%s_%02d", NIVEL[nivel], k);
                    passar(k * 0.15f - partida.tempoNoEstado - 1.0f / 60.0f, LONGE);
                    if (partida.estado != PARTIDA_ANUNCIO_PEDIDO) break;
                    capturar(nome, LONGE);
                }
                for (int i = 0, capturou = 0; i < 900 && partida.estado != PARTIDA_RESPOSTA; i++) {
                    quadro(1.0f / 60.0f, LONGE);
                    if (partida.estado != PARTIDA_COBERTURA_RESPOSTA) continue;
                    /* a VEZ DE de quem responde ao seis, com a ficha do
                       pedido, quando a tecla ja acendeu */
                    if (nivel == 1 && !capturou && partida.tempoNoEstado >= partida_trava(&partida)) {
                        capturar("38_vez_de_resposta_seis", LONGE);
                        capturou = 1;
                    }
                    partida_confirmar(&partida);
                }
                passar(partida_trava(&partida) - partida.tempoNoEstado + 0.6f, LONGE);
                snprintf(nome, sizeof nome, "35_resposta_%s", NIVEL[nivel]);
                capturar(nome, LONGE);
                if (nivel == 2 || !partida_responder(&partida, RESPOSTA_AUMENTAR)) break;
            }
            /* corre do doze: aceitar daria 12 pontos e acabaria a partida
               antes das capturas do recolher e do embaralhar */
            partida_responder(&partida, RESPOSTA_CORRER);
        }
        /* a manilha jogada: o aviso com o nome dela (desenhado por cima da
           mesa atual, no meio do pouso) */
        for (int vez = 0; vez < 2; vez++) {   /* dois quadros: a captura le o quadro anterior ao ultimo */
            tela_comecar_desenho();
            desenhar_cena();
            telas_aviso_manilha(PAUS, (Vector2){ 960.0f, 600.0f }, 0.5f);
            tela_terminar_desenho();
        }
        TakeScreenshot(CAPTURA_PREFIXO "_42_manilha_zap.png");
        /* o FIM DA RODADA (a placa do time centrada na mesa) em sequencia,
           um quadro a cada 0,15 s da apuracao, no azul, no vermelho e no
           empate, desenhado por cima da mesa atual */
        {
            static const char *const CASO[3] = { "azul", "vermelho", "empate" };
            static const int RESULTADO[3] = { 0, 1, EMPATE };
            for (int c = 0; c < 3; c++)
                for (int k = 0; k * 0.15f <= PARTIDA_TEMPO_APURACAO; k++) {
                    for (int vez = 0; vez < 2; vez++) {   /* dois quadros: a captura le o anterior ao ultimo */
                        tela_comecar_desenho();
                        desenhar_cena();
                        telas_resultado_rodada(RESULTADO[c], RESULTADO[c] == EMPATE ? "" : partida_nome_do_time(c),
                                               k * 0.15f, PARTIDA_TEMPO_APURACAO);
                        tela_terminar_desenho();
                    }
                    TakeScreenshot(TextFormat("%s_26_fim_da_rodada_%s_%02d.png", CAPTURA_PREFIXO, CASO[c], k));
                }
        }
        /* o anuncio saindo do cracha (quando quem pediu nao esta na camera):
           a palavra no meio do voo e o cracha piscando */
        for (int vez = 0; vez < 2; vez++) {   /* dois quadros: a captura le o quadro anterior ao ultimo */
            float alfa;
            tela_comecar_desenho();
            desenhar_cena();
            Rectangle cr = crachas_area(1, giroCamera, partida_nome(1), &alfa);
            telas_anuncio_pedido(1, 6, "SEIS", (Vector2){ cr.x + cr.width * 0.5f, cr.y + cr.height * 0.5f }, cr, 0.24f,
                                 anima_grito_saida_natural(6));
            tela_terminar_desenho();
        }
        TakeScreenshot(CAPTURA_PREFIXO "_37_anuncio_do_cracha.png");
    }
    /* Recolhimento: joga ate o fim da mao, clica e captura 4 momentos. */
    outroVisto = -1;
    for (int i = 0; i < 5000 && partida.estado != PARTIDA_FIM_MAO; i++) {
        if (partida.estado == PARTIDA_VEZ_DO_JOGADOR) {
            jogar(0);
        } else {
            quadro(1.0f / 60.0f, LONGE);
            partida_confirmar(&partida);
        }
    }
    {   /* a PLACA do fim da mao em SEQUENCIA, um quadro a cada 0,15 s (a
           prancha), uma vez para cada time e no empate: o vencedor desta mao e trocado
           so para a captura (o placar mostra os pontos dele somando quando
           o "+N" chega) e devolvido depois */
        static const char *const COR[3] = { "azul", "vermelho", "empate" };
        int vencedor = partida.duplaVencedoraMao, pontos = partida.pontosDaMao;
        int p1 = partida.mesa.pontosDupla1, p2 = partida.mesa.pontosDupla2;
        for (int d = 0; d < 3; d++) {
            partida.duplaVencedoraMao = d < 2 ? d : MAO_EMPATE;
            partida.pontosDaMao = d < 2 ? (pontos > 0 ? pontos : 1) : 0;
            /* os pontos da mao no time desta captura (o placar soma certo) */
            partida.mesa.pontosDupla1 = p1 - (vencedor == 0 ? pontos : 0) + (d == 0 ? partida.pontosDaMao : 0);
            partida.mesa.pontosDupla2 = p2 - (vencedor == 1 ? pontos : 0) + (d == 1 ? partida.pontosDaMao : 0);
            partida.tempoNoEstado = 0.0f;
            for (int k = 0; k * 0.15f < ANIMA_FIM_MAO_DURA - 0.05f; k++) {
                char nome[40];   /* o TextFormat seria sobrescrito pelo desenho do quadro */
                snprintf(nome, sizeof nome, "25_fim_da_mao_%s_%02d", COR[d], k);
                passar(k * 0.15f - partida.tempoNoEstado - 1.0f / 60.0f, LONGE);
                capturar(nome, LONGE);
            }
        }
        partida.duplaVencedoraMao = vencedor;
        partida.pontosDaMao = pontos;
        partida.mesa.pontosDupla1 = p1;
        partida.mesa.pontosDupla2 = p2;
        partida.tempoNoEstado = 1.0f;
        capturar("25_fim_da_mao", LONGE);
    }
    jogo.tela = JOGO_PARTIDA;   /* o roteiro dirige a partida direto: so para o painel aparecer */
    jogo_perguntar_saida(&jogo);
    jogo.tempoSaida = 1.0f;   /* a entrada ja acabou: o quadro inteiro sobre o jogo borrado */
    capturar("32_esc_voltar_ao_menu", LONGE);
    jogo_responder_saida(&jogo, 0);
    partida_confirmar(&partida);
    {   /* a placa encolhendo e sumindo, por cima do recolher */
        const float ts[2] = { 0.05f, 0.09f };
        for (int k = 0; k < 2; k++) {
            char nome[40];
            snprintf(nome, sizeof nome, "25_fim_da_mao_saida_%d", k);
            passar(ts[k] - partida.tempoNoEstado - 1.0f / 60.0f, LONGE);
            capturar(nome, LONGE);
        }
    }
    {   /* recolher em sequencia, a vira por ultimo e as tres batidas do
           embaralhar (os tempos dependem de quantas cartas voltam) */
        float vira = inventario_recolher_vira_inicio(&partida), emb = inventario_recolher_embaralhar_inicio(&partida);
        const float ts[11] = { 0.10f, 0.30f, 0.55f, vira + 0.12f, vira + 0.28f, emb + 0.12f, emb + 0.38f,
                               emb + 0.58f, emb + 0.80f, emb + 1.04f, emb + 1.40f };
        for (int k = 0; k < 11; k++) {
            char nome[32];
            passar(ts[k] - partida.tempoNoEstado - 1.0f / 60.0f, LONGE);
            snprintf(nome, sizeof nome, "26_recolher_%02d", k);
            capturar(nome, LONGE);
        }
    }
    {   /* a troca de estado: os 3 ultimos quadros do RECOLHENDO e os 3
           primeiros do DISTRIBUINDO, seguidos, a 60 por segundo */
        float fim = partida_tempo_recolher(&partida);
        while (partida.estado == PARTIDA_RECOLHENDO && partida.tempoNoEstado < fim - 6.5f / 60.0f)
            quadro(1.0f / 60.0f, LONGE);
        for (int k = 0; k < 10; k++) {   /* a prancha pega os 3 de cada lado da troca */
            char nome[64];
            quadro(1.0f / 60.0f, LONGE);   /* um quadro de jogo... */
            quadro(0.0f, LONGE);           /* ...e o mesmo de novo, para a captura */
            snprintf(nome, sizeof nome, "%s_28_troca_%d_%s_%.3f.png", CAPTURA_PREFIXO, k,
                     partida.estado == PARTIDA_RECOLHENDO ? "recolhendo" : "distribuindo", partida.tempoNoEstado);
            TakeScreenshot(nome);
        }
    }

    {   /* a tela de fim: com os nomes de 14 letras (sem truco) e de uma
           partida com truco e corrida (estatisticas cheias) */
        partida_iniciar(&partida);
        jogar_sozinho(0);
        capturar_fim(CAPTURA_PREFIXO "_33_fim_nomes_longos.png");
        for (unsigned semente = 1; semente < 50; semente++) {
            EstatisticasPartida e;
            int corridas = 0;
            srand(semente);
            partida_iniciar(&partida);
            jogar_sozinho(1);
            estatisticas_calcular(partida.historico, &e);
            for (int k = 0; k < 4; k++) corridas += e.corridas[k];
            if (corridas >= 2 && e.valor >= 6) break;   /* truco aceito e corridas: tudo aparece */
        }
        capturar_fim(CAPTURA_PREFIXO "_34_fim_truco_e_corrida.png");
        {   /* a aba MURAL com a caderneta da captura: aberta (rolada ate a
               partida) e rolada ate o fim */
            fim_mostrar_aba(1);
            for (int q = 0; q < 2; q++) {
                tela_comecar_desenho();
                fim_desenhar(&jogo);
                tela_terminar_desenho();
            }
            TakeScreenshot(CAPTURA_PREFIXO "_44_fim_mural.png");
            fim_rolar_mural(fim_mural_quantos());
            for (int q = 0; q < 2; q++) {
                tela_comecar_desenho();
                fim_desenhar(&jogo);
                tela_terminar_desenho();
            }
            TakeScreenshot(CAPTURA_PREFIXO "_44_fim_mural_rolado.png");
            fim_rolar_mural(-fim_mural_quantos());
            fim_mostrar_aba(0);
        }
        {   /* o VAR da partida que acabou: a ultima rodada e uma com a
               negociacao do truco */
            jogo_soltar_entrada(&jogo, 0);
            if (jogo_abrir_var(&jogo)) {
                for (int q = 0; q < 2; q++) {
                    tela_comecar_desenho();
                    var_desenhar(&jogo);
                    tela_terminar_desenho();
                }
                TakeScreenshot(CAPTURA_PREFIXO "_43_var_ultima_rodada.png");
                while (jogo.varAtual->info.qtdEventos < 3 && jogo_var_voltar(&jogo)) { }
                for (int q = 0; q < 2; q++) {
                    tela_comecar_desenho();
                    var_desenhar(&jogo);
                    tela_terminar_desenho();
                }
                TakeScreenshot(CAPTURA_PREFIXO "_43_var_com_truco.png");
                jogo_fechar_var(&jogo);
            }
        }
        {   /* de volta ao menu DEPOIS das partidas: o MURAL com os quatro
               delas em destaque (vivos), os outros com time apagados e os
               sem time neutros; abre rolado ate eles se estiverem fora */
            jogo.tela = JOGO_MENU;
            jogo.entradaPresa = 0;
            jogo_abrir_mural(&jogo);
            jogo.entradaPresa = 0;
            mural_atualizar(&jogo, (Vector2){ -100.0f, -100.0f }, 0.0f);   /* a rolagem ate os destacados */
            jogo.tempoMural = 2.0f;
            for (int q = 0; q < 2; q++) {
                borrao_comecar();
                menu_desenhar(&jogo);
                borrao_terminar();
                tela_comecar_desenho();
                borrao_desenhar(1.0f);
                DrawRectangle(0, 0, TELA_LARGURA, TELA_ALTURA, Fade(BLACK, 0.30f));
                mural_desenhar(&jogo);
                tela_terminar_desenho();
            }
            TakeScreenshot(CAPTURA_PREFIXO "_47_mural_depois_da_partida.png");
            jogo.vendoMural = 0;
        }
        {   /* os QUATRO RETRATOS desenhados pelo jogo no tamanho do VEZ DE
               (raio 170, anel de 7%), lado a lado na lousa: a base de cada
               busto no circulo, para conferir de perto */
            for (int q = 0; q < 2; q++) {
                tela_comecar_desenho();
                ClearBackground((Color){ 34, 42, 38, 255 });
                for (int s = 0; s < 4; s++)
                    retrato_desenhar_ex(s, partida_nome_padrao(s), (Vector2){ 240.0f + s * 480.0f, 540.0f }, 170.0f, 12.0f,
                                        1.0f);
                tela_terminar_desenho();
            }
            TakeScreenshot(CAPTURA_PREFIXO "_48_retratos_vez_de.png");
        }
        {   /* a frase de vitoria: uma partida que o azul vence, uma que o
               vermelho vence (os nomes de 14 letras de sempre) e o pior caso
               do nome, 14 letras W (a mais larga da fonte de titulo) nos dois
               times: tem que encolher e caber na largura do quadro */
            const char *arquivos[2] = { CAPTURA_PREFIXO "_46_fim_vitoria_azul.png",
                                        CAPTURA_PREFIXO "_46_fim_vitoria_vermelho.png" };
            for (int alvo = 0; alvo < 2; alvo++)
                for (unsigned semente = 100; semente < 200; semente++) {
                    srand(semente);
                    partida_iniciar(&partida);
                    jogar_sozinho(0);
                    if (partida.duplaVencedoraPartida == alvo) {
                        capturar_fim(arquivos[alvo]);
                        break;
                    }
                }
            {
                const char times[2][NOME_TAMANHO] = { "WWWWWWWWWWWWWW", "WWWWWWWWWWWWWW" };
                const char jogadores[4][NOME_TAMANHO] = { "Maximiliano Jr", "Bernadete Lima", "Cristóvão Paes",
                                                          "Washington Sol" };
                partida_definir_nomes(times, jogadores);
                srand(100);
                partida_iniciar(&partida);
                jogar_sozinho(0);
                capturar_fim(CAPTURA_PREFIXO "_46_fim_nome_mais_largo.png");
                {   /* o PLACAR com os dois times em 14 W, no assento da vez e
                       visto do assento 1 */
                    srand(100);
                    partida_iniciar(&partida);
                    quadro(1.0f / 60.0f, LONGE);
                    abrir();
                    passar(1.2f, LONGE);
                    capturar("49_placar_14W_vez", LONGE);
                    outroVisto = 1;
                    capturar("49_placar_14W_assento1", LONGE);
                    outroVisto = -1;
                    /* A TROCA DE FUNDO: cada assento tem a sua parede
                       (fundo/ambiente_N.png). Joga a carta da vez e
                       fotografa a troca inteira a cada 0,1 s (pouso,
                       cobertura entrando, giro com o VEZ DE, chegada): a
                       parede nova entra no meio do giro, com a cena borrada
                       e o painel na frente */
                    jogar(0);
                    for (int k = 0; k < 26; k++) {
                        char nome[40];
                        snprintf(nome, sizeof nome, "50_troca_fundo_%02d", k);
                        capturar(nome, LONGE);
                        passar(0.1f - 1.0f / 60.0f, LONGE);
                    }
                    /* o FUNDO GIRANDO COM A MESA: do assento 0 para o 1 e do 3
                       para o 0 (a volta), quadro a quadro */
                    srand(100);
                    partida_iniciar(&partida);
                    quadro(1.0f / 60.0f, LONGE);
                    abrir();
                    ate_a_vez_de(0);
                    fotografar_giro("51_giro_0_1");
                    abrir();
                    ate_a_vez_de(3);
                    fotografar_giro("52_giro_3_0");
                    /* o SENTIDO CONTRARIO: o 0 pede truco, o 1 aceita e a
                       camera volta do 1 para o 0 (o giro diminui) */
                    abrir();
                    ate_a_vez_de(0);
                    passar(partida_trava(&partida) - partida.tempoNoEstado + 0.03f, LONGE);
                    partida_pedir_truco(&partida);
                    for (int i = 0; i < 900 && partida.estado != PARTIDA_RESPOSTA; i++) {
                        quadro(1.0f / 60.0f, LONGE);
                        if (partida.estado == PARTIDA_COBERTURA_RESPOSTA && partida.tempoNoEstado >= partida_trava(&partida))
                            partida_confirmar(&partida);
                    }
                    passar(partida_trava(&partida) - partida.tempoNoEstado + 0.03f, LONGE);
                    partida_responder(&partida, RESPOSTA_ACEITAR);
                    fotografar_giro_ex("53_giro_1_0", 0);
                    {   /* o custo do panorama: 120 quadros com o borrao no
                           maximo e 120 parado (a janela tem VSYNC: 60 por
                           segundo da 2,0 s) */
                        double t0, t1, t2;
                        forcaDoGiro = 1.0f;
                        t0 = GetTime();
                        for (int i = 0; i < 120; i++) quadro(0.0f, LONGE);
                        forcaDoGiro = 0.0f;
                        t1 = GetTime();
                        for (int i = 0; i < 120; i++) quadro(0.0f, LONGE);
                        t2 = GetTime();
                        TraceLog(LOG_INFO, "CAPTURA: 120 quadros com o borrao do giro em %.2f s; parado em %.2f s", t1 - t0, t2 - t1);
                    }
                    TraceLog(LOG_INFO, "CAPTURA: placar de %d px; nome de 14 W a 34 px: %.0f px de largura", (int)HUD_PLACAR.width,
                             ui_medir(FONTE_TITULO, times[0], 34.0f, 1.0f).x);
                }
                {   /* o tamanho a que o nome encolheu (a mesma conta da tela_fim.c) */
                    float livre = fim_area_quadro().width - 2.0f * TEMA_TITULO_CONTORNO;
                    float w = ui_medir(FONTE_TITULO, times[0], 116.0f, 1.0f).x;
                    TraceLog(LOG_INFO, "CAPTURA: nome de 14 W: %.0f px de largura a 116; na tela com %.1f px (minimo %.0f)", w,
                             w > livre ? 116.0f * livre / w : 116.0f, TEMA_TEXTO_MIN);
                }
            }
        }
    }
    cadgui_fechar();
    times_gui_fechar();
    fundo_mesa_encerrar();
    borrao_encerrar();
    cartas_mesa_encerrar();
    recursos_descarregar();
    tela_encerrar();
    CloseWindow();
    return 0;
}
