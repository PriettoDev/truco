"""AS ARTES DOS TIMES (assets/ui/time_azul.png e time_vermelho.png) a
partir dos originais (fora do repositorio): a dupla num lado (azul a
esquerda, olhando para a direita; vermelho a direita, olhando para a
esquerda) e o resto so a cor do time.

Sao OPACAS: nada e recortado. O script confere o tamanho (1672 x 941, o
que o jogo espera: TEMA_TIME_ARTE_* em tema.h), tira um alfa que venha no
arquivo e grava. O recorte de cada uso e do jogo:
  - placar da mesa (hud.c): a FAIXA das duas cabecas com os ombros
    (TEMA_TIME_FAIXA_Y0 a _Y1), presa na ponta de fora de cada metade;
  - abertura (tela_abertura.c): a arte inteira em cada metade do VERSUS,
    cortada pela diagonal.

Uso: python3 gui/ferramentas/times.py <pasta dos originais> assets/ui
"""
import os
import sys
from PIL import Image

L, A = 1672, 941
ARTES = [
    ('Smug Strategists in Blue.png', 'time_azul.png'),
    ('Confident Red Team Duo.png', 'time_vermelho.png'),
]

if __name__ == '__main__':
    pasta, saida = sys.argv[1], sys.argv[2]
    for nome, arq in ARTES:
        im = Image.open(os.path.join(pasta, nome))
        if im.size != (L, A):
            sys.exit('%s tem %d x %d; o jogo espera %d x %d' % (nome, im.size[0], im.size[1], L, A))
        im.convert('RGB').save(os.path.join(saida, arq), optimize=True)
        print('%-18s %d x %d, opaca' % (arq, L, A))
