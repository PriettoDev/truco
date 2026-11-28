"""Os 4 RETRATOS dos personagens (assets/retratos/p1.png a p4.png, 512x512,
fundo transparente), gerados dos originais (1254x1254) que ficam FORA do
repositorio.

Limpeza: a padrao (limpar_arte.py) mais a FRANJA CIANO do contorno.

Centralizacao pela CABECA INTEIRA de cada um (cranio, cabelo, lenco e
laco, bone, barba, bigode e orelhas; ombros, toalha, gola e brincos nao
contam), nao pela caixa da imagem nem pelos olhos e queixo (a Marlene
estourava o circulo e o bone deslocava o Kiko). A caixa da cabeca sai do
original limpo: os lados e o topo pela parte opaca nas linhas ACIMA de
onde comecam ombro, gola, toalha e brinco (LIMITE), e a base e o queixo ou
a barba (BASE), lidos numa grade de 50 px.

O SEU BIGODE e o padrao (as medidas dele no retrato aprovado): a maior
medida da caixa da cabeca (largura ou altura) ocupa CABECA_MAIOR px do
quadrado de 512 (69% do diametro do circulo) e o topo da cabeca fica a
CABECA_TOPO px do alto. Nos quatro, o MEIO HORIZONTAL da caixa cai no
centro do circulo (x 256): margens esquerda e direita iguais. Nenhuma
parte da cabeca pode sair do circulo (o script confere e avisa); o busto
continua preenchendo a base. O jogo recorta o busto no circulo
(retrato.c).

AJUSTE FINO (FATOR, por personagem): a regua da cabeca inteira deixava os
ROSTOS desiguais (Seu Bigode e Tonhao grandes, Marlene e Kiko pequenos:
cabelo, laco e bone aumentam a caixa sem aumentar o rosto). O fator
multiplica a escala a partir do CENTRO da caixa da cabeca: o meio
horizontal continua em x 256 e o centro vertical fica onde a regua o
pos. Se a cabeca passar a menos de FOLGA_MINIMA px do circulo, o fator
desce de 0,01 em 0,01 ate caber (e o script avisa o valor usado).

Uso: python3 gui/ferramentas/retratos.py <pasta dos originais> <assets/retratos>
"""
import os
import sys
from PIL import Image, ImageFilter
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from limpar_arte import limpar

LADO = 512
CENTRO = LADO / 2.0
CABECA_MAIOR = 353.4   # a largura da cabeca do Seu Bigode no retrato aprovado
CABECA_TOPO = 62.0     # o topo da cabeca dele ate o alto do circulo
FOLGA_MINIMA = 15.0    # da cabeca ate o circulo, em px do quadrado
BASE_DESCE = 12.0      # ate quanto o personagem desce para o busto chegar a base

# O ajuste fino de cada um, sobre a escala da regua (1 = sem ajuste)
FATOR = {
    'p1': 0.94,   # Seu Bigode: 6% menor
    'p2': 1.12,   # Dona Marlene: 12% maior
    'p3': 0.91,   # Tonhao: 9% menor
    'p4': 1.08,   # Kiko: 8% maior
}

# arquivo original, LIMITE (a linha acima de ombro, gola, toalha e brinco),
# BASE da cabeca (queixo, ou a base da barba do Tonhao), e o meio dos olhos
# e o queixo (so para comparar o tamanho dos rostos no relatorio), no
# original de 1254 px
RETRATOS = [
    ('p1', 'Seu Bigode', 'Smug Elderly Gentleman Portrait.png', 650, 790, (810, 380), (820, 785)),
    ('p2', 'Dona Marlene', 'Dona Marlene’s Confident Floral Portrait.png', 690, 870, (835, 535), (910, 870)),
    ('p3', 'Tonhão', 'Boisterous Bearded Portrait with Towel.png', 620, 750, (805, 268), (780, 680)),
    ('p4', 'Kiko', 'Smirking Curly-Haired Portrait with Gold Chain.png', 700, 840, (825, 468), (830, 830)),
]


def caixa_da_cabeca(limpo, limite, base):
    """(esquerda, topo, direita, base) da cabeca no original."""
    a = limpo.getchannel('A').point(lambda v: 255 if v >= 128 else 0)
    x0, y0, x1, _ = a.crop((0, 0, a.width, limite)).getbbox()
    return x0, y0, x1, base


def posicao(caixa, fator):
    """Escala e deslocamento: a regua (maior medida da cabeca = CABECA_MAIOR,
    topo em CABECA_TOPO) e o fator aplicado em volta do centro da caixa da
    cabeca (meio horizontal em x 256, centro vertical onde a regua pos)."""
    x0, y0, x1, y1 = caixa
    s0 = CABECA_MAIOR / float(max(x1 - x0, y1 - y0))
    centro_y = CABECA_TOPO + (y1 - y0) * 0.5 * s0
    s = s0 * fator
    return s, CENTRO - (x0 + x1) * 0.5 * s, centro_y - (y0 + y1) * 0.5 * s


def alinhar(limpo, s, dx, dy):
    """O original escalado e deslocado, cortado no quadrado. Se o original
    acaba antes da base (escala pequena), NUNCA repete a ultima linha (fazia
    riscos verticais): ate BASE_DESCE px de falta, o personagem desce so o
    necessario; mais que isso, a faixa que falta e preenchida com a COR
    MEDIA da roupa naquela faixa, lisa, com uma transicao suave."""
    W, H = limpo.size
    falta = LADO - (dy + H * s)
    if 0 < falta <= BASE_DESCE:
        dy += falta + 0.5
        falta = 0
    reduzido = limpo.resize((round(W * s), round(H * s)), Image.LANCZOS)
    quadro = Image.new('RGBA', (LADO, LADO), (0, 0, 0, 0))
    quadro.alpha_composite(reduzido, (round(dx), round(dy)))
    if falta > 0:
        fim = round(dy) + reduzido.height          # a primeira linha vazia
        faixa = quadro.crop((0, max(0, fim - 24), LADO, fim))
        px = [p for p in faixa.getdata() if p[3] > 200]
        if px:
            media = tuple(sum(p[i] for p in px) // len(px) for i in range(3))
            ultima = quadro.crop((0, fim - 1, LADO, fim)).getchannel('A')
            # so embaixo de onde a roupa chega na ultima linha, com a borda
            # suavizada (a largura dela, borrada) e a cor lisa
            mascara = ultima.resize((LADO, LADO - fim)).filter(ImageFilter.GaussianBlur(4))
            cheio = Image.new('RGBA', (LADO, LADO - fim), media + (255,))
            cheio.putalpha(mascara)
            quadro.alpha_composite(cheio, (0, fim))
            # a costura: as ultimas 8 linhas do original misturam com a cor media
            for k in range(8):
                y = fim - 8 + k
                linha = quadro.crop((0, y, LADO, y + 1))
                lisa = Image.new('RGBA', (LADO, 1), media + (255,)); lisa.putalpha(linha.getchannel('A'))
                quadro.paste(Image.blend(linha, lisa, (k + 1) / 9.0), (0, y))
    return quadro, s, round(dx), round(dy)


def folga_no_circulo(limpo, caixa, limite, s, dx, dy):
    """A menor distancia da cabeca (pixels opacos nas linhas acima do
    LIMITE, e da caixa ate a BASE) a borda do circulo, em px do quadrado;
    negativa se algo sai."""
    x0, y0, x1, y1 = caixa
    a = limpo.getchannel('A').load()
    pior = 1e9
    for y in range(y0, y1, 2):
        xs = range(0, limpo.width, 2) if y < limite else range(x0, x1, 2)
        for x in xs:
            if a[x, y] < 128:
                continue
            px, py = x * s + dx, y * s + dy
            d = ((px - CENTRO) ** 2 + (py - CENTRO) ** 2) ** 0.5
            pior = min(pior, CENTRO - d)
    return pior


if __name__ == '__main__':
    origem, destino = sys.argv[1], sys.argv[2]
    for nome, quem, arquivo, limite, base, olhos, queixo in RETRATOS:
        _, limpo = limpar(os.path.join(origem, arquivo), 1254, 1254, ciano=20)
        caixa = caixa_da_cabeca(limpo, limite, base)
        fator = FATOR[nome]
        s, dx, dy = posicao(caixa, fator)
        folga = folga_no_circulo(limpo, caixa, limite, s, dx, dy)
        while folga < FOLGA_MINIMA and fator > 0.5:
            fator = round(fator - 0.01, 2)
            s, dx, dy = posicao(caixa, fator)
            folga = folga_no_circulo(limpo, caixa, limite, s, dx, dy)
        final, s, dx, dy = alinhar(limpo, s, dx, dy)
        final.save(os.path.join(destino, nome + '.png'), optimize=True)
        x0, y0, x1, y1 = [v * s for v in caixa]
        x0 += dx; x1 += dx; y0 += dy; y1 += dy
        rosto = ((queixo[0] - olhos[0]) ** 2 + (queixo[1] - olhos[1]) ** 2) ** 0.5 * s
        aviso = '' if fator == FATOR[nome] else '  (FATOR REDUZIDO de %.2f para caber)' % FATOR[nome]
        print('%s (%s): fator %.2f%s, escala final %.4f; olhos ao queixo %.1f px; folga ate o circulo %.1f px' %
              (nome, quem, fator, aviso, s, rosto, folga))
        print('    cabeca: x %.1f a %.1f, y %.1f a %.1f (%.1f x %.1f); margem esquerda %.1f, direita %.1f; '
              'meio em x %.1f e y %.1f; busto ate y %d' %
              (x0, x1, y0, y1, x1 - x0, y1 - y0, x0, LADO - x1, (x0 + x1) / 2, (y0 + y1) / 2,
               final.getchannel('A').getbbox()[3]))
