#include <stdio.h>
#include <stdlib.h>   // srand
#include <time.h>     // time
#include <string.h>

#include "mesa.h"
#include "mao.h"
#include "baralho.h"
#include "historico.h"
#include "professor.h" // comentarios do professor do bar
#include "ranking.h"
#include "pontuacao.h"
#include "estatisticas.h"
#include "caderneta.h"
#include "salvamento.h"

#ifdef _WIN32
#include <windows.h>
#endif

/*
 *  Truco no Bar do Pato - Integracao das Unidades 1, 2 e 3
 *  Os modulos existentes cuidam das regras. A main.c cuida das entradas, sequencia
 * de jogo, negociacoes, pontuacao e gravacao do VAR em memoria.
 * Nao ha jogadas automaticas: todas as escolhas sao feitas pelos jogadores 
 */

typedef enum {
    JOGO_ERRO = 0,
    JOGO_OK = 1,
    JOGO_SAIR = 2
} ResultadoFluxo;

/* ------------------------------------------------------------------ */
/* ENTRADA SEGURA                                                     */
/* ------------------------------------------------------------------ */

// Le uma linha, inclusive nomes com espacos, sem ultrapassar o vetor.
static int lerLinha(char *destino, size_t capacidade) {
    size_t n = 0;
    char letra;
    int longa = 0;
    int leitura;

    while ((leitura = scanf("%c", &letra)) == 1 && letra != '\n') {
        if (n + 1 < capacidade) {
            destino[n] = letra;
            n++;
        } else {
            longa = 1;
        }
    }
    destino[n] = '\0';
    if (leitura != 1 && n == 0 && !longa) return 0;
    if (longa) {
        printf("Entrada muito longa. Tente novamente.\n");
        professor_comentar(PROF_INVALIDA);
        return -1;
    }
    return 1;
}

// Identifica os espacos usados na entrada do terminal.
static int ehEspaco(char letra) {
    return letra == ' ' || letra == '\t' || letra == '\r' ||
           letra == '\n' || letra == '\v' || letra == '\f';
}

static void removerEspacosDasPontas(char *texto) {
    int inicio = 0, i = 0;
    while (ehEspaco(texto[inicio])) inicio++;
    while (texto[inicio] != '\0') {
        texto[i] = texto[inicio];
        i++;
        inicio++;
    }
    while (i > 0 && ehEspaco(texto[i - 1])) i--;
    texto[i] = '\0';
}

// Le uma opcao inteira e rejeita letras e valores fora do menu.
// Os menus deste jogo utilizam apenas numeros pequenos e nao negativos.
static int lerNumero(const char *mensagem, int minimo, int maximo, int *valor) {
    char linha[128];
    int leitura, numero, i, valido, digito;
    while (1) {
        printf("%s", mensagem);
        leitura = lerLinha(linha, sizeof(linha));
        if (leitura == 0) return 0;
        if (leitura < 0) continue;
        removerEspacosDasPontas(linha);
        numero = 0;
        i = 0;
        valido = 1;
        if (linha[i] == '+') i++;
        if (linha[i] == '\0') valido = 0;
        while (linha[i] != '\0' && valido) {
            if (linha[i] < '0' || linha[i] > '9') {
                valido = 0;
            } else {
                digito = linha[i] - '0';
                // Evita calcular um numero maior que o limite do menu.
                if (numero > maximo / 10 ||
                    (numero == maximo / 10 && digito > maximo % 10)) {
                    valido = 0;
                } else {
                    numero = numero * 10 + digito;
                }
            }
            i++;
        }
        if (valido && numero >= minimo && numero <= maximo) {
            *valor = numero;
            return 1;
        }
        printf("Opcao invalida. Digite um numero de %d a %d.\n", minimo, maximo);
        professor_comentar(PROF_INVALIDA);
    }
}

// Compara nomes sem distinguir maiusculas e minusculas de A a Z.
static int nomesIguais(const char *a, const char *b) {
    int i = 0;
    char letraA, letraB;
    while (a[i] != '\0' && b[i] != '\0') {
        letraA = a[i];
        letraB = b[i];
        if (letraA >= 'A' && letraA <= 'Z') letraA = letraA - 'A' + 'a';
        if (letraB >= 'A' && letraB <= 'Z') letraB = letraB - 'A' + 'a';
        if (letraA != letraB) return 0;
        i++;
    }
    return a[i] == '\0' && b[i] == '\0';
}

// Consulta direta pela chave da AVL, sem percorrer todos os fregueses.
static void consultarFregues(const Caderneta *caderneta) {
    char nome[128];
    const FreguesAVL *fregues;
    printf("Nome exato do fregues: ");

    if (lerLinha(nome, sizeof(nome)) != 1) return;
    removerEspacosDasPontas(nome);
    fregues = caderneta_buscar(caderneta, nome);
    if (fregues == NULL) {
        printf("Fregues nao encontrado.\n");
        return;
    }
    printf("\n%s | partidas: %llu | maos ganhas: %llu | pedidos: %llu | corridas: %llu\n",
           fregues->nome, fregues->partidas_jogadas, fregues->maos_ganhas,
           fregues->trucos_pedidos, fregues->vezes_correu);
}

/* ------------------------------------------------------------------ */
/* PREPARACAO DO JOGO                                                 */
/* ------------------------------------------------------------------ */

// Cria a mesa, os 4 jogadores e coloca todos na lista circular.
static int configurarMesa(Mesa *mesa, Caderneta *caderneta) {
    char nome[128];

    inicializarMesa(&mesa->ordem);    // fila circular vazia
    mesa->numeroDaRodada = 1;
    mesa->inicioDaRodada = -1;
    mesa->pontosDupla1 = 0;
    mesa->pontosDupla2 = 0;

    printf("\n========== TRUCO NO BAR DO PATO ==========\n");
    printf("Cadastro: os assentos 1 e 3 sao da Dupla 1;\n");
    printf("          os assentos 2 e 4 sao da Dupla 2;\n");

    for (int i = 0; i < NUM_JOGADORES; i++) {
        int repetido;
        while (1) {
            int leitura;
            printf("Nome do Jogador %d (Dupla %d): ", i+1, i%2+1);


            leitura = lerLinha(nome, sizeof(nome));
            if (leitura == 0) return 0;
            if (leitura < 0) continue;
            removerEspacosDasPontas(nome);

            if (nome[0] == '\0' || strlen(nome) >= sizeof(mesa->jogadores[i].nome)) {
                printf("Nome invalido: use de 1 a 29 caracteres.\n");
                continue;
            }

            repetido = 0;
            for (int j = 0; j < i; j++) {
                if (nomesIguais(nome, mesa->jogadores[j].nome)) repetido = 1;
            }
            if (repetido) {
                printf("Esse nome ja esta cadastrado nesta mesa.\n");
                continue;
            }
            break;
        }

        if (caderneta_buscar(caderneta, nome) == NULL) {
            int inserido = caderneta_adicionar(caderneta, nome);

            if (inserido != 1) {
                printf("Nao foi possivel cadastrar o fregues na caderneta.\n");
                return 0;
            }
            printf("Novo fregues cadastrado com estatisticas zeradas.\n");
        } else {
            printf("Fregues reconhecido; estatisticas anteriores mantidas.\n");
        }

        mesa->jogadores[i] = jogador_criar(nome, i % 2 + 1, i);
        if (!inserirMesa(&mesa->ordem, &mesa->jogadores[i])) {
            printf("Erro ao inserir jogador na fila circular.\n");
            return 0;
        }
    }
    return 1;
}

/* ------------------------------------------------------------------ */
/* DISTRIBUIÇÃO DAS CARTAS                                            */
/* ------------------------------------------------------------------ */

static int distribuirCartas(Mesa *mesa, Valor *manilha) {
    Baralho baralho;
    Carta c1, c2, c3;
    Ordem ordem = mesa->ordem;
    Jogador *jogador;

    inicializaBaralho(&baralho);
    criaBaralho(&baralho);
    embaralhaBaralho(&baralho);

    while (removerMesa(&ordem, &jogador)) {
        if (!retiraCarta(&baralho, &c1) || !retiraCarta(&baralho, &c2) || !retiraCarta(&baralho, &c3))
            return 0;
        jogador_distribuir_cartas(jogador, c1, c2, c3);
    }

    if (!retiraCarta(&baralho, &mesa->vira)) {
        printf("Erro ao virar a carta.\n");
        return 0;
    }
    *manilha = manilha_da_vira(mesa->vira);

    printf("Vira: ");
    carta_imprimir(mesa->vira);
    printf("  |  Manilha: %s\n", valor_texto(*manilha));

    return 1;
}

/* ------------------------------------------------------------------ */
/* INTERFACE E HISTORICO VAR                                          */
/* ------------------------------------------------------------------ */

static void mostrarPlacar(const Mesa *mesa) {
    printf("\nPLACAR | Dupla 1: %d | Dupla 2: %d | Meta:%d\n", mesa->pontosDupla1, mesa->pontosDupla2, PONTOS_PARA_VENCER);
}

static void mostrarCartasJogador(const Jogador *jogador) {
    printf("\nCartas de %s (Dupla %d):\n", jogador->nome, jogador->dupla);
    
    for (int i = 0; i < jogador->qtdCartas; i++) {
        printf("    %d - ", i+1);
        carta_imprimir(jogador->mao[i]);
        printf("\n");
    }
}

static void mostrarCartasNaMesa(const Rodada *r, const Mesa *mesa) {
    printf("Cartas desta rodada (%d/%d):\n", r->qtd, TOTAL_CARTAS);
    if (r->qtd == 0)
        printf("  Nenhuma carta jogada.\n");
    for (int i = 0; i < r->qtd; i++){
        const Jogada *j = &r->jogadas[i];
        printf("    %s (Dupla %d): ", mesa->jogadores[j->jogador].nome, j->dupla + 1);
        carta_imprimir(j->carta);
        printf("\n");
    }
}

static int registrarEvento(RegistroRodada *registro, TipoEventoAposta tipo, int indiceJogador, int valorAnterior, int pedido, const Mesa *mesa) {
    EventoAposta evento;
    evento.tipo = tipo;
    evento.indiceJogador = indiceJogador;
    evento.dupla = mesa->jogadores[indiceJogador].dupla;
    evento.valorAnterior = valorAnterior;
    evento.valorSolicitado = pedido;
    if (!registrarAposta(registro, evento)) {
        printf("Erro: nao foi possivel registrar a negociacao no VAR.\n");
        return 0;
    }
    return 1;
}

//Um integrante da dupla adversaria responde, sem consumir a vez de jogar
static int escolherRespondente(const Mesa *mesa, int duplaInterna, int *indice) {
    int opcao;
    int primeiro = duplaInterna;       /* Assentos: 0/2 ou 1/3. */
    int segundo = duplaInterna + 2;

    printf("\nDupla %d deve responder. Quem fala pela dupla?\n", duplaInterna + 1);
    printf("  1 - %s\n  2 - %s\n",
           mesa->jogadores[primeiro].nome, mesa->jogadores[segundo].nome);
    if (!lerNumero("Escolha (1-2): ", 1, 2, &opcao)) return 0;
    if (opcao == 1) *indice = primeiro;
    else *indice = segundo;
    return 1;
}

// Mantem os pedidos de 3/6/12 e obriga a resposta da outra dupla.
static ResultadoFluxo resolverAposta(Mesa *mesa, Mao *mao, RegistroRodada *registro) {
    while (aposta_pendente(&mao->aposta) && !mao_terminou(mao)) {
        int respondente, dupla, acao;
        int anterior = mao->aposta.valor;
        int pedido = mao->aposta.pedido;

        dupla = mao->aposta.dupla_responde;
        printf("\n>>> Pedido de %d ponto(s) para a Dupla %d!\n", pedido, dupla + 1);
        if (!escolherRespondente(mesa, dupla, &respondente)) return JOGO_ERRO;

        printf("  1 - Aceitar\n");
        if (pedido < 12) printf("  2 - Aumentar (seis/doze)\n");
        printf("  3 - Correr\n");
        if (!lerNumero("Resposta (1-3): ", 1, 3, &acao)) return JOGO_ERRO;

        if (acao == 1) {
            if (!mao_aceitar(mao, dupla)) return JOGO_ERRO;
            if (!registrarEvento(registro, VAR_ACEITOU, respondente,
                                 anterior, pedido, mesa)) return JOGO_ERRO;
            printf("%s aceitou! A mao vale %d ponto(s).\n",
                   mesa->jogadores[respondente].nome, mao->aposta.valor);
                   // comenta o evento sem alterar as regras do jogo
                   professor_comentar(PROF_ACEITE);
        } else if (acao == 2) {
            int novoPedido;
            TipoEventoAposta tipo;
            if (pedido == 12) {
                printf("Nao e possivel aumentar alem de doze.\n");
                // comenta o evento sem alterar as regras do jogo
                professor_comentar(PROF_INVALIDA);
                continue;
            }
            if (!mao_pedir(mao, dupla)) return JOGO_ERRO;
            novoPedido = mao->aposta.pedido;
            if (novoPedido == 6) tipo = VAR_PEDIU_SEIS;
            else tipo = VAR_PEDIU_DOZE;
            if (!registrarEvento(registro, tipo, respondente,
                                 pedido, novoPedido, mesa)) return JOGO_ERRO;
            printf("%s aumentou para %d!\n",
                   mesa->jogadores[respondente].nome, novoPedido);
                   // comenta o evento sem alterar as regras do jogo
                   professor_comentar(PROF_PEDIDO);
        // A contraproposta confirma o pedido anterior (3 ou 6).
        } else {
            if (!mao_correr(mao, dupla)) return JOGO_ERRO;
            if (!registrarEvento(registro, VAR_CORREU, respondente,
                                 anterior, pedido, mesa)) return JOGO_ERRO;
            printf("%s correu! Dupla %d ganha %d ponto(s).\n",
                   mesa->jogadores[respondente].nome,
                   mao->dupla_vencedora + 1, mao->pontos_ganhos);
                   // comenta o evento sem alterar as regras do jogo
                   professor_comentar(PROF_CORRIDA);
        }
    }
    return JOGO_OK;
}

static ResultadoFluxo solicitarTruco(Mesa *mesa, Mao *mao, RegistroRodada *registro) {
    int escolha, indice, dupla, anterior, pedido;
    TipoEventoAposta tipo;
    const char *nomePedido;

    if (mao->aposta.valor >= 12 || aposta_pendente(&mao->aposta)) {
        printf("Nao e possivel pedir truco neste momento.\n");
        // comenta o evento sem alterar as regras do jogo
        professor_comentar(PROF_INVALIDA);
        return JOGO_OK;
    }

    printf("\nQuem deseja pedir truco / aumentar a aposta?\n");
    for (int i = 0; i < NUM_JOGADORES; i++) {
        printf("  %d - %s (Dupla %d)\n", i + 1, mesa->jogadores[i].nome, mesa->jogadores[i].dupla);
    }
    if (!lerNumero("Jogador (1-4): ", 1, 4, &escolha)) return JOGO_ERRO;

    indice = escolha - 1;
    dupla = indice % 2;
    if (dupla == mao->aposta.ultima_dupla_pediu) {
        printf("Essa dupla fez o ultimo pedido; agora e a vez da adversaria.\n");
        // comenta o evento sem alterar as regras do jogo
        professor_comentar(PROF_INVALIDA);
        return JOGO_OK;
    }

    anterior = mao->aposta.valor;
    if (!mao_pedir(mao, dupla)) {
        printf("Pedido invalido pelas regras de aposta.\n");
        // comenta o evento sem alterar as regras do jogo
        professor_comentar(PROF_INVALIDA);
        return JOGO_OK;
    }
    pedido = mao->aposta.pedido;
    if (pedido == 3) {
        tipo = VAR_PEDIU_TRUCO;
        nomePedido = "TRUCO";
    } else if (pedido == 6) {
        tipo = VAR_PEDIU_SEIS;
        nomePedido = "SEIS";
    } else {
        tipo = VAR_PEDIU_DOZE;
        nomePedido = "DOZE";
    }
    if (!registrarEvento(registro, tipo, indice, anterior, pedido, mesa)) return JOGO_ERRO;
    printf("\n%s (Dupla %d) pediu %s!\n", mesa->jogadores[indice].nome, dupla + 1, nomePedido);
           // comenta o evento sem alterar as regras do jogo
           professor_comentar(PROF_PEDIDO);

    return resolverAposta(mesa, mao, registro);
}

/* ------------------------------------------------------------------ */
/* JOGADA, RODADA E MAO                                               */
/* ------------------------------------------------------------------ */

// Joga uma carta, removendo-a do vetor do jogador: nao eh automatica
static int jogarCarta(Jogador *jogador, Mao *mao, RegistroRodada *registro) {
    int escolha, indice = jogador_assento(jogador);
    Carta carta, removida;

    mostrarCartasJogador(jogador);
    if (jogador->qtdCartas <= 0) return 0;
    if (!lerNumero("Qual carta jogar? ", 1, jogador->qtdCartas, &escolha)) return 0;

    // Registra na rodada antes de remover, para nao perder a carta se falhar
    carta = jogador->mao[escolha - 1];
    if (!mao_jogar(mao, carta, indice, indice % 2)) return 0;
    if (!jogador_jogar_carta(jogador, escolha - 1, &removida)) return 0;
    if (!registrarJogada(registro, indice, removida)) return 0;

    printf("%s jogou ", jogador->nome);
    carta_imprimir(removida);
    printf(" | Restam %d carta(s).\n", jogador->qtdCartas);
    return 1;
}

// Mostra quem ganhou a mao que acabou de ser apurada.
static ResultadoFluxo realizarRodada(Mesa *mesa, Mao *mao, tp_listad *historico, Caderneta *caderneta) {
    const int numeroRodada = mao->rodada_atual + 1;
    Ordem fila = mesa->ordem;     // Remover da copia preserva a ordem real
    Jogador *jogador;
    Rodada *rodada = &mao->rodadas[mao->rodada_atual];
    RegistroRodada registro = criarRegistroRodada(mesa->numeroDaRodada, numeroRodada, mesa->vira, mao->aposta.valor);

    printf("\n===== MAO %d / RODADA %d =====\n", mesa->numeroDaRodada, numeroRodada);
    imprimirOrdemDaMao(mesa);

    while (!rodada_completa(rodada) && !mao_terminou(mao)) {
        int opcao;
        ResultadoFluxo resultado;

        if (!removerMesa(&fila, &jogador)) return JOGO_ERRO;
        // O jogador permanece na vez enquanto consulta ou negocia
        while (1) {
            printf("\n>>> Vez de %s (Dupla %d) <<<\n", jogador->nome, jogador->dupla);
            mostrarCartasNaMesa(rodada, mesa);
            printf("Valor confirmado: %d", mao->aposta.valor);
            if (aposta_pendente(&mao->aposta))
                printf(" | Pedido pendente: %d", mao->aposta.pedido);
            printf("\n");
            printf("  1 - Jogar uma carta\n");
            printf("  2 - Pedir truco / aumentar\n");
            printf("  3 - Consultar VAR das rodadas anteriores\n");
            printf("  4 - Mostrar placar\n");
            printf("  5 - Listar caderneta em ordem alfabetica\n");
            printf("  6 - Buscar fregues pelo nome\n");
            printf("  7 - Mostrar mural do bar\n");
            printf("  0 - Encerrar a partida\n");
            if (!lerNumero("Opcao: ", 0, 7, &opcao)) return JOGO_ERRO;

            if (opcao == 0) return JOGO_SAIR;
            if (opcao == 3) {
                consultarVar(historico, mesa->jogadores);
                continue;
            }
            if (opcao == 4) {
                mostrarPlacar(mesa);
                continue;
            }
            if (opcao == 5) {
                caderneta_listar(caderneta);
                continue;
            }
            if (opcao == 6) {
                consultarFregues(caderneta);
                continue;
            }
            if (opcao == 7) {
                ranking_exibir_mural(caderneta);
                continue;
            }
            if (opcao == 2) {
                resultado = solicitarTruco(mesa, mao, &registro);
                if (resultado != JOGO_OK) return resultado;
                if (mao_terminou(mao)) break; // Dupla correu: fim imediato
                continue;
            }
            if (!jogarCarta(jogador, mao, &registro)) {
                printf("Erro ao jogar carta ou entrada encerrada.\n");
                return JOGO_ERRO;
            }
            break;
        }
    }
    // Atualiza o resultado antes de guardar no VAR
    if (mao_terminou(mao)) {
        registro.duplaVencedora = mao->dupla_vencedora + 1;
        registro.encerradaPorCorrida = 1;
        registro.valorMao = mao->pontos_ganhos;
    } else {
        int n = mao->rodada_atual;
        if (!mao_apurar_rodada(mao)) return JOGO_ERRO;
        if (mao->resultados[n] == EMPATE) registro.duplaVencedora = 0;
        else registro.duplaVencedora = mao->resultados[n] + 1;
        registro.valorMao = mao->aposta.valor;
        if (registro.duplaVencedora == 0)
            printf("Rodada %d empatada!\n", numeroRodada);
        else
            printf("Rodada %d: Dupla %d venceu!\n",numeroRodada, registro.duplaVencedora);
    }

    if (!adicionarRodadaHistorico(historico, registro)) {
        printf("Erro ao salvar a rodada no VAR.\n");
        return JOGO_ERRO;
    }

    // O VAR permanece em memoria ate a mao terminar (checkpoint completo).
    if (!mao_terminou(mao)) {
        // O vencedor da rodada abre a proxima; no empate, quem abriu mantem.
        if (!definirPrimeiroDaMao(mesa, mao->jogador_abre)) return JOGO_ERRO;
    }
    return JOGO_OK;
}

static int registrarEstatisticasMao(Caderneta *caderneta, const Mesa *mesa, const tp_listad *historico, const Mao *mao) {
    CadernetaDelta deltas[NUM_JOGADORES] = {{0}};
    unsigned long long trucos[NUM_JOGADORES] = {0};
    unsigned long long corridas[NUM_JOGADORES] = {0};

    for (const tp_no *no = historico->ini; no != NULL; no = no->prox) {
        const RegistroRodada *registro = &no->info;

        if (registro->numeroMao != mesa->numeroDaRodada) {
            continue;
        }

        for (int i = 0; i < registro->qtdEventos; i++) {
            const EventoAposta *evento = &registro->eventos[i];
            int jogador = evento->indiceJogador;

            if (jogador < 0 || jogador >= NUM_JOGADORES) {
                return 0;
            }

            if (evento->tipo == VAR_PEDIU_TRUCO ||
                evento->tipo == VAR_PEDIU_SEIS ||
                evento->tipo == VAR_PEDIU_DOZE) {
                trucos[jogador]++;
            } else if (evento->tipo == VAR_CORREU) {
                corridas[jogador]++;
            }
        }
    }

    for (int i = 0; i < NUM_JOGADORES; i++) {
        deltas[i].nome = mesa->jogadores[i].nome;
        if (mao->dupla_vencedora == mesa->jogadores[i].dupla - 1)
            deltas[i].maos_ganhas = 1;
        else deltas[i].maos_ganhas = 0;
        if (pontuacao_partida_terminou(mesa)) deltas[i].partidas_jogadas = 1;
        else deltas[i].partidas_jogadas = 0;
        deltas[i].trucos_pedidos = trucos[i];
        deltas[i].vezes_correu = corridas[i];
    }

    return caderneta_aplicar(caderneta, deltas, NUM_JOGADORES);
}

static ResultadoFluxo jogarMao(Mesa *mesa, tp_listad *historico, Caderneta *caderneta) {
    Mao mao;
    Valor manilha;
    int abre = iniciarNovaRodada(mesa);

    if (abre < 0) return JOGO_ERRO;
    printf("\n===========================================\n");
    printf("MAO %d | Jogador que inicia: %s\n", mesa->numeroDaRodada, mesa->jogadores[abre].nome);
    printf("===========================================\n");

    if (!distribuirCartas(mesa, &manilha)) return JOGO_ERRO;
    mao_iniciar(&mao, manilha, abre);

    while (!mao_terminou(&mao)) {
        ResultadoFluxo resultado = realizarRodada(mesa, &mao, historico, caderneta);
        if (resultado != JOGO_OK) return resultado;
    }

    if (mao.dupla_vencedora == MAO_EMPATE) {
        printf("\nMao empatada: nenhuma dupla pontuou.\n");
        // comenta o evento sem alterar as regras do jogo
        professor_comentar(PROF_EMPATE);
    } else {
        printf("\nFim da mao %d: Dupla %d ganhou %d ponto(s)!\n", mesa->numeroDaRodada, mao.dupla_vencedora + 1, mao.pontos_ganhos);
        // comenta o evento sem alterar as regras do jogo
        professor_comentar(PROF_MAO_VENCIDA);
    }
    pontuacao_somar_mao(mesa, &mao);
    if (!registrarEstatisticasMao(caderneta, mesa, historico, &mao)) {
        printf("Erro ao gravar as estatisticas da mao na caderneta.\n");
        return JOGO_ERRO;
    }
    mostrarPlacar(mesa);
    mesa->numeroDaRodada++;
    
    if (!salvarPartida(ARQUIVO_PARTIDA, mesa, historico)) {
        printf("Erro ao salvar o progresso da partida no disco.\n");
        return JOGO_ERRO;
    }
    printf("Progresso da partida salvo. Dupla 1: %d | Dupla 2: %d\n",
           mesa->pontosDupla1, mesa->pontosDupla2);
    return JOGO_OK;
}

/* ------------------------------------------------------------------ */
/* PROGRAMA PRINCIPAL                                                  */
/* ------------------------------------------------------------------ */

int main(void) {
    Mesa mesa = {0};
    tp_listad *historico = NULL; /*Correção feita por Pedro Prietto, inicializar a variavel sem NULL o codigo cria um ponteiro invalido*/
    Caderneta caderneta;
    ResultadoFluxo status = JOGO_OK;
    int codigoSaida = 0;
    int consultar;

    #ifdef _WIN32
        SetConsoleOutputCP(CP_UTF8);   // Faz o terminal do Windows entender UTF-8 (os naipes)
        SetConsoleCP(CP_UTF8);
    #endif

    srand((unsigned) time(NULL));   // Aleatoriedade apenas no embaralhamento, no inicio de cada mao

    if (!caderneta_inicializar(&caderneta, "caderneta.txt")) {
        printf("Erro: caderneta.txt esta invalido ou nao pode ser lido.\n");
        return 1;
    }

    if (salvamento_disponivel(ARQUIVO_PARTIDA)) {
        int opcao;
        printf("Foi encontrada uma partida salva em partida.sav.\n");
        printf("  1 - Continuar a partida salva (inicio da ultima mao nao concluida)\n");
        printf("  2 - Comecar uma partida nova\n");
        if (!lerNumero("Opcao: ", 1, 2, &opcao)) {
            caderneta_destruir(&caderneta);
            return 1;
        }
        if (opcao == 1) {
            if (!carregarPartida(ARQUIVO_PARTIDA, &mesa, &historico)) {
                printf("Nao foi possivel ler a partida salva. O arquivo pode estar corrompido ou desatualizado.\n");
                caderneta_destruir(&caderneta);
                return 1;
            }
            printf("Partida carregada. Os jogadores, placar e VAR foram restaurados.\n");
        }
    }

    if (historico == NULL) {
        historico = inicializarHistorico();
        if (historico == NULL) {
            printf("Sem memoria para inicializar o VAR.\n");
            caderneta_destruir(&caderneta);
            return 1;
        }
        if (!configurarMesa(&mesa, &caderneta)) {
            printf("Nao foi possivel cadastrar a mesa (ou entrada encerrada).\n");
            destruirHistorico(historico);
            caderneta_destruir(&caderneta);
            return 1;
        }
        // A nova mesa não deve herdar um arquivo de uma partida anterior
        // Salva a mesa antes da primeira mao, inclusive para uma saida imediata.
        if (!salvarPartida(ARQUIVO_PARTIDA, &mesa, historico)) {
            printf("Erro ao salvar a mesa inicial.\n");
            destruirHistorico(historico);
            caderneta_destruir(&caderneta);
            return 1;
        }
    }
    mostrarPlacar(&mesa);

    // apresenta o professor depois do cadastro dos jogadores
    professor_comentar(PROF_INICIO);

    // Joga rodadas ate uma dupla chegar em PONTOS_PARA_VENCER
    while (!pontuacao_partida_terminou(&mesa)) {
        status = jogarMao(&mesa, historico, &caderneta);
        if (status != JOGO_OK) break;
    }

    if (status == JOGO_SAIR) {
        printf("\nPartida encerrada por escolha do jogador.\n\n");
    } else if (status == JOGO_ERRO) {
        printf("\nPartida interrompida por erro ou fim da entrada.\n");
        codigoSaida = 1;
    } else {
        int vencedora = pontuacao_dupla_vencedora(&mesa);
        finalizarPartidaHistorico(historico);
        if (!salvarPartida(ARQUIVO_PARTIDA, &mesa, historico))
            {
            printf("Aviso: nao foi possivel atualizar no disco o estado de partida encerrada.\n");
            codigoSaida = 1;
        }

        printf("\n========== FIM DA PARTIDA ==========\n");
        printf("A Dupla %d venceu o Truco no Bar do Pato!\n", vencedora);
        // comenta o evento sem alterar as regras do jogo
        professor_comentar(PROF_FIM);
        mostrarPlacar(&mesa);
        estatisticas_exibir_mao_mais_cara(historico);
        estatisticas_exibir_taxa_correu(historico, mesa.jogadores);


    }

    printf("O VAR registrou %d rodada(s) nesta partida.\n", historico->tamanho);
    if (!verificarHistoricoVazio(historico)) {
        if (lerNumero("Deseja consultar o VAR? (1=Sim, 2=Nao): ",
                      1, 2, &consultar) && consultar == 1) {
            consultarVar(historico, mesa.jogadores);
        }
    }

    if (lerNumero("Buscar fregues antes de fechar? (1=Sim, 2=Nao): ",
                  1, 2, &consultar) && consultar == 1) {
        consultarFregues(&caderneta);
    }

    // Exibe o mural acumulado antes de liberar a caderneta.
    ranking_exibir_mural(&caderneta);

    historico = destruirHistorico(historico);
    caderneta_destruir(&caderneta);
    return codigoSaida;
}
