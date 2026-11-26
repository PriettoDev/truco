#include "tela_menu.h"
#include "ui.h"
#include "tela.h"
#include "recursos.h"
#include "retrato.h"
#include "bar.h"
#include "anima.h"
#include "caderneta_gui.h"
#include "nomes.h"
#include <stdio.h>
#include <math.h>
#include "raymath.h"   /* Vector2Distance */

/* Colunas dos dois times (o azul a esquerda, como no placar). */
#define MENU_COLUNA_AZUL     ((Rectangle){ 230, 296, 660, 566 })
#define MENU_COLUNA_VERMELHO ((Rectangle){ 1030, 296, 660, 566 })
#define MENU_FAIXA           84.0f    /* faixa colorida com o nome da coluna */
#define MENU_CAMPO_ALTURA    76.0f
#define MENU_RETRATO_RAIO    40.0f    /* o retrato de cada jogador, ao lado do campo dele */
#define MENU_RETRATO_LARG   104.0f    /* o espaco que o retrato ocupa a esquerda do campo */
#define MENU_PATO            ((Rectangle){ 24, 846, 210, 210 })
#define MENU_LOGO            ((Rectangle){ 585, 18, 750, 250 })

static UiBotao botaoJogar, botaoSair, botaoHistorico;

static Rectangle coluna(int time) {
    return time == 0 ? MENU_COLUNA_AZUL : MENU_COLUNA_VERMELHO;
}

Rectangle menu_area_logo(void) { return MENU_LOGO; }
Rectangle menu_area_retrato(int campo) {
    Rectangle r = menu_area_campo(campo);
    float cx = r.x - MENU_RETRATO_LARG * 0.5f - 4.0f, cy = r.y + r.height * 0.5f, raio = MENU_RETRATO_RAIO + 4.0f;
    return (Rectangle){ cx - raio, cy - raio, 2 * raio, 2 * raio };
}
Rectangle menu_area_pato(void) { return MENU_PATO; }
Rectangle menu_area_coluna(int time) { return coluna(time); }

Rectangle menu_area_campo(int campo) {
    Rectangle c = coluna(campo >= CAMPO_TIME_VERMELHO ? 1 : 0);
    int linha = campo % 3;   /* nome do time, jogador 1, jogador 2 */
    Rectangle r = { c.x + 50.0f, c.y + MENU_FAIXA + 90.0f + linha * 136.0f, c.width - 100.0f, MENU_CAMPO_ALTURA };
    if (linha > 0) {   /* os jogadores: o retrato fica a esquerda do campo */
        r.x += MENU_RETRATO_LARG;
        r.width -= MENU_RETRATO_LARG;
    }
    return r;
}

Rectangle menu_area_jogar(void) { return (Rectangle){ 780, 890, 360, 104 }; }
/* O HISTORICO fica a direita do JOGAR, mais baixo e mais estreito: o JOGAR
   continua o principal. */
Rectangle menu_area_historico(void) { return (Rectangle){ 1170, 902, 330, 80 }; }
Rectangle menu_area_sair(void) { return (Rectangle){ 1680, 986, 200, 64 }; }

AcaoMenu menu_atualizar(Jogo *j, Vector2 mouse, float dt) {
    int clique = IsMouseButtonPressed(MOUSE_BUTTON_LEFT), noCampo = -1, cp;
    int jogar = ui_botao_atualizar(&botaoJogar, menu_area_jogar(), 1, mouse, clique, dt);
    int sair = ui_botao_atualizar(&botaoSair, menu_area_sair(), 1, mouse, clique, dt);
    int historico = ui_botao_atualizar(&botaoHistorico, menu_area_historico(), 1, mouse, clique, dt);

    for (int c = 0; c < JOGO_CAMPOS; c++)
        if (ui_sobre(menu_area_campo(c), mouse)) noCampo = c;
    SetMouseCursor(noCampo >= 0 ? MOUSE_CURSOR_IBEAM
                   : (ui_sobre(menu_area_jogar(), mouse) || ui_sobre(menu_area_sair(), mouse) ||
                      ui_sobre(menu_area_historico(), mouse))
                       ? MOUSE_CURSOR_POINTING_HAND : MOUSE_CURSOR_DEFAULT);

    /* clique num campo edita ele, com o cursor entre as letras onde caiu;
       fora de tudo, so sai do campo */
    if (clique && !jogar && !sair && !historico) {
        if (noCampo >= 0) jogo_clicar(j, noCampo, ui_campo_letra_no_x(menu_area_campo(noCampo), j->campo[noCampo], mouse.x));
        else jogo_focar(j, -1);
    }

    /* Teclado: as letras chegam como codepoints (a raylib ja junta os
       acentos do sistema); o que a fonte nao tem e recusado em nomes.c. */
    while ((cp = GetCharPressed()) > 0) jogo_digitar(j, cp);
    if (IsKeyPressed(KEY_BACKSPACE) || IsKeyPressedRepeat(KEY_BACKSPACE)) jogo_apagar(j);
    if (IsKeyPressed(KEY_DELETE) || IsKeyPressedRepeat(KEY_DELETE)) jogo_apagar_frente(j);
    if (IsKeyPressed(KEY_LEFT) || IsKeyPressedRepeat(KEY_LEFT)) jogo_mover_cursor(j, -1);
    if (IsKeyPressed(KEY_RIGHT) || IsKeyPressedRepeat(KEY_RIGHT)) jogo_mover_cursor(j, 1);
    if (IsKeyPressed(KEY_HOME)) jogo_cursor_inicio(j);
    if (IsKeyPressed(KEY_END)) jogo_cursor_fim(j);
    if (IsKeyPressed(KEY_TAB)) jogo_proximo_campo(j, IsKeyDown(KEY_LEFT_SHIFT) || IsKeyDown(KEY_RIGHT_SHIFT));
    if (IsKeyPressed(KEY_ESCAPE)) jogo_focar(j, -1);
    if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_KP_ENTER)) jogar = 1;

    /* H abre o HISTORICO, mas so fora dos campos: dentro, e uma letra */
    if (j->foco < 0 && IsKeyPressed(KEY_H)) historico = 1;
    if (jogar) return MENU_JOGAR;
    if (historico) return MENU_HISTORICO;
    if (sair) return MENU_SAIR;
    return MENU_NADA;
}


/* O mascote: ui/pato.png, ou um pato desenhado em codigo. */
static void desenhar_pato(float t) {
    Rectangle r = MENU_PATO;
    float balanca = 4.0f * sinf(t * 2.2f);
    if (recurso_existe(REC_UI_PATO)) {
        recurso_desenhar(REC_UI_PATO, (Rectangle){ r.x, r.y + balanca, r.width, r.height }, 0, WHITE);
        return;
    }
    {
        Vector2 corpo = { r.x + r.width * 0.45f, r.y + r.height * 0.70f + balanca };
        Vector2 cabeca = { r.x + r.width * 0.66f, r.y + r.height * 0.36f + balanca };
        Color amarelo = { 242, 196, 58, 255 }, sombra = { 196, 146, 36, 255 }, bico = { 240, 120, 40, 255 };
        DrawEllipse((int)corpo.x + 4, (int)(r.y + r.height - 8), r.width * 0.40f, 10, Fade(BLACK, 0.35f));
        DrawEllipse((int)corpo.x, (int)corpo.y, r.width * 0.40f, r.height * 0.24f, amarelo);
        DrawEllipse((int)(corpo.x - r.width * 0.05f), (int)(corpo.y + 4), r.width * 0.22f, r.height * 0.12f, sombra);
        DrawTriangle((Vector2){ corpo.x - r.width * 0.36f, corpo.y - 6 }, (Vector2){ corpo.x - r.width * 0.48f, corpo.y - 34 },
                     (Vector2){ corpo.x - r.width * 0.30f, corpo.y + 8 }, amarelo);   /* o rabo */
        DrawCircleV(cabeca, r.width * 0.20f, amarelo);
        DrawTriangle((Vector2){ cabeca.x + r.width * 0.15f, cabeca.y - 4 }, (Vector2){ cabeca.x + r.width * 0.15f, cabeca.y + 18 },
                     (Vector2){ cabeca.x + r.width * 0.36f, cabeca.y + 10 }, bico);
        DrawCircleV((Vector2){ cabeca.x + r.width * 0.06f, cabeca.y - 8 }, 7.0f, (Color){ 30, 20, 12, 255 });
        DrawCircleV((Vector2){ cabeca.x + r.width * 0.075f, cabeca.y - 10 }, 2.5f, WHITE);
    }
}

/* O sinal da caderneta, discreto, na linha do rotulo do campo e encostado
   na direita: "novo" (o nome ainda nao esta na caderneta: entra zerado no
   JOGAR) ou "freguês · N mãos" (ja e da casa; as contas continuam). Vale o
   nome que vai mesmo para a mesa: o campo arrumado como no JOGAR (sem
   espacos nas pontas, vazio vira o nome padrao). Sem caderneta, nada; com
   um caractere que a caderneta recusa (|), o aviso "nome não entra na
   caderneta", menor, para caber ao lado do rotulo. */
static void desenhar_sinal(Rectangle r, const char *campo, int assento) {
    char nome[NOME_TAMANHO], texto[48];
    FreguesAVL f;
    int achou;
    Color cor;
    snprintf(nome, sizeof nome, "%s", campo);
    nome_arrumar(nome, partida_nome_padrao(assento));
    achou = cadgui_consultar(nome, &f);
    if (achou == -1) return;
    if (achou == -2) {
        /* o nome joga, mas nao fica anotado: avisar em vez de "novo" */
        snprintf(texto, sizeof texto, "nome não entra na caderneta");
        cor = TEMA_COR_TEXTO_2;
    } else if (achou) {
        snprintf(texto, sizeof texto, "freguês · %llu %s", f.maos_ganhas, f.maos_ganhas == 1 ? "mão" : "mãos");
        cor = TEMA_COR_MOLDURA;   /* o dourado da casa */
    } else {
        snprintf(texto, sizeof texto, "novo");
        cor = TEMA_COR_TEXTO_2;
    }
    {
        float tam = achou == -2 ? 26.0f : 28.0f;
        float w = ui_medir(FONTE_TEXTO, texto, tam, 1.0f).x;
        ui_escrever(FONTE_TEXTO, texto, (Vector2){ r.x + r.width - 4.0f - w, r.y - 36.0f + (28.0f - tam) }, tam, 1.0f, cor);
    }
}

static void desenhar_coluna(const Jogo *j, int time) {
    static const char *const ROTULOS[3] = { "Nome do time", "Jogador 1", "Jogador 2" };
    Rectangle c = coluna(time);
    Color cor = time == 0 ? TEMA_COR_DUPLA_A : TEMA_COR_DUPLA_B;
    Rectangle faixa = { c.x + UI_QUADRO_BORDA, c.y + UI_QUADRO_BORDA, c.width - 2 * UI_QUADRO_BORDA, MENU_FAIXA };
    ui_painel(c);
    DrawRectangleRec(faixa, ColorBrightness(cor, -0.35f));   /* escura: o creme passa no contraste */
    ui_titulo(time == 0 ? "TIME AZUL" : "TIME VERMELHO", c.x + c.width * 0.5f, faixa.y + 14.0f, 58.0f, TEMA_COR_TEXTO);
    for (int linha = 0; linha < 3; linha++) {
        int campo = time * 3 + linha;
        Rectangle r = menu_area_campo(campo);
        if (linha > 0) {   /* o retrato do assento, fixo (retratos/pN.png), ao lado do campo */
            int assento = jogo_assento_do_campo(campo);
            retrato_desenhar_ex(assento, j->campo[campo],
                                (Vector2){ r.x - MENU_RETRATO_LARG * 0.5f - 4.0f, r.y + r.height * 0.5f },
                                MENU_RETRATO_RAIO, 4.0f, 1.0f);
        }
        ui_campo(r, ROTULOS[linha], j->campo[campo], j->foco == campo, j->cursor, j->tempo, cor);
        if (linha > 0) desenhar_sinal(r, j->campo[campo], jogo_assento_do_campo(campo));
    }
}

void menu_desenhar(const Jogo *j) {
    float t = j->tempo;
    /* o bar com vida: o fundo andando devagar, a luz oscilando, a poeira no
       ar e o neon piscando de vez em quando; um veu nos cantos segura o
       olhar no meio */
    bar_desenhar(t, 1.0f, 1);
    DrawRectangleGradientV(0, 760, TELA_LARGURA, 320, Fade(BLACK, 0.0f), Fade(BLACK, 0.55f));
    desenhar_pato(t);
    /* o logo, se a arte existir; senao, o nome do jogo em letras */
    if (recurso_existe(REC_UI_LOGO)) {
        recurso_desenhar(REC_UI_LOGO, MENU_LOGO, 0, WHITE);
    } else {
        ui_titulo("TRUCO NO BAR DO PATO", TELA_LARGURA * 0.5f, 70.0f, 120.0f, TEMA_COR_MOLDURA);
        ui_texto("Monte os times e chame a rodada", TELA_LARGURA * 0.5f, 206.0f, 40.0f, TEMA_COR_TEXTO_2);
    }
    desenhar_coluna(j, 0);
    desenhar_coluna(j, 1);
    ui_titulo("x", TELA_LARGURA * 0.5f, 520.0f, 90.0f, TEMA_COR_MOLDURA);
    /* ENTER joga: a tecla dentro do botao, como no REVANCHE (o TAB continua
       valendo nos campos, sem anuncio: quem digita ja o procura) */
    ui_botao_com_dica(&botaoJogar, menu_area_jogar(), "JOGAR", "ENTER", UI_COR_BOTAO_JOGAR, 62.0f, 1);
    ui_botao_com_dica(&botaoHistorico, menu_area_historico(), "HISTÓRICO", "H", UI_COR_BOTAO_HISTORICO, 40.0f, 1);
    ui_botao_desenhar(&botaoSair, menu_area_sair(), "SAIR", UI_COR_BOTAO_SAIR, 36.0f, 1);
}
