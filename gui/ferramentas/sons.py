"""OS SONS DO JOGO (assets/sons/*.ogg) preparados a partir dos originais
(WAV), que ficam FORA do repositorio, numa pasta ao lado dele.

  - APARA: o som comeca no primeiro ataque (3 ms antes dele) e acaba
    depois do ultimo trecho audivel, com um fade de saida curto;
  - CORTES: carta_desliza tem varios deslizes em fila (ficam 3 variacoes
    de ~0,27 s); carta_pousa1/2 tem dois toques (fica o primeiro);
    embaralhar_bom tem embaralhos com pausas (fica o corte, o embaralho
    longo e a batidinha, emendados sem pausa: ~1,2 s, o EMBARALHAR da
    animacao);
  - NIVEL: o volume medio da parte que soa (RMS) vai para o alvo da
    categoria (cartas e clique, gritos e vitoria um pouco acima, musica bem
    abaixo), sem o pico passar de -1 dBFS;
  - MUSICA: o laco emenda o fim no comeco com um cruzamento curto (sem
    estalo na volta);
  - FORMATO: OGG (as raylib do Mac e do Windows tocam). O ffmpeg daqui so
    tem o codificador Vorbis embutido, que exige 2 canais: o som (mono) vai
    igual nos dois. FORMATO = 'wav' gera WAV mono 16 bits.

O volume de cada grupo no jogo (TEMA_SOM_*) multiplica este nivel.

Uso: python3 gui/ferramentas/sons.py <pasta dos originais> assets/sons
"""
import array
import audioop
import math
import os
import subprocess
import sys
import tempfile
import wave

FORMATO = 'ogg'
TAXA = 44100
# RMS da parte que soa, dBFS. Musica no MESMO nivel das cartas: assim os
# volumes do tema.h comparam direto (musica 0,22 acima das cartas 0,20, que
# nunca a cobrem) e ela se ouve mesmo com o volume do computador no minimo.
ALVO = {'carta': -20.0, 'grito': -16.0, 'musica': -20.0}
PICO = -1.0                                              # dBFS

# saida: (original, categoria, como cortar)
SONS = [
    ('clique', 'click.wav', 'carta', ('aparar', 0.040)),
    ('carta_sobe', 'carta_sobe.wav', 'carta', ('aparar', 0.060)),
    ('carta_pousa_1', 'carta_pousa1.wav', 'carta', ('primeiro_toque', 0.25)),
    ('carta_pousa_2', 'carta_pousa2.wav', 'carta', ('primeiro_toque', 0.25)),
    ('carta_desliza', 'carta_desliza.wav', 'carta', ('deslizes', 3, 0.27)),
    # a carta sob o mouse: um deslize curtinho (so o rocar inicial), mais
    # leve que o carta_sobe, que tem corpo
    ('carta_mouse', 'carta_desliza.wav', 'carta', ('deslize_leve', 0.11)),
    ('recolher', 'embaralhar.wav', 'carta', ('aparar', 0.080)),
    ('embaralhar', 'embaralhar_bom.wav', 'carta', ('trechos', [(0.33, 0.62), (2.92, 3.50), (4.42, 4.72)])),
    ('truco', 'truco.wav', 'grito', ('aparar', 0.150)),
    ('seis', 'novo_seis.wav', 'grito', ('aparar', 0.150)),
    ('doze', 'novo_doze.wav', 'grito', ('aparar', 0.150)),
    ('ponto', 'ponto.wav', 'grito', ('aparar', 0.150)),
    ('vitoria', 'vitoria.wav', 'grito', ('aparar', 0.200)),
    ('musica', 'musica_fundo_loop.wav', 'musica', ('laco', 0.080)),
    # o MURAL: nao e laco; a saida de 1,5 s e feita no jogo (som.c)
    ('mural', 'mural_menu.wav', 'musica', ('aparar', 0.200)),
]


def ler(caminho):
    w = wave.open(caminho)
    sw, ch, sr = w.getsampwidth(), w.getnchannels(), w.getframerate()
    d = w.readframes(w.getnframes())
    if sw != 2:
        d = audioop.lin2lin(d, sw, 2)
    if ch == 2:
        d = audioop.tomono(d, 2, 0.5, 0.5)
    if sr != TAXA:
        d, _ = audioop.ratecv(d, 2, 1, sr, TAXA, None)
    return array.array('h', d)


def janelas(a, passo=0.005):
    k = int(TAXA * passo)
    return [audioop.rms(a[i:i + k].tobytes(), 2) for i in range(0, len(a) - k, k)], k


def ataque(a, limiar=0.05):
    e, k = janelas(a)
    m = max(e) or 1
    i = next(i for i, v in enumerate(e) if v > limiar * m)
    return max(0, i * k - int(TAXA * 0.003))


def fim_audivel(a, limiar=0.02):
    e, k = janelas(a)
    m = max(e) or 1
    i = max(i for i, v in enumerate(e) if v > limiar * m)
    return min(len(a), (i + 1) * k + int(TAXA * 0.020))


def fade_saida(a, seg):
    n = min(len(a), int(TAXA * seg))
    for i in range(n):
        k = len(a) - n + i
        a[k] = int(a[k] * (1.0 - (i + 1) / n))
    return a


def fade_entrada(a, seg):
    n = min(len(a), int(TAXA * seg))
    for i in range(n):
        a[i] = int(a[i] * (i / n))
    return a


def emendar(partes, cruza=0.025):
    """Junta trechos com um cruzamento curto (sem clique na emenda)."""
    n = int(TAXA * cruza)
    out = array.array('h', partes[0])
    for p in partes[1:]:
        p = array.array('h', p)
        for i in range(n):
            t = (i + 1) / (n + 1)
            k = len(out) - n + i
            out[k] = int(out[k] * (1 - t) + p[i] * t)
        out.extend(p[n:])
    return out


def nivelar(a, categoria):
    """Ganho para o RMS da parte que soa ir ao alvo, limitado pelo pico."""
    e, k = janelas(a)
    m = max(e) or 1
    soa = [v for v in e if v > 0.1 * m]
    rms = math.sqrt(sum(v * v for v in soa) / len(soa))
    pico = max(abs(min(a)), max(a)) or 1
    g = min(32767 * 10 ** (ALVO[categoria] / 20) / rms, 32767 * 10 ** (PICO / 20) / pico)
    return array.array('h', audioop.mul(a.tobytes(), 2, g)), 20 * math.log10(g)


def deslizes(a, quantos, dur):
    """Os 'quantos' deslizes mais fortes (cada um do ataque ate dur)."""
    e, k = janelas(a, 0.02)
    m = max(e)
    seg, cur = [], None
    for i, v in enumerate(e):
        if v > 0.04 * m:
            cur = [i, i] if cur is None or i - cur[1] > 2 else [cur[0], i]
            if not seg or seg[-1][0] != cur[0]:
                seg.append(cur)
            else:
                seg[-1] = cur
    fortes = sorted(seg, key=lambda s: -max(e[s[0]:s[1] + 1]))[:quantos]
    out = []
    for s in sorted(fortes):
        t0 = s[0] * k
        t = a[t0:t0 + int(TAXA * (dur + 0.05))]
        t = t[ataque(t):]
        out.append(fade_saida(t[:int(TAXA * dur)], 0.040))
    return out


def preparar(a, como):
    tipo = como[0]
    if tipo == 'aparar':
        return [fade_saida(a[ataque(a):fim_audivel(a)], como[1])]
    if tipo == 'primeiro_toque':
        t = a[ataque(a):]
        return [fade_saida(t[:int(TAXA * como[1])], 0.060)]
    if tipo == 'deslizes':
        return deslizes(a, como[1], como[2])
    if tipo == 'deslize_leve':
        # o deslize mais LIMPO do arquivo (o mais forte: os outros estao uns
        # 10 dB abaixo e, nivelados, subiriam o chiado junto), cortado no
        # rocar inicial; a leveza vem do corte curto e do volume 0,12
        t = deslizes(a, 1, como[1] + 0.05)[0]
        return [fade_saida(t[:int(TAXA * como[1])], 0.050)]
    if tipo == 'trechos':
        partes = []
        for t0, t1 in como[1]:
            p = a[int(TAXA * t0):int(TAXA * t1)]
            partes.append(p[ataque(p):])
        return [fade_saida(fade_entrada(emendar(partes), 0.004), 0.060)]
    if tipo == 'laco':
        n = int(TAXA * como[1])
        corpo = array.array('h', a[:len(a) - n])
        fim = a[len(a) - n:]
        for i in range(n):   # o fim entra cruzado no comeco: a volta do laco e continua
            t = (i + 0.5) / n
            corpo[i] = int(corpo[i] * t + fim[i] * (1 - t))
        return [corpo]
    raise ValueError(tipo)


def gravar(a, destino):
    with tempfile.NamedTemporaryFile(suffix='.wav', delete=False) as f:
        tmp = f.name
    w = wave.open(tmp if FORMATO == 'ogg' else destino, 'wb')
    w.setnchannels(1); w.setsampwidth(2); w.setframerate(TAXA)
    w.writeframes(a.tobytes()); w.close()
    if FORMATO == 'ogg':
        subprocess.run(['ffmpeg', '-hide_banner', '-loglevel', 'error', '-y', '-i', tmp, '-ac', '2',
                        '-c:a', 'vorbis', '-strict', '-2', '-b:a', '192k', destino], check=True)
    os.unlink(tmp)


if __name__ == '__main__':
    pasta, destino = sys.argv[1], sys.argv[2]
    for nome, original, categoria, como in SONS:
        partes = preparar(ler(os.path.join(pasta, original)), como)
        for k, p in enumerate(partes):
            p, ganho = nivelar(p, categoria)
            arq = '%s%s.%s' % (nome, '_%d' % (k + 1) if len(partes) > 1 else '', FORMATO)
            gravar(p, os.path.join(destino, arq))
            print('%-20s %5.2f s  ganho %+5.1f dB  (%s, de %s)' % (arq, len(p) / TAXA, ganho, categoria, original))
