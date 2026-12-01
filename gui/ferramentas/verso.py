"""O VERSO DAS CARTAS (assets/ui/verso_carta.png, 400x600) a partir do
original (a carta pintada sobre fundo preto, 4096x6144, que fica FORA do
repositorio). Hoje o verso e o VINHO (campo vinho com losangos e a pegada
de pato dourada); o verde anterior sai do mesmo processo.

O fundo preto sai pela GEOMETRIA, nao pela cor:
  1. as bordas da carta e as do campo do meio (onde a borda creme acaba)
     medidas em varias linhas e colunas longe dos cantos;
  2. o recorte apara a franja escura da beirada (APARA px) e iguala a
     borda creme dos dois lados (o lado com mais creme perde a diferenca);
  3. reduz com LANCZOS para 400x600 (a carta do jogo e 2:3; a diferenca
     de escala entre largura e altura fica abaixo de 1%, invisivel);
  4. a forma final e a da carta do JOGO: o retangulo de cantos
     arredondados das faces (DrawRectangleRounded com 0,12: raio de 6% da
     largura), com 1 px de suavizacao: verso e frente tem o mesmo contorno.

O jogo carrega o verso com mipmaps e filtro trilinear (recursos.c): ele
aparece grande na mao e pequeno nos leques de longe.

Uso: python3 gui/ferramentas/verso.py <original.png> assets/ui/verso_carta.png
"""
import math
import sys
from PIL import Image

L_SAIDA, A_SAIDA = 400, 600
RAIO_CANTO = 0.06 * L_SAIDA   # o DrawRectangleRounded(area, 0.12, ...) das faces
APARA = 3                     # px do original: a franja escura da beirada


def lum(p):
    return 0.299 * p[0] + 0.587 * p[1] + 0.114 * p[2]


def campo(p):
    """O campo do meio da arte, escuro: o creme (e o friso dourado) acaba
    onde ele comeca. Vale para o campo VERDE e para o VINHO; a sombra
    marrom do friso (pouco azul) nao conta."""
    if lum(p) >= 120:
        return False
    verde = p[1] > p[0] + 15 and p[1] > p[2] - 10
    vinho = p[0] > p[1] + 50 and p[2] > p[1] * 0.8
    return verde or vinho


def mediana(v):
    v = sorted(v)
    return v[len(v) // 2]


def medir(px, W, H):
    """Bordas da carta e do campo, pela mediana de linhas e colunas do meio
    de cada lado (longe dos cantos arredondados)."""
    linhas = range(int(H * 0.30), int(H * 0.72), max(1, H // 30))
    colunas = range(int(W * 0.32), int(W * 0.68), max(1, W // 30))
    esq, dir_, ce, cd = [], [], [], []
    for y in linhas:
        l = next(x for x in range(W) if lum(px[x, y]) > 40)
        r = next(x for x in range(W - 1, -1, -1) if lum(px[x, y]) > 40)
        esq.append(l); dir_.append(r)
        ce.append(next(x for x in range(l, W) if campo(px[x, y])))
        cd.append(next(x for x in range(r, -1, -1) if campo(px[x, y])))
    cima, baixo, cc, cb = [], [], [], []
    for x in colunas:
        t = next(y for y in range(H) if lum(px[x, y]) > 40)
        b = next(y for y in range(H - 1, -1, -1) if lum(px[x, y]) > 40)
        cima.append(t); baixo.append(b)
        cc.append(next(y for y in range(t, H) if campo(px[x, y])))
        cb.append(next(y for y in range(b, -1, -1) if campo(px[x, y])))
    return ((mediana(esq), mediana(cima), mediana(dir_), mediana(baixo)),
            (mediana(ce), mediana(cc), mediana(cd), mediana(cb)))


def mascara():
    """O retangulo de cantos arredondados das faces, 1 px de suavizacao."""
    a = Image.new('L', (L_SAIDA, A_SAIDA))
    ap = a.load()
    r = RAIO_CANTO
    meio_l, meio_a = L_SAIDA / 2.0, A_SAIDA / 2.0
    for y in range(A_SAIDA):
        for x in range(L_SAIDA):
            # distancia com sinal ate o retangulo arredondado (negativa dentro)
            qx = abs(x + 0.5 - meio_l) - (meio_l - r)
            qy = abs(y + 0.5 - meio_a) - (meio_a - r)
            d = math.hypot(max(qx, 0.0), max(qy, 0.0)) + min(max(qx, qy), 0.0) - r
            v = 0.5 - d
            ap[x, y] = 255 if v >= 1 else (0 if v <= 0 else int(255 * v))
    return a


if __name__ == '__main__':
    origem, saida = sys.argv[1], sys.argv[2]
    im = Image.open(origem).convert('RGB')
    W, H = im.size
    (l, t, r, b), (gl, gt, gr, gb) = medir(im.load(), W, H)
    print('carta: x %d..%d  y %d..%d (%d x %d); creme: esquerda %d, direita %d, cima %d, baixo %d' %
          (l, r, t, b, r - l + 1, b - t + 1, gl - l, r - gr, gt - t, b - gb))
    # O CANTO pintado pode ser mais redondo que o das faces: o preto de fora
    # dele apareceria dentro da mascara. Pela diagonal, o raio da arte; o
    # recorte entra o bastante (em todos os lados, igual) para o arco dela
    # ficar fora do arco da mascara, mais 1 px de folga na saida.
    px = im.load()
    k = mediana([next(k for k in range(2000) if lum(px[cx + sx * k, cy + sy * k]) > 40)
                 for cx, cy, sx, sy in ((l, t, 1, 1), (r, t, -1, 1), (l, b, 1, -1), (r, b, -1, -1))])
    raio_arte = k / (1.0 - math.sqrt(0.5))              # px do original
    escala = L_SAIDA / float(r - l + 1)
    sobra = (raio_arte * escala - RAIO_CANTO) * (math.sqrt(2) - 1) / math.sqrt(2)
    canto = int(math.ceil(max(0.0, sobra + 1.0) / escala))   # px do original
    print('canto da arte: raio %.0f px (%.1f na saida, o das faces %.0f); o recorte entra mais %d px em cada lado' %
          (raio_arte, raio_arte * escala, RAIO_CANTO, canto))
    # apara a franja (e o canto) e iguala o creme dos dois lados (o maior
    # perde a diferenca)
    l += APARA + canto; r -= APARA + canto; t += APARA + canto; b -= APARA + canto
    ce, cd, cc, cb = gl - l, r - gr, gt - t, b - gb
    if ce > cd: l += ce - cd
    else: r -= cd - ce
    if cc > cb: t += cc - cb
    else: b -= cb - cc
    caixa = (l, t, r + 1, b + 1)
    sx, sy = L_SAIDA / float(caixa[2] - caixa[0]), A_SAIDA / float(caixa[3] - caixa[1])
    out = im.crop(caixa).resize((L_SAIDA, A_SAIDA), Image.LANCZOS).convert('RGBA')
    out.putalpha(mascara())
    out.save(saida, optimize=True)
    creme_l, creme_a = (gl - l) * sx, (gt - t) * sy
    print('recorte %s; escala %.5f x %.5f (diferenca %.2f%%); creme na saida: lados %.1f px, cima e baixo %.1f px' %
          (caixa, sx, sy, abs(sx / sy - 1) * 100, creme_l, creme_a))
    print('salvo', saida, out.size, 'canto de raio %.0f px (o das faces)' % RAIO_CANTO)
