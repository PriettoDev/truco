"""Limpeza padrao das artes recortadas (vale para as proximas):
  1. corta a nevoa: alfa abaixo de 128 sai, o corpo fica opaco (o gerador
     entrega o corpo com 252-253);
  2. tira a franja: 'erosao' px da borda para dentro;
  3. fica so com as ilhas grandes (pontos soltos fora);
  4. ANTIALIAS: borra o alfa com raio 'suave' px. Como a erosao foi maior
     que o borrao, a borda macia cai sobre pixels do corpo (sem puxar a
     cor da franja de fora);
  5. opcional: abaixo de base_y1 o alfa ORIGINAL (esfumado intencional),
     misturando entre base_y0 e base_y1;
  6. opcional ('ciano' px, os retratos): a FRANJA COLORIDA que o gerador
     deixa DENTRO da parte opaca (uma faixa azul-esverdeada de 10 a 15 px
     no contorno, sobra do fundo) sai: perto da borda, pixel com verde e
     azul bem acima do vermelho e parecidos entre si vira transparente.
     Roupa azul de verdade tem pouco verde e fica;
  7. reduz com LANCZOS (o Pillow reduz RGBA premultiplicado).
Uso: python3 limpar_arte.py <original> <saida> <L> <A> [base_y0 base_y1]"""
import sys
from collections import deque
from PIL import Image, ImageFilter, ImageChops

def mascara_ciano(im, limiar=35):
    """255 onde o pixel e azul-esverdeado (a franja), 0 no resto."""
    r, g, b, _ = im.split()
    gr = ImageChops.subtract(g, r).point(lambda v: 255 if v > limiar else 0)
    br = ImageChops.subtract(b, r).point(lambda v: 255 if v > limiar else 0)
    parecidos = ImageChops.difference(g, b).point(lambda v: 255 if v < 70 else 0)
    return ImageChops.multiply(ImageChops.multiply(gr, br), parecidos)

def limpar(src, L, A, erosao=2, suave=1.0, base=None, minimo=0.002, ciano=0):
    im = Image.open(src).convert('RGBA'); W, H = im.size
    a = im.getchannel('A')
    # nevoa abaixo de 16 em rampa (so importa para o esfumado da base)
    a1 = a.point(lambda v: 0 if v < 6 else int(v * (v - 6) / 10) if v < 16 else v)
    duro = a.point(lambda v: 255 if v >= 128 else 0).filter(ImageFilter.MinFilter(2 * erosao + 1))
    # ilhas numa versao reduzida
    F = max(1, min(W, H) // 600); w, h = W // F, H // F
    pq = duro.resize((w, h), Image.BOX).point(lambda v: 1 if v >= 128 else 0); px = pq.load()
    rot = [[0] * w for _ in range(h)]; comps = []
    for y in range(h):
        for x in range(w):
            if px[x, y] and not rot[y][x]:
                n = len(comps) + 1; q = deque([(x, y)]); rot[y][x] = n; area = 0
                while q:
                    cx, cy = q.popleft(); area += 1
                    for nx, ny in ((cx+1, cy), (cx-1, cy), (cx, cy+1), (cx, cy-1)):
                        if 0 <= nx < w and 0 <= ny < h and px[nx, ny] and not rot[ny][nx]:
                            rot[ny][nx] = n; q.append((nx, ny))
                comps.append(area)
    total = sum(comps)
    manter = {i + 1 for i, c in enumerate(comps) if c >= minimo * total}
    porta = Image.new('L', (w, h), 0); pp = porta.load()
    for y in range(h):
        for x in range(w):
            if rot[y][x] in manter: pp[x, y] = 255
    portaBase = porta
    for _ in range(8):   # o esfumado vai ~40 px alem do corpo: a porta dele cresce ~32 px
        portaBase = portaBase.filter(ImageFilter.MaxFilter(5))
    portaBase = portaBase.resize((W, H), Image.NEAREST)
    porta = porta.resize((W, H), Image.NEAREST).filter(ImageFilter.MaxFilter(2 * F + 3))
    duro = ImageChops.multiply(duro, porta)
    if ciano:
        # a faixa da borda (ate 'ciano' px para dentro) e, nela, o ciano
        dentro = duro
        for _ in range(max(1, ciano // 2)):
            dentro = dentro.filter(ImageFilter.MinFilter(5))
        banda = ImageChops.subtract(duro, dentro)
        corte = ImageChops.multiply(banda, mascara_ciano(im))
        # sai o ciano e mais 1 px em volta (a transicao ainda puxa a cor)
        corte = corte.filter(ImageFilter.MaxFilter(3))
        duro = ImageChops.subtract(duro, corte)
        print('  franja ciano: %d px tirados' % sum(1 for v in corte.getdata() if v))
    macio = duro.filter(ImageFilter.GaussianBlur(suave))
    if base:
        y0, y1 = base
        orig = ImageChops.multiply(a1, portaBase)
        peso = Image.new('L', (W, H)); pw = peso.load()
        for y in range(H):
            t = 0 if y <= y0 else 255 if y >= y1 else int(255 * (y - y0) / (y1 - y0))
            for x in range(W): pw[x, y] = t
        # no esfumado vale o maior dos dois: o original nunca e cortado
        macio = Image.composite(ImageChops.lighter(orig, macio), macio, peso)
    limpo = im.copy(); limpo.putalpha(macio)
    print('%s: ilhas %d, mantidas %d' % (src.split('/')[-1], len(comps), len(manter)))
    return limpo.resize((L, A), Image.LANCZOS), limpo

if __name__ == '__main__':
    src, saida, L, A = sys.argv[1], sys.argv[2], int(sys.argv[3]), int(sys.argv[4])
    base = (int(sys.argv[5]), int(sys.argv[6])) if len(sys.argv) > 6 and sys.argv[5] != '-' else None
    ciano = int(sys.argv[7]) if len(sys.argv) > 7 else 0   # ex.: '- - 20' so a franja ciano
    final, _ = limpar(src, L, A, base=base, ciano=ciano)
    final.save(saida, optimize=True)
    print('salvo', saida, final.size, final.getchannel('A').getbbox())
