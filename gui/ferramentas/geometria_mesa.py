"""geometria_mesa.py - a mesma camera de gui/layout_mesa.c, em Python.

Serve para procurar posicoes e tamanhos de cartas ANTES de mexer no C:
projeta cartas deitadas e em pe na tela logica 1920x1080 e testa se os
quadrilateros se cruzam (eixo separador, como gui/conferencia.c).

Os valores CAMERA_* tem que bater com gui/layout_mesa.h (congelados).
Uso: importar as funcoes (python3 -c "from geometria_mesa import *; ...")
ou rodar direto para ver a disposicao atual em numeros.
"""
import math

DIST, ALT, INC, FOV = 1.20, 0.65, 30.0, 46.0   # CAMERA_* (congelados)
W, H = 0.17, 0.255                             # CARTA_MUNDO_LARGURA/ALTURA


def girar(ang, p):
    """layout_local_para_mundo: gira (x, y, z) local pelo angulo em volta de Y."""
    a = math.radians(ang)
    c, s = math.cos(a), math.sin(a)
    x, y, z = p
    return (x * c + z * s, y, -x * s + z * c)


def projetar(p, giro=0.0):
    """layout_projetar: ponto do mundo -> tela logica."""
    i = math.radians(INC)
    olho = girar(giro, (0, ALT, DIST))
    f = girar(giro, (0, -math.sin(i), -math.cos(i)))
    r = (-f[2], 0, f[0])
    n = math.hypot(r[0], r[2])
    r = (r[0] / n, 0, r[2] / n)
    u = (r[1] * f[2] - r[2] * f[1], r[2] * f[0] - r[0] * f[2], r[0] * f[1] - r[1] * f[0])
    d = [p[k] - olho[k] for k in range(3)]
    x = sum(d[k] * r[k] for k in range(3))
    y = sum(d[k] * u[k] for k in range(3))
    z = sum(d[k] * f[k] for k in range(3))
    t = math.tan(math.radians(FOV) / 2)
    return ((x / (z * t * 1920 / 1080) + 1) / 2 * 1920, (1 - y / (z * t)) / 2 * 1080)


def distancia_da_camera(x, z):
    return math.dist((x, 0, z), (0, ALT, DIST))


def profundidade(p, giro=0.0):
    """Profundidade na direcao do olhar (o w da projecao): o tamanho na tela
    cai com ela. E o que a compensacao das cartas jogadas usa."""
    i = math.radians(INC)
    olho = girar(giro, (0, ALT, DIST))
    f = girar(giro, (0, -math.sin(i), -math.cos(i)))
    return sum((p[k] - olho[k]) * f[k] for k in range(3))


def deitada(ang, cx, cz, graus, y=0.0, esc=1.0):
    """quad_deitado: carta no tampo, girada 'graus' no proprio plano."""
    a = math.radians(graus)
    c, s = math.cos(a), math.sin(a)
    hl, ha = W * esc / 2, H * esc / 2
    return [girar(ang, (cx + px * c + pz * s, y, cz - px * s + pz * c))
            for px, pz in ((-hl, -ha), (hl, -ha), (hl, ha), (-hl, ha))]


def em_pe(cx, cz, esc, inc, pouso=0.0, crescer=1.0):
    """quad_em_pe (giro 0): base do lado de quem ve em z = cz + h/2, levantada
    'inc' graus para longe, girada 'pouso' graus em volta do centro."""
    w, h = W * esc * crescer, H * esc * crescer
    base = cz + H * esc / 2
    a = math.radians(pouso)
    c, s = math.cos(a), math.sin(a)
    t = math.radians(inc)
    uv = []
    for u, v in ((-w / 2, h), (w / 2, h), (w / 2, 0), (-w / 2, 0)):
        vv = v - h / 2
        uv.append((u * c - vv * s, h / 2 + u * s + vv * c))
    menor = min(0.0, min(v for _, v in uv))
    return [(cx + u, (v - menor) * math.sin(t), base - (v - menor) * math.cos(t)) for u, v in uv]


T = 0.81                      # CARTA_PADRAO
JOGADA_RAIO = 0.31


def jogada(assento, pouso=0.0):
    """Carta jogada: deitada a JOGADA_RAIO, orientada para quem jogou."""
    return deitada(assento * 90.0, 0.0, JOGADA_RAIO, pouso, 0.002, T)


def vira(abre, escala=1.0):
    """Vira deitada sobre o monte, orientada para quem abre a mao."""
    return deitada(abre * 90.0, 0.030, 0.012, 0.0, 0.024, 1.08 * T * escala)


def na_tela(q, giro=0.0):
    return [projetar(p, giro) for p in q]


def caixa(ps):
    xs = [p[0] for p in ps]
    ys = [p[1] for p in ps]
    return (min(xs), min(ys), max(xs), max(ys))


def cruzam(a, b):
    """Dois poligonos convexos se cruzam (teorema do eixo separador)."""
    for P in (a, b):
        for i in range(len(P)):
            x1, y1 = P[i]
            x2, y2 = P[(i + 1) % len(P)]
            nx, ny = y1 - y2, x2 - x1
            pa = [nx * x + ny * y for x, y in a]
            pb = [nx * x + ny * y for x, y in b]
            if max(pa) < min(pb) or max(pb) < min(pa):
                return False
    return True


def largura(q):
    c = caixa(na_tela(q))
    return c[2] - c[0]


if __name__ == "__main__":
    print("centro da mesa na tela:", [round(v) for v in projetar((0, 0, 0))])
    pior = max(p[1] for pp in (-7, 0, 7) for p in na_tela(jogada(0, pp)))
    print("carta jogada de quem ve termina em y", round(pior), "(mao levantada: 790)")
    print("borda de longe:", round(projetar((0, 0, -1))[1]), "| laterais:",
          round(projetar((-1, 0, 0))[0]), round(projetar((1, 0, 0))[0]))
