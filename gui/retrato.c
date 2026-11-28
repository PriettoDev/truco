#include <math.h>
#include "retrato.h"
#include "recursos.h"
#include "tema.h"
#include "ui.h"     /* a conferencia dos quadros ve o retrato */
#include "rlgl.h"   /* a textura num circulo de triangulos */

/* As DUAS primeiras letras do nome (com nomes livres, a inicial sozinha se
   repete: tres "J" na mesa). Letras inteiras, mesmo acentuadas ("Zé" tem 3
   bytes em UTF-8): cortar no byte desenharia "?". Um espaco no meio
   ("A Bia") e pulado. */
static void desenhar_iniciais(const char *nome, Vector2 centro, float raio, float alfa) {
    Font fonte = recurso_fonte(FONTE_TITULO);
    char texto[16] = { 0 };
    int n = 0, letras = 0;
    float tamanho = raio * 0.95f;
    Vector2 medida;
    const char *p = (nome && nome[0]) ? nome : "?";
    while (*p && letras < 2) {
        int bytes = 0, codigo = GetCodepointNext(p, &bytes);
        if (bytes <= 0) break;
        if (codigo != ' ') {
            int b = 0;
            const char *u = CodepointToUTF8(codigo, &b);
            for (int i = 0; i < b && n < 15; i++) texto[n++] = u[i];
            letras++;
        }
        p += bytes;
    }
    medida = MeasureTextEx(fonte, texto, tamanho, 0.0f);
    if (medida.x > raio * 1.6f) {   /* duas letras largas ("MW") cabem no circulo */
        tamanho *= raio * 1.6f / medida.x;
        medida = MeasureTextEx(fonte, texto, tamanho, 0.0f);
    }
    DrawTextEx(fonte, texto, (Vector2){ centro.x - medida.x * 0.5f, centro.y - medida.y * 0.48f },
               tamanho, 0.0f, Fade(TEMA_COR_TEXTO, alfa));
}

/* A textura inteira (o quadrado do retrato) recortada no circulo inscrito,
   sem shader: um leque de triangulos com as coordenadas de textura do
   proprio circulo. Mesma ordem de vertices do DrawCircleSector da raylib
   (centro, proximo, atual), que e a frente para a tela. */
#define RETRATO_LADOS 64
static void textura_no_circulo(Texture2D t, Vector2 c, float raio, Color tinta) {
    rlSetTexture(t.id);
    rlBegin(RL_TRIANGLES);
    rlColor4ub(tinta.r, tinta.g, tinta.b, tinta.a);
    for (int i = 0; i < RETRATO_LADOS; i++) {
        float a0 = 2.0f * PI * i / RETRATO_LADOS, a1 = 2.0f * PI * (i + 1) / RETRATO_LADOS;
        rlTexCoord2f(0.5f, 0.5f);
        rlVertex2f(c.x, c.y);
        rlTexCoord2f(0.5f + 0.5f * cosf(a1), 0.5f + 0.5f * sinf(a1));
        rlVertex2f(c.x + raio * cosf(a1), c.y + raio * sinf(a1));
        rlTexCoord2f(0.5f + 0.5f * cosf(a0), 0.5f + 0.5f * sinf(a0));
        rlVertex2f(c.x + raio * cosf(a0), c.y + raio * sinf(a0));
    }
    rlEnd();
    rlSetTexture(0);
}

/* O FUNDO do retrato: o gradiente radial (TEMA_RETRATO_FUNDO_*) num leque
   de triangulos com cor por vertice, sem shader. O ponto mais claro fica um
   pouco acima do centro (atras da cabeca); um anel no meio do caminho, ja
   mais perto da cor da borda, deixa a queda suave em vez de linear. */
static Color misturar_cor(Color a, Color b, float t, float alfa) {
    return (Color){ (unsigned char)(a.r + (b.r - a.r) * t), (unsigned char)(a.g + (b.g - a.g) * t),
                    (unsigned char)(a.b + (b.b - a.b) * t), (unsigned char)(255 * alfa) };
}
static void fundo_do_retrato(Vector2 c, float raio, float alfa) {
    Color centro = misturar_cor(TEMA_RETRATO_FUNDO_CENTRO, TEMA_RETRATO_FUNDO_CENTRO, 0.0f, alfa);
    Color meio = misturar_cor(TEMA_RETRATO_FUNDO_CENTRO, TEMA_RETRATO_FUNDO_BORDA, 0.45f, alfa);
    Color borda = misturar_cor(TEMA_RETRATO_FUNDO_CENTRO, TEMA_RETRATO_FUNDO_BORDA, 1.0f, alfa);
    Vector2 luz = { c.x, c.y + TEMA_RETRATO_LUZ_Y * raio };
    rlBegin(RL_TRIANGLES);
    for (int i = 0; i < RETRATO_LADOS; i++) {
        float a0 = 2.0f * PI * i / RETRATO_LADOS, a1 = 2.0f * PI * (i + 1) / RETRATO_LADOS;
        Vector2 b0 = { c.x + raio * cosf(a0), c.y + raio * sinf(a0) }, b1 = { c.x + raio * cosf(a1), c.y + raio * sinf(a1) };
        /* o anel do meio: a 55% do caminho do ponto de luz ate a borda */
        Vector2 m0 = { luz.x + (b0.x - luz.x) * 0.55f, luz.y + (b0.y - luz.y) * 0.55f };
        Vector2 m1 = { luz.x + (b1.x - luz.x) * 0.55f, luz.y + (b1.y - luz.y) * 0.55f };
        /* miolo (luz, m1, m0) e coroa (m0, m1, b1) + (m0, b1, b0), na ordem
           de frente do DrawCircleSector */
        rlColor4ub(centro.r, centro.g, centro.b, centro.a); rlVertex2f(luz.x, luz.y);
        rlColor4ub(meio.r, meio.g, meio.b, meio.a); rlVertex2f(m1.x, m1.y);
        rlColor4ub(meio.r, meio.g, meio.b, meio.a); rlVertex2f(m0.x, m0.y);
        rlColor4ub(meio.r, meio.g, meio.b, meio.a); rlVertex2f(m0.x, m0.y);
        rlColor4ub(meio.r, meio.g, meio.b, meio.a); rlVertex2f(m1.x, m1.y);
        rlColor4ub(borda.r, borda.g, borda.b, borda.a); rlVertex2f(b1.x, b1.y);
        rlColor4ub(meio.r, meio.g, meio.b, meio.a); rlVertex2f(m0.x, m0.y);
        rlColor4ub(borda.r, borda.g, borda.b, borda.a); rlVertex2f(b1.x, b1.y);
        rlColor4ub(borda.r, borda.g, borda.b, borda.a); rlVertex2f(b0.x, b0.y);
    }
    rlEnd();
}

/* Multiplica o alfa que a cor ja tem (Fade troca o alfa, nao multiplica:
   o fundo do painel e meio transparente de proposito). */
static Color com_alfa(Color c, float alfa) {
    c.a = (unsigned char)(c.a * alfa);
    return c;
}

void retrato_desenhar_ex(int assento, const char *nome, Vector2 centro, float raio, float anel, float alfa) {
    RecursoId id = recurso_retrato(assento);
    Color dupla = tema_cor_da_dupla(assento);

    if (alfa <= 0.0f) return;
    if (alfa > 1.0f) alfa = 1.0f;
    ui_leitura_elemento((Rectangle){ centro.x - raio - anel, centro.y - raio - anel, 2 * (raio + anel), 2 * (raio + anel) },
                        "retrato");
    if (anel > 0.0f) DrawCircleV(centro, raio + anel, com_alfa(dupla, alfa));
    if (recurso_existe(id)) {
        /* A arte e um BUSTO no quadrado (cortado na base e nas laterais):
           SEMPRE recortada no circulo, nunca solta. O fundo escuro aparece
           onde a arte e transparente (em volta da cabeca); o anel cobre a
           costura da borda. */
        fundo_do_retrato(centro, raio, alfa);
        textura_no_circulo(recurso_textura(id), centro, raio, Fade(WHITE, alfa));
        if (anel > 0.0f) DrawRing(centro, raio - 0.75f, raio + 0.5f, 0.0f, 360.0f, 64, com_alfa(dupla, alfa));
        return;
    }
    /* Substituto: disco na cor da dupla, um pouco mais escuro no centro
       para as letras claras se destacarem. */
    DrawCircleV(centro, raio, com_alfa(ColorBrightness(dupla, -0.35f), alfa));
    DrawCircleV(centro, raio * 0.86f, com_alfa(ColorBrightness(dupla, -0.15f), alfa));
    desenhar_iniciais(nome, centro, raio, alfa);
}

void retrato_iniciais(const char *nome, Vector2 centro, float raio, Color cor, float alfa) {
    if (alfa <= 0.0f) return;
    if (alfa > 1.0f) alfa = 1.0f;
    ui_leitura_elemento((Rectangle){ centro.x - raio, centro.y - raio, 2 * raio, 2 * raio }, "icone");
    /* o mesmo disco do substituto do retrato, na cor pedida */
    DrawCircleV(centro, raio, com_alfa(ColorBrightness(cor, -0.35f), alfa));
    DrawCircleV(centro, raio * 0.86f, com_alfa(ColorBrightness(cor, -0.15f), alfa));
    desenhar_iniciais(nome, centro, raio, alfa);
}

void retrato_desenhar(int assento, const char *nome, Vector2 centro, float raio, float anel) {
    retrato_desenhar_ex(assento, nome, centro, raio, anel, 1.0f);
}

void avatar_desenhar(int assento, Rectangle r, float alfa) {
    RecursoId id = (RecursoId)(REC_AVATAR_1 + assento);
    Color time = tema_cor_da_dupla(assento);
    float cx = r.x + r.width * 0.5f, w = r.width;
    if (alfa <= 0.0f) return;
    if (recurso_existe(id)) {
        recurso_desenhar(id, r, 0, Fade(WHITE, alfa));
        return;
    }
    /* Silhueta provisoria: tronco com a camisa do time, pescoco, cabeca e
       cabelo; uma luz de recorte na borda (o holofote vem de cima). */
    {
        Color pele = { 196, 150, 112, 255 }, cabelo = { 40, 28, 20, 255 };
        Color camisa = ColorBrightness(time, -0.15f), sombra = ColorBrightness(time, -0.5f);
        Rectangle tronco = { cx - w * 0.34f, r.y + r.height * 0.40f, w * 0.68f, r.height * 0.60f };
        Vector2 cabeca = { cx, r.y + r.height * 0.24f };
        float rc = w * 0.17f;
        DrawRectangleRounded((Rectangle){ tronco.x - 3, tronco.y - 3, tronco.width + 6, tronco.height + 6 }, 0.35f, 10,
                             Fade(ColorBrightness(time, 0.5f), 0.6f * alfa));   /* recorte de luz */
        DrawRectangleRounded(tronco, 0.35f, 10, Fade(camisa, alfa));
        DrawRectangleRounded((Rectangle){ tronco.x + tronco.width * 0.62f, tronco.y + 10, tronco.width * 0.30f,
                                          tronco.height - 20 }, 0.4f, 8, Fade(sombra, 0.6f * alfa));
        DrawRectangle((int)(cx - w * 0.07f), (int)(cabeca.y + rc * 0.7f), (int)(w * 0.14f), (int)(r.height * 0.1f),
                      Fade(ColorBrightness(pele, -0.2f), alfa));   /* pescoco */
        DrawTriangle((Vector2){ cx - w * 0.12f, tronco.y }, (Vector2){ cx, tronco.y + r.height * 0.09f },
                     (Vector2){ cx + w * 0.12f, tronco.y }, Fade(ColorBrightness(pele, -0.15f), alfa));   /* gola */
        DrawCircleV(cabeca, rc + 3.0f, Fade(ColorBrightness(time, 0.5f), 0.6f * alfa));
        DrawCircleV(cabeca, rc, Fade(pele, alfa));
        DrawCircleSector(cabeca, rc + 1.0f, 180.0f, 360.0f, 24, Fade(cabelo, alfa));   /* cabelo */
        DrawCircleV((Vector2){ cabeca.x - rc * 0.38f, cabeca.y + rc * 0.15f }, rc * 0.09f, Fade(cabelo, alfa));
        DrawCircleV((Vector2){ cabeca.x + rc * 0.38f, cabeca.y + rc * 0.15f }, rc * 0.09f, Fade(cabelo, alfa));
    }
}
