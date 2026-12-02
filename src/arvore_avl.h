#ifndef ARVORE_AVL_H
#define ARVORE_AVL_H

// Limite do vetor do nome, sendo até 29 bytes de texto e o terminador nulo
#define AVL_CHAVE_MAX 30
// Ponteiro para cada um dos nós
typedef struct AVLNo *ArvAVL;

typedef struct {
    char nome[AVL_CHAVE_MAX];
    unsigned long long partidas_jogadas;
    unsigned long long maos_ganhas;
    unsigned long long trucos_pedidos;
    unsigned long long vezes_correu;
} FreguesAVL;

struct AVLNo {
    FreguesAVL fregues;
    int altura;
    ArvAVL esq;
    ArvAVL dir;
};

// Retornos da insercao: 1 inserido, 0 duplicado, -1 invalido/sem memoria.
ArvAVL *arvore_avl_criar(void);
void arvore_avl_destruir(ArvAVL *raiz);
// Retorna 1 se inserido, 0 se duplicado e -1 se inválido ou sem memória
int arvore_avl_inserir(ArvAVL *raiz, const char *chave);
int arvore_avl_remover(ArvAVL *raiz, const char *chave);
// Versão de consulta que não permite alterar os dados pelo ponteiro retornado
const FreguesAVL *arvore_avl_buscar(const ArvAVL *raiz, const char *chave);
// Versão de busca que permite modificar os dados do freguês encontrado
FreguesAVL *arvore_avl_buscar_mutavel(ArvAVL *raiz, const char *chave);
void arvore_avl_em_ordem( const ArvAVL *raiz, void (*visitar)(const FreguesAVL *, void *), void *contexto);


#endif