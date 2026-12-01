"""O AMBIENTE em volta da mesa: assets/fundo/ambiente.png (assento 0) e
ambiente_1.png a ambiente_3.png (um por assento), 1920x1080, a partir dos
originais grandes, que ficam FORA do repositorio.

Cobre a tela inteira SEM DISTORCER: recorta no meio a maior janela 16:9
que cabe no original (o que sobra sai igual dos dois lados) e reduz com
LANCZOS.

DESLOCAMENTO (PAREDES, em px da tela; a referencia e a parede 0: a linha
entre a parede e o piso cai perto da mesma altura em todas, y ~240):
  - positivo: a imagem DESCE (o que estava atras da linha do topo aparece
    abaixo dela; o que sai embaixo ja ficava atras da mesa). A faixa que
    sobra no topo e a parede escura ESTENDIDA: as primeiras linhas da
    parede LISA (colunas sem objeto no alto) espelhadas para cima e
    repetidas na largura, escurecendo para o alto. Onde ha objeto
    encostando no alto, ele termina na emenda, atras dos paineis do topo;
  - negativo: a imagem SOBE. A faixa que sobra embaixo e o chao escuro
    ESTENDIDO: as ultimas linhas espelhadas para baixo (a emenda e
    continua por construcao) e escurecendo; fica atras da mesa.

O tratamento de fundo (desfoque, saturacao, brilho) e a sombra da mesa sao
do jogo (TEMA_AMBIENTE_*, TEMA_SOMBRA_MESA_*), nao deste script. O que cada
imagem mostra de verdade esta em assets/gabarito/ambiente_molde.png.

Uso: python3 gui/ferramentas/ambiente.py <pasta dos originais> assets/fundo
     (gera as quatro, com os deslocamentos de PAREDES)
     python3 gui/ferramentas/ambiente.py <original.png> <saida.png> [--descer N]
     (uma so, para testar outro deslocamento; N negativo sobe)
"""
import os
import sys
from PIL import Image

L_SAIDA, A_SAIDA = 1920, 1080

# arquivo de saida: (original, deslocamento em px da tela, colunas de parede lisa)
PAREDES = {
    'ambiente.png':   ('magnific_music-wall-background-no-table_cp7qhQF0eP.png', 75, (470, 1240)),
    'ambiente_1.png': ('magnific_warm-boteco-storage-wall_1loz8mSr4r.png', 0, (400, 1300)),
    # piso a ~31% do topo (y 337): subindo 50 ele fica em y 287 e as camisas, a porta e a palmeira
    # ainda aparecem (escolha de 28/11/2026, entre sem, sobe 50 e sobe 95)
    'ambiente_2.png': ('magnific_painterly-brazilian-boteco-billiards-room_fHW4JrECDY.png', -50, (650, 1370)),
    # o canto do piso e bem mais baixo (y 385): subindo 110 ele chega perto da referencia (y 275);
    # escolha de 28/11/2026
    'ambiente_3.png': ('magnific_warm-boteco-corner-at-night_gOaM7rLSXO.png', -110, (860, 1380)),
}
ESCURECE_PONTA = 0.25   # a ponta da faixa estendida fica 25% mais escura


def escurecer_para(faixa, para_cima):
    """Escurece a faixa aos poucos: 0 na emenda, ESCURECE_PONTA na ponta."""
    L, n = faixa.size
    escuro = Image.new('L', (1, n))
    for y in range(n):
        t = (y + 0.5) / n
        escuro.putpixel((0, y), int(255 * ESCURECE_PONTA * ((1.0 - t) if para_cima else t)))
    return Image.composite(Image.new('RGB', (L, n)), faixa, escuro.resize((L, n)))


def deslocar(img, n, lisa):
    if n == 0:
        return img
    L, A = img.size
    out = Image.new('RGB', (L, A))
    if n > 0:   # desce: a parede lisa espelhada e repetida no topo
        out.paste(img.crop((0, 0, L, A - n)), (0, n))
        x0, x1 = lisa
        pedaco = img.crop((x0, 0, x1, n)).transpose(Image.FLIP_TOP_BOTTOM)
        faixa = Image.new('RGB', (L, n))
        x = x0 - (x1 - x0) * ((x0 + (x1 - x0) - 1) // (x1 - x0))
        while x < L:
            faixa.paste(pedaco, (x, 0))
            x += x1 - x0
        out.paste(escurecer_para(faixa, True), (0, 0))
    else:       # sobe: o chao de baixo espelhado para baixo
        n = -n
        out.paste(img.crop((0, n, L, A)), (0, 0))
        faixa = img.crop((0, A - n, L, A)).transpose(Image.FLIP_TOP_BOTTOM)
        out.paste(escurecer_para(faixa, False), (0, A - n))
    return out


def gerar(origem, n, lisa):
    im = Image.open(origem).convert('RGB')
    W, H = im.size
    # a maior janela 16:9 dentro do original, centrada
    if W * A_SAIDA > H * L_SAIDA:
        l = round(H * L_SAIDA / A_SAIDA); caixa = ((W - l) // 2, 0, (W - l) // 2 + l, H)
    else:
        a = round(W * A_SAIDA / L_SAIDA); caixa = (0, (H - a) // 2, W, (H - a) // 2 + a)
    return deslocar(im.crop(caixa).resize((L_SAIDA, A_SAIDA), Image.LANCZOS), n, lisa)


if __name__ == '__main__':
    args = [a for a in sys.argv[1:] if not a.startswith('--')]
    if '--descer' in sys.argv:
        n = int(sys.argv[sys.argv.index('--descer') + 1])
        args = [a for a in args if a != str(n)]
        saida = args[1]
        lisa = PAREDES.get(os.path.basename(saida), (None, 0, (470, 1240)))[2]
        gerar(args[0], n, lisa).save(saida, optimize=True)
        print('%s: descendo %d px' % (saida, n))
    else:
        pasta, destino = args[0], args[1]
        for arq, (nome, n, lisa) in PAREDES.items():
            gerar(os.path.join(pasta, nome), n, lisa).save(os.path.join(destino, arq), optimize=True)
            print('%-15s %s, %s %d px' % (arq, nome, 'descendo' if n >= 0 else 'subindo', abs(n)))
