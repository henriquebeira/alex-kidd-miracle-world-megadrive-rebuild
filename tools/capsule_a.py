#!/usr/bin/env python3
"""Extrai a Capsula A arremessada e os mini Alexes do original akmw.

Descritores (akmw_orig/src/data/spriteDescriptors.asm):
- capsula: $80E6, 4 tiles $18-$1B = _DATA_16FB1_ (carregado em
  $6300 ao sair do mapa, map.asm), 16x16. Indices da paleta de
  sprites do jogo (ciano 8, branco 1, preto 6, azul 7) -- NAO os
  do icone do mapa, remapeados p/ a paleta do pergaminho.
- mini: entity0x09 em regime usa _DATA_8537_ (tiles $14-$17
  espelhados, corpo x-1) andando p/ DIREITA (unknown3 bit1 set)
  e _DATA_8522_ (tiles $10-$13 = _DATA_1DCC9_, corpo x+1)
  andando p/ ESQUERDA. Os tiles crus olham p/ esquerda; o
  espelhado olha p/ direita. m470: Henrique pediu inverter
  horizontalmente o sprite da m469 -- a folha da m469 nao tinha
  entrado na ROM (ROM identica apos regenerar), entao esta e a
  inversao em relacao ao que ele testou.
Saida: res/capsula_a.png (16x16) e res/mini_alex.png (32x32:
linha 0 = direita quadros 0/1, linha 1 = esquerda quadros 0/1),
indices originais p/ PAL1/PAL2 (paleta de sprites compartilhada).
"""
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from sms import parse_asm
from extract import decode_tile32, PAL_SPR, sms_rgb
from PIL import Image

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
ORIG = os.path.join(ROOT, 'akmw_orig', 'src')


def revbits(b):
    r = 0
    for _ in range(8):
        r = (r << 1) | (b & 1)
        b >>= 1
    return r


def get_tiles(labels, mem, label, n, mirror=False):
    off = labels[label]
    out = []
    for t in range(n):
        data = bytes(mem.get(off + t * 32 + k, 0) for k in range(32))
        if mirror:
            data = bytes(revbits(b) for b in data)
        out.append(decode_tile32(data))
    return out


def new_img(w, h):
    img = Image.new('P', (w, h), 0)
    pal = [v for b in PAL_SPR for v in sms_rgb(b)]
    img.putpalette(pal + [0] * (256 * 3 - len(pal)))
    return img


def put(img, tile, x, y):
    for r in range(8):
        for c in range(8):
            v = tile[r][c]
            if v and 0 <= x + c < img.width and 0 <= y + r < img.height:
                img.putpixel((x + c, y + r), v)


def main():
    labels_d, mem_d = parse_asm(os.path.join(ORIG, 'data.asm'))
    labels_g, mem_g = parse_asm(os.path.join(ORIG, 'graphics', 'tiles.asm'))

    cap = get_tiles(labels_d, mem_d, '_DATA_16FB1_', 4)
    img = new_img(16, 16)
    for i, (x, y) in enumerate([(0, 0), (8, 0), (0, 8), (8, 8)]):
        put(img, cap[i], x, y)
    img.save(os.path.join(ROOT, 'res', 'capsula_a.png'))
    print('res/capsula_a.png')

    mini = get_tiles(labels_g, mem_g, '_DATA_1DCC9_', 4)
    mini_m = get_tiles(labels_g, mem_g, '_DATA_1DCC9_', 4, mirror=True)
    sheet = new_img(32, 32)
    # direita (anim 0): tiles espelhados, corpo x-1 ($853C/$8544)
    put(sheet, mini_m[0], 1, 0); put(sheet, mini_m[1], 0, 8)
    put(sheet, mini_m[2], 17, 0); put(sheet, mini_m[3], 16, 8)
    # esquerda (anim 1): tiles crus, corpo x+1 ($8527/$852F)
    put(sheet, mini[0], 0, 16); put(sheet, mini[1], 1, 24)
    put(sheet, mini[2], 16, 16); put(sheet, mini[3], 17, 24)
    sheet.save(os.path.join(ROOT, 'res', 'mini_alex.png'))
    print('res/mini_alex.png')


if __name__ == '__main__':
    main()
