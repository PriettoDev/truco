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
#include "raymath.h"   /* Vector3Add... (poses da mao) */
#include "tela.h"
#include "recursos.h"
#include "fundo_mesa.h"
#include "borrao.h"
#include "sons_partida.h"
#include "objetos_mesa.h"
#include "layout_mesa.h"
#include "cartas_mesa.h"
#include "desenho_cartas.h"
#include "hud.h"
#include "botoes_partida.h"
#include "conferencia.h"
#include "partida_gui.h"
#include "telas_partida.h"
#include "leitura.h"
#include "tela_abertura.h"
#include "som.h"
#include "tela_var.h"
#include "bar.h"
#include "inventario.h"
#include "anima.h"
#include "distribuicao.h"
#include "cena.h"
#include "recolhimento.h"
#include "jogo.h"
#include "tela_menu.h"
#include "tela_fim.h"
#include "tema.h"
#include "ui.h"
#include "crachas.h"
#include "caderneta_gui.h"
#include "salvamento.h"      /* ARQUIVO_PARTIDA, o nome do arquivo do terminal */
#include "times_gui.h"
#include "tela_mural.h"

/* Tamanho inicial pensado para caber em notebooks; o minimo e metade da
   resolucao logica, abaixo disso as cartas e textos ficam pequenos demais. */
#define JANELA_LARGURA_INICIAL 1280
#define JANELA_ALTURA_INICIAL   720
#define JANELA_LARGURA_MINIMA   960
#define JANELA_ALTURA_MINIMA    540

/* static: a partida nunca pode ser copiada (ver partida_gui.h) e assim vive
   o programa inteiro num lugar so. */
static PartidaGui partida;
/* As telas acima da partida (menu, abertura, partida, fim): jogo.c. */
static Jogo jogo;

/* O painel das cartas mais fortes acompanha a vira da mesa (0 de face, 1
   de costas): vira de costas quando ela entra no monte no fim da mao, fica
   assim na distribuicao e vira de face quando ela pousa. */
static float vira_de_costas_no_painel(void) {
    float t = partida.tempoNoEstado;
    if (partida.estado == PARTIDA_INICIO_MAO) return 1.0f;
    if (partida.estado == PARTIDA_DISTRIBUINDO) return 1.0f - anima_trecho(t, DIST_VIRA_POUSA, ANIMA_HUD_VIRAR);
    if (partida.estado == PARTIDA_RECOLHENDO) {
        /* a vira fica rente ao monte em 60% do caminho dela (recolhimento_vira) */
        float entra = inventario_recolher_vira_inicio(&partida) + 0.6f * ANIMA_RECOLHER_VIRA;
        return anima_trecho(t, entra, ANIMA_HUD_VIRAR);
    }
    return 0.0f;
}

/* Quanto o fim da mao durou (o clique adianta): a saida da placa e os
   pontos do placar partem dai. */
static float fimMaoDurou;

static HudDados dados_do_hud(void) {
    HudDados d = { 0 };
    char nome[16];
    EstadoPartida e = partida.estado;
    int proximo = 0;

    /* Placar fixo por time (azul a esquerda), com os nomes digitados; o
       jogador da vez em destaque (quem joga, quem responde ou quem pediu). */
    d.times[0] = partida_nome_do_time(0);
    d.times[1] = partida_nome_do_time(1);
    for (int s = 0; s < 4; s++) d.jogadores[s] = partida_nome(s);
    d.daVez = (e == PARTIDA_DISTRIBUINDO || e == PARTIDA_RECOLHENDO || e == PARTIDA_APURANDO || e == PARTIDA_FIM_MAO ||
               e == PARTIDA_FIM_PARTIDA || e == PARTIDA_INICIO_MAO) ? -1 : partida_assento_visto(&partida);
    d.tempo = (float)GetTime();
    /* ORDEM DA RODADA: a fila da mesa e quem ja jogou. O destaque e o
       primeiro da fila que ainda nao jogou (quem joga agora, ou logo depois
       do pouso); num pedido, quem responde. Fora da rodada (distribuir,
       apurar, fim), ninguem. */
    d.qtdOrdem = partida_ordem_da_rodada(&partida, d.ordem);
    d.destaque = -1;
    for (int k = 0; k < d.qtdOrdem; k++) d.jogou[k] = partida_ja_jogou(&partida, d.ordem[k]);
    if (e == PARTIDA_ANUNCIO_PEDIDO || e == PARTIDA_COBERTURA_RESPOSTA || e == PARTIDA_RESPOSTA) {
        d.destaque = partida.assentoResponde;
    } else if (e == PARTIDA_COBERTURA || e == PARTIDA_VEZ_DO_JOGADOR || e == PARTIDA_CARTA_VOANDO || e == PARTIDA_POUSO) {
        int k = 0;
        while (k < d.qtdOrdem && d.jogou[k]) k++;
        if (k < d.qtdOrdem) d.destaque = d.ordem[k];
    }
    d.pontos[0] = partida_pontos(&partida, 0);
    d.pontos[1] = partida_pontos(&partida, 1);
    {   /* FIM DA MAO: os pontos do time so SOMAM quando o "+N" chega ao
           placar (o modulo ja somou), e ai pulsam; se o clique adiantou
           antes da chegada, somam e pulsam no comeco do estado seguinte */
        int dv = partida.duplaVencedoraMao;
        if ((dv == 0 || dv == 1) && partida.pontosDaMao > 0) {
            float desde = -1.0f;
            if (e == PARTIDA_FIM_MAO) {
                if (partida.tempoNoEstado < ANIMA_FIM_MAO_CHEGA) d.pontos[dv] -= partida.pontosDaMao;
                else desde = partida.tempoNoEstado - ANIMA_FIM_MAO_CHEGA;
            } else if (e == PARTIDA_RECOLHENDO || e == PARTIDA_FIM_PARTIDA) {
                desde = fimMaoDurou < ANIMA_FIM_MAO_CHEGA ? partida.tempoNoEstado
                                                          : partida.tempoNoEstado + fimMaoDurou - ANIMA_FIM_MAO_CHEGA;
            }
            if (desde >= 0.0f && desde < ANIMA_FIM_MAO_PULSO) d.pontosPulso[dv] = 1.0f - desde / ANIMA_FIM_MAO_PULSO;
            if (d.pontos[dv] < 0) d.pontos[dv] = 0;
        }
    }
    d.valorMao = partida.mao.aposta.valor;
    for (int i = 0; i < 3; i++) d.resultados[i] = partida.mao.resultados[i];
    d.vira = partida.mesa.vira;
    /* A vira so aparece no painel quando pousa na mesa. */
    d.viraVersos = vira_de_costas_no_painel();
    d.bolinhasAlfa = partida.estado == PARTIDA_RECOLHENDO ? 1.0f - anima_trecho(partida.tempoNoEstado, 0.0f, ANIMA_HUD_APAGAR)
                                                          : 1.0f;
    d.valorPedido = partida.mao.aposta.pedido;   /* 0 sem pedido pendente */
    d.semBotoes = (e == PARTIDA_FIM_MAO || e == PARTIDA_FIM_PARTIDA);
    /* o VALE pulsa quando o letreiro do pedido chega nele (fim da saida) */
    d.valePulso = 0.0f;
    if (e == PARTIDA_ANUNCIO_PEDIDO) {
        float k = (partida.tempoNoEstado - partida_anuncio_saida(&partida) - ANIMA_GRITO_SAIDA) / ANIMA_GRITO_VALE;
        if (k >= 0.0f && k < 1.0f) d.valePulso = 1.0f - k;
    }

    /* O que acende e o que cada botao faz: botoes_partida.c (o teste aperta
       cada botao aceso). Na resposta, PEDIR MAIS aparece quando o modulo
       aceita o pedido (testado numa copia) e acende com os outros. */
    {
        int aceso[BOTAO_QTD];
        botoes_acesos(&jogo, aceso);
        d.resposta = (partida.estado == PARTIDA_RESPOSTA);
        d.pedirAtivo = partida_pode_pedir(&partida, &proximo);
        if (!d.resposta) d.pedirAtivo = aceso[BOTAO_PEDIR];
        d.respostaAtiva = aceso[BOTAO_ACEITAR];
        d.varAtivo = aceso[BOTAO_VAR];
    }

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

    /* Todo botao aceso faz o que diz, em qualquer estado (botoes_partida.c:
       na vez e na resposta). Uma acao por quadro: o clique no botao nao
       joga carta nem confirma nada. */
    if (acao != HUD_NENHUMA) {
        botoes_apertar(&jogo, (BotaoPartida)acao);
        return;
    }
    switch (partida.estado) {
    case PARTIDA_VEZ_DO_JOGADOR:
        if (clique && sob >= 0 && partida_jogar_carta(&partida, sob)) {
            /* O voo parte do lugar da carta na mao ANTES de ela sair (qtd
               e sob ainda sao de antes da jogada) e termina na pose exata da
               carta pousada: um objeto so (cartas_mesa_voo_*). */
            const CartaNaMesa *jogada = &partida.naMesa[partida.qtdNaMesa - 1];
            cartas_mesa_voo_iniciar(jogada->carta, desenho_mao_area_carta(sob, qtd),
                                    layout_angulo_do_assento(jogada->assento), jogada->assento,
                                    cartas_mesa_pouso_padrao(jogada->carta, jogada->assento));
            desenho_mao_retirar(sob, qtd);
        }
        break;
    case PARTIDA_DISTRIBUINDO:
    case PARTIDA_RECOLHENDO:
    case PARTIDA_ANUNCIO_PEDIDO:
        /* Clique ou ESPACO so pulam a animacao (no anuncio, so a
           permanencia, direto para a saida): a tela que vem depois comeca
           do zero, com a trava dela. */
        if (clique || espaco) partida_pular_animacao(&partida);
        break;
    case PARTIDA_RESPOSTA:
        /* So os botoes respondem (tratados acima): um clique solto ou
           ESPACO nao pode aceitar um truco sem querer. */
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

/* Vira em destaque (curvas em anima.h):
   - quando ela pousa no monte na distribuicao (ou quando a distribuicao e
     pulada): estouro (cresce com folga e volta, halo dourado que se
     espalha e some), 0,9 s;
   - inicio de cada vez: uma pulsada curta, 0,4 s.
   Em ambos os casos o relogio e o tempo real (tempoVira, somado no laco). */
#define VIRA_TEMPO_ESTOURO 0.9f
#define VIRA_TEMPO_PULSO   0.4f
#define VIRA_BRILHO_BASE   0.35f   /* brilho discreto de sempre */

static enum { VIRA_PARADA, VIRA_ESTOURO, VIRA_PULSO } animacaoVira = VIRA_PARADA;
static float tempoVira;
static int viraRevelada = 1;   /* 0 do comeco da distribuicao ate a vira pousar */

/* Chamado uma vez por quadro, depois da partida andar. */
static void atualizar_vira(int estadoAntes, float dt) {
    int estado = partida.estado;
    if (estado == PARTIDA_DISTRIBUINDO && estadoAntes != PARTIDA_DISTRIBUINDO) viraRevelada = 0;
    if (!viraRevelada && (estado != PARTIDA_DISTRIBUINDO || partida.tempoNoEstado >= DIST_VIRA_POUSA)) {
        animacaoVira = VIRA_ESTOURO;
        tempoVira = 0.0f;
        viraRevelada = 1;
    }
    if (estado == PARTIDA_VEZ_DO_JOGADOR && estadoAntes != PARTIDA_VEZ_DO_JOGADOR && animacaoVira != VIRA_ESTOURO) {
        animacaoVira = VIRA_PULSO;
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
        m->viraEscala = 0.7f + 0.3f * anima_com_folga(cresce);
        m->viraBrilho = VIRA_BRILHO_BASE + (1.0f - VIRA_BRILHO_BASE) * (1.0f - t);
        m->viraEstouro = t;
    } else if (animacaoVira == VIRA_PULSO) {
        float s = sinf(PI * tempoVira / VIRA_TEMPO_PULSO);   /* 0 -> 1 -> 0 */
        m->viraEscala = 1.0f + (CARTAS_MESA_VIRA_PULSO - 1.0f) * s;
        m->viraBrilho = VIRA_BRILHO_BASE + 0.45f * s;
    }
}

/* ------------------------------------------------- troca de jogador */

/* A troca de jogador acontece a vista de todos, sem nenhuma face de mao:
   1. depois da jogada (ou da resposta), a mao baixa ao leque deitado
      (desenhar_mao); se a camera vai para outro assento, o giro espera
      (partida.atrasoGiro);
   2. na cobertura a cena borra e escurece de leve e a camera GIRA em volta
      do centro ate o assento do proximo (menor caminho, saindo e chegando
      devagar, no tempo que a partida da: partida_tempo_giro, que tambem e
      a trava do clique);
   3. "VEZ DE" (telas_cobertura) aparece ja no comeco do giro; o convite
      acende quando a camera chega;
   4. no clique o borrao some e as cartas do leque do novo jogador
      levantam ate a mao. Tempos em anima.h. */
#define TROCA_TEMPO_BORRAR    ANIMA_BORRAR
#define TROCA_TEMPO_DESBORRAR ANIMA_DESBORRAR
#define TROCA_ESCURECER       0.30f    /* preto por cima do borrao: leve, nunca opaco */

static float giroCamera;               /* angulo da camera na tela, em graus */
static float giroDe, giroPara, giroTempo, giroDuracao;
static int giroVisto = -1;             /* assento para onde a camera vai (ou esta) */
/* O ambiente gira com a mesa (panorama, fundo_mesa.c): daqui so vai o
   quanto a camera esta girando, para o borrao e o escurecimento dele. */
static float giroAnterior, forcaDoGiro;

static int em_cobertura(void) {
    return partida.estado == PARTIDA_COBERTURA || partida.estado == PARTIDA_COBERTURA_RESPOSTA;
}

/* Uma vez por quadro, depois da partida andar. */
static void atualizar_troca(int estadoAntes, float dt) {
    int visto = partida_assento_visto(&partida);

    if (giroVisto < 0) {   /* primeiro quadro: a camera ja esta no lugar */
        giroVisto = visto;
        giroCamera = layout_angulo_do_assento(visto);
        giroAnterior = giroCamera;
    }
    if (visto != giroVisto) {
        /* Sai de onde a camera esta agora (ate no meio de outro giro) e vai
           pelo menor caminho: nunca mais de 180 graus. */
        float d = layout_angulo_do_assento(visto) - giroCamera;
        while (d > 180.0f) d -= 360.0f;
        while (d < -180.0f) d += 360.0f;
        giroDe = giroCamera;
        giroPara = giroCamera + d;
        giroDuracao = partida_tempo_giro(giroVisto, visto);
        /* Se a mao de quem estava na camera ainda baixa, o giro espera. */
        giroTempo = -partida.atrasoGiro;
        giroVisto = visto;
        if (giroDuracao <= 0.0f) giroCamera = layout_angulo_do_assento(visto);
    }
    if (giroDuracao > 0.0f) {
        float f;
        giroTempo += dt;
        f = fmaxf(giroTempo, 0.0f) / giroDuracao;
        giroCamera = giroDe + (giroPara - giroDe) * anima_entra_e_sai(f);
        if (giroTempo >= giroDuracao) {
            /* chega exatamente no assento (360 vira 0: no panorama e a
               mesma posicao, sem salto) */
            giroCamera = layout_angulo_do_assento(visto);
            giroDuracao = 0.0f;
        }
    }
    /* a velocidade do giro em graus por segundo (o fim de um giro que
       passa de 360 para 0 nao conta como salto) */
    if (dt > 0.0f) {
        float d = giroCamera - giroAnterior;
        while (d > 180.0f) d -= 360.0f;
        while (d < -180.0f) d += 360.0f;
        forcaDoGiro = fminf(1.0f, fabsf(d) / dt / TEMA_AMBIENTE_VEL_CHEIA);
    }
    giroAnterior = giroCamera;
    fundo_mesa_definir_movimento(forcaDoGiro);
}

/* Partida nova (JOGAR no menu): o que a tela guarda da anterior volta ao
   comeco, para nada dela aparecer na nova (camera, vira, mao). */
static void reiniciar_tela_da_partida(void) {
    giroVisto = -1;
    giroDuracao = 0.0f;
    animacaoVira = VIRA_PARADA;
    tempoVira = 0.0f;
    viraRevelada = 1;
    desenho_mao_atualizar(0, (Vector2){ -1000.0f, -1000.0f }, 1.0f);
}

/* Quanto a cena esta borrada: entra com a cobertura e sai depois do clique
   (VEZ_DO_JOGADOR e RESPOSTA so comecam por clique numa cobertura). */
/* Tempo da cobertura contado a partir de quando a troca comeca de verdade
   (depois de a mao de quem respondeu baixar). */
static float tempo_da_troca(void) {
    return partida.tempoNoEstado - partida.atrasoGiro;
}

static float alfa_do_borrao(void) {
    float t = partida.tempoNoEstado;
    /* "Voltar ao menu?": o jogo inteiro borra por tras do quadro (como o
       MURAL), a partir de onde estava */
    if (jogo.perguntandoSair) {
        float e = anima_suave(fminf(1.0f, jogo.tempoSaida / ANIMA_SAIDA_ENTRADA)), antes = 0.0f;
        if (em_cobertura()) antes = anima_suave(tempo_da_troca() / TROCA_TEMPO_BORRAR);
        else if (partida.estado == PARTIDA_VEZ_DO_JOGADOR || partida.estado == PARTIDA_RESPOSTA)
            antes = 1.0f - anima_suave(t / TROCA_TEMPO_DESBORRAR);
        return antes + (1.0f - antes) * e;
    }
    if (em_cobertura()) return anima_suave(tempo_da_troca() / TROCA_TEMPO_BORRAR);
    if (partida.estado == PARTIDA_VEZ_DO_JOGADOR || partida.estado == PARTIDA_RESPOSTA)
        return 1.0f - anima_suave(t / TROCA_TEMPO_DESBORRAR);
    /* PONTO DA MAO: o jogo borra por tras do painel (como o MURAL) e, no
       comeco do estado seguinte, desborra junto com a saida dele */
    if (partida.estado == PARTIDA_FIM_MAO) return anima_suave(fminf(1.0f, t / ANIMA_FIM_MAO_ENTRA));
    if ((partida.estado == PARTIDA_RECOLHENDO || partida.estado == PARTIDA_FIM_PARTIDA) && t < ANIMA_FIM_MAO_SAIDA)
        return (1.0f - anima_suave(t / ANIMA_FIM_MAO_SAIDA)) * anima_suave(fminf(1.0f, fimMaoDurou / ANIMA_FIM_MAO_ENTRA));
    return 0.0f;
}

/* No ponto da mao o PLACAR fica nitido por cima do borrao: o "+N" voa ate
   ele e os pontos somam e pulsam a vista. */
static int placar_por_cima(void) {
    return partida.estado == PARTIDA_FIM_MAO ||
           ((partida.estado == PARTIDA_RECOLHENDO || partida.estado == PARTIDA_FIM_PARTIDA) &&
            partida.tempoNoEstado < ANIMA_FIM_MAO_SAIDA);
}

/* ------------------------------------------------- mao de quem joga */

/* Cada carta da mao e UM objeto com tres poses (cartas_mesa_pose_*): MESA,
   deitada de costas no leque de quem ve; FILEIRA, deitada de costas no pe
   da tela, embaixo do lugar dela na mao; MAO, em pe e de frente para a
   camera. LEVANTAR (na vez e na resposta, depois do clique): todas
   ARRASTAM juntas ate a fileira e depois cada uma VIRA e sobe ate a mao,
   uma a cada ANIMA_MAO_ATRASO_VIRA; BAIXAR (depois da jogada, da resposta
   e do pedido): da MAO ao leque, das que sobraram. Parada no alto, a mao
   e o desenho 2D de sempre (nitido, com o destaque do mouse); a pose MAO
   projeta exatamente nele. Tudo sai do tempo do estado e do que a partida
   guarda (maoBaixando): nenhum relogio proprio. */
typedef enum { MAO_NA_MESA, MAO_LEVANTANDO, MAO_NO_ALTO, MAO_BAIXANDO } FaseMao;

/* Sorteio fixo de -1 a 1 pela mao e pela carta: as tres cartas nao se
   movem identicas, e a mesma mao repete o mesmo movimento. */
static float sorteio_da_mao(unsigned semente, int carta) {
    unsigned h = semente * 2654435761u + (unsigned)(carta + 900) * 40503u;
    h ^= h >> 15; h *= 2246822519u; h ^= h >> 13; h *= 3266489917u; h ^= h >> 16;
    return (float)(h % 2001u) / 1000.0f - 1.0f;
}

static FaseMao fase_da_mao(int *dono) {
    float t = partida.tempoNoEstado;
    *dono = -1;
    switch (partida.estado) {
    case PARTIDA_VEZ_DO_JOGADOR:
    case PARTIDA_RESPOSTA:
        *dono = partida_mao_visivel(&partida);
        return t < partida_tempo_mao(partida.mesa.jogadores[*dono].qtdCartas, 1) ? MAO_LEVANTANDO : MAO_NO_ALTO;
    case PARTIDA_CARTA_VOANDO:
        *dono = partida.assentoDaVez;
        return MAO_NO_ALTO;
    default:
        if (partida.maoBaixando >= 0 && t < partida.maoBaixaFim) {
            *dono = partida.maoBaixando;
            return t < partida.maoBaixaInicio ? MAO_NO_ALTO : MAO_BAIXANDO;
        }
        return MAO_NA_MESA;
    }
}

static void desenhar_mao(void) {
    int dono, qtd;
    FaseMao fase = fase_da_mao(&dono);
    const Jogador *j = partida.mesa.jogadores;
    unsigned semente = inventario_semente(&partida);   /* a mao da mesa (no fim da mao, a que acabou) */
    int mostrar;
    float t = partida.tempoNoEstado;

    if (fase == MAO_NA_MESA) return;   /* as cartas estao no leque (cartas_mesa) */
    qtd = j[dono].qtdCartas;
    /* Privacidade: a face so aparece quando a partida deixa (camera parada
       no dono); fora disso, mesmo virada para a camera, e o verso. */
    mostrar = (partida_mao_visivel(&partida) == dono);
    if (fase == MAO_NO_ALTO) {
        if (mostrar) desenho_mao(j[dono].mao, qtd);
        else desenho_mao_versos(qtd);
        return;
    }
    {
        PoseCarta mesa[3], fileira[3], mao[3];
        Rectangle naMao[3];
        Vector3 olho, frente, direita, cima, s0 = { 0 }, e0 = { 0 };
        if (qtd > 3) qtd = 3;
        layout_eixos_da_camera(giroCamera, &olho, &frente, &direita, &cima);
        for (int i = 0; i < qtd; i++) {
            naMao[i] = desenho_mao_area_carta(i, qtd);
            cartas_mesa_pose_mesa(dono, i, qtd, semente, &mesa[i]);
            cartas_mesa_pose_fileira(naMao[i], giroCamera, &fileira[i]);
            cartas_mesa_pose_mao(naMao[i], giroCamera, &mao[i]);
            s0 = Vector3Add(s0, Vector3Scale(mesa[i].centro, 1.0f / qtd));
            e0 = Vector3Add(e0, Vector3Scale(mao[i].centro, 1.0f / qtd));
        }
        for (int i = 0; i < qtd; i++) {
            Vector3 cantos[4];
            float sombra;
            if (fase == MAO_LEVANTANDO) {
                float desde = t - ANIMA_MAO_INICIO_LEVANTAR;
                float arrasta = desde / ANIMA_MAO_ARRASTA;
                float vira = (desde - ANIMA_MAO_ARRASTA - ANIMA_MAO_ATRASO_VIRA * i) / ANIMA_MAO_VIRA;
                sombra = anima_trecho(vira, 0.85f, 0.15f);
                cartas_mesa_levantar_mao(&mesa[i], &fileira[i], &mao[i], arrasta, vira, naMao[i], giroCamera, cantos);
            } else {
                /* Enquanto se fecham, as cartas guardam entre si o
                   espacamento do leque (na direcao da largura da tela). */
                float noLeque = Vector3DotProduct(Vector3Subtract(mesa[i].centro, s0), direita);
                float naLinha = Vector3DotProduct(Vector3Subtract(mao[i].centro, e0), direita);
                float u = (t - partida.maoBaixaInicio - ANIMA_MAO_ATRASO * i) / ANIMA_MAO_BAIXA;
                sombra = 1.0f - anima_trecho(u, 0.0f, 0.15f);
                cartas_mesa_baixar_mao(&mesa[i], &mao[i], u,
                                       ANIMA_MAO_INCLINA_GRAUS * sorteio_da_mao(semente, dono * 3 + i),
                                       Vector3Scale(direita, noLeque - naLinha), cantos);
            }
            cartas_mesa_desenhar_carta(j[dono].mao[i], mostrar, cantos, giroCamera, sombra);
        }
    }
}

static void desenhar_mesa(void) {
    HudDados hud = dados_do_hud();
    int voando = (partida.estado == PARTIDA_CARTA_VOANDO);
    float intensidade = intensidade_do_realce();

    /* Fundo: a mesa pela camera virtual de quem ve. Sentido anti-horario:
       a direita e o proximo assento, a frente o parceiro, a esquerda o
       anterior (CLAUDE.md). */
    /* giroCamera = o angulo do assento de quem ve, ou o caminho ate ele
       durante a troca de jogador: tudo o que esta na mesa gira junto. */
    /* CAMADAS, sem excecao: (a) tampo; (b) tudo o que esta deitado no
       tampo (sombras dos objetos, leques, monte, vira, jogadas); (c)
       objetos em pe, do mais longe para o mais perto; (d) mao de quem
       joga; (e) carta em voo; (f) HUD. Um objeto mais perto da camera cobre o
       que esta atras dele; nenhuma carta deitada aparece por cima de um
       objeto (e a conferencia garante que nenhuma fica escondida). */
    fundo_mesa_desenhar(giroCamera);          /* (a) */
    objetos_mesa_desenhar_sombras(giroCamera);   /* (b) */

    /* (b) Cartas deitadas no tampo (leques nas bordas; vira, monte e
       jogadas no centro). Cada jogada fica do lado de quem a jogou, em
       volta da vira, e gira com a camera. Durante o voo a ultima ainda nao
       chegou: ela e desenhada pelo voo (e). */
    {
        /* Tudo o que esta na mesa sai do inventario das 40 cartas
           (cena.c): nenhuma carta aparece nem some. Aqui so entram os
           enfeites: realce da apuracao e batidinha do pouso. */
        static Inventario inv;
        static CartaSolta soltas[CENA_MAX_SOLTAS];
        CartaJogadaTela jogadas[TOTAL_CARTAS];
        MesaTela m;
        inventario_montar(&partida, &inv);
        cena_montar_mesa(&partida, &inv, &m, jogadas, soltas);
        for (int i = 0; i < m.qtdJogadas; i++) {
            /* as jogadas da mesa sao naMesa na mesma ordem (a que esta no
               ar, a ultima, nao entra) */
            int k = jogadas[i].indice;
            jogadas[i].realce = k >= 0 ? realce_da_carta(k) : REALCE_NENHUM;
            /* A ultima carta acabou de pousar: a pausa do pouso conta o
               tempo da batidinha e do anel de luz. */
            jogadas[i].desdePouso = (partida.estado == PARTIDA_POUSO && k == partida.qtdNaMesa - 1)
                                        ? partida.tempoNoEstado : -1.0f;
        }
        m.intensidadeRealce = intensidade;
        destaque_da_vira(&m);
        cartas_mesa_desenhar(&m, giroCamera);
    }

    objetos_mesa_desenhar(giroCamera);   /* (c) */
    {   /* os crachas (nome perto de cada leque), da tela mas presos ao lugar
           do leque: acompanham o giro; a conferencia garante que nao cobrem
           cartas, objetos nem o centro */
        const char *nomes[4] = { partida_nome(0), partida_nome(1), partida_nome(2), partida_nome(3) };
        crachas_desenhar(giroCamera, nomes);
    }

    /* (d) A mao de quem joga, levantando, no alto ou baixando. */
    desenhar_mao();

    if (voando) cartas_mesa_voo_desenhar(partida.tempoNoEstado / PARTIDA_TEMPO_VOO, giroCamera);   /* (e) por cima da mao */
    hud_desenhar(&hud);           /* (f) */
}

/* ------------------------------------------------------------- som */

/* Tecla M: liga e desliga o som; um aviso curto no pe da tela. */
static float avisoSomAte;

static void desenhar_aviso_som(void) {
    float resta = avisoSomAte - (float)GetTime();
    Rectangle r = { TELA_LARGURA * 0.5f - 170.0f, 20.0f, 340.0f, 56.0f };
    if (resta <= 0.0f) return;
    {
        float a = fminf(1.0f, resta / 0.3f);
        DrawRectangleRounded(r, 0.4f, 8, Fade((Color){ 20, 14, 10, 255 }, 0.92f * a));
        DrawRectangleRoundedLinesEx(r, 0.4f, 8, 2.0f, Fade(TEMA_COR_MOLDURA, a));
        ui_texto(som_mudo() ? "SOM DESLIGADO (M)" : "SOM LIGADO (M)", r.x + r.width * 0.5f, r.y + 11.0f, 30.0f,
                 Fade(TEMA_COR_TEXTO, a));
    }
}

/* Todo quadro termina aqui: o aviso do som fica por cima de qualquer tela. */
static void terminar_desenho(void) {
    desenhar_aviso_som();
    tela_terminar_desenho();
}

/* Os sons da partida: QUANDO cada um toca sai de sons_partida.c (sem
   raylib, testado); aqui so se toca. */
static SonsPartida sonsPartida;

static void tocar_sons(float dt) {
    SomId lista[SONS_POR_QUADRO];
    int n = sons_partida_quadro(&sonsPartida, &jogo, &partida, lista);
    int mural, sob = -1;
    for (int i = 0; i < n; i++) som_tocar(lista[i]);
    /* a carta sob o mouse: so na vez, com a mao ja parada no alto (antes
       dela chegar o destaque nao aparece) e nada por cima da mesa */
    if (jogo.tela == JOGO_PARTIDA && partida.estado == PARTIDA_VEZ_DO_JOGADOR && !jogo.vendoVar &&
        !jogo.perguntandoSair && partida.tempoNoEstado >= partida_trava(&partida))
        sob = desenho_mao_carta_sob(partida.mesa.jogadores[partida.assentoDaVez].qtdCartas, tela_mouse());
    if (sons_partida_mouse(&sonsPartida, sob, dt)) som_tocar(SOM_CARTA_MOUSE);
    /* a musica do fim de partida: depois do som da vitoria, enquanto a
       tela de fim estiver aberta (o MURAL do menu nao a toca) */
    mural = sons_partida_musica_fim(&sonsPartida, jogo.tela == JOGO_FIM, som_tocando(SOM_VITORIA));
    if (mural > 0) som_mural_abrir();
    if (mural < 0) som_mural_fechar();
}

/* A cena: a mesa inteira (pode ser desenhada duas vezes no quadro, nitida
   e no borrao). */
static void desenhar_cena(void) {
    /* INICIO_MAO dura um quadro so (distribui e ja vai para a cobertura); a
       tela fica coberta para a mao nova nunca aparecer descoberta. */
    if (partida.estado == PARTIDA_INICIO_MAO) DrawRectangle(0, 0, TELA_LARGURA, TELA_ALTURA, BLACK);
    else desenhar_mesa();
}

/* Painel do ESC: "Voltar ao menu?". A partida fica parada por baixo e a
   cena quase toda coberta: o painel nao mostra nenhuma carta. */
#define SAIDA_SIM TELAS_SAIDA_SIM
#define SAIDA_NAO TELAS_SAIDA_NAO
static UiBotao botaoSim, botaoNao;

static void atualizar_painel_saida(Vector2 mouse, float dt) {
    int clique = IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
    if (ui_botao_atualizar(&botaoSim, SAIDA_SIM, 1, mouse, clique, dt)) jogo_responder_saida(&jogo, 1);
    else if (ui_botao_atualizar(&botaoNao, SAIDA_NAO, 1, mouse, clique, dt)) jogo_responder_saida(&jogo, 0);
    SetMouseCursor(ui_sobre(SAIDA_SIM, mouse) || ui_sobre(SAIDA_NAO, mouse) ? MOUSE_CURSOR_POINTING_HAND
                                                                            : MOUSE_CURSOR_DEFAULT);
}

static void desenhar_painel_saida(void) {
    telas_painel_saida(&botaoSim, &botaoNao, anima_suave(fminf(1.0f, jogo.tempoSaida / ANIMA_SAIDA_ENTRADA)));
}

/* FIM DA MAO: a placa no proprio estado (tempoDepois < 0) e, no estado
   seguinte (recolher ou fim de partida), a SAIDA nos primeiros
   ANIMA_FIM_MAO_SAIDA segundos, a partir de como ela estava quando o
   estado acabou (fimMaoDurou): nada salta de um quadro para o outro. */
static void desenhar_fim_mao(float tempoDepois) {
    int d = partida.duplaVencedoraMao, ganhou = (d == 0 || d == 1);
    const char *time = ganhou ? partida_nome_do_time(d) : NULL;
    if (tempoDepois < 0.0f) {
        telas_fim_mao(ganhou ? d : -1, time, partida.pontosDaMao, partida.tempoNoEstado);
        return;
    }
    if (tempoDepois >= ANIMA_FIM_MAO_SAIDA) return;
    telas_fim_mao_saida(ganhou ? d : -1, time, partida.pontosDaMao, fimMaoDurou, tempoDepois / ANIMA_FIM_MAO_SAIDA);
}

/* O que fica por cima da cena (nitido, fora do borrao). */
static void desenhar_telas(void) {
    int visto = partida_assento_visto(&partida);
    char valor[16];

    switch (partida.estado) {
    case PARTIDA_COBERTURA:
        telas_cobertura(visto, partida_nome(visto), tempo_da_troca(),
                        partida_trava(&partida) - partida.atrasoGiro);
        break;
    case PARTIDA_APURANDO:
        telas_resultado_rodada(partida.resultadoRodada,
                               partida.resultadoRodada == EMPATE ? "" : partida_nome_do_time(partida.resultadoRodada),
                               partida.tempoNoEstado, PARTIDA_TEMPO_APURACAO);
        break;
    case PARTIDA_ANUNCIO_PEDIDO:
        partida_nome_do_valor(partida.mao.aposta.pedido, valor, (int)sizeof valor);
        {
            /* a palavra nasce no lugar de quem pediu: o cracha dele, ou a mao
               (na borda de baixo), se e ele quem esta na camera */
            float alfa;
            int s = partida.assentoPediu;
            Rectangle cracha = crachas_area(s, giroCamera, partida_nome(s), &alfa);
            Rectangle mao = desenho_area_mao(3);
            Vector2 origem = { mao.x + mao.width * 0.5f, mao.y + mao.height * 0.5f };
            if (alfa > 0.5f) origem = (Vector2){ cracha.x + cracha.width * 0.5f, cracha.y + cracha.height * 0.5f };
            else cracha = (Rectangle){ 0 };
            telas_anuncio_pedido(s, partida.mao.aposta.pedido, valor, origem, cracha, partida.tempoNoEstado,
                                 partida_anuncio_saida(&partida));
        }
        break;
    case PARTIDA_COBERTURA_RESPOSTA:
        partida_nome_do_valor(partida.mao.aposta.pedido, valor, (int)sizeof valor);
        telas_cobertura_resposta(visto, partida_nome(visto), partida.assentoPediu, partida_nome(partida.assentoPediu), valor,
                                 tempo_da_troca(), partida_trava(&partida) - partida.atrasoGiro);
        break;
    case PARTIDA_POUSO:
        /* manilha jogada: um aviso curto com o nome dela, logo acima da
           carta que pousou */
        if (partida.qtdNaMesa > 0 && partida.naMesa[partida.qtdNaMesa - 1].carta.valor == partida.manilha) {
            const CartaNaMesa *c = &partida.naMesa[partida.qtdNaMesa - 1];
            Vector2 j[4];
            float topo = 1e9f, cx = 0.0f;
            cartas_mesa_contorno_jogada(c->assento, 0.0f, giroCamera, j);
            for (int k = 0; k < 4; k++) {
                cx += j[k].x * 0.25f;
                if (j[k].y < topo) topo = j[k].y;
            }
            telas_aviso_manilha(c->carta.naipe, (Vector2){ cx, topo - 12.0f }, partida.tempoNoEstado);
        }
        break;
    case PARTIDA_FIM_MAO:
        fimMaoDurou = partida.tempoNoEstado;   /* de onde a saida comeca */
        desenhar_fim_mao(-1.0f);
        break;
    case PARTIDA_RECOLHENDO:
        desenhar_fim_mao(partida.tempoNoEstado);   /* a faixa fechando por cima do recolher */
        break;
    case PARTIDA_FIM_PARTIDA:
        desenhar_fim_mao(partida.tempoNoEstado);
        fim_desenhar(&jogo);   /* entrando por cima da mesa (tela_fim.c) */
        break;
    default:
        break;
    }
    if (jogo.perguntandoSair) desenhar_painel_saida();
    if (jogo.vendoVar) var_desenhar(&jogo);
}


/* Tudo o que anda pelo tempo na tela, depois da partida andar. estadoAntes
   e o estado de antes da entrada do quadro. */
static void atualizar_tela(int estadoAntes, float dt, Vector2 mouse) {
    int qtdVez;
    atualizar_vira(estadoAntes, dt);
    atualizar_troca(estadoAntes, dt);
    /* O destaque da mao so anda na vez; fora dela volta tudo ao lugar
       (quantidade 0 zera), para o proximo jogador nao herdar uma carta
       levantada. */
    qtdVez = partida.mesa.jogadores[partida.assentoDaVez].qtdCartas;
    desenho_mao_atualizar(partida.estado == PARTIDA_VEZ_DO_JOGADOR ? qtdVez : 0, mouse, dt);
    /* A mao na tela e sempre a de quem a camera mostra (de frente ou em
       versos): as que sobraram deslizam durante o voo. */
    desenho_mao_deslizar(partida.mesa.jogadores[partida_assento_visto(&partida)].qtdCartas, dt);
}

/* Um quadro inteiro. Com borrao, a cena vai antes para a textura do
   borrao (a raylib nao aninha texturas de desenho) e, na tela, a nitida e
   a borrada se misturam enquanto ele entra ou sai: e uma FUSAO (a borrada
   inteira por cima da nitida, com alfa), nunca um borrao mais fraco. */
static void desenhar_quadro(void) {
    float borrado = alfa_do_borrao();
    if (borrado > 0.0f) {
        borrao_comecar();
        desenhar_cena();
        borrao_terminar();
    }
    tela_comecar_desenho();
    if (borrado < 1.0f) desenhar_cena();
    if (borrado > 0.0f) {
        borrao_desenhar(borrado);
        DrawRectangle(0, 0, TELA_LARGURA, TELA_ALTURA, Fade(BLACK, TROCA_ESCURECER * borrado));
        if (placar_por_cima()) {
            HudDados hud = dados_do_hud();
            hud_desenhar(&hud);
        }
    }
    desenhar_telas();
    terminar_desenho();
}

/* ATALHO DE TESTE, so no build de teste (-DMODO_TESTE): chega logo ao
   fim de partida. "make -C gui run-teste ARGS='--placar 11 11'" comeca com
   11 x 11 (dupla de Seu Bigode x dupla de Dona Marlene). O jogo de
   verdade (make -C gui, make -C gui run) nem tem o codigo. */
#ifdef MODO_TESTE
static void placar_de_teste(int argc, char **argv) {
    for (int i = 1; i + 2 < argc; i++) {   /* --placar precisa de mais dois */
        if (strcmp(argv[i], "--placar") == 0) {
            int a = atoi(argv[i + 1]), b = atoi(argv[i + 2]);
            /* Abaixo de 12: com 12 a partida ja teria acabado. */
            if (a < 0 || b < 0 || a >= PONTOS_PARA_VENCER || b >= PONTOS_PARA_VENCER) {
                TraceLog(LOG_WARNING, "TESTE: --placar precisa de dois numeros de 0 a %d",
                         PONTOS_PARA_VENCER - 1);
                return;
            }
            {   /* pelo mesmo caminho de retomar uma partida salva entre maos */
                EstadoPartidaSalvo e;
                for (int d = 0; d < 2; d++) snprintf(e.times[d], NOME_TAMANHO, "%s", partida_nome_do_time(d));
                for (int s = 0; s < NUM_JOGADORES; s++) snprintf(e.jogadores[s], NOME_TAMANHO, "%s", partida_nome(s));
                e.pontos[0] = a;   /* dupla interna 0 */
                e.pontos[1] = b;   /* dupla interna 1 */
                e.numeroDaMao = 1;
                e.abreProxima = 0;
                partida_iniciar_de(&partida, &e);
            }
            TraceLog(LOG_INFO, "TESTE: partida comeca com %d x %d", a, b);
            return;
        }
    }
}
#else
#define placar_de_teste(argc, argv) ((void)(argc), (void)(argv))
#endif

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
    borrao_iniciar();        /* texturas da cena borrada da troca de jogador */
    bar_iniciar();           /* o fundo do bar (menu e fim), antes de qualquer tela */
    conferir_posicoes();
    conferir_leitura();      /* regra de leitura: tamanho e contraste de todo texto */
    som_iniciar();           /* sons opcionais em assets/sons/; sem eles, silencio */
    /* A caderneta do bar fica AO LADO do executavel (output/ no Mac,
       jogo/ no pacote do Windows), e nao na pasta de onde o jogo foi aberto:
       o Jogar.bat, o Finder e o terminal abrem de lugares diferentes, e a
       caderneta tem que ser uma so. Abre DEPOIS das conferencias, que jogam
       partidas inteiras e nao podem gravar nada nela. */
    {
        char arquivo[512];
        snprintf(arquivo, sizeof arquivo, "%scaderneta.txt", GetApplicationDirectory());
        if (cadgui_abrir(arquivo)) TraceLog(LOG_INFO, "CADERNETA: %s", arquivo);
        /* o time de cada freguês (so da interface: a caderneta nao o guarda),
           no mesmo lugar; ausente ou estragado, o MURAL fica neutro */
        snprintf(arquivo, sizeof arquivo, "%stimes_gui.txt", GetApplicationDirectory());
        TraceLog(LOG_INFO, "TIMES: %s (%d nomes)", arquivo, times_gui_abrir(arquivo));
        /* o partida.sav (salvamento dos colegas), tambem ao lado do
           executavel e tambem so depois das conferencias; nunca o da raiz
           do repositorio. A interface so grava: retomar e pelo terminal. */
        snprintf(arquivo, sizeof arquivo, "%s" ARQUIVO_PARTIDA, GetApplicationDirectory());
        partida_arquivo_salvamento(arquivo);
        TraceLog(LOG_INFO, "SALVAMENTO: %s", arquivo);
    }
    jogo_iniciar(&jogo, &partida);   /* comeca no menu */
    sons_partida_reiniciar(&sonsPartida);

    while (!WindowShouldClose() && jogo.tela != JOGO_SAIR) {
        float dt = GetFrameTime();
        Vector2 mouse = tela_mouse();
        int clique = IsMouseButtonPressed(MOUSE_BUTTON_LEFT) || IsKeyPressed(KEY_SPACE);
        int estadoAntes = partida.estado;

        if (IsKeyPressed(KEY_F11)) tela_alternar_tela_cheia();
        /* O clique (ou ENTER/ESPACO) que trocou de tela fica preso ate ser
           solto: nenhum botao da tela nova o aceita (jogo.h). */
        /* M liga e desliga o som (menos digitando um nome no menu) */
        if (IsKeyPressed(KEY_M) && !(jogo.tela == JOGO_MENU && jogo.foco >= 0)) {
            som_alternar_mudo();
            avisoSomAte = (float)GetTime() + 1.6f;
        }
        tela_tremor((Vector2){ 0, 0 });
        tocar_sons(dt);
        som_atualizar(dt);   /* a musica: laco, entrada e abaixar sob os gritos */
        jogo_soltar_entrada(&jogo, IsMouseButtonDown(MOUSE_BUTTON_LEFT) || IsKeyDown(KEY_ENTER) ||
                                       IsKeyDown(KEY_KP_ENTER) || IsKeyDown(KEY_SPACE));
        switch (jogo.tela) {
        case JOGO_MENU: {
            /* com o MURAL aberto, so ele le o mouse e o teclado */
            AcaoMenu acao = MENU_NADA;
            if (jogo.vendoMural) mural_atualizar(&jogo, mouse, dt);
            else acao = menu_atualizar(&jogo, mouse, dt);
            if (acao == MENU_MURAL) {
                jogo_abrir_mural(&jogo);
            } else if (acao == MENU_JOGAR) {
                jogo_jogar(&jogo);
                if (jogo.tela == JOGO_ABERTURA) {   /* recusado com a entrada presa */
                    reiniciar_tela_da_partida();
                    if (jogo.partidas == 1) placar_de_teste(argc, argv);   /* so a primeira; so no build de teste */
                }
            } else if (acao == MENU_SAIR) {
                jogo_sair(&jogo);
            }
            jogo_atualizar(&jogo, dt);
            if (jogo.vendoMural) {
                /* o menu vai antes para a textura do borrao (a raylib nao
                   aninha texturas de desenho); na tela, o menu nitido some
                   por baixo do borrado enquanto a janela entra (fusao, como
                   na troca de jogador), com um veu escuro leve */
                float e = mural_entrada(&jogo);
                borrao_comecar();
                menu_desenhar(&jogo);
                borrao_terminar();
                tela_comecar_desenho();
                if (e < 1.0f) menu_desenhar(&jogo);
                borrao_desenhar(e);
                DrawRectangle(0, 0, TELA_LARGURA, TELA_ALTURA, Fade(BLACK, 0.30f * e));
                mural_desenhar(&jogo);
                terminar_desenho();
                break;
            }
            tela_comecar_desenho();
            menu_desenhar(&jogo);
            terminar_desenho();
            break;
        }
        case JOGO_ABERTURA:
            SetMouseCursor(MOUSE_CURSOR_DEFAULT);
            if (clique) jogo_pular_abertura(&jogo);
            jogo_atualizar(&jogo, dt);
            tela_comecar_desenho();
            /* a tela de VERSUS; no quadro em que ela acaba, o preto do corte */
            if (jogo.tela == JOGO_ABERTURA) abertura_desenhar(&jogo);
            else DrawRectangle(0, 0, TELA_LARGURA, TELA_ALTURA, BLACK);
            terminar_desenho();
            break;
        case JOGO_PARTIDA:
        case JOGO_FIM:
            if (jogo.tela == JOGO_PARTIDA) {
                /* ESC abre (e fecha) o "Voltar ao menu?"; aberto, a partida
                   para e so os botoes dele respondem */
                if (jogo.vendoVar) {
                    var_atualizar(&jogo, mouse, dt);   /* o VAR aberto: a partida espera (ESC fecha ele) */
                } else {
                    if (IsKeyPressed(KEY_ESCAPE)) {
                        if (jogo.perguntandoSair) jogo_responder_saida(&jogo, 0);
                        else jogo_perguntar_saida(&jogo);
                    }
                    if (jogo.perguntandoSair) atualizar_painel_saida(mouse, dt);
                    else if (jogo_aceita_entrada(&jogo)) tratar_entrada(dt);
                }
            } else if (jogo.vendoVar) {
                var_atualizar(&jogo, mouse, dt);
            } else {
                /* fim de partida: REVANCHE (os mesmos nomes), MENU PRINCIPAL
                   (trocar os nomes) ou SAIR */
                AcaoFim acao = fim_atualizar(&jogo, mouse, dt);
                if (acao == FIM_REVANCHE) {
                    jogo_revanche(&jogo);
                    reiniciar_tela_da_partida();
                } else if (acao == FIM_VAR) {
                    jogo_abrir_var(&jogo);
                } else if (acao == FIM_MENU) {
                    jogo_menu_principal(&jogo);
                } else if (acao == FIM_SAIR) {
                    jogo_sair(&jogo);
                }
            }
            jogo_atualizar(&jogo, dt);
            if (jogo.tela == JOGO_SAIR) break;
            if (jogo.tela == JOGO_MENU || jogo.tela == JOGO_ABERTURA) {
                /* A tela nova ja desenha neste quadro. Um quadro sem desenho
                   (sem EndDrawing) nao le o mouse de novo: o clique que
                   trocou de tela continuava "apertado" no quadro seguinte e
                   caia no JOGAR do menu. */
                tela_comecar_desenho();
                if (jogo.tela == JOGO_MENU) menu_desenhar(&jogo);
                else abertura_desenhar(&jogo);
                terminar_desenho();
                break;
            }
            if (jogo.tela == JOGO_FIM && jogo.tempo >= 0.40f) {
                /* a tela de fim ja cobriu a mesa: so ela */
                tela_comecar_desenho();
                fim_desenhar(&jogo);
                if (jogo.vendoVar) var_desenhar(&jogo);
                terminar_desenho();
                break;
            }
            atualizar_tela(estadoAntes, jogo.perguntandoSair ? 0.0f : dt, mouse);
            /* o pedido de truco sacode a tela inteira: mesa, placar e cartas */
            if (partida.estado == PARTIDA_ANUNCIO_PEDIDO && !jogo.perguntandoSair)
                tela_tremor(telas_tremor_do_pedido(partida.mao.aposta.pedido, partida.tempoNoEstado));
            desenhar_quadro();
            break;
        default:
            break;
        }
    }

    partida_encerrar(&partida);   /* libera o historico (main.c 535) */
    cadgui_fechar();              /* main.c 621 (progresso-salvo) */
    times_gui_fechar();
    som_encerrar();
    borrao_encerrar();
    fundo_mesa_encerrar();
    cartas_mesa_encerrar();
    recursos_descarregar();
    tela_encerrar();
    CloseWindow();
    return 0;
}
