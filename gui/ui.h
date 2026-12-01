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
#define UI_COR_BOTAO_MURAL ((Color){ 40,  70, 120, 255 })   /* o azul do VAR: consultas, nao acao */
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
/* Os paineis do topo da partida: a MOLDURA FINA pintada (ui/moldura_fina.png)
   com a madeira na espessura 'borda' e a lousa por baixo; sem o arquivo, a
   moldura em codigo (ui_quadro). A area util e a mesma nos dois casos. */
void ui_quadro_fino(Rectangle r, float borda, float alfa);
/* A mesma moldura fina sobre um FUNDO DE COR solida (a placa do fim da
   mao e as plaquinhas do VS, na cor do time) no lugar da lousa. */
void ui_quadro_fino_cor(Rectangle r, float borda, Color fundo, float alfa);
/* SOMBRA MACIA: a peca unica de toda sombra da interface. A sombra de um
   retangulo arredondado deslocada 'deslocamento' px para baixo, que
   comeca na borda dele e esmaece de forma continua ate zero em
   'espalhamento' px (sem shader: uma textura pequena borrada, gerada uma
   vez em codigo, desenhada em 9 fatias). 'opacidade' e a do miolo. Os
   pesos padrao ficam em tema.h (TEMA_SOMBRA_*), pelos atalhos abaixo. */
void ui_sombra(Rectangle r, float deslocamento, float espalhamento, float opacidade);
void ui_sombra_tecla(Rectangle r, float alfa);
void ui_sombra_peca(Rectangle r, float alfa);
void ui_sombra_painel(Rectangle r, float alfa);
/* A mesma sombra para um circulo (retratos, escudos). */
void ui_sombra_circulo(Vector2 centro, float raio, float deslocamento, float espalhamento, float opacidade);
/* HALO: a mesma tecnica da sombra, na cor dada e em mistura aditiva (soma
   luz ao que esta atras), em volta de r, sem deslocamento. */
void ui_brilho(Rectangle r, float espalhamento, Color cor, float intensidade);
#define UI_QUADRO_BORDA 22.0f   /* a dos paineis */
#define UI_PAINEL_ARTE_BORDA  44.0f   /* a moldura de ui/quadro.png na tela (paineis grandes) */
#define UI_PAINEL_ARTE_MARGEM 40.0f   /* da beirada ate a lousa dela: o conteudo fica para dentro */

/* Os paineis das telas: o quadro com a borda padrao. */
void ui_painel(Rectangle r);
/* O mesmo painel entrando ou saindo (alfa de 0 a 1). */
void ui_painel_ex(Rectangle r, float alfa);
/* PAINEL SOBRE CENARIO (colunas do menu, quadro do fim, janela do MURAL,
   VAR: o bar pintado atras): a arte ui/quadro.png com 44 px de borda (ela
   ja tem o filete dourado e a madeira clara), com a sombra de cenario
   (TEMA_SOMBRA_CENARIO_*); sem a arte, o quadro em codigo de madeira
   caramelo com um fio dourado de 2 px por fora e um fio escuro por dentro. A
   conferencia de leitura mede o contraste da borda dele com o fundo ao
   lado, nos quatro lados (TEMA_CENARIO_CONTRASTE_MIN). */
void ui_painel_cenario(Rectangle r, float alfa);
/* PAINEL GRANDE sobre a mesa (VEZ DE): a arte ui/quadro.png com 44 px de
   borda e a sombra de painel; sem a arte, o quadro em codigo. Os outros
   paineis (ESC, plaquinhas, abertura), os campos e o topo da partida
   ficam sempre com o quadro em codigo (ui_painel, ui_quadro). */
void ui_painel_arte(Rectangle r, float alfa);
/* Onde comeca a lousa de um painel grande: 40 px com a arte, a moldura
   em codigo (22) sem ela. Para o que encosta na lousa (a faixa do time). */
float ui_painel_margem(void);
/* Escurece o cenario numa mancha macia (sem borda visivel) atras da area
   dos paineis, para a parede nao competir com eles. Desenhar antes deles. */
void ui_cenario_escurecer(Rectangle area, float alfa);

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
/* Os paineis sobre cenario desenhados na tela anotada (ate max). */
int ui_leitura_cenarios(Rectangle *saida, int max);
int ui_conferir_quadros(const UiTextoVisto *vistos, int qtd, const char *tela, int *conferidos);
/* Texto centralizado em cx, com o topo em y. */
void ui_titulo(const char *texto, float cx, float y, float tamanho, Color cor);
void ui_texto(const char *texto, float cx, float y, float tamanho, Color cor);
/* Como os de cima, mas a fonte diminui ate o texto caber na largura (nomes
   de ate 14 letras: nunca cortados nem com reticencias). */
void ui_titulo_que_cabe(const char *texto, float cx, float y, float tamanho, float largura, Color cor);
void ui_texto_que_cabe(const char *texto, float cx, float y, float tamanho, float largura, Color cor);
/* Titulo SOLTO sobre a arte (sem quadro atras): a fonte de titulo, com
   contorno escuro de TEMA_TITULO_CONTORNO px e sombra macia embaixo, para
   ler sobre o fundo pintado e quente. Cabe na largura (contorno incluso);
   o alfa de cor vale para tudo. Usado no titulo provisorio do menu e no
   "FIM DE PARTIDA". */
void ui_titulo_contornado(const char *texto, float cx, float y, float tamanho, float largura, Color cor);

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
/* DICA DE TECLA: a peca unica de todo atalho do jogo. So a tecla (clara,
   com a sombra embaixo), sem pilula e sem frase ao lado: dentro do botao
   quando ha botao (ui_botao_com_dica), sozinha quando nao ha. A tecla tem
   SEMPRE a mesma altura (UI_DICA_TECLA) em qualquer tela. centro = o meio
   do corpo da tecla; respiro como em ui_tecla. Devolve a largura. */
#define UI_DICA_TECLA  54.0f
float ui_dica_largura(const char *tecla);
float ui_dica(const char *tecla, Vector2 centro, float respiro, float alfa);
/* O icone de clique do mouse (um mouse simples, botao esquerdo aceso), da
   familia da tecla: centro, altura, respiro e alfa como em ui_tecla.
   Devolve a largura. */
float ui_icone_clique(Vector2 centro, float altura, float respiro, float alfa);
/* A tecla ESPACO e o icone de clique lado a lado, centrados: onde um
   clique ou o ESPACO continuam (fim da mao, VEZ DE). */
void ui_dica_continuar(Vector2 centro, float respiro, float alfa);
/* Botao com atalho: o botao solido de sempre com a tecla na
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
