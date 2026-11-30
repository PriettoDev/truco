#ifndef SOM_H
#define SOM_H

/*
 * som.h - os sons do jogo, cada um um arquivo OPCIONAL em assets/sons/
 * (nome.ogg ou nome.wav; preparados por gui/ferramentas/sons.py). Sem o
 * arquivo, ou sem placa de som, fica em silencio, sem erro. Tecla M liga e
 * desliga tudo. Nada aqui muda regra. QUANDO cada som toca sai de
 * sons_partida.c (sem raylib, testado); aqui so se toca.
 */
typedef enum {
    SOM_CLIQUE,          /* qualquer botao */
    SOM_CARTA_DESLIZA,   /* uma carta comeca a andar (3 variacoes) */
    SOM_CARTA_POUSA,     /* a carta jogada pousa (2 alternadas, tom +-4%) */
    SOM_CARTA_SOBE,      /* a mao sobe da mesa para a frente do jogador */
    SOM_CARTA_MOUSE,     /* a carta da mao levanta sob o mouse (bem baixo) */
    SOM_VIRA_POUSA,      /* a vira encosta no monte (o pouso, sutil) */
    SOM_RECOLHER,        /* o recolhimento das cartas no fim da mao (o curto) */
    SOM_EMBARALHAR,      /* o embaralhar do fim da mao */
    SOM_PONTO,           /* o ponto aparece no fim da mao */
    SOM_TRUCO,           /* os tres gritos, um por nivel */
    SOM_SEIS,
    SOM_DOZE,
    SOM_VITORIA,         /* a tela de fim de partida */
    SOM_TOTAL
} SomId;

void som_iniciar(void);     /* depois do InitWindow; a musica comeca aqui */
void som_encerrar(void);
void som_tocar(SomId id);   /* nada acontece sem o arquivo ou com o som desligado */
void som_atualizar(float dt);   /* a musica: laco, entrada e abaixar sob os gritos */
/* A musica do FIM DE PARTIDA (mural.ogg, nao e laco): abrir toca do
   comeco, com entrada, e abaixa a de fundo; fechar (ou o fim do arquivo)
   cruza as duas de volta. Quando ela comeca sai de sons_partida.c. */
void som_mural_abrir(void);
void som_mural_fechar(void);
int som_tocando(SomId id);   /* algum som do grupo ainda soa (a vitoria, para a musica do fim) */
void som_alternar_mudo(void);
int som_mudo(void);
const char *som_nome(SomId id);   /* o arquivo (sem extensao) do primeiro som do grupo */

#endif
