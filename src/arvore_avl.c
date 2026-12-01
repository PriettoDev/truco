#include "arvore_avl.h"

#include <stdlib.h>
#include <string.h>
// static restringe as funções auxiliares ao próprio arquivo
static int maior(int a, int b) {
    if (a > b) return a;
    else return b;
}

// Considera a altura de um nó vazio como -1, de modo que uma folha tenha altura 0
static int altura(ArvAVL no) {
    if (no == NULL) return -1;
    else return no->altura;
}

// Calcula a diferença entre as alturas das subárvores esquerda e direita
static int fator_balanceamento(ArvAVL no) {
    if (no == NULL) return 0;
    else return altura(no->esq) - altura(no->dir);
}

// Recalcula a altura após uma inserção, remoção ou rotação
static void atualizar_altura(ArvAVL no) {
    if (no != NULL) no->altura = maior(altura(no->esq), altura(no->dir)) + 1;
}

// Corrige o desequilíbrio esquerda-esquerda com uma rotação simples à direita
static void RotacaoLL(ArvAVL *raiz) {
    ArvAVL nova_raiz = (*raiz)->esq;
    // Reposiciona a subárvore intermediária sem perder seus nós
    (*raiz)->esq = nova_raiz->dir;
    nova_raiz->dir = *raiz;

    // Atualiza primeiro a altura da antiga raiz e depois a da nova raiz
    atualizar_altura(*raiz);
    atualizar_altura(nova_raiz);
    *raiz = nova_raiz;
}

// Corrige o desequilíbrio direita-direita com uma rotação simples à esquerda
static void RotacaoRR(ArvAVL *raiz) {
    ArvAVL nova_raiz = (*raiz)->dir;
    (*raiz)->dir = nova_raiz->esq;
    nova_raiz->esq = *raiz;
    
    atualizar_altura(*raiz);
    atualizar_altura(nova_raiz);
    *raiz = nova_raiz;
}

// Rotação dupla para o caso esquerda-direita
static void RotacaoLR(ArvAVL *raiz) {
    RotacaoRR(&(*raiz)->esq);
    RotacaoLL(raiz);
}

// Rotação dupla para o caso direita-esquerda
static void RotacaoRL(ArvAVL *raiz) {
    RotacaoLL(&(*raiz)->dir);
    RotacaoRR(raiz);
}

static void rebalancear(ArvAVL *raiz) {
    int fb;
    if (raiz == NULL || *raiz == NULL) return;
    atualizar_altura(*raiz);
    fb = fator_balanceamento(*raiz);
    
    // Quando o fator sai do intervalo de -1 a 1, escolhe a rotação conforme o filho mais alto
    if (fb > 1) {
        if (fator_balanceamento((*raiz)->esq) < 0) RotacaoLR(raiz);
        else RotacaoLL(raiz);
    } else if (fb < -1) {
        if (fator_balanceamento((*raiz)->dir) > 0) RotacaoRL(raiz);
        else RotacaoRR(raiz);
    }
}

// Aloca o ponteiro que guarda a raiz, permitindo que ela seja alterada nas operações da AVL
ArvAVL *arvore_avl_criar(void) {
    ArvAVL *raiz = malloc(sizeof *raiz);
    if (raiz != NULL) *raiz = NULL;
    return raiz;
}

// Libera os nós em pós-ordem, destruindo os filhos antes do pai
static void destruir_nos(ArvAVL no) {
    if (no == NULL) return;
    destruir_nos(no->esq);
    destruir_nos(no->dir);
    free(no);
}

void arvore_avl_destruir(ArvAVL *raiz) {
    if (raiz == NULL) return;
    destruir_nos(*raiz);
    free(raiz);
}

// Insere o freguês usando o nome como chave de ordenação da árvore
static int inserir_recursivo(ArvAVL *raiz, const char *chave) {
    int comparacao;
    ArvAVL novo;
    int resultado;

    if (*raiz == NULL) {
        // sizeof *novo obtém o tamanho da estrutura apontada, sem repetir seu tipo
        novo = malloc(sizeof *novo);
        if (novo == NULL) return -1;

        // Inicializa os dados e as estatísticas do novo freguês com zero antes de copiar o nome
        memset(&novo->fregues, 0, sizeof novo->fregues);
        strcpy(novo->fregues.nome, chave);

        novo->altura = 0;
        novo->esq = NULL;
        novo->dir = NULL;
        *raiz = novo;
        return 1;
    }
    // strcmp compara os nomes: negativo vai à esquerda, positivo à direita e zero indica duplicidade
    comparacao = strcmp(chave, (*raiz)->fregues.nome);

    if (comparacao == 0) return 0;
    if (comparacao < 0) {
        // Passa o endereço do ponteiro do filho para permitir que a recursão altere a subárvore
        resultado = inserir_recursivo(&(*raiz)->esq, chave);

        // Rebalanceia durante o retorno da recursão, caso a inserção tenha sido bem-sucedida
        if (resultado == 1) rebalancear(raiz);
        return resultado;
    }

    resultado = inserir_recursivo(&(*raiz)->dir, chave);
    if (resultado == 1) rebalancear(raiz);
    return resultado;
}

int arvore_avl_inserir(ArvAVL *raiz, const char *chave) {
    size_t tamanho;

    // Valida os ponteiros e o tamanho da chave, reservando espaço para o terminador nulo
    if (raiz == NULL || chave == NULL) return -1;
    tamanho = strlen(chave);
    if (tamanho == 0 || tamanho >= AVL_CHAVE_MAX) return -1;

    return inserir_recursivo(raiz, chave);
}

// Busca iterativa pelo nome em O(log n) comparações, aproveitando o balanceamento da AVL
const FreguesAVL *arvore_avl_buscar(const ArvAVL *raiz, const char *chave) {
    ArvAVL atual;

    if (raiz == NULL || chave == NULL) return NULL;
    
    atual = *raiz;

    while (atual != NULL) {
        int comparacao = strcmp(chave, atual->fregues.nome);
        if (comparacao == 0) return &atual->fregues;

        // Operador ternário: escolhe a subárvore esquerda ou direita conforme a comparação
        atual = comparacao < 0 ? atual->esq : atual->dir;
    }
    return NULL;
}

FreguesAVL *arvore_avl_buscar_mutavel(ArvAVL *raiz, const char *chave) {
    // Reutiliza a busca e converte o retorno para um ponteiro modificável, permitindo atualizar as estatísticas
    return (FreguesAVL *)arvore_avl_buscar((const ArvAVL *)raiz, chave);
}

// Encontra o menor nome de uma subárvore seguindo os filhos à esquerda
static ArvAVL menor_no(ArvAVL no) {
    while (no != NULL && no->esq != NULL){
        no = no->esq;
    }
    return no;
}

// Localiza o freguês a remover e reorganiza a árvore ao retornar da recursão
static int remover_recursivo(ArvAVL *raiz, const char *chave) {
    int comparacao;
    ArvAVL removido;

    if (*raiz == NULL) return 0;
    
    comparacao = strcmp(chave, (*raiz)->fregues.nome);
    if (comparacao < 0) {
        int resultado = remover_recursivo(&(*raiz)->esq, chave);
        if (resultado == 1) rebalancear(raiz);
        return resultado;
    }

    if (comparacao > 0) {
        int resultado = remover_recursivo(&(*raiz)->dir, chave);
        if (resultado == 1) rebalancear(raiz);
        return resultado;
    }

    // Para um nó com zero ou um filho, substitui o nó pelo filho existente ou por NULL
    if ((*raiz)->esq == NULL || (*raiz)->dir == NULL) {
        removido = *raiz;
        if (removido->esq != NULL) {
            *raiz = removido->esq;
        } else{
            *raiz = removido->dir;
        }

        free(removido);
        return 1;
    }
    // Bloco com escopo próprio para tratar o caso de um nó com dois filhos
    {
        // Usa o menor nó da subárvore direita como sucessor do nó removido
        ArvAVL sucessor = menor_no((*raiz)->dir);
        (*raiz)->fregues = sucessor->fregues;
        // Remove a cópia original do sucessor; (void) indica que o retorno foi ignorado intencionalmente
        (void)remover_recursivo(&(*raiz)->dir, sucessor->fregues.nome);
        
        rebalancear(raiz);
        return 1;
    }
}

int arvore_avl_remover(ArvAVL *raiz, const char *chave) {
    if (raiz == NULL || chave == NULL) return 0;
    return remover_recursivo(raiz, chave);
}

// Visitar é um ponteiro de função; contexto permite passar dados extras para essa função
static void em_ordem_recursivo(const ArvAVL *raiz, void (*visitar)(const FreguesAVL *, void *), void *contexto) {
    if (raiz == NULL || *raiz == NULL || visitar == NULL) return;

    // Percorre esquerda, raiz e direita para visitar os fregueses na ordem de seus nomes
    em_ordem_recursivo(&(*raiz)->esq, visitar, contexto);
    visitar(&(*raiz)->fregues, contexto);
    em_ordem_recursivo(&(*raiz)->dir, visitar, contexto);
}

// Interface pública do percurso em ordem, usada para listar ou gravar os fregueses
void arvore_avl_em_ordem(const ArvAVL *raiz, void (*visitar)(const FreguesAVL *, void *), void *contexto) {
    em_ordem_recursivo(raiz, visitar, contexto);
}