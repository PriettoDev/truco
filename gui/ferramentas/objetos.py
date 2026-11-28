"""OS 4 OBJETOS DA MESA pintados (assets/objetos/*.png) a partir dos
originais (objeto sobre fundo preto liso, FORA do repositorio).

  1. RECORTE pelo fundo ligado a BORDA (preenchimento a partir das bordas,
     so por pixels quase pretos), nunca por cor global: o escuro de dentro
     do objeto (a garrafa, o pe da tigela, as sombras pintadas) nao e
     tocado, porque nao encosta no fundo;
  2. so a ILHA principal (a que tem mais area);
  3. sem FRANJA escura: o contorno sai EROSAO px para dentro; na faixa da
     borda (FRANJA px) sai o pixel muito mais escuro que o interior ao lado
     (FRANJA_RAZAO); o alfa e borrado SUAVE px (a borda macia cai sobre a
     cor do objeto);
  4. os pixels transparentes recebem a cor do objeto ao lado (sangria):
     com mipmaps, a borda nunca puxa o preto do fundo;
  5. COR: brilho e saturacao por objeto (AJUSTES), para nao sumirem no
     caramelo do tampo;
  6. ENCAIXE como a silhueta do gabarito (assets/gabarito/objeto_*.png):
     vale a ALTURA (a arte ocupa a altura inteira, base na borda de baixo,
     topo na de cima) e fica centrada na largura do arquivo. O jogo poe a
     imagem no eixo projetado do objeto (objetos_mesa.c, imagem_no_eixo):
     base no mesmo ponto e mesmo tamanho na mesa do solido em codigo.

Uso: python3 gui/ferramentas/objetos.py <pasta dos originais> assets/objetos
"""
import os
import sys
from PIL import Image, ImageChops, ImageDraw, ImageEnhance, ImageFilter, ImageMath

# nome do original, arquivo de saida e tamanho (assets/LEIAME.md)
OBJETOS = [
    ('Painterly Amber Beer on Black.png', 'copo.png', (622, 1024)),
    ('Painterly Terracotta Bowl of Peanuts.png', 'petisqueira.png', (1463, 1024)),
    ('Painterly Amber Beer Bottle.png', 'garrafa.png', (278, 1024)),
    ('Painterly Lime Wedges on a Ceramic Saucer.png', 'prato_limao.png', (1782, 1024)),
]
# (brilho, saturacao) de cada objeto: 1.0 = como foi pintado
AJUSTES = {
    'copo.png': (1.0, 1.0),
    'petisqueira.png': (1.0, 1.0),
    'garrafa.png': (1.0, 1.0),
    'prato_limao.png': (1.0, 1.0),
}
FUNDO = 12      # canal maximo do fundo (o pe da garrafa nunca fica abaixo de 35)
EROSAO = 2      # px (no original) tirados do contorno: a franja
SUAVE = 1.0     # px de borrao do alfa (antialias)
SANGRIA = 24    # px de cor do objeto puxada para dentro do transparente
FRANJA = 4      # px da borda onde se procura franja escura
MOLDURA = 16    # px de preto em volta do original antes do recorte
FRANJA_RAZAO = 0.45   # mais escuro que isso do interior ao lado = franja


def fundo_pela_borda(im):
    """255 no fundo: os pixels quase pretos LIGADOS a borda."""
    W, H = im.size
    escuro = im.convert('RGB').point(lambda v: 255 if v <= FUNDO else 0)
    r, g, b = escuro.split()
    escuro = ImageChops.multiply(ImageChops.multiply(r, g), b)   # os tres canais escuros
    m = escuro.copy()
    borda = [(x, 0) for x in range(W)] + [(x, H - 1) for x in range(W)] + \
            [(0, y) for y in range(H)] + [(W - 1, y) for y in range(H)]
    for p in borda:
        if m.getpixel(p) == 255:
            ImageDraw.floodfill(m, p, 128)
    return m.point(lambda v: 255 if v == 128 else 0)


def ilha_principal(obj):
    """So o pedaco ligado ao ponto mais 'dentro' do objeto (o centro da
    maior caixa) - pontos soltos fora."""
    x0, y0, x1, y1 = obj.getbbox()
    W, H = obj.size
    cx, cy = (x0 + x1) // 2, (y0 + y1) // 2
    # o centro da caixa pode cair num vao: procura o pixel do objeto mais perto
    for r in range(0, max(W, H)):
        achou = None
        for dx in range(-r, r + 1):
            for dy in (-r, r):
                for x, y in ((cx + dx, cy + dy), (cx + dy, cy + dx)):
                    if 0 <= x < W and 0 <= y < H and obj.getpixel((x, y)) == 255:
                        achou = (x, y)
                        break
                if achou:
                    break
            if achou:
                break
        if achou:
            break
    m = obj.copy()
    ImageDraw.floodfill(m, achou, 128)
    return m.point(lambda v: 255 if v == 128 else 0)


def sangria(rgb, alfa):
    """Cor do objeto para dentro do transparente: repete a cor da borda,
    1 px por passo."""
    duro = alfa.point(lambda v: 255 if v > 0 else 0)
    cor = rgb
    for _ in range(SANGRIA):
        maior = cor.filter(ImageFilter.MaxFilter(3))
        menor = cor.filter(ImageFilter.MinFilter(3))
        media = Image.blend(maior, menor, 0.5)
        cor = Image.composite(cor, media, duro)
        duro = duro.filter(ImageFilter.MaxFilter(3))
    return cor


def sem_franja(im, duro):
    """Tira da faixa da borda (FRANJA px) o pixel muito mais escuro que o
    interior logo ao lado: a sobra de fundo ou um risco escuro colado ao
    contorno. A borda escura de um objeto escuro (a garrafa) tem o tom do
    interior e fica."""
    dentro = duro
    for _ in range(FRANJA):
        dentro = dentro.filter(ImageFilter.MinFilter(3))
    banda = ImageChops.subtract(duro, dentro)
    lum = im.convert('L')
    # brilho medio do interior perto de cada pixel (so do interior)
    soma = ImageChops.multiply(lum, dentro).filter(ImageFilter.BoxBlur(10))
    peso = dentro.filter(ImageFilter.BoxBlur(10))
    # l < RAZAO * (soma / peso), sem divisao: l * peso * 100 < soma * RAZAO * 100
    r = int(round(FRANJA_RAZAO * 100))
    escuro = ImageMath.lambda_eval(
        lambda a: a['convert']((a['l'] * a['p'] * 100 < a['s'] * r) * 255, 'L'),
        l=lum, s=soma, p=peso)
    corte = ImageChops.multiply(banda, escuro)
    return ImageChops.subtract(duro, corte), sum(1 for v in corte.getdata() if v)


def recortar(origem):
    im = Image.open(origem).convert('RGB')
    # moldura preta: o objeto que encosta na beirada do original (a tigela,
    # o prato) tambem perde a franja ali (na beirada, a erosao do PIL
    # repetiria o pixel da borda) e o fundo continua ligado em volta
    com_moldura = Image.new('RGB', (im.width + 2 * MOLDURA, im.height + 2 * MOLDURA), (0, 0, 0))
    com_moldura.paste(im, (MOLDURA, MOLDURA))
    im = com_moldura
    obj = ImageChops.invert(fundo_pela_borda(im))
    obj = ilha_principal(obj)
    # o vao de dentro (escuro que nao toca a borda) ja e objeto; a erosao
    # tira a franja e o borrao faz o antialias por dentro dela
    duro = obj.filter(ImageFilter.MinFilter(2 * EROSAO + 1))
    duro, tirados = sem_franja(im, duro)
    print('  %s: franja escura, %d px tirados' % (os.path.basename(origem), tirados))
    alfa = duro.filter(ImageFilter.GaussianBlur(SUAVE))
    alfa = ImageChops.multiply(alfa, obj)   # nada fora do objeto original
    rgb = sangria(im, duro)
    out = rgb.convert('RGBA')
    out.putalpha(alfa)
    return out


def ajustar(im, brilho, saturacao):
    if brilho == 1.0 and saturacao == 1.0:
        return im
    a = im.getchannel('A')
    rgb = ImageEnhance.Brightness(im.convert('RGB')).enhance(brilho)
    rgb = ImageEnhance.Color(rgb).enhance(saturacao)
    out = rgb.convert('RGBA')
    out.putalpha(a)
    return out


def encaixar(im, L, A):
    """Vale a altura: a parte opaca ocupa a altura inteira (base embaixo) e
    fica centrada na largura. Se ficar um pouco mais larga que o arquivo,
    a largura encolhe para caber (sem cortar os lados)."""
    caixa = im.getchannel('A').point(lambda v: 255 if v > 8 else 0).getbbox()
    parte = im.crop(caixa)
    k = A / float(parte.height)
    prop = parte.width / float(parte.height)
    w = max(1, round(parte.width * k))
    # um pouco mais larga que o arquivo: estreita so a largura (ate ~3%,
    # invisivel) em vez de cortar os lados; mais estreita: centrada
    if w > L:
        w = L
    parte = parte.resize((w, A), Image.LANCZOS)
    out = Image.new('RGBA', (L, A), (0, 0, 0, 0))
    # a cor do transparente em volta: a da beirada (sem preto nos mipmaps)
    fundo = sangria_canvas(parte, L, A)
    out.paste(fundo, (0, 0))
    out.alpha_composite(parte, ((L - w) // 2, 0))
    return out, w, prop


def sangria_canvas(parte, L, A):
    """Fundo transparente do arquivo com a cor da beirada da arte."""
    base = Image.new('RGBA', (L, A), (0, 0, 0, 0))
    base.paste(parte.convert('RGB').resize((1, 1), Image.BOX).resize((L, A)), (0, 0))
    base.putalpha(0)
    return base


if __name__ == '__main__':
    pasta, saida = sys.argv[1], sys.argv[2]
    for nome, arq, (L, A) in OBJETOS:
        im = recortar(os.path.join(pasta, nome))
        im = ajustar(im, *AJUSTES[arq])
        out, w, prop = encaixar(im, L, A)
        out.save(os.path.join(saida, arq), optimize=True)
        print('%-16s %4d x %4d; arte na altura inteira com %d px de largura (proporcao %.3f, a do gabarito %.3f)%s' %
              (arq, L, A, w, prop, L / float(A), '  (largura ajustada %.1f%%)' % ((prop * A / L - 1) * 100) if prop * A > L + 0.5 else ''))
