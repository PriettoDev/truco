#!/bin/sh
# captura_mesa.sh - compila gui/ferramentas/captura_mesa.c, roda dentro da
# pasta dada e recorta as capturas do Retina (quadrante de baixo a esquerda)
# para 1920x1080, com o sufixo _r.png. Precisa do Pillow (pip install --user
# pillow). Uso: sh gui/ferramentas/captura_mesa.sh <pasta> [-DCONSTANTE=valor ...]
set -e
RAIZ=$(cd "$(dirname "$0")/../.." && pwd)
PASTA=$1
shift
B=$(brew --prefix raylib)
GUI=$(ls "$RAIZ"/gui/*.c | grep -v main_gui.c)
MOD=$(ls "$RAIZ"/src/*.c | grep -v /main.c)
mkdir -p "$PASTA"
# TEMPORARIO, como no gui/Makefile: sai quando o autor corrigir o
# src/caderneta.c (no Mac ele chama _commit e _fileno, que so existem no
# Windows). So o caderneta.c usa esses dois nomes.
CADERNETA_TEMP="-D_commit=fsync -D_fileno=fileno"
gcc -Wall -std=c99 -O2 $CADERNETA_TEMP "$@" -I"$RAIZ/gui" -I"$RAIZ/src" -I"$B/include" "$RAIZ/gui/ferramentas/captura_mesa.c" \
    $GUI $MOD -L"$B/lib" -lraylib -o "$RAIZ/output/captura_mesa"
cd "$PASTA"
"$RAIZ/output/captura_mesa" 2>&1 | grep -E "CONFERENCIA|CAPTURA" || true
python3 - <<'EOF'
from PIL import Image
import glob
for f in sorted(glob.glob('*.png')):
    if f.endswith('_r.png'):
        continue
    im = Image.open(f)
    w, h = im.size
    # Quadrante de baixo a esquerda = a janela inteira. Se a janela nao e
    # 16:9 (tela menor que 1920x1080), a tela.c poe barras pretas iguais em
    # cima e embaixo (ou dos lados): a cena fica CENTRALIZADA no quadrante.
    qw, qh = w // 2, h // 2
    escala = min(qw / 1920, qh / 1080)
    cw, ch = round(1920 * escala), round(1080 * escala)
    x0 = (qw - cw) // 2
    y0 = qh + (qh - ch) // 2
    im.crop((x0, y0, x0 + cw, y0 + ch)).resize((1920, 1080), Image.LANCZOS).save(f[:-4] + '_r.png')
EOF
