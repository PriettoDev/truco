"""O AMBIENTE em volta da mesa (assets/fundo/ambiente.png, 1920x1080, ou
ambiente_N.png, uma por assento) a partir do original grande, que fica
FORA do repositorio.

Cobre a tela inteira SEM DISTORCER: recorta no meio a maior janela 16:9
que cabe no original (o que sobra sai igual dos dois lados) e reduz com
LANCZOS.

DESLOCAMENTO (--descer N): a imagem desce N px da tela (o que tinha
atras da linha do topo aparece abaixo dela; o que sai embaixo ja ficava
atras da mesa). A faixa que sobra no topo e a parede escura de cima
ESTENDIDA: as N primeiras linhas da parede LISA (PAREDE_LISA, sem objeto)
espelhadas para cima e repetidas na largura (no meio a emenda e continua
por construcao, as tabuas verticais seguem), escurecendo aos poucos para
o alto. Onde ha objeto encostando no alto, ele termina na emenda, que
fica atras dos paineis do topo. Precisa de
pelo menos N linhas de parede no alto da arte. O jogo desenha a imagem parada, atras de tudo; o que ela mostra
de verdade (o resto fica atras do tampo e da linha do topo) esta em
assets/gabarito/ambiente_molde.png.

Uso: python3 gui/ferramentas/ambiente.py <original.png> assets/fundo/ambiente.png [--descer N]
"""
import sys
from PIL import Image

L_SAIDA, A_SAIDA = 1920, 1080

ESCURECE_TOPO = 0.25   # o alto da faixa estendida fica 25% mais escuro
PAREDE_LISA = (470, 1240)   # colunas (na saida) so de parede, sem objeto no alto


def descer(img, n):
    """Desce a imagem n px e estende a parede de cima no espaco que sobra."""
    if n <= 0:
        return img
    L, A = img.size
    out = Image.new('RGB', (L, A))
    out.paste(img.crop((0, 0, L, A - n)), (0, n))
    # so a parede LISA (sem objeto encostando no alto): espelhada e
    # repetida na largura; onde ha objeto ele termina na emenda, que fica
    # atras dos paineis do topo
    x0, x1 = PAREDE_LISA
    lisa = img.crop((x0, 0, x1, n)).transpose(Image.FLIP_TOP_BOTTOM)
    faixa = Image.new('RGB', (L, n))
    for x in range(x0 - (x1 - x0) * ((x0 + x1 - x0 - 1) // (x1 - x0)), L, x1 - x0):
        faixa.paste(lisa, (x, 0))
    # escurece do alto (25%) ate a emenda (0%), linha a linha
    escuro = Image.new('L', (1, n))
    for y in range(n):
        escuro.putpixel((0, y), int(255 * ESCURECE_TOPO * (1.0 - (y + 0.5) / n)))
    faixa = Image.composite(Image.new('RGB', (L, n)), faixa, escuro.resize((L, n)))
    out.paste(faixa, (0, 0))
    return out


if __name__ == '__main__':
    args = [a for a in sys.argv[1:] if not a.startswith('--')]
    n = int(sys.argv[sys.argv.index('--descer') + 1]) if '--descer' in sys.argv else 0
    if '--descer' in sys.argv:
        args.remove(str(n))
    origem, saida = args[0], args[1]
    im = Image.open(origem).convert('RGB')
    W, H = im.size
    # a maior janela 16:9 dentro do original, centrada
    if W * A_SAIDA > H * L_SAIDA:
        l = round(H * L_SAIDA / A_SAIDA); caixa = ((W - l) // 2, 0, (W - l) // 2 + l, H)
    else:
        a = round(W * A_SAIDA / L_SAIDA); caixa = (0, (H - a) // 2, W, (H - a) // 2 + a)
    out = descer(im.crop(caixa).resize((L_SAIDA, A_SAIDA), Image.LANCZOS), n)
    out.save(saida, optimize=True)
    print('original %d x %d; recorte %s (%d x %d); descendo %d px; salvo %s %s' %
          (W, H, caixa, caixa[2] - caixa[0], caixa[3] - caixa[1], n, saida, out.size))
