#include "retrato.h"
#include "recursos.h"
#include "tema.h"

static void desenhar_inicial(const char *nome, Vector2 centro, float raio, float alfa) {
    Font fonte = recurso_fonte(FONTE_TITULO);
    int bytes = 0;
    /* Primeiro caractere inteiro, mesmo acentuado ("Á" ocupa 2 bytes em
       UTF-8): cortar no primeiro byte desenharia "?". */
    int codigo = (nome && nome[0]) ? GetCodepointNext(nome, &bytes) : '?';
    const char *letra = CodepointToUTF8(codigo, &bytes);
    char texto[8] = { 0 };
    float tamanho = raio * 1.15f;
    Vector2 medida;

    for (int i = 0; i < bytes && i < 7; i++) texto[i] = letra[i];
    medida = MeasureTextEx(fonte, texto, tamanho, 0.0f);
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
       para a inicial clara se destacar. */
    DrawCircleV(centro, raio, com_alfa(ColorBrightness(dupla, -0.35f), alfa));
    DrawCircleV(centro, raio * 0.86f, com_alfa(ColorBrightness(dupla, -0.15f), alfa));
    desenhar_inicial(nome, centro, raio, alfa);
}

void retrato_desenhar(int assento, const char *nome, Vector2 centro, float raio, float anel) {
    retrato_desenhar_ex(assento, nome, centro, raio, anel, 1.0f);
}
