#include <stdio.h>
#include "tela_fim.h"
#include "ui.h"
#include "tela.h"
#include "retrato.h"
#include "estatisticas.h"
#include "anima.h"
#include "bar.h"
#include "caderneta_gui.h"
#include <string.h>
#include "rlgl.h"
#include <math.h>

#define FIM_ENTRADA ANIMA_FIM_ENTRADA   /* a tela entra por cima da mesa */

/* Um quadro no meio, com duas abas (ESTATISTICAS e MURAL DO BAR), e os
   avatares do time vencedor INTEIROS nas colunas dos lados, respirando como
   no VERSUS. As estatisticas sao frente a frente: o time azul a esquerda, o
   nome da estatistica no meio, o vermelho a direita, como no placar. */
#define FIM_QUADRO    ((Rectangle){ 330, 200, 1260, 690 })
#define FIM_AVATAR_L  260.0f   /* 512 x 768 reduzido: 260 x 390 */
#define FIM_AVATAR_A  390.0f
#define FIM_AVATAR_PE 800.0f   /* y dos pes, na altura das ultimas linhas */
#define FIM_LINHAS_TOPO 206.0f /* do alto do quadro ate a primeira linha (abaixo das abas) */
#define FIM_FOLGA_MAX  60.0f   /* folga maxima entre as linhas */
#define FIM_ABA_LARG  212.0f   /* as duas abas no meio do quadro, abaixo dos nomes dos times */
#define FIM_ABA_ALT    56.0f
#define FIM_LINHA_ALT  76.0f
#define FIM_MEIO_LARG 440.0f   /* a coluna dos nomes das estatisticas */

static UiBotao botaoRevanche, botaoMenu, botaoVar, botaoSair, botaoAba[2];
static int aba;              /* 0 = ESTATISTICAS, 1 = MURAL DO BAR */

/* MURAL: tabela dos fregueses da caderneta. A rolagem e de linha inteira
   (nada fica cortado na borda: a conferencia de quadros continua valendo)
   e a copia so e refeita quando a caderneta grava (cadgui_versao). */
#define MURAL_LINHAS   6
#define MURAL_LINHA_ALT 62.0f
#define MURAL_CAB_ALT   44.0f
#define MURAL_MAX      10000   /* o limite da caderneta (CADERNETA_LIMITE) */
static FreguesAVL mural[MURAL_MAX];
static int muralQtd, muralRolagem;
/* Ao abrir a aba, a tabela rola ate os jogadores da partida (a ordem
   crescente pode deixa-los no meio de muitos fregueses). Feito no desenho,
   que e quando a copia da caderneta esta em dia; a rolagem de quem joga
   (roda, setas) cancela. */
static int muralFocar;
static unsigned muralVersao = (unsigned)-1;
static int abaDaPartida = -1;   /* cada partida nova abre nas estatisticas */

Rectangle fim_area_revanche(void) { return (Rectangle){ 285, 920, 440, 100 }; }
Rectangle fim_area_menu(void) { return (Rectangle){ 755, 920, 420, 100 }; }
Rectangle fim_area_var(void) { return (Rectangle){ 1205, 920, 200, 100 }; }
Rectangle fim_area_sair(void) { return (Rectangle){ 1435, 920, 200, 100 }; }
Rectangle fim_area_aba(int i) {
    Rectangle q = FIM_QUADRO;
    float meio = q.x + q.width * 0.5f;
    /* numa linha so delas, abaixo dos nomes e pontos dos times (nomes de
       14 letras nao encostam nelas) */
    return (Rectangle){ i == 0 ? meio - FIM_ABA_LARG - 6.0f : meio + 6.0f, q.y + 122.0f, FIM_ABA_LARG, FIM_ABA_ALT };
}

/* No meio de cada coluna lateral (entre a borda da tela e o quadro). */
Rectangle fim_area_avatar(int k) {
    Rectangle q = FIM_QUADRO;
    float ax = k == 0 ? q.x * 0.5f : q.x + q.width + (TELA_LARGURA - q.x - q.width) * 0.5f;
    return (Rectangle){ ax - FIM_AVATAR_L * 0.5f, FIM_AVATAR_PE - FIM_AVATAR_A, FIM_AVATAR_L, FIM_AVATAR_A };
}

Rectangle fim_area_quadro(void) {
    return FIM_QUADRO;
}

/* Troca de aba; entrar no mural pede a rolagem ate a partida. */
static void escolher_aba(int i) {
    if (i == 1 && aba != 1) muralFocar = 1;
    aba = (i == 1);
}

void fim_mostrar_aba(int i) {
    escolher_aba(i);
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
        muralRolagem = 0;
        muralFocar = 0;
    }
    /* a rolagem do mural: roda do mouse sobre o quadro, setas e Page Up/Down */
    if (pode && aba == 1) {
        float roda = GetMouseWheelMove();
        int passo = 0;
        if (ui_sobre(fim_area_quadro(), mouse) && roda != 0.0f) passo = roda > 0 ? -1 : 1;
        if (IsKeyPressed(KEY_DOWN) || IsKeyPressedRepeat(KEY_DOWN)) passo = 1;
        if (IsKeyPressed(KEY_UP) || IsKeyPressedRepeat(KEY_UP)) passo = -1;
        if (IsKeyPressed(KEY_PAGE_DOWN)) passo = MURAL_LINHAS;
        if (IsKeyPressed(KEY_PAGE_UP)) passo = -MURAL_LINHAS;
        if (passo != 0) fim_rolar_mural(passo);
    }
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
    float lado = (q.width - 80.0f - FIM_MEIO_LARG) * 0.5f;
    Rectangle esq = { q.x + 40.0f, y, lado, FIM_LINHA_ALT };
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

/* "X de Y" (corridas de quantos pedidos o time respondeu); sem pedido
   respondido, o traco. */
static const char *taxa(char *buf, int n, int corridas, int respostas) {
    if (respostas == 0) return NULL;
    snprintf(buf, (size_t)n, "%d de %d", corridas, respostas);
    return buf;
}

/* Em cima de cada coluna: o nome do time e os pontos finais dele, grandes
   (o placar final mora aqui, sem repetir o nome do time em outra linha). */
static void cabecalho(const PartidaGui *p, float a) {
    Rectangle q = FIM_QUADRO;
    float lado = (q.width - 80.0f - FIM_MEIO_LARG) * 0.5f;
    for (int d = 0; d < 2; d++) {
        float cx = d == 0 ? q.x + 40.0f + lado * 0.5f : q.x + q.width - 40.0f - lado * 0.5f;
        float y = q.y + 34.0f;
        Color cor = tema_cor_texto_da_dupla(d);
        const char *pts = TextFormat("%d", partida_pontos(p, d));
        float wp = ui_medir(FONTE_TITULO, pts, 76.0f, 1.0f).x;
        /* nome e pontos lado a lado, centrados na coluna */
        float wn = ui_medir(FONTE_TITULO, partida_nome_do_time(d), 44.0f, 1.0f).x;
        if (wn > lado - wp - 60.0f) wn = lado - wp - 60.0f;
        ui_titulo_que_cabe(partida_nome_do_time(d), cx - (wp + 24.0f) * 0.5f, y + 18.0f, 44.0f, lado - wp - 60.0f,
                           Fade(cor, a));
        ui_titulo(pts, cx + (wn + 24.0f) * 0.5f, y, 76.0f, Fade(TEMA_COR_TEXTO, a));
    }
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
    float topo = q.y + FIM_LINHAS_TOPO, fundo = q.y + q.height - 34.0f;
    int semTruco;
    estatisticas_calcular(p->historico, &e);
    semTruco = (e.pedidos == 0);
    /* a linha 3 (maior mao) e a segunda quando nao houve truco */
    for (int d = 0; d < 2; d++) {
        int iMaior = semTruco ? 1 : 3;
        snprintf(m[d], sizeof m[d], "%d", conta(e.maosGanhas[d], tempo, 0));
        snprintf(t[d], sizeof t[d], "%d", conta(e.pedidosTime[d], tempo, 1));
        snprintf(x[d], sizeof x[d], "%d", conta(e.maiorMao[d], tempo, iMaior));
        e.corridasTime[d] = conta(e.corridasTime[d], tempo, 2);
        e.respondeuTime[d] = e.respondeuTime[d] > 0 ? (conta(e.respondeuTime[d], tempo, 2) > 0 ? conta(e.respondeuTime[d], tempo, 2) : 1) : 0;
    }
    cabecalho(p, a);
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
        linha(y + 2 * passo, "CORRERAM DO TRUCO", taxa(c[0], 16, e.corridasTime[0], e.respondeuTime[0]),
              taxa(c[1], 16, e.corridasTime[1], e.respondeuTime[1]), a * aparece(tempo, 2));
        linha(y + 3 * passo, "MAIOR MÃO LEVADA", e.maiorMao[0] > 0 ? x[0] : NULL, e.maiorMao[1] > 0 ? x[1] : NULL,
              a * aparece(tempo, 3));
    }
}

static void atualizar_mural(void) {
    if (muralVersao == cadgui_versao()) return;
    muralVersao = cadgui_versao();
    muralQtd = cadgui_mural(mural, MURAL_MAX);
}

int fim_mural_quantos(void) {
    atualizar_mural();
    return muralQtd;
}

void fim_rolar_mural(int passo) {
    int max;
    atualizar_mural();
    max = muralQtd > MURAL_LINHAS ? muralQtd - MURAL_LINHAS : 0;
    if (passo != 0) muralFocar = 0;   /* quem rola escolheu onde ficar */
    muralRolagem += passo;
    if (muralRolagem > max) muralRolagem = max;
    if (muralRolagem < 0) muralRolagem = 0;
}

/* O assento de quem esta nesta partida com esse nome (a chave da
   caderneta e o nome exato), ou -1. */
static int assento_na_partida(const char *nome) {
    for (int s = 0; s < 4; s++)
        if (strcmp(partida_nome(s), nome) == 0) return s;
    return -1;
}

/* As colunas: o freguês (retrato e nome) e as quatro contas da caderneta,
   centradas. A mao mais cara e a taxa de correu da partida ficam na aba
   ESTATISTICAS, tiradas do historico. */
static const float MURAL_COL_X[4] = { 640.0f, 810.0f, 980.0f, 1140.0f };   /* do x do quadro */
static const char *const MURAL_COL_NOME[4] = { "PARTIDAS", "MÃOS GANHAS", "TRUCOS", "CORREU" };

/* MURAL DO BAR: a caderneta inteira, da menor para a maior quantidade de
   maos ganhas (a ordem e so da tela; a caderneta segue alfabetica). Quem
   esta nesta partida aparece com o retrato e a faixa na cor do time. */
static void aba_mural(const PartidaGui *p, float a, float tempo) {
    Rectangle q = FIM_QUADRO;
    float x0 = q.x + 40.0f, largura = q.width - 110.0f;
    float topo = q.y + FIM_LINHAS_TOPO - 6.0f, y;
    int n;
    cabecalho(p, a);
    if (cadgui_estado() != CADGUI_ABERTA) {
        ui_texto(cadgui_estado() == CADGUI_ILEGIVEL ? "A caderneta.txt não pôde ser lida" : "Sem caderneta nesta mesa",
                 q.x + q.width * 0.5f, q.y + q.height * 0.55f, 36.0f, Fade(TEMA_COR_TEXTO_2, a));
        return;
    }
    n = fim_mural_quantos();
    if (n == 0) {
        ui_texto("Ninguém na caderneta ainda", q.x + q.width * 0.5f, q.y + q.height * 0.55f, 36.0f,
                 Fade(TEMA_COR_TEXTO_2, a));
        return;
    }
    if (muralFocar) {
        /* a primeira e a ultima linha dos jogadores da partida; se cabem
           juntas, ficam centradas na janela de 6; se nao, a primeira no topo */
        int primeira = -1, ultima = -1;
        for (int i = 0; i < n; i++)
            if (assento_na_partida(mural[i].nome) >= 0) {
                if (primeira < 0) primeira = i;
                ultima = i;
            }
        if (primeira >= 0) {
            int vao = MURAL_LINHAS - (ultima - primeira + 1);
            muralRolagem = vao >= 0 ? primeira - vao / 2 : primeira;
        }
        muralFocar = 0;
    }
    fim_rolar_mural(0);   /* a caderneta pode ter encolhido: a rolagem volta para dentro */

    /* cabecalho das colunas e, a direita, quais linhas aparecem */
    ui_escrever(FONTE_TEXTO, "FREGUÊS", (Vector2){ x0 + 16.0f, topo + 8.0f }, 28.0f, 1.0f, Fade(TEMA_COR_TEXTO_2, a));
    for (int c = 0; c < 4; c++)
        ui_texto(MURAL_COL_NOME[c], q.x + MURAL_COL_X[c], topo + 8.0f, 28.0f, Fade(TEMA_COR_TEXTO_2, a));
    DrawRectangle((int)x0, (int)(topo + MURAL_CAB_ALT - 4.0f), (int)largura, 2, Fade(TEMA_COR_MOLDURA, 0.6f * a));

    y = topo + MURAL_CAB_ALT + 4.0f;
    for (int k = 0; k < MURAL_LINHAS && muralRolagem + k < n; k++) {
        const FreguesAVL *f = &mural[muralRolagem + k];
        int s = assento_na_partida(f->nome);
        float u = a * aparece(tempo, k < 4 ? k : 3);   /* entram como as linhas das estatisticas */
        Rectangle faixa = { x0, y + 3.0f, largura, MURAL_LINHA_ALT - 6.0f };
        float meio = y + MURAL_LINHA_ALT * 0.5f;
        unsigned long long v[4] = { f->partidas_jogadas, f->maos_ganhas, f->trucos_pedidos, f->vezes_correu };
        if (s >= 0) DrawRectangleRounded(faixa, 0.3f, 8, Fade(ColorBrightness(cor_cheia(s % 2), -0.45f), 0.85f * u));
        else if (k % 2 == 0) DrawRectangleRounded(faixa, 0.3f, 8, Fade(BLACK, 0.22f * u));
        /* quem esta na partida tem o retrato; os outros, um marcador neutro
           pequeno no mesmo centro (sem vao: o nome fica na mesma coluna) */
        if (s >= 0) retrato_desenhar_ex(s, f->nome, (Vector2){ x0 + 38.0f, meio }, 22.0f, 3.0f, u);
        else DrawCircleV((Vector2){ x0 + 38.0f, meio }, 7.0f, Fade(TEMA_COR_TEXTO_2, 0.7f * u));
        ui_escrever(FONTE_TEXTO, f->nome, (Vector2){ x0 + 76.0f, meio - 17.0f }, 34.0f, 1.0f, Fade(TEMA_COR_TEXTO, u));
        for (int c = 0; c < 4; c++)
            ui_titulo(TextFormat("%llu", v[c]), q.x + MURAL_COL_X[c], meio - 22.0f, 44.0f, Fade(TEMA_COR_TEXTO, u));
        y += MURAL_LINHA_ALT;
    }

    /* a barra de rolagem, so quando nao cabe tudo */
    if (n > MURAL_LINHAS) {
        Rectangle trilho = { q.x + q.width - 56.0f, topo + MURAL_CAB_ALT + 8.0f, 10.0f, MURAL_LINHAS * MURAL_LINHA_ALT - 8.0f };
        float alt = trilho.height * MURAL_LINHAS / n, livre = trilho.height - alt;
        float pos = livre * muralRolagem / (float)(n - MURAL_LINHAS);
        DrawRectangleRounded(trilho, 1.0f, 6, Fade(BLACK, 0.35f * a));
        DrawRectangleRounded((Rectangle){ trilho.x, trilho.y + pos, trilho.width, alt < 24.0f ? 24.0f : alt }, 1.0f, 6,
                             Fade(TEMA_COR_MOLDURA, a));
        ui_escrever(FONTE_TEXTO, TextFormat("%d a %d de %d", muralRolagem + 1, muralRolagem + MURAL_LINHAS, n),
                    (Vector2){ x0 + 16.0f, y + 4.0f }, 26.0f, 1.0f, Fade(TEMA_COR_TEXTO_2, a));
    }
}

void fim_desenhar(const Jogo *j) {
    const PartidaGui *p = j->partida;
    int d = p->duplaVencedoraPartida;
    float t = j->tempo, a = anima_suave(t / FIM_ENTRADA), cx = TELA_LARGURA * 0.5f;
    float titulo = anima_suave((t - ANIMA_FIM_TITULO) / ANIMA_FIM_TITULO_DUR);
    float avatares = anima_suave((t - ANIMA_FIM_AVATARES) / ANIMA_FIM_AVATARES_DUR);
    float quadro = anima_suave((t - ANIMA_FIM_QUADRO) / ANIMA_FIM_QUADRO_DUR);
    Color cor = tema_cor_texto_da_dupla(d);
    Rectangle q = FIM_QUADRO;
    if (d != 0 && d != 1) return;

    /* o bar (o mesmo do menu, andando de lado devagar) cobre a mesa, mais
       escuro: o quadro e os avatares e que importam */
    bar_desenhar(t, a, 0);
    DrawRectangle(0, 0, TELA_LARGURA, TELA_ALTURA, Fade(BLACK, 0.5f * a));
    /* os avatares do time vencedor, inteiros, sobem sob um holofote e
       depois respiram como no VERSUS (presos pelos pes, cada um num ritmo) */
    for (int k = 0; k < 2; k++) {
        Rectangle base = fim_area_avatar(k);
        Rectangle r = { base.x, base.y + (1.0f - avatares) * 80.0f, base.width, base.height };
        int s = d + 2 * k;
        float periodo = ANIMA_ABERTURA_RESPIRA + s * ANIMA_ABERTURA_RESPIRA_PASSO;
        float inicio = ANIMA_FIM_AVATARES + ANIMA_FIM_AVATARES_DUR;
        float liga = anima_suave((t - inicio) / 0.3f), fase = (t - inicio) * 2.0f * PI / periodo + s * 1.3f;
        float sy = 1.0f + ANIMA_ABERTURA_RESPIRA_ESCALA * liga * (0.5f - 0.5f * cosf(fase));
        float giro = ANIMA_ABERTURA_BALANCO_GRAUS * liga * sinf(fase * 0.5f);
        Vector2 pe = { r.x + r.width * 0.5f, r.y + r.height };
        DrawCircleGradient((Vector2){ pe.x, base.y + base.height * 0.45f }, 230.0f,
                           Fade(ColorBrightness(cor_cheia(d), 0.4f), 0.40f * avatares), Fade(cor_cheia(d), 0.0f));
        DrawEllipse((int)pe.x, (int)pe.y, 110, 18, Fade(BLACK, 0.45f * avatares));   /* a sombra no chao */
        rlDrawRenderBatchActive();   /* a matriz nova vale so para este avatar */
        rlPushMatrix();
        rlTranslatef(pe.x, pe.y, 0);
        rlRotatef(giro, 0, 0, 1);
        rlScalef(1.0f, sy, 1.0f);
        rlTranslatef(-pe.x, -pe.y, 0);
        avatar_desenhar(s, r, avatares);
        rlDrawRenderBatchActive();
        rlPopMatrix();
        ui_leitura_elemento(base, "avatar do fim");
    }
    /* FAIXA DO TOPO: o time vencedor cai no lugar e os jogadores. O placar
       final fica no alto das colunas do quadro. */
    ui_texto("FIM DE PARTIDA", cx, 18.0f, 32.0f, Fade(TEMA_COR_MOLDURA, a));
    ui_titulo_que_cabe(partida_nome_do_time(d), cx, 52.0f - 40.0f * (1.0f - titulo), 84.0f, 900.0f, Fade(cor, titulo));
    ui_texto_que_cabe(TextFormat("%s e %s venceram!", partida_nome(d), partida_nome(d + 2)), cx, 142.0f, 36.0f, 900.0f,
                      Fade(TEMA_COR_TEXTO, titulo));

    /* o quadro sobe; as linhas chegam uma a uma, contando */
    rlPushMatrix();
    rlTranslatef(0.0f, (1.0f - quadro) * 120.0f, 0.0f);
    ui_painel_ex(q, quadro);
    desenhar_aba(0, "ESTATÍSTICAS", quadro);
    desenhar_aba(1, "MURAL DO BAR", quadro);
    if (aba == 0) aba_estatisticas(p, quadro, t);
    else aba_mural(p, quadro, t);
    rlPopMatrix();

    ui_botao_com_dica(&botaoRevanche, fim_area_revanche(), "REVANCHE", "ENTER", UI_COR_BOTAO_JOGAR, 46.0f, ativo(j));
    ui_botao_desenhar(&botaoMenu, fim_area_menu(), "MENU PRINCIPAL", UI_COR_BOTAO_SAIR, 46.0f, ativo(j));
    ui_botao_desenhar(&botaoVar, fim_area_var(), "VAR", (Color){ 40, 70, 120, 255 }, 50.0f, ativo(j));
    ui_botao_desenhar(&botaoSair, fim_area_sair(), "SAIR", UI_COR_BOTAO_SAIR, 50.0f, ativo(j));
}
