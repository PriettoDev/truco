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


# ---------------------------------------------------------------------------
# Leques deitados e objetos em pe (busca do raio dos leques, 21/11/2026).

CM = W * T / 6.3                 # MUNDO_CM: 1 cm (carta de 6,3 cm)
OBJ_ESCALA = 0.60                # OBJETOS_ESCALA
OBJETOS = [(45, 6.5, 6.5, 9.0), (119, 14.0, 14.0, 5.0), (225, 7.5, 7.5, 29.0), (315, 12.0, 12.0, 2.0)]
RAIOS_OBJ = [0.57, 0.62, 0.55, 0.57]   # raio de cada slot (layout_mesa.h)
ZONA = 0.45
HUD = [(20, 16, 320, 117), (1590, 16, 310, 158), (1580, 886, 316, 86), (1580, 986, 316, 70),
       (1580, 686, 316, 86), (1580, 786, 316, 86), (40, 860, 330, 140)]
MAO = (702, 790, 516, 270)       # desenho_area_mao(3): x, y, largura, altura


def leque_deitado(assento, raio, qtd=3, abertura=15.0, braco=0.075):
    """Leque deitado de costas para cima, aberto como na mao: as cartas giram
    em volta de um pivo do lado do dono (a 'braco' do centro de cada carta)
    e as pontas apontam para o centro. 'raio' = centro da carta do meio."""
    pivo = raio + braco
    qs = []
    for i in range(qtd):
        pos = i - (qtd - 1) / 2
        g = -pos * abertura
        a = math.radians(g)
        cx, cz = -braco * math.sin(a), pivo - braco * math.cos(a)
        qs.append(deitada(assento * 90.0, cx, cz, g, 0.002 * (i + 1), T))
    return qs


def casca(pts):
    """Casca convexa (cadeia monotona)."""
    pts = sorted(set(pts))
    def giro(o, a, b):
        return (a[0] - o[0]) * (b[1] - o[1]) - (a[1] - o[1]) * (b[0] - o[0])
    baixo, cima = [], []
    for p in pts:
        while len(baixo) >= 2 and giro(baixo[-2], baixo[-1], p) <= 0:
            baixo.pop()
        baixo.append(p)
    for p in reversed(pts):
        while len(cima) >= 2 and giro(cima[-2], cima[-1], p) <= 0:
            cima.pop()
        cima.append(p)
    return baixo[:-1] + cima[:-1]


def objeto_na_tela(i, giro):
    """Silhueta (casca) do objeto i no lugar fixado em layout_mesa.h."""
    return casca_objeto(OBJ_NOMES[i][0], OBJ_NOMES[i][1], OBJETOS[i][0], RAIOS_OBJ[i], OBJ_ESCALA, giro)


def ret(r):
    x, y, w, h = r
    return [(x, y), (x + w, y), (x + w, y + h), (x, y + h)]


def zona_na_tela(giro):
    return [projetar((ZONA * math.cos(2 * math.pi * j / 64), 0, ZONA * math.sin(2 * math.pi * j / 64)), giro)
            for j in range(64)]


def dentro(p, poli):
    x, y = p
    s = False
    for i in range(len(poli)):
        x1, y1 = poli[i]
        x2, y2 = poli[(i + 1) % len(poli)]
        if (y1 > y) != (y2 > y) and x < x1 + (y - y1) * (x2 - x1) / (y2 - y1):
            s = not s
    return s


def problemas_do_leque(raio, **kw):
    """Tudo o que um leque deitado nesse raio toca, nos 4 assentos de quem ve
    (regra da busca do raio: sem tocar objeto nenhum; hoje um objeto pode
    cobrir ate 30% de uma carta, ver problemas_objeto)."""
    achou = []
    for visto in range(4):
        giro = visto * 90.0
        zona = zona_na_tela(giro)
        objs = [objeto_na_tela(i, giro) for i in range(4)]
        for s in range(4):
            if s == visto:
                continue
            for q in leque_deitado(s, raio, **kw):
                t = na_tela(q, giro)
                if any(not (0 <= x <= 1920 and 0 <= y <= 1080) for x, y in t):
                    achou.append((visto, s, "sai da tela"))
                if any(dentro(p, zona) for p in t) or any(dentro(p, t) for p in zona):
                    achou.append((visto, s, "zona central"))
                for i, o in enumerate(objs):
                    if cruzam(t, o):
                        achou.append((visto, s, "objeto %d" % i))
                for r in HUD:
                    if cruzam(t, ret(r)):
                        achou.append((visto, s, "HUD %s" % (r,)))
                if cruzam(t, ret(MAO)):
                    achou.append((visto, s, "mao"))
    return achou


# ---------------------------------------------------------------------------
# Objetos maiores (regra nova de 21/11/2026): um objeto pode cobrir ate 30%
# de uma carta de leque, desde que a ponta de cada carta continue a vista
# (da para contar as cartas). Continua proibido tocar a zona central, a
# mao, os botoes, o placar, o painel das cartas mais fortes ou sair da tela.

LEQUE_RAIO = 0.78
COBERTURA_MAX = 0.30
HUD_PROIBIDO = [(20, 16, 320, 117), (1590, 16, 310, 158), (1580, 886, 316, 86), (1580, 986, 316, 70),
                (1580, 686, 316, 86), (1580, 786, 316, 86)]


def _garrafa(larg, alt):
    """Perfil da garrafa (y, r) em cm, proporcional ao tamanho (600 ml =
    7,5 x 29; long neck = 6 x 23): mesmo desenho."""
    R, H = larg / 2, alt
    p = [(0, 0.853 * R), (0.0138 * H, 0.96 * R), (0.0345 * H, R), (0.586 * H, R)]
    for k in range(9):
        t = k / 8
        p.append(((17 + 6 * t) / 29 * H, (0.36 + 0.64 * (0.5 + 0.5 * math.cos(math.pi * t))) * R))
    p += [(0.945 * H, 0.333 * R), (0.948 * H, 0.4 * R), (H, 0.413 * R)]
    return p


def perfil(nome, larg, fundo, alt):
    """Aneis (y, raio-lado, raio-fora) em cm de cada objeto, para a casca."""
    if nome == "copo":
        return [(0, 2.6 * larg / 6.5, 2.6 * larg / 6.5), (alt, larg / 2, larg / 2)]
    if nome == "petisqueira":
        k = larg / 14
        return [(0, 4.2 * k, 4.2 * k), (1.6 / 5 * alt, 5.7 * k, 5.7 * k), (alt, 7 * k, 7 * k)]
    if nome == "garrafa":
        return [(y, r, r) for y, r in _garrafa(larg, alt)]
    # pratinho de limao (12 x 2 cm): os gomos passam um pouco da borda
    R = larg / 2
    return [(0, 0.77 * R, 0.77 * R), (alt, R, R), (1.3 * alt, 0.8 * R, 0.8 * R)]


def casca_objeto(nome, dims, ang, raio, escala, giro):
    k = CM * escala
    caixa_ = False   # os 4 objetos sao redondos (o porta-guardanapos saiu)
    pts = []
    for y, rl, rf in perfil(nome, *dims):
        n = 4 if caixa_ else 24
        for j in range(n):
            if caixa_:
                x, z = rl * (1 if j in (1, 2) else -1), rf * (1 if j >= 2 else -1)
            else:
                t = 2 * math.pi * j / n
                x, z = rl * math.cos(t), rf * math.sin(t)
            pts.append(projetar(girar(ang, (x * k, y * k, raio + z * k)), giro))
    return casca(pts)


def recortar(sujeito, recorte):
    """Sutherland-Hodgman: parte do poligono 'sujeito' dentro do convexo
    'recorte' (os dois no mesmo sentido de giro)."""
    def lado(a, b, p):
        return (b[0] - a[0]) * (p[1] - a[1]) - (b[1] - a[1]) * (p[0] - a[0])
    s = sum(lado(recorte[i], recorte[(i + 1) % len(recorte)], recorte[(i + 2) % len(recorte)])
            for i in range(len(recorte)))
    sinal = 1 if s > 0 else -1
    saida = list(sujeito)
    for i in range(len(recorte)):
        a, b = recorte[i], recorte[(i + 1) % len(recorte)]
        entrada, saida = saida, []
        if not entrada:
            break
        for j in range(len(entrada)):
            p, q = entrada[j], entrada[(j + 1) % len(entrada)]
            dp, dq = sinal * lado(a, b, p), sinal * lado(a, b, q)
            if dp >= 0:
                saida.append(p)
            if (dp >= 0) != (dq >= 0):
                t = dp / (dp - dq)
                saida.append((p[0] + (q[0] - p[0]) * t, p[1] + (q[1] - p[1]) * t))
    return saida


def area(p):
    return abs(sum(p[i][0] * p[(i + 1) % len(p)][1] - p[(i + 1) % len(p)][0] * p[i][1] for i in range(len(p)))) / 2


def ponta(q, giro):
    """Ponto da ponta da carta (meio da borda do lado do centro, um pouco
    para dentro): no leque aberto, cada carta tem a sua."""
    a, b, c, d = q
    m = [(a[k] + b[k]) / 2 for k in range(3)]
    centro = [(a[k] + c[k]) / 2 for k in range(3)]
    p = [m[k] + 0.15 * (centro[k] - m[k]) for k in range(3)]
    return projetar(p, giro)


def problemas_objeto(nome, dims, ang, raio, escala):
    """Regras novas nos 4 assentos (quem abre nao mexe nos leques nem na
    zona). Devolve a lista de (assento, motivo)."""
    achou = []
    for visto in range(4):
        giro = visto * 90.0
        o = casca_objeto(nome, dims, ang, raio, escala, giro)
        if any(not (0 <= x <= 1920 and 0 <= y <= 1080) for x, y in o):
            achou.append((visto, "sai da tela"))
        if cruzam(o, zona_na_tela(giro)):
            achou.append((visto, "zona central"))
        if cruzam(o, ret(MAO)):
            achou.append((visto, "mao"))
        for r in HUD_PROIBIDO:
            if cruzam(o, ret(r)):
                achou.append((visto, "placar" if r[1] < 200 and r[0] < 400 else
                              "cartas fortes" if r[1] < 200 else "botoes"))
        for s in range(4):
            if s == visto:
                continue
            for q in leque_deitado(s, LEQUE_RAIO):
                t = na_tela(q, giro)
                if cruzam(t, o):
                    cob = area(recortar(t, o)) / area(t)
                    if cob > COBERTURA_MAX:
                        achou.append((visto, "cobre %.0f%% de um leque" % (cob * 100)))
                    elif dentro(ponta(q, giro), o):
                        achou.append((visto, "esconde a ponta de uma carta"))
    return achou


OBJ_NOMES = [("copo", (6.5, 6.5, 9.0)), ("petisqueira", (14.0, 14.0, 5.0)),
             ("garrafa", (7.5, 7.5, 29.0)), ("limao", (12.0, 12.0, 2.0))]
DIAGONAIS = [45, 135, 225, 315]


def melhor_lugar(i, escala, dims=None, angs=range(-25, 26, 5), raios=None):
    """Primeiro lugar (desvio da diagonal, raio) que passa, do mais perto da
    diagonal e de 0,57 para fora; senao o que tem menos problemas."""
    nome, d0 = OBJ_NOMES[i]
    dims = dims or d0
    raios = raios or [round(0.50 + 0.01 * k, 2) for k in range(46)]
    melhor = None
    for da in sorted(angs, key=abs):
        for r in sorted(raios, key=lambda r: abs(r - 0.57)):
            p = problemas_objeto(nome, dims, DIAGONAIS[i] + da, r, escala)
            if not p:
                return (da, r, [])
            if melhor is None or len(p) < len(melhor[2]):
                melhor = (da, r, p)
    return melhor
