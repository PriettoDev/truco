#ifndef UI_H
#define UI_H

/*
 * ui.h - as pecas de interface, iguais em todas as telas (menu, abertura,
 * partida, fim): painel, titulo, texto, botao e campo de texto. Cores e
 * fontes do tema.h e de recursos.c: a identidade fica igual em todo lugar,
 * e mudar o estilo e mexer so aqui.
 */
#include "raylib.h"
#include "tema.h"
#include "recursos.h"   /* FonteId */

/* Botao com mola no destaque (cresce 5% e clareia com o mouse em cima),
   desligado em cinza. Guarde um UiBotao por botao, entre um quadro e
   outro: o destaque anda pelo tempo real. */
typedef struct {
    float destaque;   /* 0 normal, 1 com o mouse em cima */
} UiBotao;

#define UI_COR_BOTAO_JOGAR  ((Color){  36, 112,  58, 255 })   /* escuro o bastante para o creme passar no contraste */
#define UI_COR_BOTAO_SAIR   ((Color){ 110,  84,  70, 255 })
#define UI_COR_DESLIGADO    ((Color){  92,  92,  92, 255 })
#define UI_BOTAO_MOLDURA    9.0f   /* a madeira em volta dos campos (os botoes sao de cor solida) */

/* O fundo das telas cheias (menu, fim): o boteco no escuro e uma luz no
   meio, como a da mesa. alfa para entrar por cima da mesa. */
void ui_fundo(float alfa);
/* QUADRO DE BAR: a moldura unica do jogo (placar, guia das cartas mais
   fortes e paineis das telas). Imagem opcional ui/quadro.png esticada em 9
   fatias (os cantos nao deformam); sem ela, um quadro gerado em codigo com
   as mesmas fatias: madeira na borda e lousa escura no meio. 'borda' e a
   largura da moldura na tela, em px. */
void ui_quadro(Rectangle r, float borda, float alfa);
#define UI_QUADRO_BORDA 22.0f   /* a dos paineis */

/* Os paineis das telas: o quadro com a borda padrao. */
void ui_painel(Rectangle r);
/* O mesmo painel entrando ou saindo (alfa de 0 a 1). */
void ui_painel_ex(Rectangle r, float alfa);

/* TEXTO: todo texto do jogo passa por aqui (e pelas funcoes abaixo, que
   chamam esta), para a conferencia de leitura (leitura.c) ver o tamanho e
   a cor de cada um. pos = canto de cima a esquerda. */
void ui_escrever(FonteId fonte, const char *texto, Vector2 pos, float tamanho, float espaco, Color cor);
Vector2 ui_medir(FonteId fonte, const char *texto, float tamanho, float espaco);
/* Texto de giz no quadro: o traco com um po leve em volta. */
void ui_giz(FonteId fonte, const char *texto, float cx, float y, float tamanho, Color cor);
void ui_giz_que_cabe(FonteId fonte, const char *texto, float cx, float y, float tamanho, float largura, Color cor);

/* Conferencia de leitura: enquanto 'vistos' nao e NULL, cada texto
   desenhado e anotado (ate 'max'). ocultar = 1 anota sem desenhar (para
   medir o fundo atras do texto). isento = 1 marca o que vem a seguir como
   desligado de proposito (botao cinza): a regra do contraste nao vale. */
typedef struct {
    Rectangle caixa;
    float tamanho;
    Color cor;
    int isento;
    char texto[40];
} UiTextoVisto;
void ui_leitura_anotar(UiTextoVisto *vistos, int max, int *qtd);
void ui_leitura_ocultar(int ocultar);
/* CONFERENCIA DOS QUADROS: enquanto anota, cada quadro desenhado
   (ui_quadro) e cada elemento (botao, tecla, retrato e o que a tela
   registrar aqui: cartas, fichas, setas) ficam guardados. Depois,
   ui_conferir_quadros acusa todo texto ou elemento que encosta num quadro
   sem caber inteiro dentro de nenhum dos quadros em que encosta (vazou pela
   moldura). Devolve os problemas e soma em *conferidos o que olhou. */
void ui_leitura_elemento(Rectangle r, const char *nome);
int ui_conferir_quadros(const UiTextoVisto *vistos, int qtd, const char *tela, int *conferidos);
/* Texto centralizado em cx, com o topo em y. */
void ui_titulo(const char *texto, float cx, float y, float tamanho, Color cor);
void ui_texto(const char *texto, float cx, float y, float tamanho, Color cor);
/* Como os de cima, mas a fonte diminui ate o texto caber na largura (nomes
   de ate 14 letras: nunca cortados nem com reticencias). */
void ui_titulo_que_cabe(const char *texto, float cx, float y, float tamanho, float largura, Color cor);
void ui_texto_que_cabe(const char *texto, float cx, float y, float tamanho, float largura, Color cor);

/* Anda o destaque e diz se o botao foi clicado neste quadro (ativo e com o
   mouse em cima). */
int ui_botao_atualizar(UiBotao *b, Rectangle r, int ativo, Vector2 mouse, int clique, float dt);
void ui_botao_desenhar(const UiBotao *b, Rectangle r, const char *rotulo, Color cor, float tamanhoTexto, int ativo);
int ui_sobre(Rectangle r, Vector2 mouse);

/* TECLA: o icone de uma tecla do teclado, desenhado em codigo (a lateral
   escura embaixo e o tampo creme com o nome em letra escura), no lugar das
   frases de instrucao ("clique ou ESPACO..."). rotulo "<" e ">" desenham as
   setas. centro = o meio do tampo; altura = a da tecla inteira (a letra e
   ~42% dela, nunca abaixo de TEMA_TEXTO_MIN). respiro de 0 a 1 (0 = parada;
   quem chama faz o seno, para cada tela escolher o ritmo): cresce um pouco e
   ganha um brilho em volta. Devolve a largura desenhada. */
#define UI_TECLA_ALTURA 66.0f
float ui_tecla(const char *rotulo, Vector2 centro, float altura, float respiro, float alfa);
float ui_tecla_largura(const char *rotulo, float altura);
/* O respiro padrao das teclas (0 a 1), pelo relogio da tela. */
float ui_tecla_respiro(float tempo);
/* DICA DE TECLA: a peca unica de todo atalho do jogo. Uma pilula escura
   com borda discreta, a tecla desenhada a esquerda e a acao a direita
   ("[TAB] proximo campo"); acao NULL ou "" = so a tecla, quando a acao e
   obvia (o botao do lado ja diz). A tecla tem SEMPRE a mesma altura
   (UI_DICA_TECLA) e a acao a mesma letra (UI_DICA_LETRA, acima do minimo
   de leitura), em qualquer tela. centro = o meio da pilula; respiro como
   em ui_tecla. Devolve a largura da pilula. */
#define UI_DICA_TECLA  54.0f
#define UI_DICA_ALTURA 72.0f
#define UI_DICA_LETRA  28.0f
float ui_dica_largura(const char *tecla, const char *acao);
float ui_dica(const char *tecla, const char *acao, Vector2 centro, float respiro, float alfa);
/* Botao com atalho: o botao solido de sempre com a dica (so a tecla) na
   ponta esquerda e o rotulo no espaco que sobra. */
void ui_botao_com_dica(const UiBotao *b, Rectangle r, const char *rotulo, const char *tecla, Color cor,
                       float tamanhoTexto, int ativo);

/* Campo de texto: rotulo pequeno em cima, caixa, texto e o cursor piscando
   na posicao 'cursor' (em bytes, nomes.h) quando esta em foco (tempo =
   segundos para o pisca). corFoco e a moldura quando em foco (a cor do
   time no menu). */
void ui_campo(Rectangle r, const char *rotulo, const char *texto, int foco, int cursor, float tempo, Color corFoco);
/* Antes de qual letra (0 = antes da primeira) cai um clique em x. */
int ui_campo_letra_no_x(Rectangle r, const char *texto, float x);

#endif
