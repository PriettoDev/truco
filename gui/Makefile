# Makefile do Truco no Bar do Pato: versao de terminal (entrega do edital) e
# versao grafica (raylib). Os caminhos sao relativos a gui/, entao rode
# "make" de dentro de gui/ ou "make -C gui" da raiz do repositorio.
#
#   make            -> jogo grafico   (output/truco_gui)
#   make terminal   -> jogo terminal  (output/truco)
#   make run        -> compila e abre o jogo grafico
#   make run-teste  -> o jogo com os atalhos de teste (-DMODO_TESTE), como
#                      ARGS='--placar 11 11' (comeca com 11 x 11)
#   make teste      -> compila e roda os testes automaticos (sem raylib)
#   make gabarito   -> gera o gabarito da arte em assets/gabarito/
#   make windows    -> do Mac, o .exe para Windows (output/windows/)
#   make pacote     -> a pasta para levar ao Windows: o .exe, assets/ e o
#                      LEIAME.txt (output/TrucoNoBarDoPato e o .zip dela)
#   make clean      -> apaga os executaveis
#
# Windows: rode no shell do MSYS2 ou do w64devkit (precisa de sh e mkdir -p).
# Se a raylib estiver em outro lugar: make RAYLIB_INC=... RAYLIB_LIB=...

CC      = gcc
CFLAGS  = -Wall -std=c99 -O2

SRC_DIR = ../src
OUT_DIR = ../output

# O jogo grafico reaproveita todos os modulos de regra, menos o main.c do
# terminal (que tem o seu proprio main e le o teclado).
MODULOS   = $(filter-out $(SRC_DIR)/main.c,$(wildcard $(SRC_DIR)/*.c))
GUI_SRC   = $(wildcard *.c)
CABECALHOS = $(wildcard *.h) $(wildcard $(SRC_DIR)/*.h)

# TEMPORARIO: sai quando o autor da caderneta corrigir src/caderneta.c.
# No bloco que nao e Windows, ele chama _commit e _fileno, que so existem
# no Windows: no Mac e no Linux o arquivo nao compila. Sem mexer no arquivo
# (src/ e dos colegas), os builds da interface que nao sao Windows compilam
# so o caderneta.c, separado, trocando os dois nomes pelos equivalentes
# POSIX (fsync e fileno; o unistd.h ele ja inclui). Os outros modulos
# compilam como sempre. O "make terminal" fica como os colegas deixaram.
CADERNETA_C    = $(SRC_DIR)/caderneta.c
MODULOS_RESTO  = $(filter-out $(CADERNETA_C),$(MODULOS))
CADERNETA_O    = $(OUT_DIR)/obj/caderneta.o
ifeq ($(OS),Windows_NT)
    CADERNETA_FLAGS =
else
    CADERNETA_FLAGS = -D_commit=fsync -D_fileno=fileno
endif

ifeq ($(OS),Windows_NT)
    EXE        = .exe
    # Caminho padrao do instalador oficial da raylib para Windows.
    RAYLIB_DIR ?= C:/raylib/raylib
    RAYLIB_INC ?= $(RAYLIB_DIR)/src
    RAYLIB_LIB ?= $(RAYLIB_DIR)/src
    LDLIBS     = -lraylib -lopengl32 -lgdi32 -lwinmm
    # "make SEM_CONSOLE=1" esconde a janela preta do console na apresentacao.
    ifeq ($(SEM_CONSOLE),1)
        LDLIBS += -mwindows
    endif
else
    EXE =
    UNAME := $(shell uname -s)
    ifeq ($(UNAME),Darwin)
        # raylib instalada pelo Homebrew (brew install raylib).
        RAYLIB_DIR ?= $(shell brew --prefix raylib 2>/dev/null)
        RAYLIB_INC ?= $(RAYLIB_DIR)/include
        RAYLIB_LIB ?= $(RAYLIB_DIR)/lib
        LDLIBS     = -lraylib
    else
        # Linux: raylib instalada no sistema.
        RAYLIB_INC ?= /usr/local/include
        RAYLIB_LIB ?= /usr/local/lib
        LDLIBS     = -lraylib -lGL -lm -lpthread -ldl -lrt -lX11
    endif
endif

TERMINAL = $(OUT_DIR)/truco$(EXE)
GRAFICO  = $(OUT_DIR)/truco_gui$(EXE)
GRAFICO_TESTE = $(OUT_DIR)/truco_gui_teste$(EXE)
TESTE    = $(OUT_DIR)/teste_partida$(EXE)
GABARITO = $(OUT_DIR)/gabarito$(EXE)

# O teste usa so a partida_gui (que nao tem raylib) e os modulos de regra:
# roda em qualquer maquina, sem janela e sem a raylib instalada.
TESTE_SRC = testes/teste_partida.c partida_gui.c inventario.c jogo.c nomes.c estatisticas.c botoes_partida.c caderneta_gui.c times_gui.c
# O teste da caderneta usa um arquivo SO DELE, em output/ (apagado no fim),
# nunca a caderneta.txt de quem joga.
TESTE_CADERNETA     = $(OUT_DIR)/teste_caderneta$(EXE)
TESTE_CADERNETA_SRC = testes/teste_caderneta.c $(filter-out testes/teste_partida.c,$(TESTE_SRC))
# O teste dos sons: cada evento chama o som certo uma vez (sons_partida.c, sem raylib).
TESTE_SONS     = $(OUT_DIR)/teste_sons$(EXE)
TESTE_SONS_SRC = testes/teste_sons.c sons_partida.c $(filter-out testes/teste_partida.c,$(TESTE_SRC))

.PHONY: all gui terminal run run-teste teste gabarito windows pacote clean

all: gui

gui: $(GRAFICO)

terminal: $(TERMINAL)

# O terminal compila exatamente como no edital: todos os .c de src/ juntos.
$(TERMINAL): $(wildcard $(SRC_DIR)/*.c) $(wildcard $(SRC_DIR)/*.h) | $(OUT_DIR)
	$(CC) $(CFLAGS) $(SRC_DIR)/*.c -o $@

$(GRAFICO): $(MODULOS_RESTO) $(CADERNETA_O) $(GUI_SRC) $(CABECALHOS) | $(OUT_DIR)
	$(CC) $(CFLAGS) -I$(SRC_DIR) -I$(RAYLIB_INC) $(MODULOS_RESTO) $(CADERNETA_O) $(GUI_SRC) -L$(RAYLIB_LIB) $(LDLIBS) -o $@

$(OUT_DIR):
	mkdir -p $@

# TEMPORARIO (ver CADERNETA_FLAGS acima): o caderneta.c sozinho.
$(CADERNETA_O): $(CADERNETA_C) $(SRC_DIR)/caderneta.h $(SRC_DIR)/arvore_avl.h
	mkdir -p $(dir $@)
	$(CC) $(CFLAGS) $(CADERNETA_FLAGS) -c $(CADERNETA_C) -o $@

run: $(GRAFICO)
	$(GRAFICO)

# O jogo com os atalhos de teste: ARGS passa as opcoes, como
# make run-teste ARGS='--placar 11 11' (comeca perto do fim da partida).
# O executavel de entrega (truco_gui) nao tem esse codigo.
ARGS ?=

$(GRAFICO_TESTE): $(MODULOS_RESTO) $(CADERNETA_O) $(GUI_SRC) $(CABECALHOS) | $(OUT_DIR)
	$(CC) $(CFLAGS) -DMODO_TESTE -I$(SRC_DIR) -I$(RAYLIB_INC) $(MODULOS_RESTO) $(CADERNETA_O) $(GUI_SRC) -L$(RAYLIB_LIB) $(LDLIBS) -o $@

run-teste: $(GRAFICO_TESTE)
	$(GRAFICO_TESTE) $(ARGS)

$(TESTE): $(MODULOS_RESTO) $(CADERNETA_O) $(TESTE_SRC) $(CABECALHOS) | $(OUT_DIR)
	$(CC) $(CFLAGS) -I. -I$(SRC_DIR) $(MODULOS_RESTO) $(CADERNETA_O) $(TESTE_SRC) -o $@

$(TESTE_CADERNETA): $(MODULOS_RESTO) $(CADERNETA_O) $(TESTE_CADERNETA_SRC) $(CABECALHOS) | $(OUT_DIR)
	$(CC) $(CFLAGS) -I. -I$(SRC_DIR) $(MODULOS_RESTO) $(CADERNETA_O) $(TESTE_CADERNETA_SRC) -o $@

$(TESTE_SONS): $(MODULOS_RESTO) $(CADERNETA_O) $(TESTE_SONS_SRC) $(CABECALHOS) | $(OUT_DIR)
	$(CC) $(CFLAGS) -I. -I$(SRC_DIR) $(MODULOS_RESTO) $(CADERNETA_O) $(TESTE_SONS_SRC) -o $@

# Roda sempre (mesmo sem recompilar): o resultado e o que interessa.
teste: $(TESTE) $(TESTE_CADERNETA) $(TESTE_SONS)
	$(TESTE)
	$(TESTE_CADERNETA) $(OUT_DIR)/teste_caderneta.txt
	$(TESTE_SONS)

# O gabarito usa a mesma geometria do jogo (sem o main_gui.c, que tem o
# main do jogo) e salva as imagens em ../assets/gabarito/.
GABARITO_SRC = ferramentas/gabarito.c $(filter-out main_gui.c,$(GUI_SRC))

$(GABARITO): $(MODULOS_RESTO) $(CADERNETA_O) $(GABARITO_SRC) $(CABECALHOS) | $(OUT_DIR)
	$(CC) $(CFLAGS) -I. -I$(SRC_DIR) -I$(RAYLIB_INC) $(MODULOS_RESTO) $(CADERNETA_O) $(GABARITO_SRC) -L$(RAYLIB_LIB) $(LDLIBS) -o $@

gabarito: $(GABARITO)
	$(GABARITO)

# ------------------------------------------------------------- Windows
# Compilacao cruzada do Mac para o Windows, sem mexer no build do Mac:
# outro compilador, outra raylib e outra pasta de saida. Precisa de
#   brew install mingw-w64
# e da raylib oficial para Windows na MESMA versao do Mac (6.2), em
# ../terceiros/ (ignorada pelo git):
#   gh release download 6.2 -R raysan5/raylib -p 'raylib-6.2_win64_mingw-w64.zip'
# -static leva junto a libgcc e a winpthread: o .exe roda num Windows
# limpo, sem DLL nenhuma ao lado. -mwindows esconde a janela preta do
# console (para ver o log das conferencias: make windows COM_CONSOLE=1).
WIN_CC      = x86_64-w64-mingw32-gcc
WIN_RAYLIB ?= ../terceiros/raylib-6.2_win64_mingw-w64
WIN_DIR     = $(OUT_DIR)/windows
WIN_GRAFICO = $(WIN_DIR)/truco_gui.exe
WIN_TERMINAL = $(WIN_DIR)/truco.exe
WIN_LDLIBS  = -static -lraylib -lopengl32 -lgdi32 -lwinmm
ifneq ($(COM_CONSOLE),1)
    WIN_LDLIBS += -mwindows
endif

windows: $(WIN_GRAFICO) $(WIN_TERMINAL)

$(WIN_DIR):
	mkdir -p $@

$(WIN_GRAFICO): $(MODULOS) $(GUI_SRC) $(CABECALHOS) | $(WIN_DIR)
	@command -v $(WIN_CC) >/dev/null || { echo "Falta o mingw-w64: brew install mingw-w64"; exit 1; }
	@test -f $(WIN_RAYLIB)/lib/libraylib.a || { echo "Falta a raylib para Windows em $(WIN_RAYLIB) (veja o comentario no Makefile)"; exit 1; }
	$(WIN_CC) $(CFLAGS) -I$(SRC_DIR) -I$(WIN_RAYLIB)/include $(MODULOS) $(GUI_SRC) -L$(WIN_RAYLIB)/lib $(WIN_LDLIBS) -o $@

# O terminal (a entrega do edital) tambem, igual ao do Mac: so os .c de src/.
$(WIN_TERMINAL): $(wildcard $(SRC_DIR)/*.c) $(wildcard $(SRC_DIR)/*.h) | $(WIN_DIR)
	$(WIN_CC) $(CFLAGS) $(SRC_DIR)/*.c -static -o $@

# A pasta para levar ao Windows. O jogo procura os recursos em
# <pasta do .exe>/../assets/ (recursos.c, som.c), entao o .exe vai em
# jogo/ e os recursos em assets/, um ao lado do outro. Sem o gabarito e os
# LEIAME (so servem para fazer a arte) e com o Jogar.bat na raiz.
PACOTE = $(OUT_DIR)/TrucoNoBarDoPato

pacote: windows
	rm -rf $(PACOTE) $(PACOTE).zip
	mkdir -p $(PACOTE)/jogo
	cp $(WIN_GRAFICO) $(WIN_TERMINAL) $(PACOTE)/jogo/
	rsync -a --exclude gabarito --exclude LEIAME.md --exclude .DS_Store ../assets/ $(PACOTE)/assets/
	cp pacote/LEIAME.txt $(PACOTE)/LEIAME.txt
	@# o pacote nunca leva dados de quem jogou: a caderneta e os times nascem
	@# vazios ao lado do executavel (jogo/) no primeiro jogo
	@test -z "$$(find $(PACOTE) \( -name caderneta.txt -o -name times_gui.txt -o -name '*.tmp' \))" || (echo 'PACOTE: arquivo de dados dentro do pacote'; exit 1)
	printf '@echo off\r\ncd /d "%%~dp0jogo"\r\nstart "" truco_gui.exe\r\n' > $(PACOTE)/Jogar.bat
	cd $(OUT_DIR) && zip -qr TrucoNoBarDoPato.zip TrucoNoBarDoPato
	@du -sh $(PACOTE) $(PACOTE).zip

clean:
	rm -f $(TERMINAL) $(GRAFICO) $(GRAFICO_TESTE) $(TESTE) $(TESTE_CADERNETA) $(TESTE_SONS) $(GABARITO) $(CADERNETA_O)
	rm -rf $(WIN_DIR) $(PACOTE) $(PACOTE).zip
