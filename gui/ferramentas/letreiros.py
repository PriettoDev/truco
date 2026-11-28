"""OS LETREIROS (assets/ui/grito_truco.png, grito_seis.png, grito_doze.png e
assets/abertura/vs.png) a partir dos originais sobre fundo VERDE liso
(#00FF00), que ficam FORA do repositorio. Cada arte ja traz o balao de
estouro atras da palavra.

  1. CHAVE DE COR: o quanto o pixel e mais verde que o resto (g - max(r, b))
     da o alfa: cheio ate CHAVE_CHEIO, zero a partir de CHAVE_VAZIO;
  2. a cor da borda e DESMISTURADA do verde (cor = (pixel - (1 - a) *
     verde) / a): sem franja verde e sem franja escura;
  3. DESPILL: o verde que sobrou nunca passa do maior entre vermelho e azul
     (a arte nao tem verde de verdade);
  4. as PECAS SOLTAS ficam (raios do SEIS, estrelas, faiscas e coroa do
     DOZE): so sai o RUIDO, ilhas de menos de RUIDO px na saida;
  5. recorta na parte opaca, reduz com LANCZOS (o Pillow reduz RGBA
     premultiplicado) e suaviza o alfa em ~1 px (SUAVE);
  6. a cor e puxada para dentro do transparente (com mipmaps a borda nunca
     puxa preto nem verde).
A proporcao do arquivo e a da arte recortada; o jogo escala pela palavra
(TEMA_GRITO_*_PALAVRA, a fracao da largura que a palavra ocupa).

Uso: python3 gui/ferramentas/letreiros.py <pasta dos originais> assets
"""
import os
import sys
from collections import deque
from PIL import Image, ImageChops, ImageFilter, ImageMath

ARTES = [   # original, saida, largura do arquivo (o maior uso na tela, com folga)
    ('magnific_golden-truco-comic-burst_KLXGYdFkqp.png', 'ui/grito_truco.png', 1440),
    ('magnific_vibrant-comic-explosion-seis-emblem_rg8Y08fxtc.png', 'ui/grito_seis.png', 1600),
    ('magnific_crowned-golden-doze-explosion_s7hTDtol8e.png', 'ui/grito_doze.png', 1800),
    ('magnific_bold-comic-vs-showdown-emblem_dt6sSdIXSL.png', 'abertura/vs.png', 1024),
]
CHAVE_CHEIO = 20     # g - max(r, b) ate aqui: opaco
CHAVE_VAZIO = 195    # daqui para cima: transparente (o verde do fundo vai de ~200 a 255, medido nas bordas)
VERDE = (4, 248, 2)  # a cor do fundo (medida nos cantos)
RUIDO = 12           # ilhas menores que isto (px na saida) saem
SUAVE = 0.6          # px de borrao no alfa da saida


def chave(im):
    r, g, b = im.split()
    rb = ImageChops.lighter(r, b)
    k = ImageChops.subtract(g, rb)                      # 0 se nao for verde
    escala = 255.0 / (CHAVE_VAZIO - CHAVE_CHEIO)
    return k.point(lambda v: 255 if v <= CHAVE_CHEIO else (0 if v >= CHAVE_VAZIO else int(255 - (v - CHAVE_CHEIO) * escala)))


def desmisturar(im, alfa):
    """cor = (pixel - (1 - a) * verde) / a, canal a canal; depois o despill."""
    r, g, b = im.split()
    saida = []
    for canal, v in zip((r, g, b), VERDE):
        c = ImageMath.lambda_eval(
            lambda e: e['convert'](e['min'](e['max']((e['p'] * 255 - (255 - e['a']) * v) / e['max'](e['a'], 1), 0), 255), 'L'),
            p=canal, a=alfa)
        saida.append(c)
    r2, g2, b2 = saida
    g2 = ImageChops.darker(g2, ImageChops.lighter(r2, b2))   # despill
    return Image.merge('RGB', (r2, g2, b2))


def sem_ruido(alfa):
    """Tira as ilhas pequenas (ruido); as pecas soltas grandes ficam."""
    W, H = alfa.size
    duro = alfa.point(lambda v: 1 if v >= 128 else 0)
    px = duro.load()
    visto = bytearray(W * H)
    tirar = []
    for y in range(H):
        for x in range(W):
            if px[x, y] and not visto[y * W + x]:
                q = deque([(x, y)]); visto[y * W + x] = 1; ilha = [(x, y)]
                while q:
                    cx, cy = q.popleft()
                    for nx, ny in ((cx + 1, cy), (cx - 1, cy), (cx, cy + 1), (cx, cy - 1)):
                        if 0 <= nx < W and 0 <= ny < H and px[nx, ny] and not visto[ny * W + nx]:
                            visto[ny * W + nx] = 1; q.append((nx, ny)); ilha.append((nx, ny))
                if len(ilha) < RUIDO:
                    tirar.extend(ilha)
    a = alfa.load()
    for x, y in tirar:
        for dx in (-1, 0, 1):
            for dy in (-1, 0, 1):
                if 0 <= x + dx < W and 0 <= y + dy < H:
                    a[x + dx, y + dy] = 0
    return alfa, len(tirar)


def sangria(rgb, alfa, passos=10):
    duro = alfa.point(lambda v: 255 if v > 0 else 0)
    cor = rgb
    for _ in range(passos):
        media = Image.blend(cor.filter(ImageFilter.MaxFilter(3)), cor.filter(ImageFilter.MinFilter(3)), 0.5)
        cor = Image.composite(cor, media, duro)
        duro = duro.filter(ImageFilter.MaxFilter(3))
    return cor


def processar(origem, largura):
    im = Image.open(origem).convert('RGB')
    alfa = chave(im)
    rgb = desmisturar(im, alfa)
    caixa = alfa.point(lambda v: 255 if v > 8 else 0).getbbox()
    out = rgb.convert('RGBA')
    out.putalpha(alfa)
    out = out.crop(caixa)
    altura = round(largura * out.height / out.width)
    out = out.resize((largura, altura), Image.LANCZOS)
    a = out.getchannel('A')
    a, tirados = sem_ruido(a)
    a = a.filter(ImageFilter.GaussianBlur(SUAVE))
    cor = sangria(out.convert('RGB'), a)
    final = cor.convert('RGBA')
    final.putalpha(a)
    return final, caixa, tirados


if __name__ == '__main__':
    pasta, destino = sys.argv[1], sys.argv[2]
    for nome, arq, largura in ARTES:
        final, caixa, tirados = processar(os.path.join(pasta, nome), largura)
        final.save(os.path.join(destino, arq), optimize=True)
        print('%-20s %d x %d (recorte %s do original; %d px de ruido tirados)' % (arq, final.width, final.height, caixa, tirados))
