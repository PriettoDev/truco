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

/* A ALTURA DO MENU, de cima para baixo, com o mesmo vao (MENU_VAO) entre
   as tres faixas: o logo no topo (780 x 260, y 20), as colunas dos times
   (y 300) e a base com o JOGAR (y 890). As colunas tem 570 px (eram 566):
   os 4 px a mais deixam os dois vaos iguais com o JOGAR onde sempre
   esteve. A conferencia do menu mede os dois vaos. */
#define MENU_LOGO            ((Rectangle){ 570, 20, 780, 260 })
#define MENU_VAO             20.0f
#define MENU_COLUNA_Y        (20.0f + 260.0f + MENU_VAO)   /* 300 */
#define MENU_COLUNA_ALT      570.0f                         /* ate 870 */
/* Colunas dos dois times (o azul a esquerda, como no placar). */
#define MENU_COLUNA_AZUL     ((Rectangle){ 230, MENU_COLUNA_Y, 660, MENU_COLUNA_ALT })
#define MENU_COLUNA_VERMELHO ((Rectangle){ 1030, MENU_COLUNA_Y, 660, MENU_COLUNA_ALT })
#define MENU_FAIXA           84.0f    /* faixa colorida com o nome da coluna */
#define MENU_FAIXA_LETRA     58.0f
#define MENU_CAMPO_ALTURA    76.0f
/* Os campos ficam no mesmo lugar com e sem a arte da moldura: medidos a
   partir da lousa da arte (UI_PAINEL_ARTE_MARGEM, a maior das duas), o
   ultimo retrato termina 10 px antes da madeira de baixo. */
#define MENU_CAMPO_TOPO      54.0f    /* do fim da faixa ao alto do primeiro campo (o rotulo fica nesse vao) */
#define MENU_CAMPO_PASSO    130.0f    /* de um campo ao seguinte: rotulo e retrato sem encostar */
#define MENU_RETRATO_RAIO    40.0f    /* o retrato de cada jogador, ao lado do campo dele */
#define MENU_RETRATO_LARG   104.0f    /* o espaco que o retrato ocupa a esquerda do campo */
/* O PATO (ui/pato.png) no canto de baixo a esquerda, 300 x 300, com a base
   na borda de baixo da tela: o esfumado da base da arte termina em 503 dos
   512 px, que caem 3 px abaixo da tela (o esfumado some na borda, mesmo
   no alto do balanco de 4 px). A conferencia mede pela forma (o alfa), nao
   pelo retangulo: o retangulo entra na coluna azul, o chapeu nao. */
#define MENU_PATO            ((Rectangle){ 24, 788, 300, 300 })
/* O pato desenhado em codigo (sem o arquivo) fica inteiro na tela. */
#define MENU_PATO_CODIGO     ((Rectangle){ 24, 846, 210, 210 })
/* O titulo provisorio (sem ui/logo.png): o nome em letras, o maior que
   cabe na largura do logo, centrado na altura dele. */
#define MENU_TITULO_LETRA    150.0f
#define MENU_LOGO_SOMBRA_DY   10.0f
#define MENU_LOGO_SOMBRA_OPAC  0.55f

static UiBotao botaoJogar, botaoSair, botaoMural;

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
    Rectangle r = { c.x + 50.0f, c.y + UI_PAINEL_ARTE_MARGEM + MENU_FAIXA + MENU_CAMPO_TOPO + linha * MENU_CAMPO_PASSO, c.width - 100.0f,
                     MENU_CAMPO_ALTURA };
    if (linha > 0) {   /* os jogadores: o retrato fica a esquerda do campo */
        r.x += MENU_RETRATO_LARG;
        r.width -= MENU_RETRATO_LARG;
    }
    return r;
}

/* A BASE DO MENU em equilibrio: o JOGAR sozinho no centro exato da tela;
   MURAL e SAIR do mesmo tamanho, lado a lado no canto de baixo a direita,
   com a base a 24 px da borda de baixo, fazendo o contrapeso do pato no
   canto esquerdo. A conferencia mede as tres coisas. */
#define MENU_BASE_MARGEM 24.0f
#define MENU_CANTO_LARG 230.0f
#define MENU_CANTO_ALT   76.0f
#define MENU_CANTO_FOLGA 20.0f
Rectangle menu_area_jogar(void) {
    return (Rectangle){ TELA_LARGURA * 0.5f - 180.0f, MENU_COLUNA_Y + MENU_COLUNA_ALT + MENU_VAO, 360, 104 };   /* 890 a 994 */
}
Rectangle menu_area_sair(void) {
    return (Rectangle){ TELA_LARGURA - MENU_BASE_MARGEM - MENU_CANTO_LARG,
                        TELA_ALTURA - MENU_BASE_MARGEM - MENU_CANTO_ALT, MENU_CANTO_LARG, MENU_CANTO_ALT };
}
Rectangle menu_area_mural(void) {
    Rectangle sair = menu_area_sair();
    return (Rectangle){ sair.x - MENU_CANTO_FOLGA - MENU_CANTO_LARG, sair.y, MENU_CANTO_LARG, MENU_CANTO_ALT };
}

AcaoMenu menu_atualizar(Jogo *j, Vector2 mouse, float dt) {
    int clique = IsMouseButtonPressed(MOUSE_BUTTON_LEFT), noCampo = -1, cp;
    int jogar = ui_botao_atualizar(&botaoJogar, menu_area_jogar(), 1, mouse, clique, dt);
    int sair = ui_botao_atualizar(&botaoSair, menu_area_sair(), 1, mouse, clique, dt);
    int mural = ui_botao_atualizar(&botaoMural, menu_area_mural(), 1, mouse, clique, dt);

    for (int c = 0; c < JOGO_CAMPOS; c++)
        if (ui_sobre(menu_area_campo(c), mouse)) noCampo = c;
    SetMouseCursor(noCampo >= 0 ? MOUSE_CURSOR_IBEAM
                   : (ui_sobre(menu_area_jogar(), mouse) || ui_sobre(menu_area_sair(), mouse) ||
                      ui_sobre(menu_area_mural(), mouse))
                       ? MOUSE_CURSOR_POINTING_HAND : MOUSE_CURSOR_DEFAULT);

    /* clique num campo edita ele, com o cursor entre as letras onde caiu;
       fora de tudo, so sai do campo */
    if (clique && !jogar && !sair && !mural) {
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
    if (mural) return MENU_MURAL;
    if (sair) return MENU_SAIR;
    return MENU_NADA;
}


/* O mascote: ui/pato.png, ou um pato desenhado em codigo. */
static void desenhar_pato(float t) {
    Rectangle r = MENU_PATO;
    float balanca = 4.0f * sinf(t * 2.2f);
    if (recurso_existe(REC_UI_PATO)) {
        /* so a arte: a luz ja esta nela (sem tinta nem degrade por cima) e
           sem sombra de contato, porque a base sai pela borda da tela e nao
           ha chao a vista para ela pousar */
        recurso_desenhar(REC_UI_PATO, (Rectangle){ r.x, r.y + balanca, r.width, r.height }, 0, WHITE);
        return;
    }
    r = MENU_PATO_CODIGO;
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

/* Na linha do rotulo do campo, encostado na direita, so quando o nome tem
   um caractere que a caderneta recusa (|): "nome não entra na caderneta"
   (o nome joga, mas nao fica anotado). Quem e freguês e quem e novo
   aparece no MURAL, nao aqui. Vale o nome que vai mesmo para a mesa:
   o campo arrumado como no JOGAR (sem espacos nas pontas, vazio vira o
   nome padrao). Sem caderneta, nada. */
static void desenhar_aviso(Rectangle r, const char *campo, int assento) {
    static const char *const AVISO = "nome não entra na caderneta";
    char nome[NOME_TAMANHO];
    float w;
    snprintf(nome, sizeof nome, "%s", campo);
    nome_arrumar(nome, partida_nome_padrao(assento));
    if (cadgui_consultar(nome, NULL) != -2) return;
    w = ui_medir(FONTE_TEXTO, AVISO, 26.0f, 1.0f).x;
    ui_escrever(FONTE_TEXTO, AVISO, (Vector2){ r.x + r.width - 4.0f - w, r.y - 34.0f }, 26.0f, 1.0f, TEMA_COR_TEXTO_2);
}

static void desenhar_coluna(const Jogo *j, int time) {
    static const char *const ROTULOS[3] = { "Nome do time", "Jogador 1", "Jogador 2" };
    Rectangle c = coluna(time);
    Color cor = time == 0 ? TEMA_COR_DUPLA_A : TEMA_COR_DUPLA_B;
    /* a faixa do time encosta na lousa, onde quer que ela comece */
    const float m = ui_painel_margem();
    Rectangle faixa = { c.x + m, c.y + m, c.width - 2 * m, MENU_FAIXA };
    ui_painel_cenario(c, 1.0f);
    DrawRectangleRec(faixa, ColorBrightness(cor, -0.35f));   /* escura: o creme passa no contraste */
    ui_titulo(time == 0 ? "TIME AZUL" : "TIME VERMELHO", c.x + c.width * 0.5f, faixa.y + (MENU_FAIXA - MENU_FAIXA_LETRA) * 0.5f,
              MENU_FAIXA_LETRA, TEMA_COR_TEXTO);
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
        if (linha > 0) desenhar_aviso(r, j->campo[campo], jogo_assento_do_campo(campo));
    }
}

void menu_desenhar(const Jogo *j) {
    float t = j->tempo;
    /* o bar com vida: o fundo andando devagar, a luz oscilando e a poeira
       no ar; um veu embaixo segura o olhar no meio */
    bar_desenhar(t, 1.0f);
    DrawRectangleGradientV(0, 760, TELA_LARGURA, 320, Fade(BLACK, 0.0f), Fade(BLACK, 0.55f));
    desenhar_pato(t);
    /* o logo, se a arte existir; senao, o nome do jogo em letras */
    if (recurso_existe(REC_UI_LOGO)) {
        /* sombra macia e discreta na forma do logo (do alfa), so para baixo:
           solta o logo do fundo pintado sem parecer um carimbo */
        recurso_desenhar_sombra(REC_UI_LOGO, MENU_LOGO, MENU_LOGO_SOMBRA_DY, MENU_LOGO_SOMBRA_OPAC);
        recurso_desenhar(REC_UI_LOGO, MENU_LOGO, 0, WHITE);
    } else {
        /* creme com contorno escuro: o dourado sumia no fundo quente */
        const char *nome = "TRUCO NO BAR DO PATO";
        float w = ui_medir(FONTE_TITULO, nome, MENU_TITULO_LETRA, 1.0f).x, livre = MENU_LOGO.width - 2.0f * TEMA_TITULO_CONTORNO;
        float letra = w > livre ? MENU_TITULO_LETRA * livre / w : MENU_TITULO_LETRA;
        ui_titulo_contornado(nome, TELA_LARGURA * 0.5f, MENU_LOGO.y + (MENU_LOGO.height - letra) * 0.5f, letra, MENU_LOGO.width,
                             TEMA_COR_TEXTO);
    }
    /* a parede escurece atras das duas colunas (uma mancha so: duas
       somariam no vao do "x") */
    ui_cenario_escurecer((Rectangle){ MENU_COLUNA_AZUL.x, MENU_COLUNA_Y, MENU_COLUNA_VERMELHO.x + MENU_COLUNA_VERMELHO.width -
                                      MENU_COLUNA_AZUL.x, MENU_COLUNA_ALT }, 1.0f);
    desenhar_coluna(j, 0);
    desenhar_coluna(j, 1);
    /* o "x" no meio da altura das colunas (a letra tem o olho um pouco
       abaixo do topo), creme com o contorno escuro do titulo: o dourado
       chapado se perdia na parede quente */
    ui_titulo_contornado("x", TELA_LARGURA * 0.5f, MENU_COLUNA_Y + MENU_COLUNA_ALT * 0.5f - 59.0f, 90.0f, 140.0f, TEMA_COR_TEXTO);
    /* ENTER joga: a tecla dentro do botao, como no REVANCHE (o TAB continua
       valendo nos campos, sem anuncio: quem digita ja o procura) */
    ui_botao_com_dica(&botaoJogar, menu_area_jogar(), "JOGAR", "ENTER", UI_COR_BOTAO_JOGAR, 62.0f, 1);
    ui_botao_desenhar(&botaoMural, menu_area_mural(), "MURAL", UI_COR_BOTAO_MURAL, 40.0f, 1);
    ui_botao_desenhar(&botaoSair, menu_area_sair(), "SAIR", UI_COR_BOTAO_SAIR, 40.0f, 1);
}
