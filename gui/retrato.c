#include "retrato.h"
#include "recursos.h"
#include "tema.h"
#include "ui.h"   /* a conferencia dos quadros ve o retrato */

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
        /* A arte vem recortada em circulo (fundo transparente): o fundo
           escuro aparece so nas bordas transparentes. */
        DrawCircleV(centro, raio, com_alfa(TEMA_COR_PAINEL, alfa));
        recurso_desenhar(id, (Rectangle){ centro.x - raio, centro.y - raio, raio * 2.0f, raio * 2.0f }, 0,
                         Fade(WHITE, alfa));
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
