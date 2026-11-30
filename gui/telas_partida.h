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




/* Recado da troca de jogador: so o retrato, "VEZ DE" e o nome, num painel
   por cima da mesa, que quem chama ja borrou e escureceu (as cartas da mao
   nunca aparecem: privacidade). Embaixo, a tecla ESPACO respirando (a
   instrucao sem frase). tempo = segundos desde que a cobertura abriu; o
   painel entra em TELAS_TEMPO_ENTRADA e a tecla acende no fim da trava
   (quando a camera termina de girar). */
#define TELAS_TEMPO_ENTRADA 0.3f
void telas_cobertura(int assento, const char *nome, float tempo, float trava);

/* FIM DA RODADA, durante a apuracao: a placa na lateral esquerda
   (TELAS_RESULTADO_RODADA, fora do centro da mesa), com a arte do time
   nitida, "RODADA" pequeno e o nome grande na parte lisa; ou a lousa com
   "EMPATE". resultado: dupla interna 0/1 ou EMPATE. tempo = segundos desde
   que a apuracao comecou (entra deslizando e sai sozinha). */
#define TELAS_RESULTADO_RODADA ((Rectangle){ 40, 846, 560, 190 })
void telas_resultado_rodada(int resultado, const char *nomeTime, float tempo, float duracao);
/* O alfa da placa (entra e, no fim da apuracao de 'duracao', sai). */
float telas_placa_alfa(float tempo, float duracao);
/* Onde ficam o rotulo e o nome na placa parada (a parte lisa da arte):
   para a conferencia (nunca em cima da dupla). */
void telas_rodada_texto(int resultado, Rectangle placa, Rectangle *rotulo, Rectangle *nome);

/* PONTO DA MAO (FIM_MAO), no padrao do MURAL: o painel grande no centro
   (quadro de bar com a arte do time nitida), "PONTO PARA", o nome e o
   "+N" no medalhao, a dica ESPACO; o "+N" voa ate os pontos do placar.
   dupla: interna 0/1, ou -1 se a mao empatou ("MÃO EMPATADA", sem
   ponto). tempo = segundos de fim de mao. O borrao atras e do main_gui. */
#define TELAS_PONTO_PAINEL ((Rectangle){ 410, 280, 1100, 520 })
void telas_fim_mao(int dupla, const char *nomeTime, int pontos, float tempo);
/* A SAIDA, no comeco do estado seguinte, a partir de como estava quando o
   fim da mao acabou (tempoFinal); saida de 0 a 1 em ANIMA_FIM_MAO_SAIDA. */
void telas_fim_mao_saida(int dupla, const char *nomeTime, int pontos, float tempoFinal, float saida);

/* As contas que a conferencia mede: o painel, a lousa, a parte lisa da
   arte (onde vai o texto) e cada peca dentro dela. */
typedef struct {
    Rectangle painel, lousa, lisa, rotulo, nome, medalhao, dica;   /* rotulo e medalhao vazios no empate */
} FimMaoLayout;
void telas_fim_mao_layout(int dupla, const char *nomeTime, int pontos, FimMaoLayout *l);
/* O quanto cada parte entrou (0 a 1), as escalas e o voo do "+N" (0 a 1),
   no tempo da tela e na saida: a conferencia confere que nada salta. */
typedef struct {
    float painel, escala, mais, escalaMais, voo, dica;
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
   destaque dos botoes), no quadro de bar (ui/quadro.png) por cima do jogo
   BORRADO e escurecido (o borrao e do main_gui, como o MURAL: nenhuma
   carta se le). entrada de 0 a 1 (ANIMA_SAIDA_ENTRADA). O conteudo fica
   dentro da lousa da arte. */
#define TELAS_SAIDA_PAINEL ((Rectangle){ 580, 280, 760, 540 })
#define TELAS_SAIDA_SIM    ((Rectangle){ 690, 620, 250, 92 })
#define TELAS_SAIDA_NAO    ((Rectangle){ 980, 620, 250, 92 })
void telas_painel_saida(const UiBotao *sim, const UiBotao *nao, float entrada);

/* Manilha jogada: um aviso curto com o nome dela (ZAP, COPAS, ESPADILHA,
   OUROS), com a base (meio de baixo) em 'base', durante o pouso. */
void telas_aviso_manilha(int naipe, Vector2 base, float tempo);

/* O fim de partida e uma tela inteira: tela_fim.c. */

#endif
