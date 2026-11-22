#include "retrato.h"
#include "recursos.h"
#include "tema.h"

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

/* O numero do jogador (1 a 4, o assento + 1, como o arquivo pN_neutro.png)
   num circulo pequeno no canto: dois nomes parecidos nao se confundem. */
static void desenhar_numero(int assento, Vector2 centro, float raio, float alfa) {
    Font fonte = recurso_fonte(FONTE_TITULO);
    float r = raio * 0.34f;
    Vector2 c = { centro.x + raio * 0.70f, centro.y + raio * 0.70f };
    const char *t = TextFormat("%d", assento + 1);
    Vector2 m;
    DrawCircleV(c, r, Fade(TEMA_COR_PAINEL, alfa));
    DrawCircleLinesV(c, r, Fade(tema_cor_da_dupla(assento), alfa));
    m = MeasureTextEx(fonte, t, r * 1.4f, 0.0f);
    DrawTextEx(fonte, t, (Vector2){ c.x - m.x * 0.5f, c.y - m.y * 0.48f }, r * 1.4f, 0.0f, Fade(TEMA_COR_TEXTO, alfa));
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
       para as letras claras se destacarem, e o numero do jogador. */
    DrawCircleV(centro, raio, com_alfa(ColorBrightness(dupla, -0.35f), alfa));
    DrawCircleV(centro, raio * 0.86f, com_alfa(ColorBrightness(dupla, -0.15f), alfa));
    desenhar_iniciais(nome, centro, raio, alfa);
    desenhar_numero(assento, centro, raio, alfa);
}

void retrato_desenhar(int assento, const char *nome, Vector2 centro, float raio, float anel) {
    retrato_desenhar_ex(assento, nome, centro, raio, anel, 1.0f);
}
