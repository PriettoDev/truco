#include <math.h>
#include <stdio.h>
#include <string.h>

#include "recursos.h"
#include "retrato_assento.h"   /* o retrato e da cadeira */
#include "tema.h"

#define LADO_MAXIMO_TEXTURA 4096   /* limite combinado; acima disso algumas
                                      placas de video antigas recusam a textura */
#define TAMANHO_CAMINHO     512

/* Caminhos relativos a assets/, na mesma ordem do enum RecursoId. Os nomes
   em si moram em tema.h, junto com o tamanho de cada imagem. */
static const char *nomes[REC_TOTAL] = {
    TEMA_IMG_TAMPO,
    TEMA_IMG_AMBIENTE,
    TEMA_IMG_AMBIENTE_1, TEMA_IMG_AMBIENTE_2, TEMA_IMG_AMBIENTE_3,
    TEMA_IMG_RETRATO_1, TEMA_IMG_RETRATO_2, TEMA_IMG_RETRATO_3, TEMA_IMG_RETRATO_4,
    TEMA_IMG_LOGO,
    TEMA_IMG_VERSO,
    TEMA_IMG_GRITO_TRUCO, TEMA_IMG_GRITO_SEIS, TEMA_IMG_GRITO_DOZE, TEMA_IMG_GRITO_FUNDO,
    TEMA_IMG_QUADRO,
    TEMA_IMG_MOLDURA_FINA,
    TEMA_IMG_TIME_AZUL, TEMA_IMG_TIME_VERMELHO,
    TEMA_IMG_MENU_FUNDO, TEMA_IMG_PATO,
    TEMA_IMG_ABERTURA_FUNDO, TEMA_IMG_ABERTURA_FRENTE, TEMA_IMG_ABERTURA_VS,
    TEMA_IMG_AVATAR_1, TEMA_IMG_AVATAR_2, TEMA_IMG_AVATAR_3, TEMA_IMG_AVATAR_4,
    TEMA_IMG_OBJ_COPO, TEMA_IMG_OBJ_PETISQUEIRA, TEMA_IMG_OBJ_GARRAFA, TEMA_IMG_OBJ_LIMAO,
};

static const char *nomesFontes[FONTE_TOTAL] = {
    TEMA_FONTE_TITULO,
    TEMA_FONTE_TEXTO,
    TEMA_FONTE_NAIPES,
};

/* Tamanho em que cada fonte e gerada. Grande de proposito: reduzir uma letra
   grande fica nitido, ampliar uma pequena fica borrado. */
static const int tamanhosFontes[FONTE_TOTAL] = { 128, 96, 128 };

static Texture2D texturas[REC_TOTAL];
static int carregada[REC_TOTAL];
static Font fontes[FONTE_TOTAL];
/* So para as imagens com sombra (o logo): a sombra macia tirada do alfa e
   a caixa da parte opaca (em pixels da imagem), feitas no carregamento. */
static Texture2D sombras[REC_TOTAL];
static int temSombra[REC_TOTAL];
static Rectangle formas[REC_TOTAL];

static int fonteCarregada[FONTE_TOTAL];

/* O executavel fica em output/ e os recursos em assets/, irmaos na raiz do
   repositorio. Montar o caminho a partir do executavel (e nao da pasta
   atual) faz o jogo achar os recursos mesmo aberto com duplo clique. */
static void montar_caminho(char *destino, const char *relativo) {
    snprintf(destino, TAMANHO_CAMINHO, "%s../assets/%s", GetApplicationDirectory(), relativo);
}

/* A sombra macia de uma imagem recortada, na FORMA dela e sem shader: o
   alfa reduzido a 1/RECURSO_SOMBRA_REDUCAO, com margem para espalhar,
   pintado de preto e borrado uma vez (ImageBlurGaussian). Ampliada no
   desenho, a reducao vira mais maciez de graca. Feita aqui, com a imagem
   ainda na memoria: nada de ler a textura de volta da placa no meio de um
   desenho. */
static void gerar_sombra(RecursoId id, Image imagem) {
    const int r = RECURSO_SOMBRA_REDUCAO, m = RECURSO_SOMBRA_MARGEM;
    Image s = ImageCopy(imagem);
    Color *px;
    ImageFormat(&s, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
    ImageResize(&s, imagem.width / r, imagem.height / r);
    ImageResizeCanvas(&s, s.width + 2 * m, s.height + 2 * m, m, m, BLANK);
    px = (Color *)s.data;
    for (int i = 0; i < s.width * s.height; i++) px[i] = (Color){ 0, 0, 0, px[i].a };
    ImageBlurGaussian(&s, RECURSO_SOMBRA_BORRAO);
    sombras[id] = LoadTextureFromImage(s);
    SetTextureFilter(sombras[id], TEXTURE_FILTER_BILINEAR);
    temSombra[id] = IsTextureValid(sombras[id]);
    UnloadImage(s);
}

static void carregar_textura(RecursoId id) {
    char caminho[TAMANHO_CAMINHO];
    Image imagem;

    montar_caminho(caminho, nomes[id]);
    if (!FileExists(caminho)) {
        /* a imagem de um assento e um extra: sem ela vale ambiente.png, e
           nao e falta de nada */
        if (id >= REC_FUNDO_AMBIENTE_1 && id <= REC_FUNDO_AMBIENTE_3)
            TraceLog(LOG_INFO, "RECURSO: sem assets/%s (o assento usa %s)", nomes[id], TEMA_IMG_AMBIENTE);
        else
            TraceLog(LOG_WARNING, "RECURSO: falta assets/%s (usando marcador provisorio)", nomes[id]);
        return;
    }
    imagem = LoadImage(caminho);
    if (imagem.data == NULL) {
        TraceLog(LOG_WARNING, "RECURSO: assets/%s nao abriu (arquivo corrompido?)", nomes[id]);
        return;
    }
    if (imagem.width > LADO_MAXIMO_TEXTURA || imagem.height > LADO_MAXIMO_TEXTURA) {
        /* Recusa em vez de reduzir sozinho: o aviso faz a arte ser corrigida
           na origem, e o jogo nao gasta tempo redimensionando na abertura. */
        TraceLog(LOG_WARNING, "RECURSO: assets/%s tem %dx%d px; o maximo e %d de lado",
                 nomes[id], imagem.width, imagem.height, LADO_MAXIMO_TEXTURA);
        UnloadImage(imagem);
        return;
    }
    texturas[id] = LoadTextureFromImage(imagem);
    if (id == REC_UI_LOGO) {
        formas[id] = GetImageAlphaBorder(imagem, 0.5f);
        gerar_sombra(id, imagem);
    }
    UnloadImage(imagem);
    if (!IsTextureValid(texturas[id])) {
        TraceLog(LOG_WARNING, "RECURSO: assets/%s nao foi para a placa de video", nomes[id]);
        return;
    }
    if ((id >= REC_RETRATO_1 && id <= REC_RETRATO_4) || id == REC_UI_VERSO_CARTA ||
        (id >= REC_OBJ_COPO && id <= REC_OBJ_LIMAO) || id == REC_UI_TIME_AZUL || id == REC_UI_TIME_VERMELHO ||
        (id >= REC_GRITO_TRUCO && id <= REC_GRITO_DOZE) || id == REC_ABERTURA_VS) {
        /* os retratos (512 px) aparecem bem pequenos (crachas, fichas de
           ~40 px), e o verso (400 x 600) grande na mao e pequeno nos leques
           de longe, os objetos da mesa (1024 px de altura, ~150 na tela) e as
           artes dos times (941 px de altura, 134 no placar): com mipmaps e
           filtro trilinear (bilinear entre os niveis) ficam nitidos em vez
           de granulados */
        GenTextureMipmaps(&texturas[id]);
        SetTextureFilter(texturas[id], TEXTURE_FILTER_TRILINEAR);
        /* a base do circulo encosta na borda de baixo do arquivo: sem
           repetir, a amostragem nao puxa a linha de cima (transparente) */
        SetTextureWrap(texturas[id], TEXTURE_WRAP_CLAMP);
    } else {
        SetTextureFilter(texturas[id], TEXTURE_FILTER_BILINEAR);
    }
    carregada[id] = 1;
}

/* Monta a lista de caracteres que cada fonte precisa gerar. A raylib so
   desenha os caracteres pedidos aqui; o resto vira "?". */
static int montar_codepoints(FonteId id, int *codepoints) {
    int n = 0;
    for (int c = 32; c <= 126; c++) codepoints[n++] = c;        /* ASCII visivel */
    if (id == FONTE_NAIPES) {
        codepoints[n++] = 0x2660;   /* espadas */
        codepoints[n++] = 0x2663;   /* paus    */
        codepoints[n++] = 0x2665;   /* copas   */
        codepoints[n++] = 0x2666;   /* ouros   */
        /* Seta do HUD durante um pedido de truco ("VALE 1 -> 3?"): as fontes
           de titulo e de texto nao tem (conferir_fontes.py), a de naipes tem. */
        codepoints[n++] = 0x2192;
    } else {
        /* Latin-1 (a0 a ff): acentos do portugues, como em MAO com til. */
        for (int c = 0xA0; c <= 0xFF; c++) codepoints[n++] = c;
        /* Pontuacao tipografica das falas e mensagens. */
        codepoints[n++] = 0x2014;   /* travessao   */
        codepoints[n++] = 0x2026;   /* reticencias */
        codepoints[n++] = 0x201C;   /* aspas curvas de abertura   */
        codepoints[n++] = 0x201D;   /* aspas curvas de fechamento */
    }
    return n;
}

/* Maior lista possivel: ASCII (95) + Latin-1 (96) + pontuacao (4). A de
   naipes (95 + 4 naipes + seta) e menor. */
#define MAX_CODEPOINTS (95 + 96 + 4)

static void carregar_fonte(FonteId id) {
    char caminho[TAMANHO_CAMINHO];
    int codepoints[MAX_CODEPOINTS];
    int quantidade;

    fontes[id] = GetFontDefault();   /* garante uma fonte valida em qualquer caso */
    montar_caminho(caminho, nomesFontes[id]);
    if (!FileExists(caminho)) {
        TraceLog(LOG_WARNING, "RECURSO: falta assets/%s (usando a fonte padrao)", nomesFontes[id]);
        return;
    }
    quantidade = montar_codepoints(id, codepoints);
    fontes[id] = LoadFontEx(caminho, tamanhosFontes[id], codepoints, quantidade);
    /* Se a leitura falhar a raylib devolve a fonte padrao sem dar erro:
       comparar a textura e o jeito de saber. */
    if (fontes[id].texture.id == GetFontDefault().texture.id) {
        TraceLog(LOG_WARNING, "RECURSO: assets/%s nao abriu (usando a fonte padrao)", nomesFontes[id]);
        return;
    }
    SetTextureFilter(fontes[id].texture, TEXTURE_FILTER_BILINEAR);
    fonteCarregada[id] = 1;
}

void recursos_carregar(void) {
    int faltando = 0;

    for (int i = 0; i < REC_TOTAL; i++) {
        carregar_textura((RecursoId)i);
        if (!carregada[i]) faltando++;
    }
    for (int i = 0; i < FONTE_TOTAL; i++) {
        carregar_fonte((FonteId)i);
        if (!fonteCarregada[i]) faltando++;
    }
    TraceLog(LOG_INFO, "RECURSO: %d de %d arquivos carregados",
             REC_TOTAL + FONTE_TOTAL - faltando, REC_TOTAL + FONTE_TOTAL);
}

void recursos_descarregar(void) {
    for (int i = 0; i < REC_TOTAL; i++) {
        if (carregada[i]) UnloadTexture(texturas[i]);
        if (temSombra[i]) UnloadTexture(sombras[i]);
        carregada[i] = 0;
        temSombra[i] = 0;
    }
    for (int i = 0; i < FONTE_TOTAL; i++) {
        /* A fonte padrao pertence a raylib: descarregar ela quebraria o texto. */
        if (fonteCarregada[i]) UnloadFont(fontes[i]);
        fonteCarregada[i] = 0;
    }
}

RecursoId recurso_retrato(int assento) {
    /* so a cadeira escolhe o retrato (retrato_assento.h, conferido no teste) */
    return (RecursoId)(REC_RETRATO_1 + retrato_do_assento(assento) - 1);
}

int recurso_existe(RecursoId id) {
    return (int)id >= 0 && (int)id < REC_TOTAL && carregada[id];
}

const char *recurso_nome(RecursoId id) {
    if ((int)id < 0 || (int)id >= REC_TOTAL) return "?";
    return nomes[id];
}

Vector2 recurso_tamanho(RecursoId id) {
    Vector2 tamanho = { 0.0f, 0.0f };
    if (recurso_existe(id)) {
        tamanho.x = (float)texturas[id].width;
        tamanho.y = (float)texturas[id].height;
    }
    return tamanho;
}

Texture2D recurso_textura(RecursoId id) {
    Texture2D vazia = { 0 };
    return recurso_existe(id) ? texturas[id] : vazia;
}

/* Cor fixa por nome (hash djb2): o mesmo arquivo sempre tem a mesma cor, o
   que ajuda a reconhecer cada marcador de relance entre uma execucao e outra. */
static Color cor_do_nome(const char *nome) {
    unsigned long hash = 5381;
    while (*nome) hash = hash * 33 + (unsigned char)*nome++;
    return ColorFromHSV((float)(hash % 360), 0.45f, 0.70f);
}

static void desenhar_marcador(RecursoId id, Rectangle destino, Color tinta) {
    const char *nome = recurso_nome(id);
    Font fonte = recurso_fonte(FONTE_TEXTO);
    Color cor = cor_do_nome(nome);
    float tamanho = 36.0f;
    Vector2 medida;

    /* A tinta tambem vale para o marcador: quando a cena escurecer ou fizer
       fade, o provisorio se comporta como a imagem real. */
    cor = ColorTint(cor, tinta);
    cor.a = (unsigned char)(220 * tinta.a / 255);
    DrawRectangleRec(destino, cor);
    DrawRectangleLinesEx(destino, 3.0f, Fade(BLACK, 0.6f * tinta.a / 255.0f));

    /* Diminui o texto ate caber na largura (com folga para a borda). */
    medida = MeasureTextEx(fonte, nome, tamanho, 1.0f);
    while (medida.x > destino.width - 16.0f && tamanho > 10.0f) {
        tamanho -= 2.0f;
        medida = MeasureTextEx(fonte, nome, tamanho, 1.0f);
    }
    DrawTextEx(fonte, nome,
               (Vector2){ destino.x + (destino.width - medida.x) * 0.5f,
                          destino.y + (destino.height - medida.y) * 0.5f },
               tamanho, 1.0f, Fade(BLACK, tinta.a / 255.0f));
}

void recurso_desenhar(RecursoId id, Rectangle destino, int espelhado, Color tinta) {
    Rectangle origem;

    if (!recurso_existe(id)) {
        desenhar_marcador(id, destino, tinta);
        return;
    }
    /* Largura negativa na origem espelha a imagem sem precisar de outro arquivo. */
    origem = (Rectangle){ 0.0f, 0.0f, (float)texturas[id].width, (float)texturas[id].height };
    if (espelhado) origem.width = -origem.width;
    DrawTexturePro(texturas[id], origem, destino, (Vector2){ 0.0f, 0.0f }, 0.0f, tinta);
}

void recurso_desenhar_girado(RecursoId id, Vector2 centro, Vector2 tamanho,
                             float graus, Color tinta) {
    /* Na raylib a rotacao e em torno de "origin", medido a partir do canto do
       destino; com origin = metade do tamanho e destino no centro, gira em
       torno do centro. */
    Rectangle destino = { centro.x, centro.y, tamanho.x, tamanho.y };
    Vector2 meio = { tamanho.x * 0.5f, tamanho.y * 0.5f };

    if (!recurso_existe(id)) {
        Font fonte = recurso_fonte(FONTE_TEXTO);
        Color cor = ColorTint(cor_do_nome(recurso_nome(id)), tinta);
        float letra = 14.0f;
        Vector2 medida = MeasureTextEx(fonte, recurso_nome(id), letra, 1.0f);
        cor.a = (unsigned char)(220 * tinta.a / 255);
        DrawRectanglePro(destino, meio, graus, cor);
        /* Texto pequeno e girado junto: so para identificar, o marcador e
           do tamanho de uma carta. */
        DrawTextPro(fonte, recurso_nome(id), centro,
                    (Vector2){ medida.x * 0.5f, medida.y * 0.5f }, graus + 90.0f,
                    letra, 1.0f, Fade(BLACK, tinta.a / 255.0f));
        return;
    }
    DrawTexturePro(texturas[id],
                   (Rectangle){ 0.0f, 0.0f, (float)texturas[id].width, (float)texturas[id].height },
                   destino, meio, graus, tinta);
}

void recurso_desenhar_sombra(RecursoId id, Rectangle destino, float deslocamento, float opacidade) {
    const float r = RECURSO_SOMBRA_REDUCAO, m = RECURSO_SOMBRA_MARGEM;
    Vector2 tam = recurso_tamanho(id);
    float ex, ey;
    if (!temSombra[id] || opacidade <= 0.0f || tam.x <= 0.0f) return;
    /* a margem da sombra, convertida para a escala em que a imagem aparece */
    ex = m * r * destino.width / tam.x;
    ey = m * r * destino.height / tam.y;
    DrawTexturePro(sombras[id], (Rectangle){ 0, 0, (float)sombras[id].width, (float)sombras[id].height },
                   (Rectangle){ destino.x - ex, destino.y - ey + deslocamento, destino.width + 2 * ex, destino.height + 2 * ey },
                   (Vector2){ 0, 0 }, 0.0f, Fade(WHITE, opacidade));
}

Image recurso_imagem(RecursoId id) {
    char caminho[TAMANHO_CAMINHO];
    montar_caminho(caminho, nomes[id]);
    if (!FileExists(caminho)) return (Image){ 0 };
    return LoadImage(caminho);
}

Rectangle recurso_forma(RecursoId id) {
    return formas[id];
}

Font recurso_fonte(FonteId id) {
    if ((int)id < 0 || (int)id >= FONTE_TOTAL) return GetFontDefault();
    /* Antes do recursos_carregar o vetor ainda esta zerado: cai na padrao. */
    if (!fonteCarregada[id]) return GetFontDefault();
    return fontes[id];
}

int recurso_fonte_existe(FonteId id) {
    return (int)id >= 0 && (int)id < FONTE_TOTAL && fonteCarregada[id];
}

/* O tratamento dos fundos pintados (menu e ambiente da mesa): uma vez so,
   no carregamento; nada por quadro. */
Texture2D recurso_textura_tratada(RecursoId id, float desfoque, float saturacao, float escurece) {
    Image img = recurso_imagem(id);
    Texture2D tex = { 0 };
    Color *px;
    const float brilho = 1.0f - escurece;
    if (img.data == NULL) return tex;
    ImageFormat(&img, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
    /* o desfoque da raylib (caixas em passos, aproxima a gaussiana) so
       aceita raio inteiro: com meio pixel (1.5), a imagem e ampliada 2x,
       desfocada com o dobro do raio (3) e reduzida de volta, o que da
       metade do raio na tela. */
    if (desfoque > 0.0f) {
        if (fabsf(desfoque - roundf(desfoque)) < 0.01f) {
            ImageBlurGaussian(&img, (int)roundf(desfoque));
        } else {
            int w = img.width, h = img.height;
            ImageResize(&img, 2 * w, 2 * h);
            ImageBlurGaussian(&img, (int)roundf(2.0f * desfoque));
            ImageResize(&img, w, h);
        }
    }
    px = (Color *)img.data;
    for (int i = 0; i < img.width * img.height; i++) {
        /* a saturacao puxa cada canal para o cinza de mesma luminancia */
        float r = px[i].r, g = px[i].g, b = px[i].b, cinza = 0.299f * r + 0.587f * g + 0.114f * b;
        r = (cinza + (r - cinza) * saturacao) * brilho;
        g = (cinza + (g - cinza) * saturacao) * brilho;
        b = (cinza + (b - cinza) * saturacao) * brilho;
        px[i].r = (unsigned char)fminf(255.0f, fmaxf(0.0f, r + 0.5f));
        px[i].g = (unsigned char)fminf(255.0f, fmaxf(0.0f, g + 0.5f));
        px[i].b = (unsigned char)fminf(255.0f, fmaxf(0.0f, b + 0.5f));
    }
    tex = LoadTextureFromImage(img);
    UnloadImage(img);
    SetTextureFilter(tex, TEXTURE_FILTER_BILINEAR);
    return tex;
}
