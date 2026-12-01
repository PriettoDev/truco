#include <math.h>    /* expf: a musica volta suave */
#include <stdio.h>
#include <stdlib.h>   /* rand: o tom do pouso */
#include "raylib.h"
#include "som.h"
#include "tema.h"

/* Os arquivos de cada som (sem extensao): mais de um = variacoes, tocadas
   em rodizio. */
#define SOM_VARIACOES 3
static const char *const ARQUIVOS[SOM_TOTAL][SOM_VARIACOES] = {
    { "clique" },
    { "carta_desliza_1", "carta_desliza_2", "carta_desliza_3" },
    { "carta_pousa_1", "carta_pousa_2" },
    { "carta_sobe" },
    { "carta_mouse" },
    { "carta_pousa_1", "carta_pousa_2" },   /* a vira: o mesmo pouso, mais baixo */
    { "recolher" },
    { "embaralhar" },
    { "ponto" },
    { "truco" }, { "seis" }, { "doze" },
    { "vitoria" },
};
/* VOZES: cada variacao tem copias (LoadSoundAlias), para dois sons iguais
   seguidos nao se cortarem (a distribuicao solta uma carta a cada 0,22 s e
   o deslize tem 0,27). */
#define SOM_VOZES 2
#define SOM_MAX (SOM_VARIACOES * SOM_VOZES)

static Sound sons[SOM_TOTAL][SOM_MAX];
static int quantos[SOM_TOTAL], proximo[SOM_TOTAL];
static Music musica, mural;
static int temMusica, temMural;
static float tempoMusica, abaixa = 1.0f;
/* A MUSICA DO FIM DE PARTIDA (o arquivo mural.ogg): o volume dela (0 a 1,
   sobe em MURAL_ENTRADA s e desce em MURAL_SAIDA s) e se esta subindo
   (tela de fim aberta) ou descendo. A de fundo segue
   o mesmo numero, ao contrario: o cruzamento e um so, sem buraco. */
static float muralNivel;
static int muralSubindo;
static int iniciado, mudo;

const char *som_nome(SomId id) {
    return (id >= 0 && id < SOM_TOTAL) ? ARQUIVOS[id][0] : "";
}

/* O volume de cada grupo (TEMA_SOM_*): cartas e clique baixos, gritos um
   pouco acima, a vitoria no meio. */
static float volume_do_som(int id) {
    if (id == SOM_VITORIA) return TEMA_SOM_VITORIA;
    if (id == SOM_PONTO) return TEMA_SOM_PONTO;
    if (id == SOM_CARTA_MOUSE) return TEMA_SOM_MOUSE;
    if (id == SOM_VIRA_POUSA) return TEMA_SOM_VIRA;
    if (id >= SOM_TRUCO && id <= SOM_DOZE) return TEMA_SOM_GRITOS;
    return TEMA_SOM_CARTAS;
}

static int achar(const char *nome, char *caminho, int tamanho) {
    /* como as imagens: relativo ao executavel (output/ e assets/ sao irmaos) */
    const char *ext[2] = { "ogg", "wav" };
    for (int e = 0; e < 2; e++) {
        snprintf(caminho, tamanho, "%s../assets/sons/%s.%s", GetApplicationDirectory(), nome, ext[e]);
        if (FileExists(caminho)) return 1;
    }
    return 0;
}

void som_iniciar(void) {
    char caminho[512];
    int achou = 0, esperado = 0;
    InitAudioDevice();
    iniciado = IsAudioDeviceReady();
    if (!iniciado) {
        TraceLog(LOG_WARNING, "SOM: sem placa de som; o jogo segue em silencio");
        return;
    }
    SetMasterVolume(TEMA_SOM_GERAL);
    for (int i = 0; i < SOM_TOTAL; i++) {
        for (int v = 0; v < SOM_VARIACOES && ARQUIVOS[i][v]; v++) {
            Sound base;
            esperado++;
            if (!achar(ARQUIVOS[i][v], caminho, sizeof caminho)) continue;
            base = LoadSound(caminho);
            if (!IsSoundValid(base)) continue;
            achou++;
            SetSoundVolume(base, volume_do_som(i));
            sons[i][quantos[i]++] = base;
        }
        /* as vozes extras, intercaladas: variacao 1, 2, 3, 1, 2, 3 (o pouso
           alterna as duas) */
        {
            int n = quantos[i];
            for (int voz = 1; voz < SOM_VOZES; voz++)
                for (int k = 0; k < n; k++) {
                    sons[i][quantos[i]] = LoadSoundAlias(sons[i][k]);
                    SetSoundVolume(sons[i][quantos[i]], volume_do_som(i));
                    quantos[i]++;
                }
        }
    }
    esperado++;
    if (achar("musica", caminho, sizeof caminho)) {
        musica = LoadMusicStream(caminho);
        temMusica = IsMusicValid(musica);
        if (temMusica) {
            musica.looping = true;
            SetMusicVolume(musica, 0.0f);   /* entra com fade (som_atualizar) */
            PlayMusicStream(musica);
            achou++;
        }
    }
    esperado++;
    if (achar("mural", caminho, sizeof caminho)) {
        mural = LoadMusicStream(caminho);
        temMural = IsMusicValid(mural);
        if (temMural) {
            mural.looping = false;   /* 15 s, uma vez; a proxima tela de fim toca de novo */
            achou++;
        }
    }
    TraceLog(LOG_INFO, "SOM: %d de %d arquivos carregados (os outros ficam em silencio)", achou, esperado);
}

void som_encerrar(void) {
    for (int i = 0; i < SOM_TOTAL; i++) {
        int n = quantos[i] / SOM_VOZES;   /* as primeiras n sao os sons, o resto alias */
        for (int k = quantos[i] - 1; k >= 0; k--) {
            if (k >= n) UnloadSoundAlias(sons[i][k]);
            else UnloadSound(sons[i][k]);
        }
        quantos[i] = 0;
    }
    if (temMusica) UnloadMusicStream(musica);
    if (temMural) UnloadMusicStream(mural);
    temMusica = temMural = 0;
    if (iniciado) CloseAudioDevice();
    iniciado = 0;
}

void som_tocar(SomId id) {
    Sound s;
    if (!iniciado || mudo || id < 0 || id >= SOM_TOTAL || quantos[id] == 0) return;
    s = sons[id][proximo[id]];
    proximo[id] = (proximo[id] + 1) % quantos[id];
    if (id == SOM_CARTA_POUSA || id == SOM_VIRA_POUSA)   /* cada pouso um pouco diferente: tom +-4% */
        SetSoundPitch(s, 1.0f + TEMA_SOM_POUSO_TOM * (2.0f * (float)rand() / (float)RAND_MAX - 1.0f));
    PlaySound(s);
}

int som_tocando(SomId id) {
    if (!iniciado || id < 0 || id >= SOM_TOTAL) return 0;
    for (int k = 0; k < quantos[id]; k++)
        if (IsSoundPlaying(sons[id][k])) return 1;
    return 0;
}

/* Algum grito (truco, seis, doze) ou a vitoria tocando agora. */
static int grito_tocando(void) {
    for (int i = SOM_TRUCO; i <= SOM_VITORIA; i++)
        for (int k = 0; k < quantos[i]; k++)
            if (IsSoundPlaying(sons[i][k])) return 1;
    return 0;
}

void som_mural_abrir(void) {
    if (!iniciado || !temMural) return;
    /* do comeco, mesmo que a saida da vez anterior ainda soe: a entrada
       parte do nivel em que estava (sem salto) */
    StopMusicStream(mural);
    PlayMusicStream(mural);
    muralSubindo = 1;
}

void som_mural_fechar(void) {
    muralSubindo = 0;   /* som_atualizar desce o nivel em MURAL_SAIDA s */
}

/* O MURAL anda: entra, sai (fechado ou no fim do arquivo) e para quando
   chega a zero. Devolve o fator da musica de fundo (1 sem MURAL). */
static float atualizar_mural(float dt) {
    if (!temMural) return 1.0f;
    if (IsMusicStreamPlaying(mural)) {
        UpdateMusicStream(mural);
        /* os ultimos MURAL_SAIDA s do arquivo ja sao a saida */
        if (GetMusicTimeLength(mural) - GetMusicTimePlayed(mural) <= TEMA_SOM_MURAL_SAIDA) muralSubindo = 0;
    } else {
        muralSubindo = 0;
        muralNivel = 0.0f;
    }
    if (muralSubindo) muralNivel += dt / TEMA_SOM_MURAL_ENTRADA;
    else muralNivel -= dt / TEMA_SOM_MURAL_SAIDA;
    if (muralNivel > 1.0f) muralNivel = 1.0f;
    if (muralNivel <= 0.0f) {
        muralNivel = 0.0f;
        if (!muralSubindo && IsMusicStreamPlaying(mural)) StopMusicStream(mural);
    }
    SetMusicVolume(mural, TEMA_SOM_MURAL * muralNivel);
    return 1.0f - (1.0f - TEMA_SOM_MURAL_FUNDO) * muralNivel;
}

void som_atualizar(float dt) {
    float alvo, entrada, fundo;
    if (!iniciado) return;
    fundo = atualizar_mural(dt);
    if (!temMusica) return;
    UpdateMusicStream(musica);   /* o laco: a raylib volta ao comeco sozinha */
    tempoMusica += dt;
    entrada = tempoMusica / TEMA_SOM_MUSICA_ENTRADA;
    if (entrada > 1.0f) entrada = 1.0f;
    /* abaixa pela metade sob os gritos e volta suave (aproxima o alvo
       com a mesma rapidez em qualquer FPS) */
    alvo = grito_tocando() ? TEMA_SOM_MUSICA_ABAIXA : 1.0f;
    abaixa += (alvo - abaixa) * (1.0f - expf(-dt / TEMA_SOM_MUSICA_SUAVE));
    SetMusicVolume(musica, TEMA_SOM_MUSICA * entrada * abaixa * fundo);
}

void som_alternar_mudo(void) {
    mudo = !mudo;
    /* tudo de uma vez, inclusive a musica e o que ja estava tocando */
    if (iniciado) SetMasterVolume(mudo ? 0.0f : TEMA_SOM_GERAL);
}

int som_mudo(void) {
    return mudo;
}
