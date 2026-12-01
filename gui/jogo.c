#include <stdio.h>
#include <string.h>
#include "jogo.h"
#include "anima.h"

static const int ASSENTO_DO_CAMPO[JOGO_CAMPOS] = { -1, 0, 2, -1, 1, 3 };

int jogo_assento_do_campo(int campo) {
    return (campo >= 0 && campo < JOGO_CAMPOS) ? ASSENTO_DO_CAMPO[campo] : -1;
}

const char *jogo_padrao_do_campo(int campo) {
    if (campo == CAMPO_TIME_AZUL) return partida_time_padrao(0);
    if (campo == CAMPO_TIME_VERMELHO) return partida_time_padrao(1);
    return partida_nome_padrao(jogo_assento_do_campo(campo));
}

static void mudar_tela(Jogo *j, TelaJogo tela) {
    j->tela = tela;
    j->tempo = 0.0f;
    j->perguntandoSair = 0;
    j->entradaPresa = 1;   /* o clique que trouxe ate aqui nao vale na tela nova */
    j->vendoVar = 0;
    j->varAtual = NULL;
    j->vendoMural = 0;
}

void jogo_soltar_entrada(Jogo *j, int algoApertado) {
    if (!algoApertado) j->entradaPresa = 0;
}

int jogo_aceita_entrada(const Jogo *j) {
    return !j->entradaPresa;
}

void jogo_iniciar(Jogo *j, PartidaGui *partida) {
    j->partida = partida;
    j->foco = -1;
    j->cursor = 0;
    j->partidas = 0;
    for (int c = 0; c < JOGO_CAMPOS; c++) snprintf(j->campo[c], NOME_TAMANHO, "%s", jogo_padrao_do_campo(c));
    mudar_tela(j, JOGO_MENU);
    j->entradaPresa = 0;   /* o jogo abriu: nada foi clicado ainda */
}

void jogo_focar(Jogo *j, int campo) {
    if (campo < 0 || campo >= JOGO_CAMPOS) campo = -1;
    if (campo == j->foco && campo >= 0) return;   /* ja esta nele: nao mexe no que esta sendo digitado */
    /* quem sai do campo: vazio volta ao padrao */
    if (j->foco >= 0) nome_arrumar(j->campo[j->foco], jogo_padrao_do_campo(j->foco));
    j->foco = campo;
    j->cursor = campo >= 0 ? (int)strlen(j->campo[campo]) : 0;
}

void jogo_clicar(Jogo *j, int campo, int letra) {
    if (j->tela != JOGO_MENU) return;
    jogo_focar(j, campo);
    if (j->foco >= 0) j->cursor = nome_byte_da_letra(j->campo[j->foco], letra);
}

void jogo_proximo_campo(Jogo *j, int voltar) {
    int c = j->foco < 0 ? (voltar ? JOGO_CAMPOS - 1 : 0)
                        : (j->foco + (voltar ? JOGO_CAMPOS - 1 : 1)) % JOGO_CAMPOS;
    jogo_focar(j, c);
}

static int editando(const Jogo *j) {
    return j->tela == JOGO_MENU && j->foco >= 0;
}

int jogo_digitar(Jogo *j, int codepoint) {
    return editando(j) && nome_inserir_em(j->campo[j->foco], &j->cursor, codepoint);
}

int jogo_apagar(Jogo *j) {
    return editando(j) && nome_apagar_antes(j->campo[j->foco], &j->cursor);
}

int jogo_apagar_frente(Jogo *j) {
    return editando(j) && nome_apagar_depois(j->campo[j->foco], j->cursor);
}

void jogo_mover_cursor(Jogo *j, int letras) {
    if (editando(j)) j->cursor = nome_cursor_andar(j->campo[j->foco], j->cursor, letras);
}

void jogo_cursor_inicio(Jogo *j) {
    if (editando(j)) j->cursor = 0;
}

void jogo_cursor_fim(Jogo *j) {
    if (editando(j)) j->cursor = (int)strlen(j->campo[j->foco]);
}

/* Entrega os nomes do menu e comeca uma partida do zero (placar, maos e
   numeros: partida_iniciar). A mesa so anda quando a abertura termina: a
   distribuicao comeca do primeiro quadro. */
static void comecar_partida(Jogo *j) {
    char times[2][NOME_TAMANHO], jogadores[NUM_JOGADORES][NOME_TAMANHO];
    for (int c = 0; c < JOGO_CAMPOS; c++) nome_arrumar(j->campo[c], jogo_padrao_do_campo(c));
    snprintf(times[0], NOME_TAMANHO, "%s", j->campo[CAMPO_TIME_AZUL]);
    snprintf(times[1], NOME_TAMANHO, "%s", j->campo[CAMPO_TIME_VERMELHO]);
    for (int c = 0; c < JOGO_CAMPOS; c++)
        if (jogo_assento_do_campo(c) >= 0) snprintf(jogadores[jogo_assento_do_campo(c)], NOME_TAMANHO, "%s", j->campo[c]);
    partida_definir_nomes((const char (*)[NOME_TAMANHO])times, (const char (*)[NOME_TAMANHO])jogadores);
    partida_iniciar(j->partida);
    j->partidas++;
    mudar_tela(j, JOGO_ABERTURA);
}

int jogo_abrir_mural(Jogo *j) {
    if (j->tela != JOGO_MENU || j->entradaPresa || j->vendoMural) return 0;
    jogo_focar(j, -1);   /* sai do campo (e arruma o nome, como ao jogar) */
    j->vendoMural = 1;
    j->tempoMural = 0.0f;
    j->entradaPresa = 1;   /* o clique do botao nao fecha a janela que abriu */
    return 1;
}

int jogo_fechar_mural(Jogo *j) {
    if (!j->vendoMural || j->entradaPresa) return 0;
    j->vendoMural = 0;
    j->entradaPresa = 1;   /* o clique fora (ou o FECHAR) nao vale no menu */
    return 1;
}

void jogo_jogar(Jogo *j) {
    if (j->tela != JOGO_MENU || j->entradaPresa || j->vendoMural) return;
    jogo_focar(j, -1);
    comecar_partida(j);
}

void jogo_revanche(Jogo *j) {
    if (j->tela != JOGO_FIM || j->entradaPresa) return;
    comecar_partida(j);   /* os mesmos nomes, que ficaram nos campos */
}

void jogo_sair(Jogo *j) {
    if (j->entradaPresa || j->vendoMural) return;
    if (j->tela == JOGO_MENU || j->tela == JOGO_FIM) mudar_tela(j, JOGO_SAIR);
}

void jogo_pular_abertura(Jogo *j) {
    /* o clique do JOGAR nao pula a abertura que ele abriu */
    if (j->tela == JOGO_ABERTURA && !j->entradaPresa) mudar_tela(j, JOGO_PARTIDA);
}

void jogo_atualizar(Jogo *j, float dt) {
    j->tempo += dt;
    if (j->vendoMural) j->tempoMural += dt;
    if (j->perguntandoSair) j->tempoSaida += dt;   /* a entrada do "Voltar ao menu?" */
    switch (j->tela) {
    case JOGO_ABERTURA:
        if (j->tempo >= ANIMA_ABERTURA) mudar_tela(j, JOGO_PARTIDA);
        break;
    case JOGO_PARTIDA:
        if (j->perguntandoSair || j->vendoVar) break;   /* pausa: o painel do ESC ou o VAR esta aberto */
        partida_atualizar(j->partida, dt);
        /* 12 pontos: a partida para (FIM_PARTIDA, sem recolher) e a tela de
           fim entra por cima da mesa. */
        if (j->partida->estado == PARTIDA_FIM_PARTIDA) mudar_tela(j, JOGO_FIM);
        break;
    case JOGO_FIM:
        partida_atualizar(j->partida, dt);   /* so o tempo (trava e animacoes da tela de fim) */
        break;
    default:
        break;
    }
}

void jogo_menu_principal(Jogo *j) {
    if (j->tela == JOGO_FIM && !j->entradaPresa) mudar_tela(j, JOGO_MENU);
}

void jogo_voltar_ao_menu(Jogo *j) {
    if (j->tela == JOGO_PARTIDA || j->tela == JOGO_ABERTURA) mudar_tela(j, JOGO_MENU);
}

void jogo_perguntar_saida(Jogo *j) {
    if (j->tela == JOGO_PARTIDA && !j->perguntandoSair) {
        j->perguntandoSair = 1;
        j->tempoSaida = 0.0f;
    }
}

void jogo_responder_saida(Jogo *j, int sim) {
    if (!j->perguntandoSair) return;
    j->perguntandoSair = 0;
    if (sim) jogo_voltar_ao_menu(j);
}

/* ------------------------------------------------------------------ VAR */

int jogo_abrir_var(Jogo *j) {
    const tp_listad *h = j->partida ? j->partida->historico : NULL;
    if ((j->tela != JOGO_PARTIDA && j->tela != JOGO_FIM) || j->perguntandoSair || !h || verificarHistoricoVazio(h))
        return 0;
    j->varAtual = obterUltimaRodadaVar(h);   /* a mais recente: o lance que acabou de acontecer */
    j->vendoVar = (j->varAtual != NULL);
    return j->vendoVar;
}

void jogo_fechar_var(Jogo *j) {
    j->vendoVar = 0;
    j->varAtual = NULL;
}

int jogo_var_avancar(Jogo *j) {
    const tp_no *prox = j->vendoVar ? avancarVar(j->varAtual) : NULL;
    if (!prox) return 0;
    j->varAtual = prox;
    return 1;
}

int jogo_var_voltar(Jogo *j) {
    const tp_no *ant = j->vendoVar ? voltarVar(j->varAtual) : NULL;
    if (!ant) return 0;
    j->varAtual = ant;
    return 1;
}

void jogo_var_posicao(const Jogo *j, int *posicao, int *total) {
    int pos = 0;
    for (const tp_no *no = j->varAtual; no != NULL; no = voltarVar(no)) pos++;
    *posicao = pos;
    *total = (j->partida && j->partida->historico) ? j->partida->historico->tamanho : 0;
}
