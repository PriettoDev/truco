#include <math.h>
#include <stdio.h>
#include <string.h>
#include "leitura.h"
#include "ui.h"
#include "tema.h"
#include "tela.h"
#include "hud.h"
#include "crachas.h"
#include "cartas_mesa.h"
#include "telas_partida.h"
#include "tela_menu.h"
#include "tela_fim.h"
#include "jogo.h"
#include "tela_abertura.h"
#include "tela_var.h"
#include "rodada.h"   /* EMPATE */
#include "caderneta_gui.h"
#include "times_gui.h"
#include "tela_mural.h"
#include "bar.h"

#define MAX_VISTOS 400

static PartidaGui partida;
static Jogo jogo;
static const char *NOMES[4] = { "Maximiliano Jr", "Bernadete Lima", "Cristóvão Paes", "Washington Sol" };
static const char *TIMES[2] = { "Os Invencíveis", "Patos do Brejo" };

/* -------------------------------------------------------- as telas */

/* O que fica atras dos avisos da partida: o tampo claro sob a luz, o pior
   caso para texto claro. */
static void mesa_de_fundo(void) {
    ClearBackground(TEMA_MADEIRA_CENTRO);
}

static HudDados hud_base(void) {
    HudDados d = { 0 };
    for (int t = 0; t < 2; t++) d.times[t] = TIMES[t];
    for (int s = 0; s < 4; s++) d.jogadores[s] = NOMES[s];
    d.daVez = 1;
    d.tempo = 10.0f;
    d.qtdOrdem = 4;
    for (int k = 0; k < 4; k++) d.ordem[k] = (3 + k) % 4;   /* 3, 0, 1, 2: o 3 e o 0 ja jogaram */
    d.jogou[0] = d.jogou[1] = 1;
    d.destaque = 1;
    d.pontos[0] = 11;
    d.pontos[1] = 10;
    d.valorMao = 3;
    d.resultados[0] = 0;
    d.resultados[1] = EMPATE;
    d.resultados[2] = INDEFINIDO;
    d.vira = (Carta){ 3, 2 };
    d.bolinhasAlfa = 1.0f;
    d.pedirAtivo = 1;
    snprintf(d.rotuloPedir, sizeof d.rotuloPedir, "PEDIR SEIS");
    return d;
}

static void tela_hud(void) {
    HudDados d = hud_base();
    mesa_de_fundo();
    hud_desenhar(&d);
    crachas_desenhar(0.0f, NOMES);
    cartas_mesa_desenhar_rotulo_vira(0.0f, 0, 0u, 9);
}

/* O PIOR CASO do nome no placar: 14 letras W nos dois times, sobre a arte
   do time (o nome encolhe na metade e nao pode cair abaixo do minimo). */
static void tela_hud_14w(void) {
    HudDados d = hud_base();
    d.times[0] = d.times[1] = "WWWWWWWWWWWWWW";
    mesa_de_fundo();
    hud_desenhar(&d);
}

static void tela_hud_pedido(void) {
    HudDados d = hud_base();
    d.valorPedido = 6;
    mesa_de_fundo();
    hud_desenhar(&d);
}

static void tela_hud_resposta(void) {
    HudDados d = hud_base();
    d.resposta = 1;
    d.valorPedido = 6;
    d.respostaAtiva = 1;
    snprintf(d.rotuloPedir, sizeof d.rotuloPedir, "PEDIR DOZE");
    mesa_de_fundo();
    hud_desenhar(&d);
}

static void tela_cobertura(void) {
    mesa_de_fundo();
    telas_cobertura(1, NOMES[1], 5.0f, 0.0f);
}

static void tela_rodada(void) {
    mesa_de_fundo();
    telas_resultado_rodada(1, TIMES[1], 1.0f, PARTIDA_TEMPO_APURACAO);
}

static void tela_rodada_azul(void) {
    mesa_de_fundo();
    telas_resultado_rodada(0, TIMES[0], 1.0f, PARTIDA_TEMPO_APURACAO);
}

static void tela_rodada_empate(void) {
    mesa_de_fundo();
    telas_resultado_rodada(EMPATE, "", 1.0f, PARTIDA_TEMPO_APURACAO);
}

static void tela_fim_mao(void) {
    mesa_de_fundo();
    telas_fim_mao(0, TIMES[0], 3, ANIMA_FIM_MAO_SOLTA - 0.05f);   /* a placa assentada, com o "+N" ainda nela */
}

static void tela_fim_mao_vermelho(void) {
    mesa_de_fundo();
    telas_fim_mao(1, TIMES[1], 12, ANIMA_FIM_MAO_SOLTA - 0.05f);
}

static void tela_fim_mao_empate(void) {
    mesa_de_fundo();
    telas_fim_mao(-1, NULL, 0, ANIMA_FIM_MAO_SOLTA - 0.05f);
}

static void tela_anuncio(void) {
    mesa_de_fundo();
    telas_anuncio_pedido(3, 12, "DOZE", (Vector2){ 260, 430 }, crachas_area(3, 0.0f, NOMES[3], NULL),
                         ANIMA_GRITO_ENTRADA + ANIMA_GRITO_BATIDA + 1.0f, anima_grito_saida_natural(12));   /* o maior nivel, parado no fim */
}

static void tela_cobertura_resposta(void) {
    mesa_de_fundo();
    telas_cobertura_resposta(2, NOMES[2], 1, NOMES[1], "SEIS", 5.0f, 0.0f);
}

static void tela_saida(void) {
    UiBotao b = { 0 };
    mesa_de_fundo();   /* no jogo, a mesa borrada e escurecida por tras */
    DrawRectangle(0, 0, TELA_LARGURA, TELA_ALTURA, Fade(BLACK, 0.30f));
    telas_painel_saida(&b, &b, 1.0f);
}

/* CADERNETA DE EXEMPLO, so em memoria (arquivo vazio: caderneta_salvar
   recusa, nada vai para o disco), montada com as funcoes publicas da
   arvore: dois jogadores da conferencia ja sao fregueses (com a cor do
   time no MURAL) e o MURAL tem mais linhas do que cabem
   (a barra de rolagem e o rodape tambem sao conferidos). So vale enquanto
   o menu e o historico sao desenhados: as partidas da conferencia nao a
   usam. */
static Caderneta exemplo;
static void montar_exemplo(void) {
    static const char *const OUTROS[] = { "Zé do Bandolim", "Aparecida Dias", "Joãozinho Neto", "Raimundo Nonato",
                                          "Valdemar Couto", "Iracema Sousa", "Severino Lopes" };
    int n = (int)(sizeof OUTROS / sizeof OUTROS[0]);
    exemplo = (Caderneta){ 0 };
    exemplo.raiz = arvore_avl_criar();
    if (exemplo.raiz == NULL) return;
    for (int i = 0; i < n + 2; i++) {
        const char *nome = i < n ? OUTROS[i] : NOMES[(i - n) * 2];
        FreguesAVL *f;
        if (arvore_avl_inserir(exemplo.raiz, nome) != 1) continue;
        f = arvore_avl_buscar_mutavel(exemplo.raiz, nome);
        f->partidas_jogadas = 10ull + (unsigned)i * 7u;
        f->maos_ganhas = 100ull + (unsigned)((i * 37) % 900);   /* 3 algarismos: o pior caso da coluna */
        f->trucos_pedidos = 20ull + (unsigned)i * 3u;
        f->vezes_correu = (unsigned)i * 2u;
        exemplo.quantidade++;
    }
}

static void tela_menu(void) {
    Caderneta *antes = cadgui_usar(&exemplo);
    char guardado[NOME_TAMANHO];
    /* o ultimo jogador com um | (a caderneta recusa): o aviso mais longo,
       "nome não entra na caderneta", tambem e conferido */
    snprintf(guardado, sizeof guardado, "%s", jogo.campo[CAMPO_ASSENTO_3]);
    snprintf(jogo.campo[CAMPO_ASSENTO_3], NOME_TAMANHO, "Washington|Sol");
    menu_desenhar(&jogo);
    snprintf(jogo.campo[CAMPO_ASSENTO_3], NOME_TAMANHO, "%s", guardado);
    cadgui_usar(antes);
}

/* O menu com todos os nomes de 14 W (o pior caso): o titulo e os campos
   encolhem para caber, sem ficar abaixo de 26 px. */
static void tela_menu_14w(void) {
    char guardado[JOGO_CAMPOS][NOME_TAMANHO];
    for (int c = 0; c < JOGO_CAMPOS; c++) {
        memcpy(guardado[c], jogo.campo[c], NOME_TAMANHO);   /* a copia inteira (sem aviso de corte) */
        snprintf(jogo.campo[c], NOME_TAMANHO, "WWWWWWWWWWWWWW");
    }
    menu_desenhar(&jogo);
    for (int c = 0; c < JOGO_CAMPOS; c++) memcpy(jogo.campo[c], guardado[c], NOME_TAMANHO);
}

static void tela_abertura(void) {
    float antes = jogo.tempo;
    jogo.tempo = 2.6f;   /* depois da batida e dos nomes, antes do corte */
    abertura_desenhar(&jogo);
    jogo.tempo = antes;
}

static void tela_fim(void) {
    fim_mostrar_aba(0);
    fim_desenhar(&jogo);
}

/* Procura uma rodada com pedido de truco, para a negociacao aparecer. */
static void tela_var_com_truco(void) {
    jogo_abrir_var(&jogo);
    while (jogo.varAtual->info.qtdEventos < 2 && jogo_var_voltar(&jogo)) { }
    var_desenhar(&jogo);
    jogo_fechar_var(&jogo);
}

/* O pior caso da linha do tempo: 8 fichas (o maximo do historico), numa
   copia da rodada (a lista da partida nao muda). */
static void tela_var_oito_fichas(void) {
    static const TipoEventoAposta TIPOS[VAR_MAX_EVENTOS] = { VAR_PEDIU_TRUCO, VAR_PEDIU_SEIS, VAR_PEDIU_DOZE, VAR_ACEITOU,
                                                             VAR_PEDIU_TRUCO, VAR_PEDIU_SEIS, VAR_PEDIU_DOZE, VAR_CORREU };
    tp_no copia;
    jogo_abrir_var(&jogo);
    copia = *jogo.varAtual;
    copia.info.qtdEventos = VAR_MAX_EVENTOS;
    for (int k = 0; k < VAR_MAX_EVENTOS; k++) {
        copia.info.eventos[k].tipo = TIPOS[k];
        copia.info.eventos[k].indiceJogador = k % 4;
        copia.info.eventos[k].dupla = k % 2 + 1;
        copia.info.eventos[k].valorAnterior = 1;
        copia.info.eventos[k].valorSolicitado = TIPOS[k] == VAR_PEDIU_TRUCO ? 3 : (TIPOS[k] == VAR_PEDIU_SEIS ? 6 : 12);
    }
    jogo.varAtual = &copia;
    var_desenhar(&jogo);
    jogo_fechar_var(&jogo);
}

/* A janela MURAL por cima do menu, inteira, cheia e vazia. Atras,
   so o fundo do bar com o veu: o menu de verdade fica BORRADO (sem texto
   legivel nem pecas inteiras), e a raylib nao aninha texturas de desenho
   para borrar aqui dentro; desenhado nitido, os textos e botoes dele
   seriam cobrados como se estivessem a vista. */
static void desenhar_mural(void) {
    jogo.vendoMural = 1;
    jogo.tempoMural = 3.0f;   /* entrada acabada, linhas todas a mostra */
    bar_desenhar(3.3f, 1.0f);
    DrawRectangle(0, 0, TELA_LARGURA, TELA_ALTURA, Fade(BLACK, 0.30f));
    mural_desenhar(&jogo);
    jogo.vendoMural = 0;
}
static void tela_mural(void) {
    Caderneta *antes = cadgui_usar(&exemplo);
    desenhar_mural();
    cadgui_usar(antes);
}
/* O MURAL na cor dos times (times_gui): os sete "outros" ficam no topo da
   lista (menos maos ganhas). Azul, vermelho e sem time misturados; com o
   DESTAQUE de uma partida (dois de cada time vivos, os outros com time
   apagados), as duas versoes de cada cor sao medidas. */
static void times_do_exemplo(void) {
    static const char *const TIMES_OUTROS[][2] = { { "Zé do Bandolim", "0" }, { "Aparecida Dias", "1" },
                                                   { "Joãozinho Neto", "0" }, { "Raimundo Nonato", "1" },
                                                   { "Valdemar Couto", "0" }, { "Iracema Sousa", "1" } };
    times_gui_limpar();
    for (int i = 0; i < 6; i++) times_gui_definir(TIMES_OUTROS[i][0], TIMES_OUTROS[i][1][0] - '0');
    times_gui_definir(NOMES[0], 0);   /* o Severino Lopes e o NOMES[2] ficam sem time: neutros */
}
static void tela_mural_depois_da_partida(void) {
    static const char *const JOGARAM[4] = { "Zé do Bandolim", "Aparecida Dias", "Joãozinho Neto", "Raimundo Nonato" };
    times_gui_definir_destaque(JOGARAM);
    tela_mural();
    times_do_exemplo();   /* sem o destaque de novo */
}
static void tela_mural_vazio(void) {
    Caderneta vazia = { 0 };
    Caderneta *antes;
    vazia.raiz = arvore_avl_criar();
    antes = cadgui_usar(&vazia);
    desenhar_mural();
    cadgui_usar(antes);
    caderneta_destruir(&vazia);
}

static void tela_fim_mural(void) {
    static const char *const JOGARAM[4] = { "Zé do Bandolim", "Aparecida Dias", "Joãozinho Neto", "Raimundo Nonato" };
    Caderneta *antes = cadgui_usar(&exemplo);
    times_gui_definir_destaque(JOGARAM);   /* a aba do fim vem sempre depois de uma partida */
    fim_mostrar_aba(1);
    fim_rolar_mural(1);   /* rolado uma linha: o rodape "2 a 7 de 9" aparece */
    fim_desenhar(&jogo);
    fim_rolar_mural(-1);
    fim_mostrar_aba(0);
    times_do_exemplo();   /* tira o destaque */
    cadgui_usar(antes);
}

/* ---------------------------------------------------- a medida */

/* Luminancia relativa e contraste do WCAG. */
static float canal(float c) {
    c /= 255.0f;
    return c <= 0.03928f ? c / 12.92f : powf((c + 0.055f) / 1.055f, 2.4f);
}
static float luminancia(float r, float g, float b) {
    return 0.2126f * canal(r) + 0.7152f * canal(g) + 0.0722f * canal(b);
}

static int conferidosQuadros, problemasQuadros;   /* a conferencia dos quadros, somada em todas as telas */
static int ladosConferidos, problemasBordas;       /* a borda dos paineis sobre cenario, idem */
static float menorBorda = 1e9f;

/* A cor media de uma faixa paralela a um lado do painel, de 'de' a 'ate'
   px a partir da borda (negativo: por dentro), sem os 30 px de cada ponta
   (os cantos e os pregos). lado: 0 cima, 1 baixo, 2 esquerda, 3 direita.
   Devolve 0 se a faixa cai fora da tela. */
static int media_faixa(const Color *px, int w, int h, Rectangle r, int lado, int de, int ate, float rgb[3]) {
    float n = 0;
    rgb[0] = rgb[1] = rgb[2] = 0;
    for (int d = de; d <= ate; d++) {
        int horizontal = lado < 2;
        float comp = horizontal ? r.width : r.height;
        for (float t = 30.0f; t < comp - 30.0f; t += 2.0f) {
            int x, y;
            if (horizontal) {
                x = (int)(r.x + t);
                y = lado == 0 ? (int)r.y - 1 - d : (int)(r.y + r.height) + d;
            } else {
                y = (int)(r.y + t);
                x = lado == 2 ? (int)r.x - 1 - d : (int)(r.x + r.width) + d;
            }
            if (x < 0 || y < 0 || x >= w || y >= h) return 0;
            rgb[0] += px[y * w + x].r; rgb[1] += px[y * w + x].g; rgb[2] += px[y * w + x].b;
            n++;
        }
    }
    if (n == 0) return 0;
    rgb[0] /= n; rgb[1] /= n; rgb[2] /= n;
    return 1;
}

/* PAINEIS SOBRE CENARIO: a borda de fora contra o fundo real logo ao
   lado (de 4 a 12 px para fora), nos quatro lados, com pelo menos
   TEMA_CENARIO_CONTRASTE_MIN. A "borda" e o anel de 1 px mais claro dos 8
   px de dentro: no quadro em codigo, o fio dourado da beirada; na arte, o
   filete dourado dela (a faixa de fora da arte e vinho escuro, e e o
   filete que separa o painel da parede). Lado fora da tela nao conta. */
static int conferir_bordas(const Color *px, int w, int h, const char *nome) {
    static const char *const LADO[4] = { "de cima", "de baixo", "da esquerda", "da direita" };
    Rectangle cen[8];
    int n = ui_leitura_cenarios(cen, 8), achou = 0;
    for (int i = 0; i < n; i++)
        for (int lado = 0; lado < 4; lado++) {
            float anel[3], fora[3], lb = -1.0f, lf, c;
            int ok = 1;
            for (int d = -8; d <= -1 && ok; d++) {
                ok = media_faixa(px, w, h, cen[i], lado, d, d, anel);
                if (ok) lb = fmaxf(lb, luminancia(anel[0], anel[1], anel[2]));
            }
            if (!ok || !media_faixa(px, w, h, cen[i], lado, 4, 12, fora)) continue;
            lf = luminancia(fora[0], fora[1], fora[2]);
            c = (fmaxf(lb, lf) + 0.05f) / (fminf(lb, lf) + 0.05f);
            ladosConferidos++;
            if (c < menorBorda) menorBorda = c;
            if (c < TEMA_CENARIO_CONTRASTE_MIN) {
                TraceLog(LOG_WARNING, "CONFERENCIA: bordas: lado %s do painel %d com contraste %.1f:1 (minimo %.1f) em %s",
                         LADO[lado], i + 1, c, TEMA_CENARIO_CONTRASTE_MIN, nome);
                achou++;
            }
        }
    problemasBordas += achou;
    return achou;
}

static int conferir_tela(RenderTexture2D rt, const char *nome, void (*desenhar)(void), float *menorTam,
                         float *menorContraste, int *total) {
    static UiTextoVisto vistos[MAX_VISTOS];
    int qtd = 0, achou = 0;
    Image img;
    Color *px;

    /* o fundo de cada texto: a tela inteira, so que sem os textos */
    BeginTextureMode(rt);
    ClearBackground(BLACK);
    ui_leitura_anotar(vistos, MAX_VISTOS, &qtd);
    ui_leitura_ocultar(1);
    desenhar();
    ui_leitura_ocultar(0);
    ui_leitura_anotar(NULL, 0, NULL);
    EndTextureMode();
    img = LoadImageFromTexture(rt.texture);
    ImageFlipVertical(&img);   /* a textura de desenho guarda a imagem de cabeca para baixo */
    px = LoadImageColors(img);

    for (int i = 0; i < qtd; i++) {
        const UiTextoVisto *v = &vistos[i];
        float r = 0, g = 0, b = 0, n = 0, a = v->cor.a / 255.0f, lt, lf, contraste;
        int x0 = (int)fmaxf(v->caixa.x, 0), x1 = (int)fminf(v->caixa.x + v->caixa.width, img.width - 1);
        int y0 = (int)fmaxf(v->caixa.y, 0), y1 = (int)fminf(v->caixa.y + v->caixa.height, img.height - 1);
        (*total)++;
        if (v->tamanho < TEMA_TEXTO_MIN - 0.01f) {
            TraceLog(LOG_WARNING, "CONFERENCIA: leitura: \"%s\" com %.1f px (minimo %.0f) em %s", v->texto, v->tamanho,
                     TEMA_TEXTO_MIN, nome);
            achou++;
        }
        if (v->tamanho < *menorTam) *menorTam = v->tamanho;
        if (v->isento || v->cor.a == 0 || x1 <= x0 || y1 <= y0) continue;
        /* a tela parada (fim das entradas): texto meio transparente e o
           "cinza sobre escuro" da regra; o secundario e o creme opaco */
        if (v->cor.a < 242) {
            TraceLog(LOG_WARNING, "CONFERENCIA: leitura: \"%s\" desbotado (alfa %.2f) em %s; use TEMA_COR_TEXTO_2", v->texto,
                     a, nome);
            achou++;
        }
        for (int y = y0; y <= y1; y += 2)
            for (int x = x0; x <= x1; x += 2) {
                Color c = px[y * img.width + x];
                r += c.r; g += c.g; b += c.b; n++;
            }
        r /= n; g /= n; b /= n;
        /* o texto transparente se mistura com o fundo */
        lt = luminancia(v->cor.r * a + r * (1 - a), v->cor.g * a + g * (1 - a), v->cor.b * a + b * (1 - a));
        lf = luminancia(r, g, b);
        contraste = (fmaxf(lt, lf) + 0.05f) / (fminf(lt, lf) + 0.05f);
        if (contraste < *menorContraste) *menorContraste = contraste;
        if (contraste < TEMA_CONTRASTE_MIN) {
            TraceLog(LOG_WARNING, "CONFERENCIA: leitura: \"%s\" com contraste %.1f:1 (minimo %.1f) em %s", v->texto,
                     contraste, TEMA_CONTRASTE_MIN, nome);
            achou++;
        }
    }
    /* antes de soltar os pixels: a borda dos paineis sobre cenario */
    achou += conferir_bordas(px, img.width, img.height, nome);
    UnloadImageColors(px);
    UnloadImage(img);
    /* nada sai do quadro em que esta (texto e elementos) */
    {
        int q = ui_conferir_quadros(vistos, qtd, nome, &conferidosQuadros);
        problemasQuadros += q;
        achou += q;
    }
    return achou;
}

/* Uma partida jogada sozinha ate o fim (a primeira carta sempre), com ou
   sem truco, para a tela de fim ter o que mostrar. */
static void jogar_ate_o_fim(int truco) {
    jogo.tela = JOGO_MENU;
    jogo_soltar_entrada(&jogo, 0);
    jogo_jogar(&jogo);
    jogo_soltar_entrada(&jogo, 0);
    jogo_pular_abertura(&jogo);
    for (int passo = 0; passo < 400000 && partida.estado != PARTIDA_FIM_PARTIDA; passo++) {
        partida_atualizar(&partida, 0.05f);
        if (partida.tempoNoEstado < partida_trava(&partida)) continue;
        if (partida.estado == PARTIDA_VEZ_DO_JOGADOR) {
            if (truco && partida_pode_pedir(&partida, NULL) && passo % 3 == 0) partida_pedir_truco(&partida);
            else partida_jogar_carta(&partida, 0);
        } else if (partida.estado == PARTIDA_RESPOSTA) {
            if (passo % 2 || !partida_responder(&partida, RESPOSTA_CORRER)) partida_responder(&partida, RESPOSTA_ACEITAR);
        } else {
            partida_confirmar(&partida);
        }
    }
    jogo.tela = JOGO_FIM;
    jogo.tempo = 5.0f;
    partida.tempoNoEstado = 5.0f;   /* botoes acesos */
}

int conferir_leitura(void) {
    struct { const char *nome; void (*desenhar)(void); } telas[] = {
        { "placar, guia, crachas e VIRA", tela_hud },
        { "placar com os dois times em 14 W", tela_hud_14w },
        { "pedido pendente", tela_hud_pedido },
        { "resposta ao truco", tela_hud_resposta },
        { "cobertura da troca", tela_cobertura },
        { "placa da rodada (vermelho)", tela_rodada },
        { "placa da rodada (azul)", tela_rodada_azul },
        { "placa da rodada (empate)", tela_rodada_empate },
        { "fim da mao (azul)", tela_fim_mao },
        { "fim da mao (vermelho, +12)", tela_fim_mao_vermelho },
        { "fim da mao empatada", tela_fim_mao_empate },
        { "anuncio do truco", tela_anuncio },
        { "cobertura da resposta", tela_cobertura_resposta },
        { "painel do ESC", tela_saida },
        { "menu", tela_menu },
        { "menu com 14 W em todos os nomes", tela_menu_14w },
        { "mural no menu (jogo aberto do zero: tons normais dos times)", tela_mural },
        { "mural no menu, depois de uma partida (vivos e apagados)", tela_mural_depois_da_partida },
        { "mural vazio", tela_mural_vazio },
    };
    RenderTexture2D rt = LoadRenderTexture(TELA_LARGURA, TELA_ALTURA);
    float menorTam = 1e9f, menorContraste = 1e9f;
    int achou = 0, total = 0, qtdTelas = 0;
    char times[2][NOME_TAMANHO], jogadores[4][NOME_TAMANHO];

    montar_exemplo();
    times_do_exemplo();
    jogo_iniciar(&jogo, &partida);
    for (int t = 0; t < 2; t++) snprintf(jogo.campo[t == 0 ? CAMPO_TIME_AZUL : CAMPO_TIME_VERMELHO], NOME_TAMANHO, "%s", TIMES[t]);
    snprintf(jogo.campo[CAMPO_ASSENTO_0], NOME_TAMANHO, "%s", NOMES[0]);
    snprintf(jogo.campo[CAMPO_ASSENTO_1], NOME_TAMANHO, "%s", NOMES[1]);
    snprintf(jogo.campo[CAMPO_ASSENTO_2], NOME_TAMANHO, "%s", NOMES[2]);
    snprintf(jogo.campo[CAMPO_ASSENTO_3], NOME_TAMANHO, "%s", NOMES[3]);
    jogo_focar(&jogo, CAMPO_ASSENTO_1);
    for (int i = 0; i < (int)(sizeof telas / sizeof telas[0]); i++, qtdTelas++)
        achou += conferir_tela(rt, telas[i].nome, telas[i].desenhar, &menorTam, &menorContraste, &total);
    jogo_focar(&jogo, -1);

    /* a tela de fim, com truco e sem truco (as duas frases); antes, a
       abertura com os nomes desta partida */
    jogar_ate_o_fim(1);
    achou += conferir_tela(rt, "abertura (versus)", tela_abertura, &menorTam, &menorContraste, &total);
    qtdTelas++;
    achou += conferir_tela(rt, "fim de partida com truco", tela_fim, &menorTam, &menorContraste, &total);
    achou += conferir_tela(rt, "VAR (com a negociacao do truco)", tela_var_com_truco, &menorTam, &menorContraste, &total);
    achou += conferir_tela(rt, "VAR (8 fichas na negociacao)", tela_var_oito_fichas, &menorTam, &menorContraste, &total);
    qtdTelas++;
    jogar_ate_o_fim(0);
    achou += conferir_tela(rt, "fim de partida sem truco", tela_fim, &menorTam, &menorContraste, &total);
    achou += conferir_tela(rt, "fim de partida, aba do mural", tela_fim_mural, &menorTam, &menorContraste, &total);
    qtdTelas += 4;
    /* o PIOR CASO do nome do time: 14 letras W (o maximo do menu, com a
       letra mais larga da fonte de titulo) nos dois times. A frase de
       vitoria e o nome ao lado dos pontos encolhem, e nenhum pode cair
       abaixo de TEMA_TEXTO_MIN (era o que passava despercebido: os nomes
       reais de 14 letras cabem sem encolher tanto) */
    for (int t = 0; t < 2; t++)
        snprintf(jogo.campo[t == 0 ? CAMPO_TIME_AZUL : CAMPO_TIME_VERMELHO], NOME_TAMANHO, "%s", "WWWWWWWWWWWWWW");
    jogar_ate_o_fim(0);
    achou += conferir_tela(rt, "fim de partida, nome mais largo (14 W)", tela_fim, &menorTam, &menorContraste, &total);
    qtdTelas++;
    for (int t = 0; t < 2; t++)
        snprintf(jogo.campo[t == 0 ? CAMPO_TIME_AZUL : CAMPO_TIME_VERMELHO], NOME_TAMANHO, "%s", TIMES[t]);
    partida_encerrar(&partida);

    /* devolve os nomes padrao (a conferencia nao deixa rastro) */
    for (int t = 0; t < 2; t++) snprintf(times[t], NOME_TAMANHO, "%s", partida_time_padrao(t));
    for (int s = 0; s < 4; s++) snprintf(jogadores[s], NOME_TAMANHO, "%s", partida_nome_padrao(s));
    partida_definir_nomes((const char (*)[NOME_TAMANHO])times, (const char (*)[NOME_TAMANHO])jogadores);
    caderneta_destruir(&exemplo);
    times_gui_limpar();   /* nenhum time nem destaque fica da conferencia */
    UnloadRenderTexture(rt);

    TraceLog(problemasQuadros ? LOG_WARNING : LOG_INFO,
             "CONFERENCIA: quadros: %d textos e elementos em %d telas; %d saem do quadro em que estao", conferidosQuadros,
             qtdTelas, problemasQuadros);
    TraceLog(problemasBordas || ladosConferidos == 0 ? LOG_WARNING : LOG_INFO,
             "CONFERENCIA: bordas: %d lados de paineis sobre cenario; menor contraste %.1f:1 com o fundo ao lado (minimo "
             "%.1f); %d abaixo",
             ladosConferidos, menorBorda, TEMA_CENARIO_CONTRASTE_MIN, problemasBordas);
    TraceLog(achou ? LOG_WARNING : LOG_INFO,
             "CONFERENCIA: leitura: %d textos em %d telas; menor letra %.1f px (minimo %.0f), menor contraste %.1f:1 "
             "(minimo %.1f); %d problemas",
             total, qtdTelas, menorTam, TEMA_TEXTO_MIN, menorContraste, TEMA_CONTRASTE_MIN, achou);
    return achou == 0;
}
