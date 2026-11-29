#include <stdio.h>
#include "tela_fim.h"
#include "ui.h"
#include "tela.h"
#include "estatisticas.h"
#include "anima.h"
#include "bar.h"
#include "tabela_fregueses.h"
#include "rlgl.h"
#include <math.h>

#define FIM_ENTRADA ANIMA_FIM_ENTRADA   /* a tela entra por cima da mesa */

/* Um quadro no meio, com duas abas (ESTATISTICAS e MURAL), centrado na
   largura; as laterais ficam so com o fundo do bar (os bonecos de pe sairam:
   o vencedor ja esta no titulo). As estatisticas sao frente a frente: o
   time azul a esquerda, o nome da estatistica no meio, o vermelho a
   direita, como no placar. */
#define FIM_QUADRO    ((Rectangle){ 330, 200, 1260, 690 })
#define FIM_LINHAS_TOPO 240.0f /* do alto do quadro ate a primeira linha: placar, folga, abas, folga */
#define FIM_FOLGA_MAX  60.0f   /* folga maxima entre as linhas */
#define FIM_ABA_LARG  212.0f   /* as duas abas no meio do quadro, abaixo do placar final */
#define FIM_ABA_Y     162.0f   /* do alto do quadro: 28 px abaixo do placar (que acaba em 134) */
#define FIM_ABA_ALT    56.0f
#define FIM_LINHA_ALT  76.0f
#define FIM_MEIO_LARG 440.0f   /* a coluna dos nomes das estatisticas */
/* Do lado de dentro da moldura ate o conteudo: a lousa da arte comeca a
   ~40 px da beirada; 56 deixa as caixas respirarem longe da madeira. */
#define FIM_MARGEM     56.0f
/* A FRASE DE VITORIA no topo, em duas linhas centradas: o NOME DO TIME,
   grande, na cor dele, e "VENCEU O JOGO", menor, em creme (o tamanho que
   era do "FIM DE PARTIDA"); as duas com o contorno escuro e a sombra macia
   (ui_titulo_contornado). Juntas ocupam ~178 px dos 200 acima do quadro.
   O nome encolhe ate caber na largura do quadro (14 letras largas cabem
   com folga acima do minimo de leitura). */
#define FIM_TIME_Y      10.0f
#define FIM_TIME_LETRA 116.0f
#define FIM_VENCEU_Y   130.0f
#define FIM_VENCEU_LETRA 58.0f

static UiBotao botaoRevanche, botaoMenu, botaoVar, botaoSair, botaoAba[2];
static int aba;              /* 0 = ESTATISTICAS, 1 = MURAL */

/* A aba MURAL: a tabela dos fregueses (tabela_fregueses.c, a mesma
   da janela do menu), entre as abas e o fundo do quadro. */
static TabelaFregueses tabela;
static Rectangle area_tabela(void) {
    Rectangle q = FIM_QUADRO;
    return (Rectangle){ q.x + FIM_MARGEM, q.y + FIM_LINHAS_TOPO - 6.0f, q.width - 2.0f * FIM_MARGEM,
                        q.height - FIM_LINHAS_TOPO + 6.0f - FIM_MARGEM };
}
static int abaDaPartida = -1;   /* cada partida nova abre nas estatisticas */

Rectangle fim_area_revanche(void) { return (Rectangle){ 285, 920, 440, 100 }; }
Rectangle fim_area_menu(void) { return (Rectangle){ 755, 920, 420, 100 }; }
Rectangle fim_area_var(void) { return (Rectangle){ 1205, 920, 200, 100 }; }
Rectangle fim_area_sair(void) { return (Rectangle){ 1435, 920, 200, 100 }; }
Rectangle fim_area_aba(int i) {
    Rectangle q = FIM_QUADRO;
    float meio = q.x + q.width * 0.5f;
    /* numa linha so delas, com uma folga clara abaixo do placar final: nao
       encostam nem parecem parte dele */
    return (Rectangle){ i == 0 ? meio - FIM_ABA_LARG - 6.0f : meio + 6.0f, q.y + FIM_ABA_Y, FIM_ABA_LARG, FIM_ABA_ALT };
}

Rectangle fim_area_quadro(void) {
    return FIM_QUADRO;
}

/* Troca de aba; entrar no historico pede a rolagem ate a partida. */
static void escolher_aba(int i) {
    if (i == 1 && aba != 1) tabela_fregueses_abrir(&tabela);   /* abre rolada ate a partida */
    aba = (i == 1);
}

void fim_mostrar_aba(int i) {
    escolher_aba(i);
}

int fim_aba(const Jogo *j) {
    /* a aba guardada e da partida anterior ate o fim_atualizar desta trocar */
    return (abaDaPartida == j->partidas) ? aba : 0;
}

static int ativo(const Jogo *j) {
    return j->tempo >= FIM_ENTRADA && j->partida->tempoNoEstado >= PARTIDA_TEMPO_TRAVA && jogo_aceita_entrada(j);
}

AcaoFim fim_atualizar(const Jogo *j, Vector2 mouse, float dt) {
    int clique = IsMouseButtonPressed(MOUSE_BUTTON_LEFT), pode = ativo(j), sobre = 0;
    int revanche = ui_botao_atualizar(&botaoRevanche, fim_area_revanche(), pode, mouse, clique, dt);
    int menu = ui_botao_atualizar(&botaoMenu, fim_area_menu(), pode, mouse, clique, dt);
    int sair = ui_botao_atualizar(&botaoSair, fim_area_sair(), pode, mouse, clique, dt);
    int var = ui_botao_atualizar(&botaoVar, fim_area_var(), pode, mouse, clique, dt);
    if (abaDaPartida != j->partidas) {
        abaDaPartida = j->partidas;
        aba = 0;
        tabela = (TabelaFregueses){ 0 };
    }
    /* a rolagem do historico: roda do mouse sobre a tabela, setas e Page Up/Down */
    if (pode && aba == 1) tabela_fregueses_atualizar(&tabela, area_tabela(), mouse);
    for (int i = 0; i < 2; i++) {
        if (ui_botao_atualizar(&botaoAba[i], fim_area_aba(i), pode && aba != i, mouse, clique, dt)) escolher_aba(i);
        sobre |= pode && aba != i && ui_sobre(fim_area_aba(i), mouse);
    }
    sobre |= pode && (ui_sobre(fim_area_revanche(), mouse) || ui_sobre(fim_area_menu(), mouse) ||
                      ui_sobre(fim_area_sair(), mouse) || ui_sobre(fim_area_var(), mouse));
    SetMouseCursor(sobre ? MOUSE_CURSOR_POINTING_HAND : MOUSE_CURSOR_DEFAULT);
    if (pode && (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_KP_ENTER))) revanche = 1;
    if (pode && IsKeyPressed(KEY_TAB)) escolher_aba(!aba);
    if (revanche) return FIM_REVANCHE;
    if (menu) return FIM_MENU;
    if (var) return FIM_VAR;
    if (sair) return FIM_SAIR;
    return FIM_NADA;
}

static Color cor_cheia(int dupla) {
    return dupla == 0 ? TEMA_COR_DUPLA_A : TEMA_COR_DUPLA_B;
}

/* Uma aba: a escolhida e dourada com texto escuro (parte do quadro); a
   outra e escura, e clicavel. */
static void desenhar_aba(int i, const char *rotulo, float a) {
    Rectangle r = fim_area_aba(i);
    int escolhida = (aba == i);
    float d = botaoAba[i].destaque;
    Color fundo = escolhida ? TEMA_COR_MOLDURA : ColorBrightness((Color){ 52, 44, 36, 255 }, 0.3f * d);
    Color texto = escolhida ? (Color){ 30, 20, 12, 255 } : TEMA_COR_TEXTO;
    ui_sombra_peca(r, a);
    DrawRectangleRounded(r, 0.3f, 8, Fade(fundo, a));
    if (!escolhida) DrawRectangleRoundedLinesEx(r, 0.3f, 8, 2.0f, Fade(TEMA_COR_MOLDURA, a));
    ui_titulo_que_cabe(rotulo, r.x + r.width * 0.5f, r.y + (r.height - 30.0f) * 0.5f, 30.0f, r.width - 16.0f, Fade(texto, a));
}

/* Uma linha frente a frente: o valor de cada time sobre um fundo leve na
   cor dele, o nome no meio. Valor NULL: um traco (nao se aplica). */
/* Uma linha entrando: desliza do lado de fora e acende (u de 0 a 1). */
static void linha(float y, const char *nome, const char *azul, const char *vermelho, float a) {
    Rectangle q = FIM_QUADRO;
    if (a <= 0.0f) return;
    float meio = q.x + q.width * 0.5f;
    float lado = (q.width - 2.0f * FIM_MARGEM - FIM_MEIO_LARG) * 0.5f;
    Rectangle esq = { q.x + FIM_MARGEM, y, lado, FIM_LINHA_ALT };
    Rectangle dir = { meio + FIM_MEIO_LARG * 0.5f, y, lado, FIM_LINHA_ALT };
    const char *v[2] = { azul ? azul : "—", vermelho ? vermelho : "—" };
    Rectangle lados[2] = { esq, dir };
    for (int d = 0; d < 2; d++) {
        DrawRectangleRounded(lados[d], 0.25f, 8, Fade(ColorBrightness(cor_cheia(d), -0.45f), 0.85f * a));
        ui_titulo(v[d], lados[d].x + lados[d].width * 0.5f, y + (FIM_LINHA_ALT - 60.0f) * 0.5f, 60.0f,
                  Fade(TEMA_COR_TEXTO, a));
    }
    ui_texto(nome, meio, y + (FIM_LINHA_ALT - 32.0f) * 0.5f, 32.0f, Fade(TEMA_COR_TEXTO_2, a));
}


/* O PLACAR FINAL, na mesma linguagem do placar da mesa (hud.c): uma faixa
   so, na largura das linhas de estatistica, com a moldura fina e o fio
   dourado em volta (ui_quadro) e a sombra macia; metade esquerda do time
   azul, direita do vermelho. Em cada metade, o nome do time em creme na
   ponta de fora e, colado ao centro, os pontos num ENCAIXE mais escuro da
   mesma cor; no meio, entre os dois numeros, um "X" pequeno dourado. O
   VENCEDOR fica no tom vivo do time (o mesmo do MURAL) e com os pontos
   maiores; o perdedor, num tom proprio do placar, menos vivo mas ainda
   claramente azul ou vermelho (TEMA_PLACAR_*_PERDEU); o encaixe e a ponta
   de fora acompanham, mais escuros. Quem ganhou se ve de relance so pela
   faixa. O nome encolhe
   dentro da sua metade (14 W: ~32 px). */
#define FIM_PLACAR_Y       50.0f   /* do alto do quadro (a lousa comeca a ~40) */
#define FIM_PLACAR_ALT     84.0f
#define FIM_PLACAR_BORDA   10.0f   /* a moldura fina */
#define FIM_PLACAR_MEIO    64.0f   /* a faixa escura do "X" */
#define FIM_PLACAR_NOME    40.0f
#define FIM_PONTOS_VENCEU  60.0f
#define FIM_PONTOS_PERDEU  46.0f
static Rectangle placar_rect(void) {
    Rectangle q = FIM_QUADRO;
    return (Rectangle){ q.x + FIM_MARGEM, q.y + FIM_PLACAR_Y, q.width - 2.0f * FIM_MARGEM, FIM_PLACAR_ALT };
}
static void placar_final(const PartidaGui *p, float a) {
    Rectangle f = placar_rect();
    Rectangle in = { f.x + FIM_PLACAR_BORDA, f.y + FIM_PLACAR_BORDA, f.width - 2.0f * FIM_PLACAR_BORDA,
                     f.height - 2.0f * FIM_PLACAR_BORDA };
    float metade = (in.width - FIM_PLACAR_MEIO) * 0.5f, cx = in.x + in.width * 0.5f;
    ui_quadro(f, FIM_PLACAR_BORDA, a);
    for (int d = 0; d < 2; d++) {
        int venceu = (d == p->duplaVencedoraPartida);
        Color base = d == 0 ? (venceu ? TEMA_MURAL_AZUL_VIVO : TEMA_PLACAR_AZUL_PERDEU)
                            : (venceu ? TEMA_MURAL_VERMELHO_VIVO : TEMA_PLACAR_VERMELHO_PERDEU);
        Color fora = ColorBrightness(base, -0.25f), encaixe = ColorBrightness(base, -0.45f);
        Rectangle h = { d == 0 ? in.x : cx + FIM_PLACAR_MEIO * 0.5f, in.y, metade, in.height };
        const char *pts = TextFormat("%d", partida_pontos(p, d));
        float tam = venceu ? FIM_PONTOS_VENCEU : FIM_PONTOS_PERDEU;
        float we = ui_medir(FONTE_TITULO, "12", FIM_PONTOS_VENCEU, 1.0f).x + 28.0f;   /* a largura de "12" grande: igual nos dois */
        Rectangle enc = { d == 0 ? h.x + h.width - we - 8.0f : h.x + 8.0f, h.y + 6.0f, we, h.height - 12.0f };
        float nomeX0 = d == 0 ? h.x + 16.0f : enc.x + enc.width + 14.0f;
        float nomeX1 = d == 0 ? enc.x - 14.0f : h.x + h.width - 16.0f;
        /* a cor mais escura na ponta de fora, a cheia junto do centro */
        if (d == 0) DrawRectangleGradientH((int)h.x, (int)h.y, (int)h.width, (int)h.height, Fade(fora, a), Fade(base, a));
        else DrawRectangleGradientH((int)h.x, (int)h.y, (int)h.width, (int)h.height, Fade(base, a), Fade(fora, a));
        DrawRectangleRounded(enc, 0.25f, 8, Fade(encaixe, a));
        ui_titulo(pts, enc.x + enc.width * 0.5f, enc.y + (enc.height - tam) * 0.5f, tam, Fade(TEMA_COR_TEXTO, a));
        ui_titulo_que_cabe(partida_nome_do_time(d), (nomeX0 + nomeX1) * 0.5f, h.y + (h.height - FIM_PLACAR_NOME) * 0.5f,
                           FIM_PLACAR_NOME, nomeX1 - nomeX0, Fade(TEMA_COR_TEXTO, a));
    }
    /* o meio: a faixa escura e o "X" dourado entre os dois numeros */
    DrawRectangleRec((Rectangle){ cx - FIM_PLACAR_MEIO * 0.5f, in.y, FIM_PLACAR_MEIO, in.height }, Fade((Color){ 26, 22, 20, 255 }, a));
    ui_titulo("X", cx, in.y + (in.height - 32.0f) * 0.5f, 32.0f, Fade(TEMA_COR_MOLDURA, a));
}

/* O tempo de cada linha: aparece na sua vez e os numeros contam de zero. */
static float aparece(float t, int i) {
    return anima_suave((t - ANIMA_FIM_LINHA0 - i * ANIMA_FIM_LINHA_PASSO) / ANIMA_FIM_LINHA_DUR);
}
static int conta(int valor, float t, int i) {
    float u = anima_suave((t - ANIMA_FIM_LINHA0 - i * ANIMA_FIM_LINHA_PASSO) / ANIMA_FIM_CONTA);
    return (int)lroundf(valor * u);
}

static void aba_estatisticas(const PartidaGui *p, float a, float tempo) {
    Rectangle q = FIM_QUADRO;
    EstatisticasPartida e;
    char m[2][8], t[2][8], c[2][16], x[2][8];
    float topo = q.y + FIM_LINHAS_TOPO, fundo = q.y + q.height - 56.0f;   /* acima da madeira de baixo */
    int semTruco;
    estatisticas_calcular(p->historico, &e);
    semTruco = (e.pedidos == 0);
    /* a linha 3 (maior mao) e a segunda quando nao houve truco */
    for (int d = 0; d < 2; d++) {
        int iMaior = semTruco ? 1 : 3;
        snprintf(m[d], sizeof m[d], "%d", conta(e.maosGanhas[d], tempo, 0));
        snprintf(t[d], sizeof t[d], "%d", conta(e.pedidosTime[d], tempo, 1));
        snprintf(x[d], sizeof x[d], "%d", conta(e.maiorMao[d], tempo, iMaior));
        /* CORRERAM DO TRUCO: so quantas vezes (estatisticas_texto_corridas) */
        estatisticas_texto_corridas(conta(e.corridasTime[d], tempo, 2), c[d], (int)sizeof c[d]);
    }
    placar_final(p, a);
    {
        /* As linhas ocupam a altura do quadro abaixo das abas: folga igual
           entre elas (no maximo FIM_FOLGA_MAX), o bloco centrado. Sem
           truco, so as duas que valem e a nota embaixo. */
        int n = semTruco ? 2 : 4;
        float nota = semTruco ? 26.0f + 40.0f : 0.0f;
        float folga = (fundo - topo - n * FIM_LINHA_ALT - nota) / (n - 1);
        float passo, y;
        if (folga > FIM_FOLGA_MAX) folga = FIM_FOLGA_MAX;
        passo = FIM_LINHA_ALT + folga;
        y = topo + (fundo - topo - (n * FIM_LINHA_ALT + (n - 1) * folga + nota)) * 0.5f;
        if (semTruco) {
            linha(y, "MÃOS GANHAS", m[0], m[1], a * aparece(tempo, 0));
            linha(y + passo, "MAIOR MÃO LEVADA", e.maiorMao[0] > 0 ? x[0] : NULL, e.maiorMao[1] > 0 ? x[1] : NULL,
                  a * aparece(tempo, 1));
            ui_texto("Ninguém pediu truco nesta partida", q.x + q.width * 0.5f, y + passo + FIM_LINHA_ALT + 26.0f, 32.0f,
                     Fade(TEMA_COR_TEXTO_2, a * aparece(tempo, 2)));
            return;
        }
        linha(y, "MÃOS GANHAS", m[0], m[1], a * aparece(tempo, 0));
        linha(y + passo, "TRUCOS PEDIDOS", t[0], t[1], a * aparece(tempo, 1));
        linha(y + 2 * passo, "CORRERAM DO TRUCO", c[0], c[1], a * aparece(tempo, 2));
        linha(y + 3 * passo, "MAIOR MÃO LEVADA", e.maiorMao[0] > 0 ? x[0] : NULL, e.maiorMao[1] > 0 ? x[1] : NULL,
              a * aparece(tempo, 3));
    }
}

int fim_mural_quantos(void) {
    return tabela_fregueses_quantos();
}

void fim_rolar_mural(int passo) {
    tabela_fregueses_rolar(&tabela, area_tabela(), passo);
}

/* MURAL: a caderneta inteira, crescente de maos ganhas, cada linha na cor
   do time; os quatro desta partida em destaque (times_gui). */
static void aba_mural(const PartidaGui *p, float a, float tempo) {
    placar_final(p, a);
    tabela_fregueses_desenhar(&tabela, area_tabela(), a, tempo - ANIMA_FIM_LINHA0);
}

void fim_desenhar(const Jogo *j) {
    const PartidaGui *p = j->partida;
    int d = p->duplaVencedoraPartida;
    float t = j->tempo, a = anima_suave(t / FIM_ENTRADA), cx = TELA_LARGURA * 0.5f;
    float titulo = anima_suave((t - ANIMA_FIM_TITULO) / ANIMA_FIM_TITULO_DUR);
    float quadro = anima_suave((t - ANIMA_FIM_QUADRO) / ANIMA_FIM_QUADRO_DUR);
    Color cor = tema_cor_texto_da_dupla(d);
    Rectangle q = FIM_QUADRO;
    if (d != 0 && d != 1) return;

    /* o bar (o mesmo do menu, andando de lado devagar) cobre a mesa, mais
       escuro: o quadro e o titulo e que importam; as laterais ficam so com
       ele */
    bar_desenhar(t, a);
    DrawRectangle(0, 0, TELA_LARGURA, TELA_ALTURA, Fade(BLACK, 0.5f * a));
    /* a parede escurece atras do quadro, parada (so o quadro sobe). ANTES
       do titulo: a mancha passa ~70 px para fora do quadro e cobria o
       "VENCEU O JOGO", logo acima dele */
    ui_cenario_escurecer(q, quadro);
    /* A FRASE DE VITORIA, centrada no espaco acima do quadro (y 0 a 200):
       o nome do time vencedor, grande, na cor dele, caindo no lugar, e
       "VENCEU O JOGO" em creme logo abaixo, as duas com o contorno escuro e
       a sombra macia (soltas sobre o fundo pintado e quente). Nome largo
       encolhe ate caber na largura do quadro e fica centrado na altura da
       linha dele (o vao ate a linha 2 nao abre). Os nomes dos jogadores
       ficam no MURAL; o placar final, no alto das colunas do quadro. */
    {
        const char *nome = partida_nome_do_time(d);
        float livre = q.width - 2.0f * TEMA_TITULO_CONTORNO;
        float w = ui_medir(FONTE_TITULO, nome, FIM_TIME_LETRA, 1.0f).x;
        float letra = w > livre ? FIM_TIME_LETRA * livre / w : FIM_TIME_LETRA;
        float y = FIM_TIME_Y + (FIM_TIME_LETRA - letra) * 0.5f - 40.0f * (1.0f - titulo);
        ui_titulo_contornado(nome, cx, y, letra, q.width, Fade(cor, titulo));
        ui_titulo_contornado("VENCEU O JOGO", cx, FIM_VENCEU_Y, FIM_VENCEU_LETRA, q.width, Fade(TEMA_COR_TEXTO, titulo));
    }

    /* o quadro sobe; as linhas chegam uma a uma, contando */
    rlPushMatrix();
    rlTranslatef(0.0f, (1.0f - quadro) * 120.0f, 0.0f);
    ui_painel_cenario(q, quadro);
    desenhar_aba(0, "ESTATÍSTICAS", quadro);
    desenhar_aba(1, "MURAL", quadro);
    if (aba == 0) aba_estatisticas(p, quadro, t);
    else aba_mural(p, quadro, t);
    rlPopMatrix();

    ui_botao_com_dica(&botaoRevanche, fim_area_revanche(), "REVANCHE", "ENTER", UI_COR_BOTAO_JOGAR, 46.0f, ativo(j));
    ui_botao_desenhar(&botaoMenu, fim_area_menu(), "MENU PRINCIPAL", UI_COR_BOTAO_SAIR, 46.0f, ativo(j));
    ui_botao_desenhar(&botaoVar, fim_area_var(), "VAR", (Color){ 40, 70, 120, 255 }, 50.0f, ativo(j));
    ui_botao_desenhar(&botaoSair, fim_area_sair(), "SAIR", UI_COR_BOTAO_SAIR, 50.0f, ativo(j));
}
