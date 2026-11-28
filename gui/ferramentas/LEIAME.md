# Ferramentas da interface gráfica

Programas de apoio ao desenvolvimento da interface. **Não entram no jogo**:
o `gui/Makefile` só compila os `.c` de `gui/` (não as subpastas). Ficam
versionados aqui porque o scratchpad do assistente é apagado de tempos em
tempos; o que for gerado por eles (imagens, saídas) vai para o scratchpad.

| Arquivo | Para que serve | Como usar (da raiz do repositório) |
|---|---|---|
| `conferir_fontes.py` | Confere se as fontes de `assets/ui/` têm todos os caracteres que o jogo pede (a raylib troca o que falta por "?" sem avisar). As listas precisam bater com `montar_codepoints()` em `gui/recursos.c`. | `python3 gui/ferramentas/conferir_fontes.py` |
| `geometria_mesa.py` | A mesma câmera congelada de `gui/layout_mesa.c`, em Python: projeta cartas deitadas e em pé na tela 1920x1080 e testa se se cruzam (eixo separador, como a conferência). Serve para procurar posições e tamanhos antes de mexer no C. Os valores `CAMERA_*` têm que bater com `layout_mesa.h`. | `python3 gui/ferramentas/geometria_mesa.py` mostra o centro e as bordas da mesa; para buscas, importe as funções (`from geometria_mesa import *`). |
| `captura_mesa.c` | Roteiro de capturas: inclui o `main_gui.c` (com o `main` renomeado), joga uma partida fixa (`srand(7)`) sem mouse e tira `TakeScreenshot` nos momentos da revisão visual (início da mão, vez com a mão inteira, cobertura entrando, pouso, as 4 jogadas, apuração, assento ao lado). Para comparar opções, ponha a constante de `layout_mesa.h` dentro de um `#ifndef` provisório e troque o valor na linha de comando (tirar o `#ifndef` depois da escolha). | Pelo `captura_mesa.sh`. |
| `captura_mesa.sh` | Compila o `captura_mesa.c` com a raylib do Homebrew, roda na pasta dada e recorta cada imagem para 1920x1080 (`_r.png`). No Retina a imagem sai com o dobro do tamanho e a janela no quadrante de baixo à esquerda; se a janela não é 16:9, a cena fica centralizada com barras pretas (o letterbox da `tela.c`), e o recorte tira as barras. Precisa do Pillow (`pip install --user pillow`). | `sh gui/ferramentas/captura_mesa.sh <pasta> [-DCAPTURA_PREFIXO='"x"'] [-DCONSTANTE=valor ...]` |
| `limpar_arte.py` | A LIMPEZA PADRÃO das artes recortadas (logo, pato e as próximas): corta a névoa (alfa abaixo de 128 sai, o corpo fica opaco de verdade), tira 2 px de franja, fica só com as ilhas grandes (pontos soltos fora), dá um ANTIALIAS de 1 px no alfa (borrão depois da erosão, para a borda macia cair sobre o corpo e não puxar a cor da franja) e reduz com LANCZOS. Com `base_y0 base_y1`, abaixo de `base_y1` vale o alfa original (um esfumado intencional, como a base do pato), misturando entre os dois. Com o 7º argumento (`ciano`, em px), tira também a FRANJA AZUL-ESVERDEADA que o gerador deixa dentro da parte opaca, perto da borda (os retratos usam 20). O original grande nunca entra no repositório. Precisa do Pillow. | `python3 gui/ferramentas/limpar_arte.py <original> assets/ui/<nome>.png <L> <A> [base_y0 base_y1]` (o logo: `1500 600`; o pato: `512 512 1050 1100`) |
| `retratos.py` | Os 4 RETRATOS (`assets/retratos/p1.png` a `p4.png`, 512x512) a partir dos originais de 1254 px (fora do repositório): a limpeza padrão com a franja ciano; a RÉGUA DA CABEÇA INTEIRA (lados e topo pela parte opaca acima do ombro, a base pelo queixo ou barba): meio horizontal em x 256, a maior medida e o topo iguais aos do Seu Bigode, e o `FATOR` de cada personagem (fácil de mexer) para os rostos parecerem do mesmo tamanho; a cabeça a pelo menos 15 px do círculo (o fator desce sozinho se precisar); se o original não chega à base, desce até 12 px ou preenche com a cor média da roupa (nunca repete linha). Imprime, de cada um, a escala, a caixa da cabeça, as margens, a folga e a distância dos olhos ao queixo. | `python3 gui/ferramentas/retratos.py ~/Downloads assets/retratos` |
| `tampo.py` | O TAMPO DA MESA (`assets/fundo/tampo_mesa.png`, 2048x2048) do original (disco pintado sobre fundo preto, fora do repositório): o preto sai pela GEOMETRIA, não pela cor (o aro escuro da madeira seria confundido): círculo ajustado a 720 pontos da borda, máscara no mesmo centro com o raio reduzido do pior desvio para dentro (o disco pintado não é um círculo perfeito) e 1 px de suavização calculada em 2048, o disco ocupando o quadrado. Reduz com LANCZOS e mede o anel pintado contra a zona do jogo (869 px). | `python3 gui/ferramentas/tampo.py <original.png> assets/fundo/tampo_mesa.png` |

Regra do projeto (CLAUDE.md): para conferir a tela, só `TakeScreenshot` de
dentro de um programa do jogo — nunca captura do sistema.

## gabarito.c
Gera `assets/gabarito/` (molde do tampo visto de cima, a mesa de cada
assento e cada objeto a 29°) com a mesma geometria do jogo. As imagens são
desenhadas em texturas do tamanho final e exportadas direto, sem captura de
tela. Rodar: `make -C gui gabarito`. Explicação de cada arquivo em
`assets/gabarito/LEIAME.md`.
