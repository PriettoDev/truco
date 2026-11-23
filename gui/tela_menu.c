#include "tela_menu.h"
#include "ui.h"
#include "tela.h"
#include "recursos.h"
#include "retrato.h"
#include "anima.h"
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

static UiBotao botaoJogar, botaoSair;

static Rectangle coluna(int time) {
    return time == 0 ? MENU_COLUNA_AZUL : MENU_COLUNA_VERMELHO;
}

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


/* ------------------------------------------------- o bar atras do menu */

/* Ruido fixo (sem rand: a poeira e o fundo saem iguais em toda abertura). */
static float ruido(int i, int k) {
    unsigned h = (unsigned)i * 374761393u + (unsigned)k * 668265263u;
    h = (h ^ (h >> 13)) * 1274126177u;
    return (float)((h ^ (h >> 16)) & 0xFFFF) / 65535.0f;
}

/* O provisorio do menu/fundo.png, no mesmo tamanho (com a folga): parede
   de tabuas no escuro, duas prateleiras com garrafas e o lambri embaixo.
   Desenhado uma vez numa textura. NADA DE CIGARRO. */
static Texture2D fundo_provisorio(void) {
    static RenderTexture2D rt;
    static int pronto;
    const int L = TEMA_MENU_FUNDO_L, A = TEMA_MENU_FUNDO_A;
    if (pronto) return rt.texture;
    rt = LoadRenderTexture(L, A);
    BeginTextureMode(rt);
    DrawRectangleGradientV(0, 0, L, A, (Color){ 42, 26, 18, 255 }, (Color){ 22, 14, 10, 255 });
    for (int x = 0; x < L; x += 96)   /* tabuas da parede */
        DrawRectangle(x, 0, 3, (int)(A * 0.64f), (Color){ 18, 11, 8, 255 });
    for (int p = 0; p < 2; p++) {     /* prateleiras com garrafas */
        int y = 330 + p * 230;
        for (int k = 0; k < 40; k++) {
            float x = 40.0f + k * 52.0f + ruido(k, p) * 20.0f, h = 90.0f + ruido(k, p + 7) * 60.0f;
            Color c = ruido(k, p + 3) < 0.5f ? (Color){ 48, 70, 46, 255 } : (Color){ 82, 50, 26, 255 };
            if (ruido(k, p + 11) < 0.25f) continue;   /* um vao aqui e ali */
            DrawRectangleRounded((Rectangle){ x, y - h, 30.0f, h }, 0.3f, 4, c);
            DrawRectangle((int)x + 10, (int)(y - h - 34.0f), 10, 36, c);
            DrawRectangle((int)x + 4, (int)(y - h * 0.6f), 22, (int)(h * 0.3f), Fade((Color){ 200, 180, 140, 255 }, 0.25f));
        }
        DrawRectangle(0, y, L, 18, (Color){ 74, 44, 24, 255 });
        DrawRectangle(0, y + 18, L, 8, (Color){ 20, 12, 8, 255 });
    }
    DrawRectangle(0, (int)(A * 0.64f), L, (int)(A * 0.36f), (Color){ 30, 18, 12, 255 });   /* lambri */
    for (int x = 0; x < L; x += 140) DrawRectangle(x, (int)(A * 0.64f), 4, (int)(A * 0.36f), (Color){ 16, 10, 7, 255 });
    DrawRectangle(0, (int)(A * 0.64f), L, 10, (Color){ 70, 42, 22, 255 });
    EndTextureMode();
    SetTextureFilter(rt.texture, TEXTURE_FILTER_BILINEAR);
    pronto = 1;
    return rt.texture;
}

/* O fundo anda devagar dentro da folga (no maximo 80% dela: a borda nunca
   aparece). */
static void desenhar_fundo(float t) {
    const float folgaX = (TEMA_MENU_FUNDO_L - TELA_LARGURA) * 0.5f, folgaY = (TEMA_MENU_FUNDO_A - TELA_ALTURA) * 0.5f;
    float ox = 0.8f * folgaX * sinf(t * 2.0f * PI / MENU_FUNDO_PERIODO_X);
    float oy = 0.8f * folgaY * sinf(t * 2.0f * PI / MENU_FUNDO_PERIODO_Y + 1.0f);
    Rectangle destino = { -folgaX + ox, -folgaY + oy, (float)TEMA_MENU_FUNDO_L, (float)TEMA_MENU_FUNDO_A };
    if (recurso_existe(REC_MENU_FUNDO)) {
        recurso_desenhar(REC_MENU_FUNDO, destino, 0, WHITE);
    } else {
        Texture2D tx = fundo_provisorio();
        /* textura de desenho: guardada de cabeca para baixo */
        DrawTexturePro(tx, (Rectangle){ 0, 0, (float)tx.width, -(float)tx.height }, destino, (Vector2){ 0, 0 }, 0.0f, WHITE);
    }
}

/* A luz da lampada sobre o meio: oscila devagar, com um tremido leve. */
static float luz(float t) {
    return 0.34f + 0.05f * sinf(t * 1.7f) + 0.025f * sinf(t * 5.3f + 1.0f);
}

/* Poeira no ar: graos subindo devagar e balancando, mais visiveis na luz. */
#define MENU_POEIRA 70
static void desenhar_poeira(float t) {
    for (int i = 0; i < MENU_POEIRA; i++) {
        float vel = 8.0f + 14.0f * ruido(i, 1);
        float y = fmodf(ruido(i, 2) * TELA_ALTURA - t * vel + 10.0f * TELA_ALTURA, (float)TELA_ALTURA);
        float x = ruido(i, 3) * TELA_LARGURA + 14.0f * sinf(t * (0.3f + 0.4f * ruido(i, 4)) + i);
        float perto = 1.0f - fminf(1.0f, Vector2Distance((Vector2){ x, y }, (Vector2){ 960, 260 }) / 900.0f);
        float brilho = (0.5f + 0.5f * sinf(t * (1.0f + ruido(i, 5)) + i * 1.7f)) * (0.15f + 0.6f * perto);
        DrawCircleV((Vector2){ x, y }, 1.2f + 1.6f * ruido(i, 6), Fade((Color){ 255, 230, 180, 255 }, 0.55f * brilho));
    }
}

/* Letreiro de neon na parede: um copo de chope com espuma, que pisca de vez
   em quando (falha curta, como neon velho). */
static void tubo(Vector2 a, Vector2 b, Color cor, float aceso) {
    DrawLineEx(a, b, 16.0f, Fade(cor, 0.10f * aceso));
    DrawLineEx(a, b, 9.0f, Fade(cor, 0.22f * aceso));
    DrawLineEx(a, b, 3.5f, Fade(ColorBrightness(cor, 0.6f), 0.25f + 0.75f * aceso));
}

static void desenhar_neon(float t) {
    float fase = fmodf(t, MENU_NEON_PERIODO);
    int falha = (fase < 0.08f) || (fase > 0.16f && fase < 0.22f) || (fase > 0.30f && fase < 0.36f);
    float aceso = falha ? 0.0f : 1.0f;
    Color rosa = { 255, 80, 160, 255 }, ciano = { 80, 220, 255, 255 };
    const float x = 120.0f, y = 70.0f;   /* canto de cima a esquerda, longe do logo e das colunas */
    /* o copo */
    tubo((Vector2){ x + 40, y + 40 }, (Vector2){ x + 56, y + 190 }, ciano, aceso);
    tubo((Vector2){ x + 56, y + 190 }, (Vector2){ x + 150, y + 190 }, ciano, aceso);
    tubo((Vector2){ x + 150, y + 190 }, (Vector2){ x + 166, y + 40 }, ciano, aceso);
    tubo((Vector2){ x + 166, y + 70 }, (Vector2){ x + 206, y + 80 }, ciano, aceso);   /* a asa */
    tubo((Vector2){ x + 206, y + 80 }, (Vector2){ x + 200, y + 150 }, ciano, aceso);
    tubo((Vector2){ x + 200, y + 150 }, (Vector2){ x + 156, y + 160 }, ciano, aceso);
    /* a espuma transbordando */
    for (int k = 0; k < 4; k++)
        DrawRing((Vector2){ x + 50 + k * 36, y + 36 }, 14.0f, 18.0f, 180, 360, 16, Fade(rosa, 0.25f + 0.75f * aceso));
    DrawCircleGradient((Vector2){ x + 103, y + 110 }, 170.0f, Fade(rosa, 0.10f * aceso), Fade(rosa, 0.0f));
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
    }
}

void menu_desenhar(const Jogo *j) {
    float t = j->tempo;
    /* o bar com vida: o fundo andando devagar, a luz oscilando, a poeira no
       ar e o neon piscando de vez em quando; um veu nos cantos segura o
       olhar no meio */
    desenhar_fundo(t);
    DrawCircleGradient((Vector2){ 960.0f, 240.0f }, 1050.0f, Fade(TEMA_FUNDO_LUZ, luz(t)), Fade(TEMA_FUNDO_LUZ, 0.0f));
    desenhar_neon(t);
    desenhar_poeira(t);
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
    ui_botao_desenhar(&botaoJogar, menu_area_jogar(), "JOGAR", UI_COR_BOTAO_JOGAR, 62.0f, 1);
    ui_botao_desenhar(&botaoSair, menu_area_sair(), "SAIR", UI_COR_BOTAO_SAIR, 36.0f, 1);
    ui_texto("Clique num nome para mudar  ·  setas, Home e End andam  ·  TAB troca de campo  ·  ENTER joga", TELA_LARGURA * 0.5f, 1022.0f, 28.0f,
             TEMA_COR_TEXTO_2);
}
