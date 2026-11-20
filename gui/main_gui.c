/*
 * main_gui.c - ponto de entrada da interface grafica do Truco no Bar do Pato.
 *
 * Os modulos de src/ continuam donos das regras e partida_gui.c e dono do
 * fluxo (a maquina de estados). Este arquivo so le o mouse e o teclado,
 * avisa a partida e desenha o estado que ela tem.
 */
#include <math.h>     /* sinf, para o pulso do realce */
#include <stdio.h>    /* snprintf */
#include <stdlib.h>   /* srand, atoi */
#include <string.h>   /* strcmp */
#include <time.h>     /* time */

#include "raylib.h"
#include "tela.h"
#include "recursos.h"
#include "fundo_mesa.h"
#include "objetos_mesa.h"
#include "layout_mesa.h"
#include "cartas_mesa.h"
#include "desenho_cartas.h"
#include "hud.h"
#include "conferencia.h"
#include "partida_gui.h"
#include "telas_partida.h"

/* Tamanho inicial pensado para caber em notebooks; o minimo e metade da
   resolucao logica, abaixo disso as cartas e textos ficam pequenos demais. */
#define JANELA_LARGURA_INICIAL 1280
#define JANELA_ALTURA_INICIAL   720
#define JANELA_LARGURA_MINIMA   960
#define JANELA_ALTURA_MINIMA    540

/* static: a partida nunca pode ser copiada (ver partida_gui.h) e assim vive
   o programa inteiro num lugar so. */
static PartidaGui partida;

static HudDados dados_do_hud(void) {
    HudDados d = { 0 };
    char nome[16];
    int proximo = 0;
    int travaPassou = partida.tempoNoEstado >= PARTIDA_TEMPO_TRAVA;

    d.pontos[0] = partida_pontos(&partida, 0);
    d.pontos[1] = partida_pontos(&partida, 1);
    d.valorMao = partida.mao.aposta.valor;
    for (int i = 0; i < 3; i++) d.resultados[i] = partida.mao.resultados[i];
    d.vira = partida.mesa.vira;
    d.valorPedido = partida.mao.aposta.pedido;   /* 0 sem pedido pendente */

    /* Ativo so quando o modulo aceita o pedido (testado numa copia) e a
       trava passou: o botao acende junto com o momento em que vale clicar. */
    d.resposta = (partida.estado == PARTIDA_RESPOSTA);
    d.pedirAtivo = partida_pode_pedir(&partida, &proximo) && travaPassou;
    d.respostaAtiva = d.resposta && travaPassou;
    d.varAtivo = 0;   /* VAR na Etapa 4 */

    /* Cinza, o rotulo ainda mostra o proximo valor que existe ("PEDIR SEIS"
       quando so a outra dupla pode pedir); no maximo, nao ha o que pedir. */
    if (proximo == 0) proximo = partida_proximo_valor(&partida);
    if (proximo > 0) {
        partida_nome_do_valor(proximo, nome, (int)sizeof nome);
        snprintf(d.rotuloPedir, sizeof d.rotuloPedir, "PEDIR %s", nome);
    } else if (mao_terminou(&partida.mao)) {
        /* Mao encerrada (corrida, fim de mao): o modulo recusa qualquer
           pedido, mas nao porque a mao esta no maximo. */
        snprintf(d.rotuloPedir, sizeof d.rotuloPedir, "PEDIR TRUCO");
    } else {
        snprintf(d.rotuloPedir, sizeof d.rotuloPedir, "NO MÁXIMO");
    }
    return d;
}

/* Cliques e ESPACO vao para a partida, que decide se aceita (travas). Uma
   acao por quadro: o clique que tira a cobertura nao pode jogar uma carta
   no mesmo quadro. */
static void tratar_entrada(float dt) {
    Vector2 mouse = tela_mouse();
    int clique = IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
    int espaco = IsKeyPressed(KEY_SPACE);
    int vez = (partida.estado == PARTIDA_VEZ_DO_JOGADOR);
    int qtd = partida.mesa.jogadores[partida.assentoDaVez].qtdCartas;
    int sob = vez ? desenho_mao_carta_sob(qtd, mouse) : -1;
    HudDados hud = dados_do_hud();
    HudAcao acao = hud_atualizar(&hud, mouse, dt);

    /* A maozinha aparece sobre o que da para clicar: carta na vez ou botao
       ativo. Na resposta as cartas so se olham. */
    SetMouseCursor((sob >= 0 || hud_mouse_sobre_botao()) ? MOUSE_CURSOR_POINTING_HAND : MOUSE_CURSOR_DEFAULT);

    switch (partida.estado) {
    case PARTIDA_VEZ_DO_JOGADOR:
        if (acao == HUD_PEDIR_TRUCO) {
            partida_pedir_truco(&partida);
        } else if (clique && sob >= 0 && partida_jogar_carta(&partida, sob)) {
            /* O voo parte do lugar da carta na mao ANTES de ela sair (qtd
               e sob ainda sao de antes da jogada). */
            /* O voo termina exatamente onde a mesa vai desenhar a carta. */
            const CartaNaMesa *jogada = &partida.naMesa[partida.qtdNaMesa - 1];
            float giro = layout_angulo_do_assento(jogada->assento), largura, graus;
            Vector2 destino;
            cartas_mesa_destino(jogada->assento, cartas_mesa_pouso_padrao(jogada->carta, jogada->assento), giro,
                                &destino, &largura, &graus);
            desenho_voo_iniciar(jogada->carta, sob, qtd, destino, largura, graus);
            desenho_mao_retirar(sob, qtd);
        }
        break;
    case PARTIDA_RESPOSTA:
        /* So os botoes respondem: um clique solto ou ESPACO nao pode
           aceitar um truco sem querer. */
        if (acao == HUD_ACEITAR) partida_responder(&partida, RESPOSTA_ACEITAR);
        if (acao == HUD_AUMENTAR) partida_responder(&partida, RESPOSTA_AUMENTAR);
        if (acao == HUD_CORRER) partida_responder(&partida, RESPOSTA_CORRER);
        break;
    default:
        if (clique || espaco) partida_confirmar(&partida);
        break;
    }
}

/* O realce vale da apuracao ate a mesa ser limpa (rodada ou mao nova):
   nas telas de fim, a ultima rodada continua mostrando quem ganhou. A
   partida marca destaque -1 quando nao ha nada para realcar. */
static RealceCarta realce_da_carta(int indice) {
    if (partida.destaque[0] < 0) return REALCE_NENHUM;
    if (indice == partida.destaque[0] || indice == partida.destaque[1]) return REALCE_DESTAQUE;
    return REALCE_APAGADA;
}

/* Na apuracao o realce surge em 0,2 s e depois pulsa devagar, para chamar
   o olho; nas telas de fim fica parado. */
static float intensidade_do_realce(void) {
    float t = partida.tempoNoEstado;
    if (partida.estado != PARTIDA_APURANDO) return 1.0f;
    if (t < 0.2f) return t / 0.2f;
    return 0.8f + 0.2f * cosf((t - 0.2f) * 2.0f * PI * 1.5f);
}

/* Resultado da rodada visto por quem esta na camera: a mesma dupla e "Nos"
   para um e "Eles" para o outro, como no placar. */
static ResultadoVisto resultado_visto(int visto) {
    if (partida.resultadoRodada == EMPATE) return RODADA_EMPATE;
    return (partida.resultadoRodada == visto % 2) ? RODADA_NOS : RODADA_ELES;
}

/* "Seu Bigode e Tonhao": dupla interna d = assentos d e d+2. */
static void nomes_da_dupla(int dupla, char *saida, int tamanho) {
    snprintf(saida, (size_t)tamanho, "%s e %s", partida_nome(dupla), partida_nome(dupla + 2));
}

/* Vira em destaque. PROVISORIO ate o kit de animacao (anima.h, commit dos
   efeitos): as curvas ficam aqui por enquanto.
   - inicio de cada mao: estouro (cresce com folga e volta, halo dourado
     que se espalha e some), 0,9 s;
   - inicio de cada vez: uma pulsada curta, 0,4 s.
   Nos dois casos o relogio e o tempo real (tempoVira, somado no laco). */
#define VIRA_TEMPO_ESTOURO 0.9f
#define VIRA_TEMPO_PULSO   0.4f
#define VIRA_BRILHO_BASE   0.35f   /* brilho discreto de sempre */

static enum { VIRA_PARADA, VIRA_ESTOURO, VIRA_PULSO } animacaoVira = VIRA_PARADA;
static float tempoVira;
static int revelarNaProximaVez = 1;   /* a primeira vez da partida revela */

static float suave_com_folga(float t) {
    /* easeOutBack: passa um pouco do fim e volta, como um estouro */
    const float c1 = 1.70158f, c3 = c1 + 1.0f;
    float u = t - 1.0f;
    return 1.0f + c3 * u * u * u + c1 * u * u;
}

/* Chamado uma vez por quadro, depois da partida andar. A mao nova so e
   revelada quando a cobertura sai (antes disso a mesa esta tapada). */
static void atualizar_vira(int estadoAntes, float dt) {
    int estado = partida.estado;
    if (estado == PARTIDA_INICIO_MAO || estado == PARTIDA_FIM_MAO || estado == PARTIDA_FIM_PARTIDA)
        revelarNaProximaVez = 1;
    if (estado == PARTIDA_VEZ_DO_JOGADOR && estadoAntes != PARTIDA_VEZ_DO_JOGADOR) {
        animacaoVira = revelarNaProximaVez ? VIRA_ESTOURO : VIRA_PULSO;
        revelarNaProximaVez = 0;
        tempoVira = 0.0f;
    }
    tempoVira += dt;
    if (animacaoVira == VIRA_ESTOURO && tempoVira >= VIRA_TEMPO_ESTOURO) animacaoVira = VIRA_PARADA;
    if (animacaoVira == VIRA_PULSO && tempoVira >= VIRA_TEMPO_PULSO) animacaoVira = VIRA_PARADA;
}

static void destaque_da_vira(MesaTela *m) {
    m->viraEscala = 1.0f;
    m->viraBrilho = VIRA_BRILHO_BASE;
    m->viraEstouro = -1.0f;
    if (animacaoVira == VIRA_ESTOURO) {
        float t = tempoVira / VIRA_TEMPO_ESTOURO;
        float cresce = tempoVira < 0.45f ? tempoVira / 0.45f : 1.0f;
        /* de 70% ao tamanho normal passando de leve (folga do easeOutBack) */
        m->viraEscala = 0.7f + 0.3f * suave_com_folga(cresce);
        m->viraBrilho = VIRA_BRILHO_BASE + (1.0f - VIRA_BRILHO_BASE) * (1.0f - t);
        m->viraEstouro = t;
    } else if (animacaoVira == VIRA_PULSO) {
        float s = sinf(PI * tempoVira / VIRA_TEMPO_PULSO);   /* 0 -> 1 -> 0 */
        m->viraEscala = 1.0f + (CARTAS_MESA_VIRA_PULSO - 1.0f) * s;
        m->viraBrilho = VIRA_BRILHO_BASE + 0.45f * s;
    }
}

static void desenhar_mesa(void) {
    int visto = partida_assento_visto(&partida);
    int visivel = partida_mao_visivel(&partida);
    const Jogador *j = partida.mesa.jogadores;
    HudDados hud = dados_do_hud();
    int voando = (partida.estado == PARTIDA_CARTA_VOANDO);
    float intensidade = intensidade_do_realce();

    /* Fundo: a mesa pela camera virtual de quem ve. Sentido anti-horario:
       a direita e o proximo assento, a frente o parceiro, a esquerda o
       anterior (CLAUDE.md). */
    fundo_mesa_desenhar(layout_angulo_do_assento(visto));
    /* Copo, petisqueira, garrafa e porta-guardanapos presos ao tampo: deslizam em
       volta quando a camera gira. Antes das cartas: nao se encostam. */
    objetos_mesa_desenhar(layout_angulo_do_assento(visto));

    /* Cartas da mesa em perspectiva (leques nas bordas; vira, monte e
       jogadas no centro), do fundo para a frente. Cada jogada fica do lado
       de quem a jogou, em volta da vira, e gira com a camera. Durante o voo a ultima ainda nao chegou: ela e
       desenhada pelo voo, por cima. */
    {
        CartaJogadaTela jogadas[TOTAL_CARTAS];
        MesaTela m = { 0 };
        for (int s = 0; s < 4; s++) m.qtdCartas[s] = j[s].qtdCartas;
        m.visto = visto;
        m.vira = partida.mesa.vira;
        m.temVira = 1;
        m.qtdMonte = MONTE_CAMADAS;
        m.abre = partida.mao.jogador_abre;
        m.semente = (unsigned)partida.mesa.numeroDaRodada;   /* numero da MAO (nome enganoso) */
        m.qtdJogadas = partida.qtdNaMesa - (voando ? 1 : 0);
        for (int i = 0; i < m.qtdJogadas; i++) {
            jogadas[i].carta = partida.naMesa[i].carta;
            jogadas[i].assento = partida.naMesa[i].assento;
            jogadas[i].pouso = cartas_mesa_pouso_padrao(jogadas[i].carta, jogadas[i].assento);
            jogadas[i].realce = realce_da_carta(i);
            /* A ultima carta acabou de pousar: a pausa do pouso conta o
               tempo da batidinha e do anel de luz. */
            jogadas[i].desdePouso = (partida.estado == PARTIDA_POUSO && i == partida.qtdNaMesa - 1)
                                        ? partida.tempoNoEstado : -1.0f;
        }
        m.jogadas = jogadas;
        m.intensidadeRealce = intensidade;
        destaque_da_vira(&m);
        cartas_mesa_desenhar(&m, layout_angulo_do_assento(visto));
    }

    /* Camada 5. Privacidade: so quem esta na vez ve a propria mao; nas
       outras telas todos olham, entao a mao aparece como versos. */
    if (visivel >= 0) desenho_mao(j[visivel].mao, j[visivel].qtdCartas);
    else desenho_mao_versos(j[visto].qtdCartas);

    /* Depois da mao: a carta sai de dentro dela e passa por cima. */
    if (voando) desenho_voo();

    hud_desenhar(&hud, visto);   /* camada 6 */
}

static void desenhar_estado(void) {
    int visto = partida_assento_visto(&partida);
    char nomes[96];
    char valor[16];

    switch (partida.estado) {
    case PARTIDA_INICIO_MAO:
        /* Dura um quadro so (distribui e ja vai para a cobertura); a tela
           fica coberta para a mao nova nunca aparecer descoberta. */
        DrawRectangle(0, 0, TELA_LARGURA, TELA_ALTURA, BLACK);
        break;
    case PARTIDA_COBERTURA:
        desenhar_mesa();
        telas_cobertura(visto, partida_nome(visto), partida.tempoNoEstado, PARTIDA_TEMPO_TRAVA);
        break;
    case PARTIDA_APURANDO:
        desenhar_mesa();
        telas_resultado_rodada(resultado_visto(visto), partida.tempoNoEstado);
        break;
    case PARTIDA_ANUNCIO_PEDIDO:
        desenhar_mesa();
        partida_nome_do_valor(partida.mao.aposta.pedido, valor, (int)sizeof valor);
        telas_anuncio_pedido(partida_nome(partida.assentoPediu), valor, partida.tempoNoEstado);
        break;
    case PARTIDA_COBERTURA_RESPOSTA:
        desenhar_mesa();
        partida_nome_do_valor(partida.mao.aposta.pedido, valor, (int)sizeof valor);
        telas_cobertura_resposta(visto, partida_nome(visto), partida_nome(partida.assentoPediu), valor,
                                 partida.tempoNoEstado, PARTIDA_TEMPO_TRAVA);
        break;
    case PARTIDA_RESPOSTA:
        desenhar_mesa();
        partida_nome_do_valor(partida.mao.aposta.pedido, valor, (int)sizeof valor);
        telas_pedido_pendente(partida_nome(partida.assentoPediu), valor);
        break;
    case PARTIDA_FIM_MAO:
        desenhar_mesa();
        if (partida.duplaVencedoraMao == 0 || partida.duplaVencedoraMao == 1) {
            char correu[96];
            nomes_da_dupla(partida.duplaVencedoraMao, nomes, (int)sizeof nomes);
            if (partida.assentoCorreu >= 0) nomes_da_dupla(partida.assentoCorreu % 2, correu, (int)sizeof correu);
            telas_fim_mao(nomes, partida.assentoCorreu >= 0 ? correu : NULL, partida.pontosDaMao,
                          partida.tempoNoEstado, PARTIDA_TEMPO_TRAVA);
        } else {
            telas_fim_mao(NULL, NULL, 0, partida.tempoNoEstado, PARTIDA_TEMPO_TRAVA);
        }
        break;
    case PARTIDA_FIM_PARTIDA: {
        int d = partida.duplaVencedoraPartida;
        nomes_da_dupla(d, nomes, (int)sizeof nomes);
        telas_fim_partida(d, partida_nome(d), d + 2, partida_nome(d + 2), nomes,
                          partida_pontos(&partida, d), partida_pontos(&partida, 1 - d),
                          partida.tempoNoEstado, PARTIDA_TEMPO_TRAVA);
        break;
    }
    default:
        desenhar_mesa();
        break;
    }
}

/* PROVISORIO: atalho de teste para chegar logo ao fim de partida.
   "make -C gui run ARGS='--placar 11 11'" comeca com 11 x 11 (dupla de
   Seu Bigode x dupla de Dona Marlene). Tirar antes da entrega. */
static void placar_de_teste(int argc, char **argv) {
    for (int i = 1; i + 2 < argc; i++) {   /* --placar precisa de mais dois */
        if (strcmp(argv[i], "--placar") == 0) {
            int a = atoi(argv[i + 1]), b = atoi(argv[i + 2]);
            /* Abaixo de 12: com 12 a partida ja teria acabado. */
            if (a < 0 || b < 0 || a >= PONTOS_PARA_VENCER || b >= PONTOS_PARA_VENCER) {
                TraceLog(LOG_WARNING, "PROVISORIO: --placar precisa de dois numeros de 0 a %d",
                         PONTOS_PARA_VENCER - 1);
                return;
            }
            partida.mesa.pontosDupla1 = a;   /* dupla interna 0 */
            partida.mesa.pontosDupla2 = b;   /* dupla interna 1 */
            TraceLog(LOG_INFO, "PROVISORIO: partida comeca com %d x %d", a, b);
            return;
        }
    }
}

int main(int argc, char **argv) {
    /* O baralho embaralha com rand(); sem semente cada partida seria igual. */
    srand((unsigned)time(NULL));

    /* As flags precisam vir antes do InitWindow: MSAA e HIGHDPI so valem na
       criacao do contexto. HIGHDPI evita a imagem borrada/pixelada em telas
       Retina; VSYNC evita "rasgos" na animacao. */
    SetConfigFlags(FLAG_MSAA_4X_HINT | FLAG_WINDOW_HIGHDPI |
                   FLAG_VSYNC_HINT | FLAG_WINDOW_RESIZABLE);
    InitWindow(JANELA_LARGURA_INICIAL, JANELA_ALTURA_INICIAL, "Truco no Bar do Pato");
    SetWindowMinSize(JANELA_LARGURA_MINIMA, JANELA_ALTURA_MINIMA);

    /* Esc vai ser usado para fechar menus; nao pode encerrar a partida. */
    SetExitKey(KEY_NULL);

    tela_iniciar();
    recursos_carregar();
    cartas_mesa_iniciar();   /* atlas das 40 faces e do verso */
    fundo_mesa_iniciar();    /* tampo visto de cima (arquivo ou gerado) */
    conferir_posicoes();
    partida_iniciar(&partida);
    placar_de_teste(argc, argv);   /* PROVISORIO */

    while (!WindowShouldClose()) {
        float dt = GetFrameTime();
        int qtdVez;
        int estadoAntes = partida.estado;

        if (IsKeyPressed(KEY_F11)) tela_alternar_tela_cheia();
        tratar_entrada(dt);
        partida_atualizar(&partida, dt);
        atualizar_vira(estadoAntes, dt);

        /* O destaque da mao so anda na vez; fora dela volta tudo ao lugar
           (quantidade 0 zera), para o proximo jogador nao herdar uma carta
           levantada. */
        qtdVez = partida.mesa.jogadores[partida.assentoDaVez].qtdCartas;
        desenho_mao_atualizar(partida.estado == PARTIDA_VEZ_DO_JOGADOR ? qtdVez : 0, tela_mouse(), dt);
        desenho_voo_atualizar(dt);
        /* A mao na tela e sempre a de quem a camera mostra (de frente ou
           em versos): as que sobraram deslizam durante o voo. */
        desenho_mao_deslizar(partida.mesa.jogadores[partida_assento_visto(&partida)].qtdCartas, dt);

        tela_comecar_desenho();
        desenhar_estado();
        tela_terminar_desenho();
    }

    fundo_mesa_encerrar();
    cartas_mesa_encerrar();
    recursos_descarregar();
    tela_encerrar();
    CloseWindow();
    return 0;
}
