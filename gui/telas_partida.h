#ifndef TELAS_PARTIDA_H
#define TELAS_PARTIDA_H

/*
 * telas_partida.h - telas que cobrem a mesa no passa a vez: a cobertura
 * entre uma vez e outra, o resultado da rodada e os avisos de fim de mao e
 * de partida.
 *
 * So desenham: quem decide quando cada uma aparece e partida_gui.c.
 * Recebem nomes e numeros prontos para nao depender da struct da partida.
 */
#include "raylib.h"
#include "ui.h"    /* UiBotao */

/* Plaquinha "Rodada:" no canto de baixo a esquerda, fora da zona central,
   dos leques e da mao (conferencia.c confere). Na resposta ao truco, o
   mesmo lugar lembra quem pediu e o que. */
/* A plaquinha cresce com o nome do time (pelo menos 48 px de folga de cada
   lado dele, dentro da madeira); este e o tamanho MAXIMO, o que a
   conferencia de sobreposicao testa. Acima dele a letra encolhe. */
#define TELAS_RESULTADO_RODADA ((Rectangle){ 40, 860, 640, 140 })
#define TELAS_RESULTADO_MINIMA 330.0f
#define TELAS_RESULTADO_FOLGA   48.0f


/* Recado da troca de jogador: so o retrato, "VEZ DE" e o nome, num painel
   por cima da mesa, que quem chama ja borrou e escureceu (as cartas da mao
   nunca aparecem: privacidade). Embaixo, a tecla ESPACO respirando (a
   instrucao sem frase). tempo = segundos desde que a cobertura abriu; o
   painel entra em TELAS_TEMPO_ENTRADA e a tecla acende no fim da trava
   (quando a camera termina de girar). */
#define TELAS_TEMPO_ENTRADA 0.3f
void telas_cobertura(int assento, const char *nome, float tempo, float trava);

/* "Rodada: <nome do time>" na cor do time, ou "Empate", durante a
   apuracao. resultado: dupla interna 0/1 ou EMPATE. tempo = segundos desde
   que a apuracao comecou (a plaquinha aparece aos poucos). */
void telas_resultado_rodada(int resultado, const char *nomeTime, float tempo, float duracao);
/* O alfa da plaquinha (entra e, no fim da apuracao de 'duracao', sai). */
float telas_placa_alfa(float tempo, float duracao);

/* Fim de mao por cima da mesa escurecida: a faixa com "FIM DA MÃO", o
   nome do time vencedor na cor dele e a ficha "+N PONTOS". dupla: interna
   0/1, ou -1 se a mao empatou (ninguem pontua). timeCorreu: NULL, ou o nome
   do time que correu do truco ("<time> correu"). */
void telas_fim_mao(int dupla, const char *nomeTime, const char *timeCorreu, int pontos, float tempo, float trava);
/* A SAIDA, no comeco do estado seguinte: tudo fecha na ordem inversa a
   partir de como estava quando o fim da mao acabou (tempoFinal: quanto ele
   durou); saida de 0 a 1 em ANIMA_FIM_MAO_SAIDA. */
void telas_fim_mao_saida(int dupla, const char *nomeTime, const char *timeCorreu, int pontos, float tempoFinal,
                         float trava, float saida);

/* A faixa centrada na tela, de lado a lado: as contas que a conferencia
   mede (o bloco de conteudo centrado na faixa, a faixa no centro). */
#define TELAS_FIM_MAO_CENTRO  540.0f
#define TELAS_FIM_MAO_ALT     440.0f
#define TELAS_FIM_MAO_DEGRADE  40.0f
typedef struct {
    Rectangle faixa;
    Rectangle rotulo, nome, ficha, correu, teclas;   /* correu vazio se ninguem correu */
    int temCorreu;
    float centroBloco;   /* o meio do bloco de conteudo, em y */
} FimMaoLayout;
void telas_fim_mao_layout(int dupla, const char *nomeTime, const char *timeCorreu, int pontos, FimMaoLayout *l);
/* O quanto cada parte entrou (0 a 1) e as escalas, no tempo da tela e na
   saida: a conferencia confere que nada salta de um quadro para o outro. */
typedef struct {
    float abre, rotulo, nome, escalaNome, ficha, escalaFicha, conta, correu, teclas;
} FimMaoAnima;
void telas_fim_mao_anima(float tempo, float saida, FimMaoAnima *a);

/* --- truco. nomeValor vem de partida_nome_do_valor ("TRUCO", "SEIS"...). */

/* ANUNCIO do pedido, em fases (anima.h, ANIMA_GRITO_*): a palavra nasce
   pequena em 'origem' (o cracha de quem pediu ou, se ele esta na camera, a
   mao) e voa ate o centro, bate, fica respirando com os efeitos do nivel e
   sai encolhendo para o VALE do placar a partir de 'inicioSaida'
   (partida_anuncio_saida); o cracha (se cracha.width > 0) pisca na cor do
   time. tempo = segundos de anuncio. */
void telas_anuncio_pedido(int assento, int valor, const char *nomeValor, Vector2 origem, Rectangle cracha,
                          float tempo, float inicioSaida);
/* palavra (fundo 0) ou estouro (fundo 1), ja parados no centro */
Rectangle telas_area_grito(int valor, int fundo);
/* O letreiro pintado do nivel no MAIOR tamanho da BATIDA (a unica fase
   que pode passar por cima dos paineis do topo), sem giro; largura 0 sem
   o arquivo. Para a conferencia: inteiro na tela. */
Rectangle telas_area_letreiro_maior(int valor);
/* O ponto mais alto do letreiro PARADO no maior ponto da respiracao e do
   balanco (a conferencia: abaixo da linha do topo). */
float telas_topo_letreiro_parado(int valor);
/* O tremor da tela inteira no anuncio (curto, na batida; cresce com o
   nivel do pedido). */
Vector2 telas_tremor_do_pedido(int valor, float tempo);

/* Passa o computador para quem responde: a mesma tela da vez ("VEZ DE
   <quem responde>", com o retrato dele) e, no alto, a ficha do pedido
   (retrato de quem pediu e TRUCO, SEIS ou DOZE), a mesma do VAR. */
void telas_cobertura_resposta(int assentoResponde, const char *nomeResponde, int assentoPediu, const char *nomePediu,
                              const char *nomeValor, float tempo, float trava);

/* Lembrete durante a resposta, no lugar da plaquinha da rodada. */

/* Painel do ESC: "Voltar ao menu?", com SIM e NAO (o main_gui guarda o
   destaque dos botoes). Fundo opaco: nenhuma carta aparece. */
#define TELAS_SAIDA_PAINEL ((Rectangle){ 610, 310, 700, 470 })
#define TELAS_SAIDA_SIM    ((Rectangle){ 690, 560, 250, 92 })
#define TELAS_SAIDA_NAO    ((Rectangle){ 980, 560, 250, 92 })
void telas_painel_saida(const UiBotao *sim, const UiBotao *nao);

/* Manilha jogada: um aviso curto com o nome dela (ZAP, COPAS, ESPADILHA,
   OUROS), com a base (meio de baixo) em 'base', durante o pouso. */
void telas_aviso_manilha(int naipe, Vector2 base, float tempo);

/* O fim de partida e uma tela inteira: tela_fim.c. */

#endif
