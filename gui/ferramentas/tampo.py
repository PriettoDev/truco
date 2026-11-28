"""O TAMPO DA MESA (assets/fundo/tampo_mesa.png, 2048x2048) a partir do
original (o disco pintado sobre fundo preto, 5016x5016, que fica FORA do
repositorio).

O fundo preto sai pela GEOMETRIA, nao pela cor (o aro escuro da madeira
seria confundido com o preto):
  1. 720 raios do centro da imagem ate a borda do disco (o primeiro ponto
     claro vindo de fora) e um circulo ajustado a esses pontos (minimos
     quadrados);
  2. o disco pintado nao e um circulo perfeito: a mascara usa o mesmo
     centro com o raio reduzido do pior desvio para dentro (mais 1 px), e
     nunca maior que a distancia ate a borda da imagem: nada de preto
     aparece;
  3. o quadrado inscrito nesse circulo, reduzido com LANCZOS para 2048, e
     a mascara do circulo com 1 px de suavizacao calculada ja em 2048: o
     disco ocupa o quadrado inteiro, centrado (como o tampo_molde.png).
Depois mede o ANEL PINTADO (a linha escura em volta do centro) e compara
com a zona central do jogo (ZONA_CENTRAL_RAIO: 869 px de diametro no mapa).

O jogo carrega o tampo com mipmaps e filtro trilinear (fundo_mesa.c): a
parte de longe aparece muito reduzida.

Uso: python3 gui/ferramentas/tampo.py <original.png> assets/fundo/tampo_mesa.png
"""
import math
import sys
from PIL import Image

LADO = 2048
ZONA_DIAMETRO = 869   # a zona central no mapa de 2048 (tampo_molde.png)


def lum(p):
    return 0.299 * p[0] + 0.587 * p[1] + 0.114 * p[2]


def borda_do_disco(px, W, H, raios=720, limiar=40):
    """Os pontos da borda do disco: em cada direcao, de fora para dentro,
    o primeiro pixel mais claro que o fundo."""
    cx0, cy0 = W / 2.0, H / 2.0
    pts = []
    for k in range(raios):
        a = 2 * math.pi * k / raios
        ux, uy = math.cos(a), math.sin(a)
        lim = []
        if ux: lim.append((W - 1 - cx0) / abs(ux))
        if uy: lim.append((H - 1 - cy0) / abs(uy))
        r = min(lim)
        while r > 0 and lum(px[int(cx0 + ux * r), int(cy0 + uy * r)]) <= limiar:
            r -= 0.5
        pts.append((cx0 + ux * r, cy0 + uy * r))
    return pts


def circulo(pts):
    """Centro e raio por minimos quadrados (metodo de Kasa)."""
    n = len(pts)
    sx = sum(p[0] for p in pts) / n
    sy = sum(p[1] for p in pts) / n
    u = [p[0] - sx for p in pts]
    v = [p[1] - sy for p in pts]
    suu = sum(a * a for a in u); svv = sum(b * b for b in v); suv = sum(a * b for a, b in zip(u, v))
    suuu = sum(a ** 3 for a in u); svvv = sum(b ** 3 for b in v)
    suvv = sum(a * b * b for a, b in zip(u, v)); svuu = sum(b * a * a for a, b in zip(u, v))
    det = suu * svv - suv * suv
    b0, b1 = 0.5 * (suuu + suvv), 0.5 * (svvv + svuu)
    uc = (b0 * svv - b1 * suv) / det
    vc = (suu * b1 - suv * b0) / det
    return uc + sx, vc + sy, math.sqrt(uc * uc + vc * vc + (suu + svv) / n)


def anel_pintado(img):
    """O raio mediano da linha escura do anel em 72 direcoes, no mapa."""
    px = img.load()
    r0 = LADO / 2.0
    raios = []
    for k in range(72):
        g = 2 * math.pi * k / 72
        ux, uy = math.cos(g), math.sin(g)
        melhor = None
        for i in range(241):
            rr = 380 + i * 0.5
            v = sum(lum(px[int(r0 + ux * rr - uy * t), int(r0 + uy * rr + ux * t)]) for t in (-2, 0, 2)) / 3
            if melhor is None or v < melhor[0]:
                melhor = (v, rr)
        raios.append(melhor[1])
    raios.sort()
    return raios[len(raios) // 2], raios[3], raios[-4]


if __name__ == '__main__':
    origem, saida = sys.argv[1], sys.argv[2]
    im = Image.open(origem).convert('RGB')
    W, H = im.size
    px = im.load()
    pts = borda_do_disco(px, W, H)
    cx, cy, R = circulo(pts)
    desvios = [math.hypot(p[0] - cx, p[1] - cy) - R for p in pts]
    # para dentro do pior desvio e da borda da imagem: nunca aparece preto
    Rm = min(R + min(desvios) - 1.0, cx, cy, W - cx, H - cy)
    print('disco: centro (%.1f, %.1f), raio %.1f; desvio da borda %.1f a %.1f px; mascara com raio %.1f' %
          (cx, cy, R, min(desvios), max(desvios), Rm))
    caixa = (round(cx - Rm), round(cy - Rm), round(cx + Rm), round(cy + Rm))
    out = im.crop(caixa).resize((LADO, LADO), Image.LANCZOS)
    # o circulo inscrito, com 1 px de suavizacao na borda
    alfa = Image.new('L', (LADO, LADO))
    ap = alfa.load()
    r = LADO / 2.0
    for y in range(LADO):
        dy = y + 0.5 - r
        for x in range(LADO):
            v = r - math.hypot(x + 0.5 - r, dy) + 0.5
            ap[x, y] = 255 if v >= 1 else (0 if v <= 0 else int(255 * v))
    final = out.convert('RGBA')
    final.putalpha(alfa)
    final.save(saida, optimize=True)
    med, mn, mx = anel_pintado(out)
    print('anel pintado: %.0f px de diametro (de %.0f a %.0f em volta); a zona do jogo: %d px' %
          (2 * med, 2 * mn, 2 * mx, ZONA_DIAMETRO))
    print('salvo', saida, final.size)
