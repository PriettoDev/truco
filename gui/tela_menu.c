#include "tela_menu.h"
#include "ui.h"
#include "tela.h"
#include "recursos.h"

/* Colunas dos dois times (o azul a esquerda, como no placar). */
#define MENU_COLUNA_AZUL     ((Rectangle){ 250, 300, 640, 540 })
#define MENU_COLUNA_VERMELHO ((Rectangle){ 1030, 300, 640, 540 })
#define MENU_FAIXA           96.0f    /* faixa colorida com o nome da coluna */
#define MENU_CAMPO_ALTURA    76.0f

static UiBotao botaoJogar, botaoSair;

static Rectangle coluna(int time) {
    return time == 0 ? MENU_COLUNA_AZUL : MENU_COLUNA_VERMELHO;
}

Rectangle menu_area_campo(int campo) {
    Rectangle c = coluna(campo >= CAMPO_TIME_VERMELHO ? 1 : 0);
    int linha = campo % 3;   /* nome do time, jogador 1, jogador 2 */
    return (Rectangle){ c.x + 50.0f, c.y + MENU_FAIXA + 76.0f + linha * 136.0f, c.width - 100.0f, MENU_CAMPO_ALTURA };
}

Rectangle menu_area_jogar(void) { return (Rectangle){ 780, 890, 360, 104 }; }
Rectangle menu_area_sair(void) { return (Rectangle){ 1680, 986, 200, 64 }; }

AcaoMenu menu_atualizar(Jogo *j, Vector2 mouse, float dt) {
    int clique = IsMouseButtonPressed(MOUSE_BUTTON_LEFT), noCampo = -1, cp;
    int jogar = ui_botao_atualizar(&botaoJogar, menu_area_jogar(), 1, mouse, clique, dt);
    int sair = ui_botao_atualizar(&botaoSair, menu_area_sair(), 1, mouse, clique, dt);

    for (int c = 0; c < JOGO_CAMPOS; c++)
        if (ui_sobre(menu_area_campo(c), mouse)) noCampo = c;
    SetMouseCursor(noCampo >= 0 ? MOUSE_CURSOR_IBEAM
                   : (ui_sobre(menu_area_jogar(), mouse) || ui_sobre(menu_area_sair(), mouse))
                       ? MOUSE_CURSOR_POINTING_HAND : MOUSE_CURSOR_DEFAULT);

    /* clique num campo edita ele, com o cursor entre as letras onde caiu;
       fora de tudo, so sai do campo */
    if (clique && !jogar && !sair) {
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

    if (jogar) return MENU_JOGAR;
    if (sair) return MENU_SAIR;
    return MENU_NADA;
}


static void desenhar_coluna(const Jogo *j, int time) {
    static const char *const ROTULOS[3] = { "Nome do time", "Jogador 1", "Jogador 2" };
    Rectangle c = coluna(time);
    Color cor = time == 0 ? TEMA_COR_DUPLA_A : TEMA_COR_DUPLA_B;
    Rectangle faixa = { c.x, c.y, c.width, MENU_FAIXA };
    ui_painel(c);
    DrawRectangleRounded(faixa, 0.3f, 10, ColorBrightness(cor, -0.35f));   /* escura: o creme passa no contraste */
    ui_titulo(time == 0 ? "TIME AZUL" : "TIME VERMELHO", c.x + c.width * 0.5f, c.y + 18.0f, 60.0f, TEMA_COR_TEXTO);
    for (int linha = 0; linha < 3; linha++) {
        int campo = time * 3 + linha;
        ui_campo(menu_area_campo(campo), ROTULOS[linha], j->campo[campo], j->foco == campo, j->cursor, j->tempo, cor);
    }
}

void menu_desenhar(const Jogo *j) {
    ui_fundo(1.0f);
    /* o logo, se a arte existir; senao, o nome do jogo em letras */
    if (recurso_existe(REC_UI_LOGO)) {
        recurso_desenhar(REC_UI_LOGO, (Rectangle){ 585, 20, 750, 250 }, 0, WHITE);
    } else {
        ui_titulo("TRUCO NO BAR DO PATO", TELA_LARGURA * 0.5f, 70.0f, 120.0f, TEMA_COR_MOLDURA);
        ui_texto("Monte os times e chame a rodada", TELA_LARGURA * 0.5f, 206.0f, 40.0f, TEMA_COR_TEXTO_2);
    }
    desenhar_coluna(j, 0);
    desenhar_coluna(j, 1);
    ui_titulo("x", TELA_LARGURA * 0.5f, 520.0f, 90.0f, TEMA_COR_MOLDURA);
    ui_botao_desenhar(&botaoJogar, menu_area_jogar(), "JOGAR", UI_COR_BOTAO_JOGAR, 62.0f, 1);
    ui_botao_desenhar(&botaoSair, menu_area_sair(), "SAIR", UI_COR_BOTAO_SAIR, 36.0f, 1);
    ui_texto("Clique num nome para mudar  ·  setas, Home e End andam  ·  TAB troca de campo  ·  ENTER joga", TELA_LARGURA * 0.5f, 1022.0f, 28.0f,
             TEMA_COR_TEXTO_2);
}
