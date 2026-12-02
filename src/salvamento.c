#include "salvamento.h"

#include <stdint.h>
#include <stdio.h>
#include <string.h>

// Identifica o formato do arquivo binário e permite verificar sua versão durante a recuperação
#define VERSAO_SALVAMENTO 1
static const unsigned char assinatura[9] = {'T', 'R', 'U', 'C', 'O', 'S', 'A', 'V', 'E'};

// Converte para um inteiro de 32 bits para gravar os valores com tamanho definido
static int gravarI32(FILE *arquivo, int valor) {
    int32_t salvo = (int32_t)valor;
    // fwrite retorna a quantidade de elementos gravados; 1 indica que a escrita foi concluída
    return fwrite(&salvo, sizeof(salvo), 1, arquivo) == 1;
}

// Lê um inteiro de 32 bits e converte o valor para o tipo int usado no programa
static int lerI32(FILE *arquivo, int *valor) {
    int32_t lido;
    if (fread(&lido, sizeof(lido), 1, arquivo) != 1) return 0;
    *valor = (int)lido;
    return 1;
}

// Grava somente o naipe e o valor da carta, sem escrever a estrutura inteira
static int gravarCarta(FILE *arquivo, Carta carta) {
    return gravarI32(arquivo, (int)carta.naipe) && gravarI32(arquivo, (int)carta.valor);
}

// Recupera a carta e rejeita naipes ou valores fora dos limites definidos pelo jogo
static int lerCarta(FILE *arquivo, Carta *carta) {
    int naipe, valor;
    if (!lerI32(arquivo, &naipe) || !lerI32(arquivo, &valor) ||
        naipe < OUROS || naipe >= NUM_NAIPES || valor < QUATRO || valor >= NUM_VALORES)
        return 0;
    // Converte os inteiros validados para os tipos enumerados de naipe e valor
    carta->naipe = (Naipe)naipe;
    carta->valor = (Valor)valor;
    return 1;
}

// O cabeçalho contém a assinatura, a versão e a indicação de partida em andamento
static int gravarCabecalho(FILE *arquivo, int andamento) {
    return fwrite(assinatura, sizeof(assinatura), 1, arquivo) == 1 &&
           gravarI32(arquivo, VERSAO_SALVAMENTO) && gravarI32(arquivo, andamento);
}

static int lerCabecalho(FILE *arquivo, int *andamento) {
    unsigned char lida[sizeof(assinatura)];
    int versao;
    // memcmp compara os bytes da assinatura; também são validados a versão e o indicador de andamento
    if (fread(lida, sizeof(lida), 1, arquivo) != 1 || memcmp(lida, assinatura, sizeof(lida)) != 0 ||
        !lerI32(arquivo, &versao) || versao != VERSAO_SALVAMENTO ||
        !lerI32(arquivo, andamento) || (*andamento != 0 && *andamento != 1)) return 0;
    return 1;
}

// Consulta apenas o cabeçalho para identificar uma possível partida a recuperar
int salvamento_disponivel(const char *caminho) {
    int andamento = 0;
    FILE *arquivo;
    if (caminho == NULL) return 0;
    arquivo = fopen(caminho, "rb");
    if (arquivo == NULL) return 0;
    int valido = lerCabecalho(arquivo, &andamento);
    fclose(arquivo);
    return valido && andamento;
}

// Serializa os dados da mesa e a ordem dos jogadores em vez de salvar endereços de memória
static int gravarMesa(FILE *arquivo, const Mesa *mesa) {
    int assentos[NUM_JOGADORES];
    int quantidade = 0;
    Ordem ordem;
    Jogador *jogador;

    // Valida a pontuação e os dados da rodada antes de gravá-los junto com a carta vira
    if (mesa->pontosDupla1 < 0 || mesa->pontosDupla1 > PONTOS_PARA_VENCER || mesa->pontosDupla2 < 0 || mesa->pontosDupla2 > PONTOS_PARA_VENCER ||
        mesa->numeroDaRodada < 1 || mesa->inicioDaRodada < -1 || mesa->inicioDaRodada >= NUM_JOGADORES ||
        !gravarI32(arquivo, mesa->pontosDupla1) || !gravarI32(arquivo, mesa->pontosDupla2) ||
        !gravarI32(arquivo, mesa->numeroDaRodada) || !gravarI32(arquivo, mesa->inicioDaRodada) || !gravarCarta(arquivo, mesa->vira)) return 0;

    // Grava nome, dupla e assento; (i % 2) + 1 define as duplas alternando entre 1 e 2
    for (int i = 0; i < NUM_JOGADORES; i++) {
        const Jogador *j = &mesa->jogadores[i];
        size_t tamanho = strlen(j->nome);
        if (tamanho == 0 || tamanho >= sizeof(j->nome) || j->assento != i || j->dupla != (i % 2) + 1 || fwrite(j->nome, sizeof(j->nome), 1, arquivo) != 1 ||
            !gravarI32(arquivo, j->dupla) || !gravarI32(arquivo, j->assento)) return 0;
    }

    // Percorre uma cópia da ordem da mesa, registrando os assentos dos jogadores
    ordem = mesa->ordem;
    while (removerMesa(&ordem, &jogador)) {
        int assento = jogador_assento(jogador);
        if (assento < 0 || assento >= NUM_JOGADORES || quantidade >= NUM_JOGADORES) return 0;
        // Rejeita assentos repetidos para evitar uma ordem de jogadores inválida
        for (int i = 0; i < quantidade; i++) if (assentos[i] == assento) return 0;
        assentos[quantidade++] = assento;
    }
    // Exige todos os jogadores e grava a sequência de assentos na ordem obtida
    if (quantidade != NUM_JOGADORES || !gravarI32(arquivo, quantidade)) return 0;
    for (int i = 0; i < quantidade; i++) if (!gravarI32(arquivo, assentos[i])) return 0;
    return 1;
}

// Reconstrói os dados da mesa a partir do arquivo binário, validando os campos lidos
static int lerMesa(FILE *arquivo, Mesa *mesa) {
    int quantidade, assentos[NUM_JOGADORES];
    if (!lerI32(arquivo, &mesa->pontosDupla1) || !lerI32(arquivo, &mesa->pontosDupla2) ||
        !lerI32(arquivo, &mesa->numeroDaRodada) || !lerI32(arquivo, &mesa->inicioDaRodada) || !lerCarta(arquivo, &mesa->vira) || mesa->pontosDupla1 < 0 ||
        mesa->pontosDupla1 > PONTOS_PARA_VENCER || mesa->pontosDupla2 < 0 || mesa->pontosDupla2 > PONTOS_PARA_VENCER || mesa->numeroDaRodada < 1 ||
        mesa->inicioDaRodada < -1 || mesa->inicioDaRodada >= NUM_JOGADORES) return 0;

    for (int i = 0; i < NUM_JOGADORES; i++) {
        Jogador *j = &mesa->jogadores[i];
        // memchr verifica se o vetor do nome contém um terminador nulo dentro de seu limite
        if (fread(j->nome, sizeof(j->nome), 1, arquivo) != 1 || !memchr(j->nome, '\0', sizeof(j->nome)) || !lerI32(arquivo, &j->dupla) ||
            !lerI32(arquivo, &j->assento) || j->nome[0] == '\0' || j->assento != i || j->dupla != (i % 2) + 1) return 0;
        // As cartas da mão não são recuperadas neste formato de salvamento.
        j->qtdCartas = 0;
    }

    // Valida a quantidade de jogadores e a sequência de assentos antes de reconstruir a ordem
    if (!lerI32(arquivo, &quantidade) || quantidade != NUM_JOGADORES) return 0;
    for (int i = 0; i < quantidade; i++) {
        if (!lerI32(arquivo, &assentos[i]) || assentos[i] < 0 || assentos[i] >= NUM_JOGADORES)
            return 0;
        for (int j = 0; j < i; j++) if (assentos[j] == assentos[i]) return 0;
    }

    // Recria a ordem com ponteiros para os jogadores da mesa atual, usando os assentos gravados
    inicializarMesa(&mesa->ordem);
    for (int i = 0; i < quantidade; i++)
        if (!inserirMesa(&mesa->ordem, &mesa->jogadores[assentos[i]])) return 0;
    return 1;
}

// Salva o estado da partida e seu histórico em um arquivo binário temporário
int salvarPartida(const char *caminho, const Mesa *mesa, const tp_listad *historico) {
    char temporario[512];
    FILE *arquivo;
    int sucesso;
    if (caminho == NULL || mesa == NULL || historico == NULL ||
        strlen(caminho) + sizeof(".tmp") > sizeof(temporario)) return 0;
    // Monta o caminho do arquivo temporário após verificar o tamanho disponível no vetor
    strcpy(temporario, caminho);
    strcat(temporario, ".tmp");
    arquivo = fopen(temporario, "wb");
    if (arquivo == NULL) return 0;

    // Grava o cabeçalho, a mesa e o histórico; o ternário marca 0 para encerrada e 1 para em andamento
    sucesso = gravarCabecalho(arquivo, historico->partidaEncerrada ? 0 : 1) &&
              gravarMesa(arquivo, mesa) && gravarHistorico(arquivo, historico);
    if (fclose(arquivo) != 0) sucesso = 0;
    // Descarta o arquivo temporário caso a escrita ou o fechamento falhe.
    if (!sucesso) {
        remove(temporario);
        return 0;
    }

    // Remove o destino antes de renomear para compatibilidade com Windows; se a troca falhar, o salvamento anterior pode ser perdido
    remove(caminho);
    // Tenta mover o temporário para o caminho definitivo; se falhar, remove o temporário
    if (rename(temporario, caminho) != 0) {
        remove(temporario);
        return 0;
    }
    return 1;
}

// Recupera uma partida em andamento e devolve o histórico pelo ponteiro duplo
int carregarPartida(const char *caminho, Mesa *mesa, tp_listad **historico) {
    FILE *arquivo;
    int andamento;
    tp_listad *lista;

    if (caminho == NULL || mesa == NULL || historico == NULL) return 0;
    arquivo = fopen(caminho, "rb");
    if (arquivo == NULL) return 0;
    // Só prossegue se o cabeçalho indicar uma partida em andamento e a mesa for válida
    if (!lerCabecalho(arquivo, &andamento) || !andamento || !lerMesa(arquivo, mesa)) {
        fclose(arquivo);
        return 0;
    }
    // Recupera a lista do histórico e rejeita a leitura caso haja erro ou a partida esteja encerrada
    lista = lerHistorico(arquivo);
    if (fclose(arquivo) != 0 || lista == NULL || lista->partidaEncerrada) {
        destruirHistorico(lista);
        return 0;
    }
    // Descarta os registros da mão interrompida e entrega o histórico restante ao chamador
    descartarRegistrosDaMaoEmAndamento(lista, mesa->numeroDaRodada);
    *historico = lista;
    
    return 1;
}