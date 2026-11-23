#include <stdio.h>
#include "raylib.h"
#include "som.h"

static const char *const NOMES[SOM_TOTAL] = {
    "carta_desliza", "carta_pousa", "embaralhar", "truco", "seis", "doze", "clique", "vitoria",
};

static Sound sons[SOM_TOTAL];
static int carregado[SOM_TOTAL];
static int iniciado, mudo;

const char *som_nome(SomId id) {
    return (id >= 0 && id < SOM_TOTAL) ? NOMES[id] : "";
}

void som_iniciar(void) {
    char caminho[512];
    int achou = 0;
    InitAudioDevice();
    iniciado = IsAudioDeviceReady();
    if (!iniciado) {
        TraceLog(LOG_WARNING, "SOM: sem placa de som; o jogo segue em silencio");
        return;
    }
    for (int i = 0; i < SOM_TOTAL; i++) {
        /* como as imagens: relativo ao executavel (output/ e assets/ sao irmaos) */
        const char *ext[2] = { "wav", "ogg" };
        for (int e = 0; e < 2 && !carregado[i]; e++) {
            snprintf(caminho, sizeof caminho, "%s../assets/sons/%s.%s", GetApplicationDirectory(), NOMES[i], ext[e]);
            if (!FileExists(caminho)) continue;
            sons[i] = LoadSound(caminho);
            carregado[i] = IsSoundValid(sons[i]);
        }
        achou += carregado[i];
    }
    TraceLog(LOG_INFO, "SOM: %d de %d sons carregados (os outros ficam em silencio)", achou, SOM_TOTAL);
}

void som_encerrar(void) {
    for (int i = 0; i < SOM_TOTAL; i++)
        if (carregado[i]) UnloadSound(sons[i]);
    if (iniciado) CloseAudioDevice();
    iniciado = 0;
}

void som_tocar(SomId id) {
    if (!iniciado || mudo || id < 0 || id >= SOM_TOTAL || !carregado[id]) return;
    PlaySound(sons[id]);
}

void som_alternar_mudo(void) {
    mudo = !mudo;
}

int som_mudo(void) {
    return mudo;
}
