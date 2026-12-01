#ifndef _WIN32
#define _POSIX_C_SOURCE 200809L
#endif

#include "caderneta.h"

#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// Compilação condicional que adapta a sinconização de arquivos para Windows e POSIX
// Foi necessário adicionar isso em algumas partes devido ao fato de um dos integrantes da equipe não usar Windows
#ifdef _WIN32
#include <io.h>
#include <windows.h>
#define sync_file(fd) _commit(fd)
#define file_fd(arquivo) _fileno(arquivo)
#else
#include <unistd.h>
#define sync_file(fd) fsync(fd)
#define file_fd(arquivo) fileno(arquivo)
#endif

// Limita a quantidade de registros e define a identificação do formato da caderneta
#define CADERNETA_LIMITE 10000u
#define CABECALHO "# CADERNETA_TRUCO_BAR_DO_PATO\n"

typedef struct {
    FILE *arquivo;
    int ok;
} ContextoGravacao;

static int nome_valido(const char *nome) {
    size_t tamanho;

    if (nome == NULL) return 0;
    tamanho = strlen(nome);
    if (tamanho == 0 || tamanho >= CADERNETA_NOME_MAX) return 0;

    // strpbrk procura caracteres que poderiam interferor nos separadores ou nas linhas do arquivo
    return strpbrk(nome, "\t\r\n|") == NULL;
}

// Função chamada para cada freguês durante o percurso em ordem da AVLA
static void gravar_no(const FreguesAVL *fregues, void *arg) {
    ContextoGravacao *contexto = arg;

    // Grava as estatísticas em colunas de largura definida
    // %llu formata um unsigned long long
    if (contexto->ok &&
        fprintf(contexto->arquivo, "%-29s | %16llu | %11llu | %14llu | %16llu\n",
            fregues->nome,
            fregues->partidas_jogadas,
            fregues->maos_ganhas,
            fregues->trucos_pedidos,
            fregues->vezes_correu) < 0){
        contexto->ok = 0;
    }
}

// Salva a caderneta em um arquivo temporário antes de substituir o arquivo principal
int caderneta_salvar(const Caderneta *caderneta) {
    char temporario[300];
    FILE *arquivo;
    ContextoGravacao contexto;
    int ok;

    if (caderneta == NULL || caderneta->raiz == NULL 
        || caderneta->arquivo[0] == '\0' || caderneta->quantidade > CADERNETA_LIMITE) {
        return 0;
    }
    // snprintf limita a escrita ao tamanho do vetor e o retorno permite identificar truncamento.
    if (snprintf(temporario, sizeof temporario, "%s.tmp", caderneta->arquivo) >= (int)sizeof temporario) {
        return 0;
    }

    arquivo = fopen(temporario, "w");
    if (arquivo == NULL) return 0;

    contexto.arquivo = arquivo;
    contexto.ok = fputs(CABECALHO, arquivo) >= 0;

    // Escreve os títulos das colunas para facilitar a leitura do arquivo de texto
    if (contexto.ok &&
        fprintf(arquivo, "# %-29s | %16s | %11s | %14s | %16s\n",
            "Nome",
            "Partidas jogadas",
            "Maos ganhas",
            "Trucos pedidos",
            "Vezes que correu") < 0) {
        contexto.ok = 0;
    }

    // Grava os fregueses na ordem dos nomes, passando o contexto por endereço
    arvore_avl_em_ordem( caderneta->raiz, gravar_no, &contexto);
    ok = contexto.ok;

    // fflush envia os dados pendentes do buffer da biblioteca C ao sistema operacional
    if (ok && fflush(arquivo) != 0) ok = 0;

    // Solicita a sincronização dos dados com o armazenamento antes de fechar o arquivo
    if (ok && sync_file(file_fd(arquivo)) != 0) ok = 0;

    if (fclose(arquivo) != 0) ok = 0;

    // Só substitui o arquivo principal se as etapas anteriores tiverem sucesso
    if (ok) {
#ifdef _WIN32
        // Combina as opções do Windows com |: substituição do destino e solicitação de gravação concluída
        ok = MoveFileExA(temporario, caderneta->arquivo, MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH) != 0;
#else
        ok = rename(temporario, caderneta->arquivo) == 0;
#endif
    }

    // Remove o temporário em caso de falha e retorna o estado final da operação
    if (!ok) remove(temporario);
    return ok;
}

// Converte um campo de texto em um contador inteiro sem sinal e valida a conversão
static int parse_u64(char *texto, unsigned long long *resultado) {
    char *fim;
    unsigned long long valor;

    if (texto == NULL || *texto == '\0' || *texto == '-') return 0;
    // Zera errno antes da conversão para identificar erros como valores fora do intervalo
    errno = 0;

    // strtoull usa base decimal; fim aponta para o primeiro caractere que não foi convertido
    valor = strtoull(texto, &fim, 10);
    if (errno != 0 || fim == texto || *fim != '\0') return 0;
    *resultado = valor;
    return 1;
}

// Remove os espaços e tabulações das extremidades do campo, sem criar outro vetor
static char *aparar_espacos(char *texto) {
    char *fim;

    while (*texto == ' ' || *texto == '\t') {
        texto++;
    }
    fim = texto + strlen(texto);
    // fim[-1] acessa o caractere anterior ao ponteiro; *--fim recua e escreve o terminador nulo
    while (fim > texto && (fim[-1] == ' ' || fim[-1] == '\t')) {
        *--fim = '\0';
    }

    return texto;
}

// interpreta uma linha do arquivo e recupera os dados do freguês na AVL
static int carregar_linha(Caderneta *caderneta, char *linha, char anterior[CADERNETA_NOME_MAX], size_t *quantidade, int legado) {
    char *campos[5];
    char *separador;
    char separadorCampo;
    size_t tamanho = strlen(linha);
    FreguesAVL *fregues;

    // Exige uma linha completa e retira os caracteres de fim de linha, inclusive CRLF
    if (tamanho == 0 || linha[tamanho - 1] != '\n') return 0;

    linha[--tamanho] = '\0';

    if (tamanho > 0 && linha[tamanho - 1] == '\r') {
        linha[--tamanho] = '\0';
    }

    // Ignora as linhas de identificação e o cabeçalho das colunas
    if (linha[0] == '#') return 1;
    campos[0] = linha;

    // O formato antigo contém apenas o nome; no formato atual, também são lidas as estatísticas
    if (legado) {
        campos[0] = aparar_espacos(campos[0]);

        if (!nome_valido(campos[0])) return 0;
    } else {
        // Aceita tanto o separador | quanto a tabulação, conforme o conteúdo da linha
        separadorCampo = strchr(linha, '|') != NULL ? '|' : '\t';

        for (int i = 1; i < 5; i++) {
            separador = strchr(campos[i - 1], separadorCampo);
            if (separador == NULL) return 0;

            // Troca cada separador por um terminador nulo e aponta para o início do próximo campo
            *separador = '\0';
            campos[i] = separador + 1;
        }

        // Rejeita linhas com mais campos que o esperado
        if (strchr(campos[4], separadorCampo) != NULL) return 0;

        for (int i = 0; i < 5; i++) {
            campos[i] = aparar_espacos(campos[i]);
        }

        if (!nome_valido(campos[0])) return 0;
    }

    // Exige nomes em ordem crescente, sem duplicidades, e respeita o limite de registros
    if ((*quantidade > 0 && strcmp(anterior, campos[0]) >= 0) || *quantidade >= CADERNETA_LIMITE) {
        return 0;
    }

    // Reconstrói o nó na árvore e obtém acesso modificável aos dados recém-inseridos
    if (arvore_avl_inserir(caderneta->raiz, campos[0]) != 1) return 0;

    fregues = arvore_avl_buscar_mutavel(caderneta->raiz, campos[0]);
    if (fregues == NULL) return 0;

    // Converte os quatro contadores do formato atual; no legado eles permanecem zerados
    if (!legado &&
        (!parse_u64(campos[1], &fregues->partidas_jogadas) ||
         !parse_u64(campos[2], &fregues->maos_ganhas) ||
         !parse_u64(campos[3], &fregues->trucos_pedidos) ||
         !parse_u64(campos[4], &fregues->vezes_correu))) {
        return 0;
    }

    strcpy(anterior, campos[0]);
    (*quantidade)++;

    return 1;
}

// inicializa a estrutura em memória e tenta recuperar a caderneta armazenada.
int caderneta_inicializar(Caderneta *caderneta, const char *arquivo_nome) {
    FILE *arquivo;
    char linha[256];
    char anterior[CADERNETA_NOME_MAX] = "";
    size_t quantidade = 0;
    int legado;

    if (caderneta == NULL || arquivo_nome == NULL || strlen(arquivo_nome) >= sizeof caderneta->arquivo) {
        return 0;
    }

    caderneta->raiz = arvore_avl_criar();
    caderneta->quantidade = 0;
    caderneta->arquivo[0] = '\0';

    if (caderneta->raiz == NULL) return 0;
    strcpy(caderneta->arquivo, arquivo_nome);
    arquivo = fopen(arquivo_nome, "r");

    // ENOENT indica que o arquivo não existe: nesse caso, a caderneta começa vazia
    if (arquivo == NULL) return errno == ENOENT;
    if (fgets(linha, sizeof linha, arquivo) == NULL) goto erro;
    // Distingue o formato atual do antigo pela primeira linha do arquivo
    legado = strcmp(linha, CABECALHO) != 0;

    if (legado &&
        !carregar_linha( caderneta, linha, anterior, &quantidade, 1)) {
        goto erro;
    }

    // Lê as demais linhas e interrompe a recuperação se algum registro for inválido
    while (fgets(linha, sizeof linha, arquivo) != NULL) {
        if (!carregar_linha(caderneta, linha, anterior, &quantidade, legado)) {
            goto erro;
        }
    }

    if (ferror(arquivo) || fclose(arquivo) != 0) {
        caderneta_destruir(caderneta);
        return 0;
    }
    caderneta->quantidade = quantidade;
    return 1;

// Rótulo usado pelo goto para centralizar a limpeza em caso de erro durante a leitura
erro:
    fclose(arquivo);
    caderneta_destruir(caderneta);
    return 0;
}

// Libera a árvore e reinicializa os campos da caderneta
void caderneta_destruir(Caderneta *caderneta) {
    if (caderneta == NULL) return;

    arvore_avl_destruir(caderneta->raiz);
    caderneta->raiz = NULL;
    caderneta->quantidade = 0;
    caderneta->arquivo[0] = '\0';
}

// Encaminha a consulta à AVL para localizar o freguês pelo nome
const FreguesAVL *caderneta_buscar(const Caderneta *caderneta, const char *nome) {
    if (caderneta == NULL || caderneta->raiz == NULL) return NULL;
    return arvore_avl_buscar(caderneta->raiz, nome);
}

// Cadastra o freguês e tenta persistir a alteração imediatamente
int caderneta_adicionar(Caderneta *caderneta, const char *nome) {
    int resultado;

    if (caderneta == NULL || caderneta->raiz == NULL || !nome_valido(nome) || caderneta->quantidade >= CADERNETA_LIMITE) return -1;
    resultado = arvore_avl_inserir(caderneta->raiz, nome);

    if (resultado != 1) return resultado;
    caderneta->quantidade++;

    // Se o salvamento falhar, desfaz a inserção para manter os dados em memória coerentes
    if (!caderneta_salvar(caderneta)) {
        (void)arvore_avl_remover(caderneta->raiz, nome);
        caderneta->quantidade--;
        return -1;
    }

    return 1;
}

// Evita overflow verificando o espaço disponível antes de somar o incremento ao contador
static int somar(unsigned long long *valor, unsigned long long incremento) {
    if (ULLONG_MAX - *valor < incremento) return 0;
    *valor += incremento;
    return 1;
}

// Aplica os incrementos das estatísticas de até quatro fregueses e salva as alterações em conjunto
int caderneta_aplicar(Caderneta *caderneta, const CadernetaDelta deltas[], size_t quantidade) {
    FreguesAVL *alvos[4];
    FreguesAVL antigos[4];

    if (caderneta == NULL || deltas == NULL || quantidade > 4) return 0;

    // Localiza todos os fregueses e guarda uma cópia de seus dados antes de alterá-los
    for (size_t i = 0; i < quantidade; i++) {
        if (deltas[i].nome == NULL) return 0;

        alvos[i] = arvore_avl_buscar_mutavel(caderneta->raiz, deltas[i].nome);

        if (alvos[i] == NULL) return 0;
        antigos[i] = *alvos[i];
    }

    // Atualiza os contadores e restaura os dados anteriores caso alguma soma seja inválida
    for (size_t i = 0; i < quantidade; i++) {
        if (!somar(&alvos[i]->partidas_jogadas, deltas[i].partidas_jogadas) ||
            !somar(&alvos[i]->maos_ganhas, deltas[i].maos_ganhas) ||
            !somar(&alvos[i]->trucos_pedidos, deltas[i].trucos_pedidos) ||
            !somar(&alvos[i]->vezes_correu, deltas[i].vezes_correu)) {
            for (size_t j = 0; j <= i; j++) {
                *alvos[j] = antigos[j];
            }

            return 0;
        }
    }

    // Se a gravação falhar, restaura as estatísticas originais dos fregueses
    if (!caderneta_salvar(caderneta)) {
        for (size_t i = 0; i < quantidade; i++) {
            *alvos[i] = antigos[i];
        }
        return 0;
    }
    return 1;
}

static void imprimir_fregues(const FreguesAVL *fregues, void *contexto) {
    // (void) indica que o parâmetro contexto não é utilizado por esta função de visita
    (void)contexto;

    // LIterais de texto adjacentes são concatenados automaticamente pelo compilador
    printf("%-29s | partidas: %llu | maos ganhas: %llu" " | trucos pedidos: %llu | correu: %llu\n",
        fregues->nome,
        fregues->partidas_jogadas,
        fregues->maos_ganhas,
        fregues->trucos_pedidos,
        fregues->vezes_correu
    );
}

void caderneta_listar(const Caderneta *caderneta) {
    if (caderneta == NULL || caderneta->raiz == NULL) return;

    printf("\n--- CADERNETA DO BAR: %zu fregues(es) ---\n", caderneta->quantidade);

    if (caderneta->quantidade == 0) puts("Ainda nao ha fregueses cadastrados.");

    // Usa o percurso em ordem para imprimir a caderneta organizada pelos nomes
    arvore_avl_em_ordem(caderneta->raiz, imprimir_fregues, NULL);
}
