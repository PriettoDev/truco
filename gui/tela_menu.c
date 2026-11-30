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
#include <string.h>   /* memcpy: a largura de um pedaco do nome */
#include <math.h>
#include "raymath.h"   /* Vector2Distance */
#include "rlgl.h"      /* o balanco do logo */

/* A ALTURA DO MENU: o logo no topo, as colunas dos times (y 300, 570 px)
   e a base com o JOGAR (y 890, 20 px abaixo delas). O LOGO (ui/logo.png,
   5:2, com o pato) e o maior que cabe entre o alto da tela e as colunas
   (com a folga da conferencia) mesmo nas pontas do balanco de 1 grau:
   710 x 284 na tela. Ele e posicionado pela PARTE OPACA (recurso_forma),
   nao pela caixa da imagem: o pato faz o desenho pesar para um lado e a
   caixa centrada deixaria o conjunto torto. */
#define MENU_LOGO_L          710.0f
#define MENU_LOGO_A          284.0f
#define MENU_LOGO_CENTRO_Y   146.0f   /* o meio da parte opaca: entre y 0 e y 292 (8 px acima das colunas) */
#define MENU_VAO             20.0f    /* das colunas ao JOGAR */
#define MENU_COLUNA_Y        300.0f
#define MENU_COLUNA_ALT      570.0f   /* ate 870 */
/* Colunas dos dois times (o azul a esquerda, como no placar). */
#define MENU_COLUNA_AZUL     ((Rectangle){ 200, MENU_COLUNA_Y, 700, MENU_COLUNA_ALT })
#define MENU_COLUNA_VERMELHO ((Rectangle){ 1020, MENU_COLUNA_Y, 700, MENU_COLUNA_ALT })
/* O titulo provisorio (sem ui/logo.png): o nome em letras, o maior que
   cabe na largura do logo, centrado na altura dele. */
#define MENU_TITULO_LETRA    150.0f
#define MENU_LOGO_SOMBRA_DY   10.0f
#define MENU_LOGO_SOMBRA_OPAC  0.55f
#define MENU_VS_L            112.0f   /* o VS pintado entre as colunas (o vao entre elas e de 120) */

static UiBotao botaoJogar, botaoSair, botaoMural;

static Rectangle coluna(int time) {
    return time == 0 ? MENU_COLUNA_AZUL : MENU_COLUNA_VERMELHO;
}

/* A caixa da imagem do logo na tela, com a parte opaca centrada em x e em
   MENU_LOGO_CENTRO_Y (sem o arquivo, a caixa inteira centrada). */
Rectangle menu_area_logo(void) {
    Vector2 tam = recurso_tamanho(REC_UI_LOGO);
    float ox = MENU_LOGO_L * 0.5f, oy = MENU_LOGO_A * 0.5f;
    if (recurso_existe(REC_UI_LOGO) && tam.x > 0.0f) {
        Rectangle f = recurso_forma(REC_UI_LOGO);
        float s = MENU_LOGO_L / tam.x;
        ox = (f.x + f.width * 0.5f) * s;
        oy = (f.y + f.height * 0.5f) * s;
    }
    return (Rectangle){ TELA_LARGURA * 0.5f - ox, MENU_LOGO_CENTRO_Y - oy, MENU_LOGO_L, MENU_LOGO_A };
}

Rectangle menu_area_logo_opaca(void) {
    Rectangle r = menu_area_logo();
    Vector2 tam = recurso_tamanho(REC_UI_LOGO);
    if (recurso_existe(REC_UI_LOGO) && tam.x > 0.0f) {
        Rectangle f = recurso_forma(REC_UI_LOGO);
        float s = MENU_LOGO_L / tam.x;
        return (Rectangle){ r.x + f.x * s, r.y + f.y * s, f.width * s, f.height * s };
    }
    return r;
}
Rectangle menu_area_coluna(int time) { return coluna(time); }

/* A BASE DO MENU: o JOGAR maior, no centro exato da tela, logo abaixo das
   colunas; MURAL e SAIR menores, um de cada lado dele, no mesmo nivel (o
   meio da altura deles no meio da do JOGAR) e do mesmo tamanho. A
   conferencia mede o centro, a mesma base e que nada encosta. */
#define MENU_JOGAR_L    420.0f
#define MENU_JOGAR_A    112.0f
#define MENU_LADO_L     230.0f
#define MENU_LADO_A      76.0f
#define MENU_LADO_FOLGA  40.0f   /* do JOGAR ao MURAL e ao SAIR */
Rectangle menu_area_jogar(void) {
    return (Rectangle){ TELA_LARGURA * 0.5f - MENU_JOGAR_L * 0.5f, MENU_COLUNA_Y + MENU_COLUNA_ALT + MENU_VAO + 2.0f,
                        MENU_JOGAR_L, MENU_JOGAR_A };   /* 892 a 1004 */
}
Rectangle menu_area_mural(void) {
    Rectangle j = menu_area_jogar();
    return (Rectangle){ j.x - MENU_LADO_FOLGA - MENU_LADO_L, j.y + (j.height - MENU_LADO_A) * 0.5f, MENU_LADO_L, MENU_LADO_A };
}
Rectangle menu_area_sair(void) {
    Rectangle j = menu_area_jogar();
    return (Rectangle){ j.x + j.width + MENU_LADO_FOLGA, j.y + (j.height - MENU_LADO_A) * 0.5f, MENU_LADO_L, MENU_LADO_A };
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

/* O CABECALHO de cada coluna: a ARTE DO TIME nitida, das cabecas aos
   ombros (MENU_ARTE_*), com a dupla na ponta de DENTRO (perto
   do meio da tela): as duas duplas se encaram por cima do JOGAR. A parte
   LISA da arte (so a cor do time) e esticada na ponta de fora, onde vai o
   NOME DO TIME, que e o proprio campo (clique e edite ali; um lapis
   pequeno ao lado). A dupla do azul (a esquerda no arquivo, olhando para
   a direita) e o vermelho (a direita, olhando para a esquerda) ja olham
   para o meio: nada e espelhado; so a ordem das duas partes troca (a
   montagem e a transicao: arte_do_cabecalho). */
#define MENU_CABECALHO       140.0f   /* altura da arte, do alto da lousa (mais alta, a dupla alarga e o nome de 14 W cai abaixo de 26 px) */
#define MENU_ARTE_Y0           0.0f   /* o recorte da arte: do alto do arquivo (as cabecas inteiras) */
#define MENU_ARTE_ALT        580.0f   /* ... ate antes do braco do Seu Bigode, que encosta na borda do arquivo:
                                         a beirada da dupla junto da parte lisa e so fundo */
#define MENU_TITULO_MAX       56.0f   /* o nome do time; encolhe para caber (14 W: ~27 px) */
#define MENU_LAPIS            40.0f   /* o espaco do lapis ao lado do texto (com folga: ele e inclinado) */
#define MENU_LINHA_TOPO       24.0f   /* do fim do cabecalho ao rotulo do primeiro jogador */
#define MENU_LINHA_PASSO     150.0f   /* de um jogador ao seguinte */
#define MENU_ROTULO_ALT       34.0f   /* o rotulo "Jogador 1" em cima do campo */
#define MENU_CAMPO_ALT        76.0f
#define MENU_RETRATO          52.0f   /* raio do retrato, com o anel do time */
#define MENU_CAMPO_X         128.0f   /* da beirada da lousa ao campo (o retrato fica nesse vao) */
#define MENU_CAMPO_BORDA      10.0f   /* a madeira da moldura fina do campo */
#define MENU_CAMPO_MARGEM     18.0f   /* da madeira ao texto */
#define MENU_CAMPO_LETRA      40.0f   /* o nome do jogador; encolhe para caber (14 W: ~32 px) */

static int campoSobMouse = -1;   /* o campo sob o mouse (o realce), visto no menu_atualizar */

static Rectangle lousa_da_coluna(int time) {
    Rectangle c = coluna(time);
    float m = ui_painel_margem();
    return (Rectangle){ c.x + m, c.y + m, c.width - 2.0f * m, c.height - 2.0f * m };
}

static Rectangle cabecalho(int time) {
    Rectangle l = lousa_da_coluna(time);
    return (Rectangle){ l.x, l.y, l.width, MENU_CABECALHO };
}

/* A escala da arte no cabecalho e a largura da dupla na tela. */
static float largura_da_dupla(void) {
    return TEMA_TIME_DUPLA_L * MENU_CABECALHO / MENU_ARTE_ALT;
}

/* A parte lisa do cabecalho (a ponta de fora): onde o nome do time fica. */
static Rectangle parte_lisa(int time) {
    Rectangle h = cabecalho(time);
    float dw = recurso_existe(time == 0 ? REC_UI_TIME_AZUL : REC_UI_TIME_VERMELHO) ? largura_da_dupla() : 0.0f;
    return time == 0 ? (Rectangle){ h.x, h.y, h.width - dw, h.height } : (Rectangle){ h.x + dw, h.y, h.width - dw, h.height };
}

Rectangle menu_area_campo(int campo) {
    int time = campo >= CAMPO_TIME_VERMELHO ? 1 : 0, linha = campo % 3;   /* nome do time, jogador 1, jogador 2 */
    Rectangle l = lousa_da_coluna(time);
    if (linha == 0) {   /* o titulo: a faixa do texto na parte lisa */
        Rectangle p = parte_lisa(time);
        return (Rectangle){ p.x + 8.0f, p.y + (p.height - 78.0f) * 0.5f, p.width - 16.0f, 78.0f };
    }
    return (Rectangle){ l.x + MENU_CAMPO_X, l.y + MENU_CABECALHO + MENU_LINHA_TOPO + (linha - 1) * MENU_LINHA_PASSO + MENU_ROTULO_ALT,
                        l.width - MENU_CAMPO_X - 12.0f, MENU_CAMPO_ALT };
}

Rectangle menu_area_retrato(int campo) {
    Rectangle r = menu_area_campo(campo), l = lousa_da_coluna(campo >= CAMPO_TIME_VERMELHO ? 1 : 0);
    float cx = l.x + (MENU_CAMPO_X - 8.0f) * 0.5f, cy = r.y + r.height * 0.5f, raio = MENU_RETRATO + 4.0f;
    return (Rectangle){ cx - raio, cy - raio, 2 * raio, 2 * raio };
}

/* COMO o texto de um campo e escrito: a fonte, o tamanho (encolhido para
   caber sem passar do lapis), onde comeca e a altura. O desenho, o
   cursor e o clique usam a mesma conta. */
typedef struct {
    FonteId fonte;
    float tam;
    Vector2 pos;
} TextoCampo;

static TextoCampo texto_do_campo(int campo, const char *texto) {
    Rectangle r = menu_area_campo(campo);
    TextoCampo t;
    float livre, w;
    if (campo % 3 == 0) {   /* o titulo: centrado no que sobra depois do lapis */
        t.fonte = FONTE_TITULO;
        t.tam = MENU_TITULO_MAX;
        livre = r.width - MENU_LAPIS - 8.0f;
    } else {
        t.fonte = FONTE_TEXTO;
        t.tam = MENU_CAMPO_LETRA;
        livre = r.width - 2.0f * MENU_CAMPO_MARGEM - MENU_LAPIS;
    }
    w = ui_medir(t.fonte, texto, t.tam, 1.0f).x;
    if (w > livre) {
        t.tam *= livre / w;
        w = livre;
    }
    if (campo % 3 == 0) t.pos = (Vector2){ r.x + 4.0f + (r.width - MENU_LAPIS - 8.0f - w) * 0.5f, r.y + (r.height - t.tam) * 0.5f };
    else t.pos = (Vector2){ r.x + MENU_CAMPO_MARGEM, r.y + (r.height - t.tam) * 0.5f };
    return t;
}

/* Largura dos primeiros 'bytes' bytes do texto. */
static float largura_ate(const TextoCampo *t, const char *texto, int bytes) {
    char pedaco[NOME_TAMANHO];
    if (bytes <= 0) return 0.0f;
    if (bytes > (int)sizeof pedaco - 1) bytes = (int)sizeof pedaco - 1;
    memcpy(pedaco, texto, (size_t)bytes);
    pedaco[bytes] = '\0';
    return ui_medir(t->fonte, pedaco, t->tam, 1.0f).x;
}

/* A letra onde o clique caiu (antes da letra cujo meio ele nao passou;
   UTF-8: os bytes 10xxxxxx continuam a mesma letra). */
static int letra_no_x(int campo, const char *texto, float x) {
    TextoCampo t = texto_do_campo(campo, texto);
    float alvo = x - t.pos.x, antes = 0.0f;
    int letra = 0, n = (int)strlen(texto);
    for (int b = 1; b <= n; b++) {
        float depois;
        if (b < n && ((unsigned char)texto[b] & 0xC0) == 0x80) continue;
        depois = largura_ate(&t, texto, b);
        if (alvo < (antes + depois) * 0.5f) return letra;
        antes = depois;
        letra++;
    }
    return letra;
}

/* Um LAPIS pequeno (desenho, nao texto): o corpo inclinado, a ponta e a
   borracha, na cor dada, centrado em c. */
static void lapis(Vector2 c, float tam, Color cor) {
    float w = tam * 0.24f, h = tam * 0.62f;
    rlPushMatrix();
    rlTranslatef(c.x, c.y, 0.0f);
    rlRotatef(45.0f, 0.0f, 0.0f, 1.0f);
    DrawRectangleRec((Rectangle){ -w * 0.5f, -h * 0.5f, w, h }, cor);                              /* o corpo */
    DrawRectangleRec((Rectangle){ -w * 0.5f, -h * 0.5f - w * 0.55f, w, w * 0.45f }, Fade(cor, 0.7f)); /* a borracha */
    DrawTriangle((Vector2){ -w * 0.5f, h * 0.5f }, (Vector2){ 0.0f, h * 0.5f + w * 1.1f }, (Vector2){ w * 0.5f, h * 0.5f },
                 cor);                                                                                /* a ponta */
    rlPopMatrix();
}

/* O texto do campo com a sombra curta (2 px, 35%; fora do ui_escrever: e
   fundo, nao outro texto) e, em edicao, o cursor piscando. */
static void escrever_campo(int campo, const char *texto, int foco, int cursor, float tempo, Color cursorCor) {
    TextoCampo t = texto_do_campo(campo, texto);
    if (campo % 3 == 0)
        DrawTextEx(recurso_fonte(t.fonte), texto, (Vector2){ t.pos.x, t.pos.y + 2.0f }, t.tam, 1.0f, Fade(BLACK, 0.35f));
    ui_escrever(t.fonte, texto, t.pos, t.tam, 1.0f, TEMA_COR_TEXTO);
    if (foco && fmodf(tempo, 1.0f) < 0.5f) {   /* meio segundo aceso, meio apagado */
        float x = t.pos.x + largura_ate(&t, texto, cursor) + (cursor > 0 ? 1.0f : -1.0f);
        DrawRectangle((int)x, (int)(t.pos.y + 2.0f), 3, (int)(t.tam - 2.0f), cursorCor);
    }
}

/* A arte do time no cabecalho, MONTADA UMA VEZ (na primeira vez que o
   menu aparece), numa imagem so: a dupla copiada pixel a pixel (100%
   nitida, na cor original) e a parte lisa esticada ao lado, onde a cor de
   cada linha desliza, sem degraus, ate a cor do fundo junto da dupla
   (a media das primeiras colunas dela, suavizada entre linhas vizinhas).
   A transicao acontece so no FUNDO: o recorte (MENU_ARTE_Y0 a
   MENU_ARTE_ALT) para antes do braco do Seu Bigode, que encosta na borda
   do arquivo; nos dois times a beirada da dupla e so fundo. */
#define MENU_TRANSICAO 260   /* px do arquivo: o trecho da parte lisa que desliza ate a cor da dupla */
static Texture2D cabecalhoArte[2];
static int cabecalhoFeito[2];

static Color media_da_beirada(const Color *px, int largura, int altura, int y, int x0, int passo) {
    int r = 0, g = 0, b = 0, n = 0;
    for (int dy = -6; dy <= 6; dy++) {
        int yy = y + dy;
        if (yy < 0 || yy >= altura) continue;
        for (int k = 0; k < 6; k++) {
            Color c = px[yy * largura + x0 + k * passo];
            r += c.r; g += c.g; b += c.b; n++;
        }
    }
    return (Color){ (unsigned char)(r / n), (unsigned char)(g / n), (unsigned char)(b / n), 255 };
}

static Texture2D arte_do_cabecalho(int time) {
    RecursoId id = time == 0 ? REC_UI_TIME_AZUL : REC_UI_TIME_VERMELHO;
    Image a, c;
    Color *src, *dst;
    float kt, k;
    int y0, ah, dw, lisaSrc, total, lisaW;
    if (cabecalhoFeito[time]) return cabecalhoArte[time];
    cabecalhoFeito[time] = 1;
    a = recurso_imagem(id);
    if (a.data == NULL) return cabecalhoArte[time];
    ImageFormat(&a, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
    kt = (float)a.width / TEMA_TIME_ARTE_L;
    y0 = (int)(MENU_ARTE_Y0 * kt);
    ah = (int)(MENU_ARTE_ALT * kt);
    dw = (int)(TEMA_TIME_DUPLA_L * kt);
    lisaSrc = a.width - dw;
    k = MENU_CABECALHO / (float)ah;                             /* px da tela por px do arquivo */
    total = (int)(lousa_da_coluna(time).width / k + 0.5f);
    lisaW = total - dw;
    c = GenImageColor(total, ah, BLANK);
    src = (Color *)a.data;
    dst = (Color *)c.data;
    for (int y = 0; y < ah; y++) {
        int linha = y0 + y;
        /* a cor do fundo junto da dupla, nesta linha */
        Color beirada = time == 0 ? media_da_beirada(src, a.width, a.height, linha, 0, 1)
                                  : media_da_beirada(src, a.width, a.height, linha, a.width - 6, 1);
        for (int x = 0; x < total; x++) {
            Color cor;
            int naDupla = time == 0 ? x >= lisaW : x < dw;
            if (naDupla) {
                int sx = time == 0 ? x - lisaW : lisaSrc + x;
                cor = src[linha * a.width + sx];   /* a dupla, intacta */
            } else {
                /* a parte lisa esticada (interpolada) e, perto da dupla, a
                   cor deslizando ate a da beirada (smoothstep: sem degrau) */
                int xl = time == 0 ? x : x - dw;                        /* 0 a lisaW na parte lisa */
                float f = (float)xl / (float)(lisaW > 1 ? lisaW - 1 : 1);
                float sxf = time == 0 ? dw + f * (lisaSrc - 1) : f * (lisaSrc - 1);
                int s0 = (int)sxf, s1 = s0 + 1 < a.width ? s0 + 1 : s0;
                float fr = sxf - s0, perto, t;
                Color p0 = src[linha * a.width + s0], p1 = src[linha * a.width + s1];
                cor = (Color){ (unsigned char)(p0.r + (p1.r - p0.r) * fr), (unsigned char)(p0.g + (p1.g - p0.g) * fr),
                               (unsigned char)(p0.b + (p1.b - p0.b) * fr), 255 };
                perto = time == 0 ? (float)(lisaW - 1 - xl) : (float)xl;   /* px ate a dupla */
                if (perto < MENU_TRANSICAO) {
                    t = 1.0f - perto / MENU_TRANSICAO;
                    t = t * t * (3.0f - 2.0f * t);
                    cor.r = (unsigned char)(cor.r + (beirada.r - cor.r) * t);
                    cor.g = (unsigned char)(cor.g + (beirada.g - cor.g) * t);
                    cor.b = (unsigned char)(cor.b + (beirada.b - cor.b) * t);
                }
            }
            dst[y * total + x] = cor;
        }
    }
    cabecalhoArte[time] = LoadTextureFromImage(c);
    GenTextureMipmaps(&cabecalhoArte[time]);
    SetTextureFilter(cabecalhoArte[time], TEXTURE_FILTER_TRILINEAR);
    UnloadImage(c);
    UnloadImage(a);
    return cabecalhoArte[time];
}

static void arte_no_cabecalho(int time, Rectangle h) {
    Texture2D t = arte_do_cabecalho(time);
    if (t.id == 0) return;
    DrawTexturePro(t, (Rectangle){ 0, 0, (float)t.width, (float)t.height }, h, (Vector2){ 0, 0 }, 0.0f, WHITE);
}

static void desenhar_coluna(const Jogo *j, int time) {
    static const char *const ROTULOS[3] = { "", "Jogador 1", "Jogador 2" };
    Rectangle c = coluna(time), h = cabecalho(time), lisa = parte_lisa(time);
    Color cor = time == 0 ? TEMA_COR_DUPLA_A : TEMA_COR_DUPLA_B;
    Color viva = time == 0 ? TEMA_MURAL_AZUL_VIVO : TEMA_MURAL_VERMELHO_VIVO;
    ui_painel_cenario(c, 1.0f);
    /* o CABECALHO: a cor do time, a arte nitida e, na parte lisa, um
       degrade escuro do tom do time sob o nome (nasce junto da dupla) */
    DrawRectangleRec(h, viva);
    arte_no_cabecalho(time, h);
    {   /* o degrade escuro de leitura SO sob o nome: mais forte atras do
           texto e sumindo para os lados, sem chegar na dupla */
        Rectangle nome = menu_area_campo(time * 3);
        Color escura = Fade(ColorBrightness(viva, -0.65f), 0.55f), nada = Fade(escura, 0.0f);
        float meio = nome.x + nome.width * 0.5f, aba = nome.width * 0.5f;
        DrawRectangleGradientH((int)(meio - aba), (int)lisa.y, (int)aba, (int)lisa.height, nada, escura);
        DrawRectangleGradientH((int)meio, (int)lisa.y, (int)aba, (int)lisa.height, escura, nada);
    }
    DrawRectangleRec((Rectangle){ h.x, h.y + h.height - 3.0f, h.width, 3.0f }, Fade(TEMA_COR_MOLDURA, 0.85f));   /* o fio que fecha a arte */
    for (int linha = 0; linha < 3; linha++) {
        int campo = time * 3 + linha, foco = (j->foco == campo), sob = (campoSobMouse == campo);
        Rectangle r = menu_area_campo(campo);
        if (linha == 0) {
            /* o NOME DO TIME e o campo: em edicao, o fio dourado em volta;
               com o mouse em cima, clareia de leve */
            TextoCampo t = texto_do_campo(campo, j->campo[campo]);
            float fim = t.pos.x + ui_medir(t.fonte, j->campo[campo], t.tam, 1.0f).x;
            if (sob && !foco) DrawRectangleRounded(r, 0.25f, 8, Fade(WHITE, 0.07f));
            if (foco) {
                DrawRectangleRounded(r, 0.25f, 8, Fade(BLACK, 0.25f));
                DrawRectangleRoundedLinesEx(r, 0.25f, 8, 2.5f, TEMA_COR_MOLDURA);
            }
            escrever_campo(campo, j->campo[campo], foco, j->cursor, j->tempo, TEMA_COR_MOLDURA);
            lapis((Vector2){ fim + MENU_LAPIS * 0.62f, r.y + r.height * 0.5f }, 26.0f,
                  Fade(TEMA_COR_TEXTO, foco ? 1.0f : 0.75f));
            continue;
        }
        {   /* um JOGADOR: o retrato do assento com o anel do time, o rotulo
               discreto e o campo na moldura fina, com o lapis dentro */
            int assento = jogo_assento_do_campo(campo);
            Rectangle rr = menu_area_retrato(campo);
            Rectangle in = { r.x + MENU_CAMPO_BORDA, r.y + MENU_CAMPO_BORDA, r.width - 2.0f * MENU_CAMPO_BORDA,
                             r.height - 2.0f * MENU_CAMPO_BORDA };
            retrato_desenhar_ex(assento, j->campo[campo], (Vector2){ rr.x + rr.width * 0.5f, rr.y + rr.height * 0.5f },
                                MENU_RETRATO, 4.0f, 1.0f);
            ui_escrever(FONTE_TEXTO, ROTULOS[linha], (Vector2){ r.x + 4.0f, r.y - MENU_ROTULO_ALT }, 26.0f, 1.0f,
                        foco ? ColorBrightness(cor, 0.45f) : TEMA_COR_TEXTO_2);
            ui_quadro_fino(r, MENU_CAMPO_BORDA, 1.0f);
            if (sob && !foco) DrawRectangleRec(in, Fade(WHITE, 0.07f));
            if (foco) {
                DrawRectangleRec(in, Fade(cor, 0.14f));
                DrawRectangleLinesEx((Rectangle){ in.x + 1.0f, in.y + 1.0f, in.width - 2.0f, in.height - 2.0f }, 2.0f,
                                     ColorBrightness(TEMA_COR_MOLDURA, 0.25f));
            }
            escrever_campo(campo, j->campo[campo], foco, j->cursor, j->tempo, cor);
            lapis((Vector2){ r.x + r.width - MENU_CAMPO_BORDA - MENU_LAPIS * 0.6f, r.y + r.height * 0.5f }, 24.0f,
                  Fade(TEMA_COR_TEXTO_2, foco ? 1.0f : 0.8f));
            desenhar_aviso(r, j->campo[campo], assento);
        }
    }
}

AcaoMenu menu_atualizar(Jogo *j, Vector2 mouse, float dt) {
    int clique = IsMouseButtonPressed(MOUSE_BUTTON_LEFT), noCampo = -1, cp;
    int jogar = ui_botao_atualizar(&botaoJogar, menu_area_jogar(), 1, mouse, clique, dt);
    int sair = ui_botao_atualizar(&botaoSair, menu_area_sair(), 1, mouse, clique, dt);
    int mural = ui_botao_atualizar(&botaoMural, menu_area_mural(), 1, mouse, clique, dt);

    for (int c = 0; c < JOGO_CAMPOS; c++)
        if (ui_sobre(menu_area_campo(c), mouse)) noCampo = c;
    campoSobMouse = noCampo;   /* o realce do campo (clareia de leve) */
    SetMouseCursor(noCampo >= 0 ? MOUSE_CURSOR_IBEAM
                   : (ui_sobre(menu_area_jogar(), mouse) || ui_sobre(menu_area_sair(), mouse) ||
                      ui_sobre(menu_area_mural(), mouse))
                       ? MOUSE_CURSOR_POINTING_HAND : MOUSE_CURSOR_DEFAULT);

    /* clique num campo edita ele, com o cursor entre as letras onde caiu;
       fora de tudo, so sai do campo */
    if (clique && !jogar && !sair && !mural) {
        if (noCampo >= 0) jogo_clicar(j, noCampo, letra_no_x(noCampo, j->campo[noCampo], mouse.x));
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


void menu_desenhar(const Jogo *j) {
    float t = j->tempo;
    /* o bar com vida: o fundo andando devagar, a luz oscilando e a poeira
       no ar; um veu embaixo segura o olhar no meio */
    bar_desenhar(t, 1.0f);
    DrawRectangleGradientV(0, 760, TELA_LARGURA, 320, Fade(BLACK, 0.0f), Fade(BLACK, 0.55f));
    /* o logo, se a arte existir; senao, o nome do jogo em letras. Os dois
       balancam de leve (ANIMA_LOGO_*) em volta do meio da parte opaca, com
       a sombra junto */
    {
        Rectangle logo = menu_area_logo(), opaco = menu_area_logo_opaca();
        Vector2 pivo = { opaco.x + opaco.width * 0.5f, opaco.y + opaco.height * 0.5f };
        rlDrawRenderBatchActive();
        rlPushMatrix();
        rlTranslatef(pivo.x, pivo.y, 0.0f);
        rlRotatef(ANIMA_LOGO_GRAUS * sinf(t * 2.0f * PI / ANIMA_LOGO_PERIODO), 0.0f, 0.0f, 1.0f);
        rlTranslatef(-pivo.x, -pivo.y, 0.0f);
        if (recurso_existe(REC_UI_LOGO)) {
            /* sombra macia e discreta na forma do logo (do alfa), so para
               baixo: solta o logo do fundo pintado sem parecer um carimbo */
            recurso_desenhar_sombra(REC_UI_LOGO, logo, MENU_LOGO_SOMBRA_DY, MENU_LOGO_SOMBRA_OPAC);
            recurso_desenhar(REC_UI_LOGO, logo, 0, WHITE);
        } else {
        /* creme com contorno escuro: o dourado sumia no fundo quente */
            const char *nome = "TRUCO NO BAR DO PATO";
            float w = ui_medir(FONTE_TITULO, nome, MENU_TITULO_LETRA, 1.0f).x, livre = logo.width - 2.0f * TEMA_TITULO_CONTORNO;
            float letra = w > livre ? MENU_TITULO_LETRA * livre / w : MENU_TITULO_LETRA;
            ui_titulo_contornado(nome, TELA_LARGURA * 0.5f, logo.y + (logo.height - letra) * 0.5f, letra, logo.width,
                                 TEMA_COR_TEXTO);
        }
        rlDrawRenderBatchActive();
        rlPopMatrix();
    }
    /* a parede escurece atras das duas colunas (uma mancha so: duas
       somariam no vao do "x") */
    ui_cenario_escurecer((Rectangle){ MENU_COLUNA_AZUL.x, MENU_COLUNA_Y, MENU_COLUNA_VERMELHO.x + MENU_COLUNA_VERMELHO.width -
                                      MENU_COLUNA_AZUL.x, MENU_COLUNA_ALT }, 1.0f);
    desenhar_coluna(j, 0);
    desenhar_coluna(j, 1);
    /* o VS pintado (abertura/vs.png), pequeno, entre as colunas, na altura
       das duplas que se encaram; sem a arte, o "x" creme com contorno */
    if (recurso_existe(REC_ABERTURA_VS)) {
        Vector2 tam = recurso_tamanho(REC_ABERTURA_VS);
        float w = MENU_VS_L, h = tam.x > 0.0f ? w * tam.y / tam.x : w * 0.75f;
        float cy = MENU_COLUNA_Y + ui_painel_margem() + MENU_CABECALHO * 0.5f;
        recurso_desenhar(REC_ABERTURA_VS, (Rectangle){ TELA_LARGURA * 0.5f - w * 0.5f, cy - h * 0.5f, w, h }, 0, WHITE);
    } else {
        ui_titulo_contornado("x", TELA_LARGURA * 0.5f, MENU_COLUNA_Y + MENU_COLUNA_ALT * 0.5f - 59.0f, 90.0f, 140.0f,
                             TEMA_COR_TEXTO);
    }
    /* JOGAR: o maior, com um brilho dourado leve que pulsa devagar e a
       moldura dourada, a tecla ENTER dentro; MURAL e SAIR menores, ao lado */
    {
        Rectangle jr = menu_area_jogar();
        float p = 0.5f + 0.5f * sinf(t * 2.0f * PI / ANIMA_MENU_JOGAR_PULSO);
        Rectangle moldura = { jr.x - 5.0f, jr.y - 5.0f, jr.width + 10.0f, jr.height + 10.0f };
        ui_brilho(moldura, 36.0f, TEMA_HALO_COR, 0.20f + 0.22f * p);
        DrawRectangleRoundedLinesEx(moldura, 0.22f, 10, 3.0f, TEMA_COR_MOLDURA);
        ui_botao_com_dica(&botaoJogar, jr, "JOGAR", "ENTER", UI_COR_BOTAO_JOGAR, 66.0f, 1);
    }
    ui_botao_desenhar(&botaoMural, menu_area_mural(), "MURAL", UI_COR_BOTAO_MURAL, 40.0f, 1);
    ui_botao_desenhar(&botaoSair, menu_area_sair(), "SAIR", UI_COR_BOTAO_SAIR, 40.0f, 1);
}
