#ifndef RECURSOS_H
#define RECURSOS_H

/*
 * recursos.h - imagens e fontes carregadas por nome fixo em assets/.
 *
 * Por que nome fixo: quem faz a arte so precisa salvar o arquivo com o nome
 * combinado (lista em assets/LEIAME.md) e o jogo passa a usa-lo, sem mexer
 * no codigo. Se um arquivo faltar, o jogo desenha um retangulo colorido com
 * o nome dele no lugar e segue funcionando.
 */
#include "raylib.h"

/* Os nomes dos arquivos e o tamanho de cada um ficam em tema.h. Os 4
   retratos e os 4 gritos estao em sequencia para o id ser calculado. */
typedef enum {
    REC_FUNDO_TAMPO,      /* gira com a camera (fundo_mesa.c) */
    REC_FUNDO_AMBIENTE,   /* parado, em volta da mesa (assento 0 e quem nao tem a sua) */
    REC_FUNDO_AMBIENTE_1, /* opcionais: a do assento s e REC_FUNDO_AMBIENTE + s */
    REC_FUNDO_AMBIENTE_3 = REC_FUNDO_AMBIENTE_1 + 2,

    REC_RETRATO_1,
    REC_RETRATO_4 = REC_RETRATO_1 + 3,

    REC_UI_LOGO,
    REC_UI_VERSO_CARTA,

    REC_GRITO_TRUCO,
    REC_GRITO_SEIS,
    REC_GRITO_DOZE,
    REC_GRITO_FUNDO,       /* o estouro atras da palavra do pedido */

    REC_UI_QUADRO,         /* quadro de bar em 9 fatias (ui.c) */
    REC_UI_MOLDURA_FINA,   /* a moldura dos paineis do topo da partida (ui.c) */
    REC_UI_TIME_AZUL,      /* arte dos times, na ordem das duplas internas */
    REC_UI_TIME_VERMELHO,
    REC_MENU_FUNDO,        /* o bar atras do menu, com folga para o movimento */
    REC_UI_PATO,           /* o mascote do menu */
    REC_ABERTURA_FUNDO,    /* camadas da tela de VERSUS */
    REC_ABERTURA_FRENTE,
    REC_ABERTURA_VS,
    REC_AVATAR_1,          /* avatar de corpo do assento s: REC_AVATAR_1 + s */
    REC_AVATAR_4 = REC_AVATAR_1 + 3,

    REC_OBJ_COPO,          /* os 4 objetos da mesa, na ordem de OBJETOS_SLOTS */
    REC_OBJ_PETISQUEIRA,
    REC_OBJ_GARRAFA,
    REC_OBJ_LIMAO,

    REC_TOTAL
} RecursoId;

typedef enum {
    FONTE_TITULO,
    FONTE_TEXTO,
    FONTE_NAIPES,
    FONTE_TOTAL
} FonteId;

/* Carrega tudo de uma vez (chamar depois do InitWindow) e avisa no terminal
   cada arquivo que faltar. Nunca encerra o jogo por falta de arquivo. */
void recursos_carregar(void);
void recursos_descarregar(void);

/* Retrato do assento (0 a 3): o do assento s e o arquivo p(s+1). */
RecursoId recurso_retrato(int assento);

int recurso_existe(RecursoId id);
const char *recurso_nome(RecursoId id);

/* Tamanho original da imagem em pixels; {0,0} se o arquivo faltar. Serve
   para quem precisa manter a proporcao (ex.: o panorama ajustado pela altura). */
Vector2 recurso_tamanho(RecursoId id);

/* A propria textura, para quem desenha por conta propria (o tampo projetado
   em grade). Com id 0 se o arquivo faltar: testar recurso_existe antes. */
Texture2D recurso_textura(RecursoId id);

/* Desenha a imagem esticada no retangulo (coordenadas logicas). espelhado=1
   inverte na horizontal. Sem o arquivo, desenha o marcador provisorio no
   mesmo retangulo (quem tem substituto procedural testa recurso_existe
   antes e nem chega aqui). */
void recurso_desenhar(RecursoId id, Rectangle destino, int espelhado, Color tinta);

/* Mesma ideia, girada em graus em torno do centro (versos em leque, cartas
   dos jogadores laterais). O marcador provisorio gira junto. */
void recurso_desenhar_girado(RecursoId id, Vector2 centro, Vector2 tamanho,
                             float graus, Color tinta);

/* Sombra macia na forma da imagem (do alfa dela), para quem fica solto
   sobre a arte: hoje so o logo. destino e o mesmo retangulo da imagem; a
   sombra desce deslocamento px. Sem o arquivo, nada. */
#define RECURSO_SOMBRA_REDUCAO 4    /* o alfa reduzido a 1/4 antes de borrar */
#define RECURSO_SOMBRA_MARGEM  12   /* px (ja reduzidos) para a sombra espalhar */
#define RECURSO_SOMBRA_BORRAO  5    /* raio do borrao, em px reduzidos (~20 px na imagem) */
void recurso_desenhar_sombra(RecursoId id, Rectangle destino, float deslocamento, float opacidade);
/* A caixa da parte opaca da imagem (alfa acima da metade), em pixels dela;
   so do logo (a conferencia do menu confere que ele aparece inteiro). */
Rectangle recurso_forma(RecursoId id);
/* A imagem do arquivo, lida de novo do disco (para quem trata a imagem uma
   vez no carregamento, como o fundo do bar); data NULL se faltar. Quem
   chama descarrega com UnloadImage. */
Image recurso_imagem(RecursoId id);
/* Uma textura NOVA com a imagem TRATADA para ficar atras (fundos pintados):
   desfoque (px; aceita meio pixel), saturacao (1 = igual) e escurecimento
   (0 = igual), feitos uma vez, no carregamento. Sem o arquivo, devolve uma
   textura invalida (IsTextureValid falso). Quem chama descarrega. */
Texture2D recurso_textura_tratada(RecursoId id, float desfoque, float saturacao, float escurece);

/* Sempre devolve uma fonte utilizavel: a do arquivo ou a padrao da raylib. */
Font recurso_fonte(FonteId id);
int recurso_fonte_existe(FonteId id);

#endif
