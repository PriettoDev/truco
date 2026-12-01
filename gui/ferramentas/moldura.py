"""A MOLDURA FINA dos tres paineis do topo da partida (assets/ui/moldura_fina.png,
480 x 480, 9 fatias) a partir do original (moldura de madeira sobre preto,
com o miolo preto; fica FORA do repositorio).

  1. RECORTE pela geometria do preto, nunca por cor global: o preto de
     FORA sai por preenchimento a partir das bordas e o de DENTRO por
     preenchimento a partir do centro (o escuro da madeira nao encosta em
     nenhum dos dois). Fica a madeira, o fio dourado e as tachinhas. O
     preenchimento e feito numa reducao (TRABALHO px) para caber em
     Python; a erosao de 1 px ali tira a franja escura, e a reducao final
     para 480 da a suavizacao de ~1 px;
  2. a cor do objeto e puxada para dentro do transparente (a borda nunca
     puxa o preto ao esticar ou ao filtrar);
  3. COR: a MADEIRA vai para o caramelo do ui/quadro.png (matiz, saturacao
     e brilho medianos dele, MADEIRA_ALVO); o DOURADO (fio e tachinhas:
     matiz de 34 a 72 graus, saturado e claro) fica como esta, com uma
     transicao suave entre os dois;
  4. mede a FAIXA (espessura da madeira, do lado de fora ate o fim do fio
     dourado) e a FATIA dos cantos (a tachinha e a curva de dentro
     inteiras), que vao para TEMA_MOLDURA_FINA_* em tema.h.

Uso: python3 gui/ferramentas/moldura.py <original.png> assets/ui/moldura_fina.png
"""
import colorsys
import sys
from PIL import Image, ImageChops, ImageDraw, ImageFilter

LADO = 480
TRABALHO = 1254          # px da reducao onde o recorte e feito
PRETO = 24               # canal maximo do preto de fora e de dentro
MADEIRA_ALVO = (26.0 / 360.0, 0.77, 0.70)   # o caramelo do ui/quadro.png (mediana medida)
MADEIRA_ORIGEM = (22.0 / 360.0, 0.93, 0.80)  # o laranja do original (mediana medida)


def preenchido(escuro, sementes):
    """255 onde o escuro esta ligado a alguma semente."""
    m = escuro.copy()
    for p in sementes:
        if m.getpixel(p) == 255:
            ImageDraw.floodfill(m, p, 128)
    return m.point(lambda v: 255 if v == 128 else 0)


def dourado(h, s, v):
    """Peso do dourado (fio e tachinhas): 1 no dourado, 0 na madeira."""
    graus = h * 360.0
    def passo(a, b, x):
        t = min(1.0, max(0.0, (x - a) / (b - a)))
        return t * t * (3 - 2 * t)
    return passo(30.0, 38.0, graus) * (1.0 - passo(70.0, 78.0, graus)) * passo(0.35, 0.50, s) * passo(0.45, 0.60, v)


def ajustar_cor(im):
    px = im.load()
    W, H = im.size
    dh = MADEIRA_ALVO[0] - MADEIRA_ORIGEM[0]
    ks, kv = MADEIRA_ALVO[1] / MADEIRA_ORIGEM[1], MADEIRA_ALVO[2] / MADEIRA_ORIGEM[2]
    for y in range(H):
        for x in range(W):
            r, g, b, a = px[x, y]
            if a == 0:
                continue
            h, s, v = colorsys.rgb_to_hsv(r / 255.0, g / 255.0, b / 255.0)
            w = 1.0 - dourado(h, s, v)   # quanto e madeira
            h2, s2, v2 = (h + dh * w) % 1.0, s * (1 + (ks - 1) * w), v * (1 + (kv - 1) * w)
            r2, g2, b2 = colorsys.hsv_to_rgb(h2, min(1.0, s2), min(1.0, v2))
            px[x, y] = (int(r2 * 255 + 0.5), int(g2 * 255 + 0.5), int(b2 * 255 + 0.5), a)
    return im


def sangria(rgb, alfa, passos=12):
    duro = alfa.point(lambda v: 255 if v > 0 else 0)
    cor = rgb
    for _ in range(passos):
        media = Image.blend(cor.filter(ImageFilter.MaxFilter(3)), cor.filter(ImageFilter.MinFilter(3)), 0.5)
        cor = Image.composite(cor, media, duro)
        duro = duro.filter(ImageFilter.MaxFilter(3))
    return cor


def medir(alfa):
    """FAIXA: do lado de fora ate o fim da parte opaca na linha do meio;
    FATIA: ate onde a curva de dentro do canto termina (a primeira linha a
    partir do topo em que o buraco ja e reto) mais a folga da tachinha."""
    W, H = alfa.size
    a = alfa.load()
    meio = H // 2
    fora = next(x for x in range(W) if a[x, meio] > 128)
    dentro = next(x for x in range(fora, W) if a[x, meio] <= 128)
    faixa = dentro - fora
    # o buraco nas linhas de cima: onde comeca o transparente de dentro
    reto = None
    for y in range(faixa, H // 2):
        inicio = next((x for x in range(fora, W // 2) if a[x, y] <= 128), None)
        if inicio is not None and abs(inicio - dentro) <= 1:
            reto = y
            break
    return fora, faixa, reto


if __name__ == '__main__':
    origem, saida = sys.argv[1], sys.argv[2]
    im = Image.open(origem).convert('RGB')
    im = im.resize((TRABALHO, round(TRABALHO * im.height / im.width)), Image.LANCZOS)
    W, H = im.size
    r, g, b = im.split()
    escuro = ImageChops.lighter(ImageChops.lighter(r, g), b).point(lambda v: 255 if v <= PRETO else 0)
    borda = [(x, 0) for x in range(W)] + [(x, H - 1) for x in range(W)] + [(0, y) for y in range(H)] + [(W - 1, y) for y in range(H)]
    fora = preenchido(escuro, borda)
    dentro = preenchido(escuro, [(W // 2, H // 2)])
    obj = ImageChops.invert(ImageChops.lighter(fora, dentro))
    obj = obj.filter(ImageFilter.MinFilter(3))          # 1 px: a franja escura
    caixa = obj.getbbox()
    rgb = sangria(im, obj).crop(caixa).resize((LADO, LADO), Image.LANCZOS)
    alfa = obj.crop(caixa).resize((LADO, LADO), Image.LANCZOS)
    out = rgb.convert('RGBA')
    out.putalpha(alfa)
    out = ajustar_cor(out)
    out.save(saida, optimize=True)
    borda_fora, faixa, reto = medir(alfa)
    print('recorte %s em %d px; saida %d x %d' % (caixa, TRABALHO, LADO, LADO))
    print('faixa da madeira: %d px (do lado de fora %d ao buraco); a curva de dentro do canto acaba em y %s' %
          (faixa, borda_fora, reto))
