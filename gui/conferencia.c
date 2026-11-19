#include "conferencia.h"
#include "desenho_cartas.h"
#include "cartas_mesa.h"
#include "layout_mesa.h"
#include "hud.h"
#include "telas_partida.h"

typedef struct {
    Rectangle area;
    const char *nome;
} Area;

#define QTD(v) ((int)(sizeof(v) / sizeof((v)[0])))

/* Retangulo contra a elipse da zona central: cruza se um canto do
   retangulo cai dentro do contorno ou um ponto do contorno cai dentro do
   retangulo (os dois sao convexos, entao isso basta). O retangulo da zona
   tem cantos vazios onde a elipse nao chega: testar contra ele acusaria
   sobreposicao que nao existe. */
static int cruza_zona(Rectangle r, const Vector2 *contorno, int n) {
    Vector2 cantos[4] = { { r.x, r.y }, { r.x + r.width, r.y }, { r.x + r.width, r.y + r.height },
                          { r.x, r.y + r.height } };
    for (int i = 0; i < 4; i++) if (CheckCollisionPointPoly(cantos[i], contorno, n)) return 1;
    for (int i = 0; i < n; i++) if (CheckCollisionPointRec(contorno[i], r)) return 1;
    return 0;
}

static int contra_zona(const Area quem[], int qtd, const Vector2 *contorno, int n, const char *verbo) {
    int achou = 0;
    for (int i = 0; i < qtd; i++) {
        if (cruza_zona(quem[i].area, contorno, n)) {
            TraceLog(LOG_WARNING, "CONFERENCIA: %s %s a zona central (ajuste as constantes)", quem[i].nome, verbo);
            achou++;
        }
    }
    return achou;
}

/* Compara cada area de "quem" com cada area de "contra" e avisa as que se
   cruzam. Devolve quantas sobreposicoes achou. */
static int cruzar(const Area quem[], int qtdQuem, const Area contra[], int qtdContra,
                  const char *verbo) {
    int achou = 0;
    for (int i = 0; i < qtdQuem; i++) {
        for (int j = 0; j < qtdContra; j++) {
            if (CheckCollisionRecs(quem[i].area, contra[j].area)) {
                TraceLog(LOG_WARNING, "CONFERENCIA: %s %s %s (ajuste as constantes)",
                         quem[i].nome, verbo, contra[j].nome);
                achou++;
            }
        }
    }
    return achou;
}

int conferir_posicoes(void) {
    /* Tudo medido pela camera do assento 0: para qualquer outro assento a
       tela e a mesma, so com a mesa girada. Leques com 3 cartas (o maior). */
    const float giro = 0.0f;
    const Area hud[] = {
        { HUD_PLACAR, "HUD placar" },
        { HUD_CARTAS_FORTES, "HUD cartas mais fortes" },
        { HUD_BOTAO_TRUCO, "botao PEDIR TRUCO" },
        { HUD_BOTAO_VAR, "botao VAR" },
        { HUD_BOTAO_ACEITAR, "botao ACEITAR" },
        { HUD_BOTAO_AUMENTAR, "botao PEDIR MAIS" },
        { HUD_BOTAO_CORRER, "botao CORRER" },
        { TELAS_RESULTADO_RODADA, "plaquinha da rodada / pedido" },
    };
    const Area mesa[] = {
        { cartas_mesa_area_leque(2, 3, giro), "leque da frente" },
        { cartas_mesa_area_leque(3, 3, giro), "leque da esquerda" },
        { cartas_mesa_area_leque(1, 3, giro), "leque da direita" },
        { cartas_mesa_area_monte_e_vira(giro), "monte e vira" },
    };
    Vector2 contorno[ZONA_PONTOS];
    const Area mao[] = { { desenho_area_mao(3), "mao do jogador" } };
    int achou = 0;

    layout_contorno_zona_central(giro, contorno);
    /* A interface nao cobre nada do que se joga. */
    achou += cruzar(hud, QTD(hud), mesa, QTD(mesa), "cobre");
    achou += contra_zona(hud, QTD(hud), contorno, ZONA_PONTOS, "cobre");
    achou += cruzar(hud, QTD(hud), mao, QTD(mao), "cobre");
    /* Zona central: so cartas jogadas, efeitos e anuncios. */
    achou += contra_zona(mesa, QTD(mesa), contorno, ZONA_PONTOS, "invade");
    achou += contra_zona(mao, QTD(mao), contorno, ZONA_PONTOS, "invade");
    /* Leques, monte e vira nao se encostam. */
    for (int i = 0; i < QTD(mesa); i++)
        achou += cruzar(&mesa[i], 1, &mesa[i + 1], QTD(mesa) - i - 1, "encosta em");
    if (achou == 0) TraceLog(LOG_INFO, "CONFERENCIA: nenhuma area de tela se sobrepoe");
    return achou == 0;
}
