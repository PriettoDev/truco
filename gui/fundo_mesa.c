#include <math.h>
#include <stddef.h>   /* NULL */

#include "fundo_mesa.h"
#include "layout_mesa.h"
#include "recursos.h"
#include "tela.h"
#include "tema.h"
#include "rlgl.h"   /* triangulos com cor por vertice (degrade sem shader) */

#define SEGMENTOS 120              /* pontos do contorno da mesa */
#define BORDA_RAIO   1.06f         /* a madeira passa um pouco do feltro imaginario */
#define ESPESSURA    0.09f         /* altura da lateral do tampo */

/* O tampo e uma textura VISTA DE CIMA: o disco de raio BORDA_RAIO ocupa o
   quadrado inteiro (FUNDO_TAMPO_LADO px = 2 * BORDA_RAIO do mundo). Ela e
   projetada pela camera numa grade, como as cartas: assim o tampo gira de
   verdade quando a camera gira. A grade evita a dobra da textura que um
   quadrilatero so teria (a projecao nao e afim). */
#define GRADE_TAMPO 32

static Texture2D tampo;            /* a do arquivo ou a gerada em codigo */
static RenderTexture2D tampoGerado;
static int tampoPronto;
static int tampoInvertido;         /* textura de desenho: linhas de baixo para cima */

static Color misturar(Color a, Color b, float t) {
    return (Color){ (unsigned char)(a.r + (b.r - a.r) * t), (unsigned char)(a.g + (b.g - a.g) * t),
                    (unsigned char)(a.b + (b.b - a.b) * t), (unsigned char)(a.a + (b.a - a.a) * t) };
}

static void vertice(Vector2 p, Color c) {
    rlColor4ub(c.r, c.g, c.b, c.a);
    rlVertex2f(p.x, p.y);
}

/* Anel do mundo (raio r, altura y) projetado na tela. */
static void anel(float r, float y, float giro, Vector2 saida[SEGMENTOS + 1]) {
    for (int i = 0; i <= SEGMENTOS; i++) {
        float a = (float)i / SEGMENTOS * 2.0f * PI;
        saida[i] = layout_projetar((Vector3){ r * cosf(a), y, r * sinf(a) }, giro, NULL);
    }
}

/* Faixa entre dois aneis, com uma cor em cada: e assim que sai o degrade
   radial (luz no centro, beirada escura) sem shader. */
static void faixa(const Vector2 *dentro, Color corDentro, const Vector2 *fora, Color corFora) {
    rlBegin(RL_TRIANGLES);
    for (int i = 0; i < SEGMENTOS; i++) {
        vertice(dentro[i], corDentro); vertice(fora[i], corFora); vertice(fora[i + 1], corFora);
        vertice(dentro[i], corDentro); vertice(fora[i + 1], corFora); vertice(dentro[i + 1], corDentro);
    }
    rlEnd();
}

/* ------------------------------------------- tampo procedural (de cima) */

/* Ponto do tampo (x, z do mundo) -> pixel da textura vista de cima. O
   assento 0 fica embaixo da imagem e o 1 a direita (+X), como num mapa. */
static Vector2 no_tampo(float x, float z) {
    float escala = FUNDO_TAMPO_LADO / (2.0f * BORDA_RAIO);
    return (Vector2){ (x + BORDA_RAIO) * escala, (z + BORDA_RAIO) * escala };
}

static void anel_no_tampo(float r, Vector2 saida[SEGMENTOS + 1]) {
    for (int i = 0; i <= SEGMENTOS; i++) {
        float a = (float)i / SEGMENTOS * 2.0f * PI;
        saida[i] = no_tampo(r * cosf(a), r * sinf(a));
    }
}

/* Linha grossa entre dois pontos do tampo (DrawLineEx ja e em pixels da
   textura). As linhas na direcao do olhar encurtam na perspectiva: por isso
   saem mais grossas aqui do que sairiam desenhadas direto na tela. */
static void linha_no_tampo(float x0, float z0, float x1, float z1, float grossura, Color cor) {
    DrawLineEx(no_tampo(x0, z0), no_tampo(x1, z1), grossura, cor);
}

/* Emendas das tabuas, paralelas ao eixo X do mundo, e veios em onda dentro
   de cada tabua: giram junto com a camera e mostram a troca de jogador. */
static void tabuas_no_tampo(void) {
    for (float z = -0.75f; z <= 0.751f; z += 0.25f) {
        float meia = sqrtf(BORDA_RAIO * BORDA_RAIO * 0.98f - z * z);
        linha_no_tampo(-meia, z, meia, z, 3.0f, TEMA_MADEIRA_VEIO);
    }
    for (float z = -0.875f; z <= 0.876f; z += 0.25f) {
        float meia = sqrtf(fmaxf(BORDA_RAIO * BORDA_RAIO * 0.96f - z * z, 0.0f));
        for (int i = 0; i < 60; i++) {
            float xa = -meia + 2.0f * meia * i / 60.0f, xb = -meia + 2.0f * meia * (i + 1) / 60.0f;
            linha_no_tampo(xa, z + 0.012f * sinf(xa * 9.0f + z * 13.0f),
                           xb, z + 0.012f * sinf(xb * 9.0f + z * 13.0f), 2.0f, Fade(TEMA_MADEIRA_VEIO, 0.55f));
        }
    }
}

/* Centro com identidade: anel duplo marcado na madeira no limite da zona
   central, com quatro losangos incrustados nas direcoes dos assentos.
   Discreto e preso a mesa: gira com a camera. So existe na madeira
   provisoria: com assets/fundo/tampo_mesa.png nada disto e desenhado (a
   arte pode pintar um anel discreto de 869 px; assets/LEIAME.md). */
static void anel_central_no_tampo(void) {
    const float raios[2] = { ZONA_CENTRAL_RAIO, ZONA_CENTRAL_RAIO * 0.93f };
    for (int k = 0; k < 2; k++) {
        Vector2 p[SEGMENTOS + 1];
        anel_no_tampo(raios[k], p);
        for (int i = 0; i < SEGMENTOS; i++) {
            DrawLineEx(p[i], p[i + 1], k == 0 ? 4.0f : 2.0f, Fade(TEMA_MADEIRA_LATERAL, k == 0 ? 0.55f : 0.35f));
        }
    }
    for (int s = 0; s < 4; s++) {
        float r = ZONA_CENTRAL_RAIO * 0.965f, t = 0.022f;
        Vector3 c = layout_ponto_do_assento(s, (Vector2){ 0.0f, r });
        Vector3 dir = layout_ponto_do_assento(s, (Vector2){ 0.0f, 1.0f });   /* unitario para fora */
        Vector3 lado = layout_ponto_do_assento(s, (Vector2){ 1.0f, 0.0f });
        Vector2 p[4] = {
            no_tampo(c.x + dir.x * t * 1.6f, c.z + dir.z * t * 1.6f),
            no_tampo(c.x + lado.x * t, c.z + lado.z * t),
            no_tampo(c.x - dir.x * t * 1.6f, c.z - dir.z * t * 1.6f),
            no_tampo(c.x - lado.x * t, c.z - lado.z * t),
        };
        rlBegin(RL_TRIANGLES);
        vertice(p[0], TEMA_MADEIRA_FRISO); vertice(p[1], TEMA_MADEIRA_FRISO); vertice(p[2], TEMA_MADEIRA_FRISO);
        vertice(p[0], TEMA_MADEIRA_FRISO); vertice(p[2], TEMA_MADEIRA_FRISO); vertice(p[3], TEMA_MADEIRA_FRISO);
        rlEnd();
    }
}

/* Sem assets/fundo/tampo_mesa.png: desenha o tampo de madeira UMA vez numa
   textura do mesmo formato. Assim os dois caminhos sao o mesmo (projetar
   uma textura vista de cima) e o quadro nao gasta tempo com veios. */
static void gerar_tampo(void) {
    Vector2 centro[SEGMENTOS + 1], meio[SEGMENTOS + 1], borda[SEGMENTOS + 1], fora[SEGMENTOS + 1];
    Color corMeio = misturar(TEMA_MADEIRA_CENTRO, TEMA_MADEIRA_BORDA, 0.45f);

    tampoGerado = LoadRenderTexture(FUNDO_TAMPO_LADO, FUNDO_TAMPO_LADO);
    for (int i = 0; i <= SEGMENTOS; i++) centro[i] = no_tampo(0.0f, 0.0f);
    anel_no_tampo(BORDA_RAIO * 0.55f, meio);
    anel_no_tampo(BORDA_RAIO * 0.997f, borda);
    anel_no_tampo(BORDA_RAIO, fora);

    BeginTextureMode(tampoGerado);
    ClearBackground(BLANK);
    /* Na textura, a mistura padrao tambem multiplica o ALFA: um veio
       translucido abriria um furo no tampo. Separada, a cor mistura e o
       alfa so soma (o tampo continua opaco). */
    rlSetBlendFactorsSeparate(RL_SRC_ALPHA, RL_ONE_MINUS_SRC_ALPHA, RL_ONE, RL_ONE_MINUS_SRC_ALPHA,
                              RL_FUNC_ADD, RL_FUNC_ADD);
    BeginBlendMode(BLEND_CUSTOM_SEPARATE);
    rlDisableBackfaceCulling();
    faixa(centro, TEMA_MADEIRA_CENTRO, meio, corMeio);
    faixa(meio, corMeio, borda, TEMA_MADEIRA_BORDA);
    /* 0,3% do raio esmaecendo: a borda do disco nao fica serrilhada. */
    faixa(borda, TEMA_MADEIRA_BORDA, fora, Fade(TEMA_MADEIRA_BORDA, 0.0f));
    tabuas_no_tampo();
    anel_central_no_tampo();
    rlDrawRenderBatchActive();
    rlEnableBackfaceCulling();
    EndBlendMode();
    EndTextureMode();

    tampo = tampoGerado.texture;
    tampoInvertido = 1;
}

/* o ambiente de cada assento ja TRATADO (TEMA_AMBIENTE_*), feito uma vez
   em fundo_mesa_iniciar; sem o arquivo do assento, fica invalido */
static Texture2D ambienteTratado[4];

void fundo_mesa_iniciar(void) {
    for (int s = 0; s < 4; s++) {
        RecursoId id = (RecursoId)(REC_FUNDO_AMBIENTE + s);
        if (recurso_existe(id))
            ambienteTratado[s] = recurso_textura_tratada(id, TEMA_AMBIENTE_DESFOQUE, TEMA_AMBIENTE_SATURACAO, TEMA_AMBIENTE_ESCURECE);
    }
    if (recurso_existe(REC_FUNDO_TAMPO)) {
        /* Qualquer lado ate o limite de 4096 (recursos.c recusa acima):
           a grade usa coordenadas de 0 a 1, nao pixels. So precisa ser
           quadrada, senao o disco vira elipse. */
        tampo = recurso_textura(REC_FUNDO_TAMPO);
        tampoInvertido = 0;
        if (tampo.width != tampo.height)
            TraceLog(LOG_WARNING, "RECURSO: assets/%s tem %dx%d px; o tampo precisa ser quadrado",
                     recurso_nome(REC_FUNDO_TAMPO), tampo.width, tampo.height);
    } else {
        gerar_tampo();
    }
    /* Do lado de longe a textura encolhe muito na vertical: sem mipmaps os
       veios cintilariam quando a camera gira. */
    GenTextureMipmaps(&tampo);
    SetTextureFilter(tampo, TEXTURE_FILTER_TRILINEAR);
    tampoPronto = 1;
}

void fundo_mesa_encerrar(void) {
    for (int s = 0; s < 4; s++) {
        if (IsTextureValid(ambienteTratado[s])) UnloadTexture(ambienteTratado[s]);
        ambienteTratado[s] = (Texture2D){ 0 };
    }
    /* A do arquivo e de recursos.c; so a gerada e daqui. */
    if (tampoPronto && tampoInvertido) UnloadRenderTexture(tampoGerado);
    tampoPronto = 0;
}

/* ------------------------------------------------------- quadro a quadro */

/* Cantos escuros e chao com luz quente: elipses na tela (nao no mundo),
   centradas no meio da mesa. Ficam paradas no giro: em volta do centro a
   cena e simetrica, so o tampo e o que esta nele giram. */
static int ambienteDe = -1, ambientePara = -1;   /* -1: pelo giro */
static float ambienteMistura;

void fundo_mesa_definir_ambiente(int de, int para, float mistura) {
    ambienteDe = de;
    ambientePara = para;
    ambienteMistura = mistura < 0.0f ? 0.0f : (mistura > 1.0f ? 1.0f : mistura);
}

/* A imagem do assento: a dele, se existir; senao ambiente.png. */
static RecursoId ambiente_do_assento(int s) {
    RecursoId id = (RecursoId)(REC_FUNDO_AMBIENTE + ((s % 4) + 4) % 4);
    return recurso_existe(id) ? id : REC_FUNDO_AMBIENTE;
}

static void desenhar_ambiente_tratado(RecursoId id, float alfa) {
    Texture2D t = ambienteTratado[id - REC_FUNDO_AMBIENTE];
    const Rectangle tela = { 0, 0, TELA_LARGURA, TELA_ALTURA };
    if (IsTextureValid(t))
        DrawTexturePro(t, (Rectangle){ 0, 0, (float)t.width, (float)t.height }, tela, (Vector2){ 0, 0 }, 0.0f, Fade(WHITE, alfa));
    else
        recurso_desenhar(id, tela, 0, Fade(WHITE, alfa));
}

static void desenhar_ambiente(Vector2 centro, float giro) {
    Vector2 pts[3][SEGMENTOS + 1];
    const float raios[3] = { 0.0f, 620.0f, 1300.0f };
    const Color cores[3] = { TEMA_FUNDO_LUZ, misturar(TEMA_FUNDO_LUZ, TEMA_FUNDO_ESCURO, 0.55f), TEMA_FUNDO_ESCURO };

    if (recurso_existe(REC_FUNDO_AMBIENTE)) {
        RecursoId de, para;
        if (ambienteDe < 0) {
            /* sem quem diga (gabarito, capturas): o assento mais perto */
            de = para = ambiente_do_assento((int)lroundf(giro / 90.0f));
        } else {
            de = ambiente_do_assento(ambienteDe);
            para = ambiente_do_assento(ambientePara);
        }
        /* A nova entra por cima da antiga (nunca as duas meio apagadas
           sobre o preto); sem as imagens extras, de == para e o desenho e
           um so, igual ao de sempre. */
        desenhar_ambiente_tratado(de, 1.0f);
        if (para != de && ambienteMistura > 0.0f)
            desenhar_ambiente_tratado(para, ambienteMistura);
        return;
    }
    DrawRectangle(0, 0, TELA_LARGURA, TELA_ALTURA, TEMA_FUNDO_ESCURO);
    for (int k = 0; k < 3; k++) {
        for (int i = 0; i <= SEGMENTOS; i++) {
            float a = (float)i / SEGMENTOS * 2.0f * PI;
            /* achatada como a mesa, para a luz parecer cair sobre ela */
            pts[k][i] = (Vector2){ centro.x + raios[k] * cosf(a), centro.y + raios[k] * 0.62f * sinf(a) };
        }
    }
    faixa(pts[0], cores[0], pts[1], cores[1]);
    faixa(pts[1], cores[1], pts[2], cores[2]);
}

/* A textura do tampo projetada pela camera, celula por celula. As celulas
   inteiras fora do disco sao puladas (la a textura e transparente). */
static void desenhar_tampo(float giro) {
    const float lado = 2.0f * BORDA_RAIO / GRADE_TAMPO;
    rlSetTexture(tampo.id);
    rlBegin(RL_QUADS);
    rlColor4ub(255, 255, 255, 255);
    for (int i = 0; i < GRADE_TAMPO; i++) {
        for (int k = 0; k < GRADE_TAMPO; k++) {
            float x0 = -BORDA_RAIO + i * lado, z0 = -BORDA_RAIO + k * lado;
            /* ponto da celula mais perto do centro */
            float px = fmaxf(x0, fminf(0.0f, x0 + lado)), pz = fmaxf(z0, fminf(0.0f, z0 + lado));
            const float cx[4] = { x0, x0, x0 + lado, x0 + lado }, cz[4] = { z0, z0 + lado, z0 + lado, z0 };
            if (px * px + pz * pz > BORDA_RAIO * BORDA_RAIO) continue;
            for (int c = 0; c < 4; c++) {
                Vector2 t = no_tampo(cx[c], cz[c]);
                Vector2 p = layout_projetar((Vector3){ cx[c], 0.0f, cz[c] }, giro, NULL);
                float u = t.x / FUNDO_TAMPO_LADO, v = t.y / FUNDO_TAMPO_LADO;
                rlTexCoord2f(u, tampoInvertido ? 1.0f - v : v);
                rlVertex2f(p.x, p.y);
            }
        }
    }
    rlEnd();
    rlSetTexture(0);
}

void fundo_mesa_desenhar(float giro) {
    static Vector2 topo[SEGMENTOS + 1], base[SEGMENTOS + 1], sombra[SEGMENTOS + 1];
    Vector2 centro = layout_projetar((Vector3){ 0, 0, 0 }, giro, NULL);
    Vector2 ponto[SEGMENTOS + 1];

    for (int i = 0; i <= SEGMENTOS; i++) ponto[i] = centro;

    /* Os triangulos sao montados em qualquer sentido (a projecao inverte
       metade deles): sem descarte, todos aparecem. */
    rlDisableBackfaceCulling();
    desenhar_ambiente(centro, giro);

    /* Sombra no chao, embaixo e um pouco maior que a mesa. */
    anel(BORDA_RAIO * 1.12f, -0.55f, giro, sombra);
    faixa(ponto, Fade(BLACK, 0.55f), sombra, Fade(BLACK, 0.0f));

    /* Sombra da mesa sobre o ambiente (TEMA_SOMBRA_MESA_*): parte da borda
       projetada do tampo e vai para fora na tela, perpendicular a ela,
       apagando em curva (tres aneis: forte, um terco, zero) para nao ter
       borda visivel. O tampo, desenhado depois, cobre o lado de dentro. */
    if (TEMA_SOMBRA_MESA_FORCA > 0.0f) {
        static Vector2 borda[SEGMENTOS + 1], meio[SEGMENTOS + 1], fim[SEGMENTOS + 1];
        anel(BORDA_RAIO, 0.0f, giro, borda);
        for (int i = 0; i <= SEGMENTOS; i++) {
            /* a tangente pelos vizinhos (o anel fecha: 0 e SEGMENTOS sao o
               mesmo ponto); a normal aponta para longe do centro da mesa */
            Vector2 a = borda[i == 0 ? SEGMENTOS - 1 : i - 1], b = borda[i == SEGMENTOS ? 1 : i + 1];
            Vector2 n = { -(b.y - a.y), b.x - a.x };
            float len = sqrtf(n.x * n.x + n.y * n.y);
            if (len > 0.0f) { n.x /= len; n.y /= len; }
            if (n.x * (borda[i].x - centro.x) + n.y * (borda[i].y - centro.y) < 0.0f) { n.x = -n.x; n.y = -n.y; }
            meio[i] = (Vector2){ borda[i].x + n.x * TEMA_SOMBRA_MESA_LARGURA * 0.45f, borda[i].y + n.y * TEMA_SOMBRA_MESA_LARGURA * 0.45f };
            fim[i] = (Vector2){ borda[i].x + n.x * TEMA_SOMBRA_MESA_LARGURA, borda[i].y + n.y * TEMA_SOMBRA_MESA_LARGURA };
        }
        faixa(borda, Fade(BLACK, TEMA_SOMBRA_MESA_FORCA), meio, Fade(BLACK, TEMA_SOMBRA_MESA_FORCA * 0.33f));
        faixa(meio, Fade(BLACK, TEMA_SOMBRA_MESA_FORCA * 0.33f), fim, Fade(BLACK, 0.0f));
    }

    /* Lateral do tampo: faixa entre a borda de cima e a de baixo. O tampo
       vem depois e cobre a metade de tras. Lateral e sombra sao simetricas
       em volta do centro: podem ficar em codigo, a camera girar nao muda. */
    anel(BORDA_RAIO, 0.0f, giro, topo);
    anel(BORDA_RAIO, -ESPESSURA, giro, base);
    faixa(topo, TEMA_MADEIRA_LATERAL, base, misturar(TEMA_MADEIRA_LATERAL, BLACK, 0.4f));

    if (tampoPronto) desenhar_tampo(giro);
    /* A rlgl junta tudo num lote e so desenha depois: sem esvaziar o lote
       aqui, o descarte religado valeria para estes triangulos tambem. */
    rlDrawRenderBatchActive();
    rlEnableBackfaceCulling();

    /* Friso de luz na quina do tampo. */
    for (int i = 0; i < SEGMENTOS; i++) DrawLineEx(topo[i], topo[i + 1], 3.0f, TEMA_MADEIRA_FRISO);
}
