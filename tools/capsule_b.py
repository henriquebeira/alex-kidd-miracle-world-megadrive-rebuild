#!/usr/bin/env python3
"""Barreira da Capsula B (entity 0x08) do original akmw.

Descritor $8CD2: 6 sprites, tiles 20-22 (VRAM $6280, carregados de
_DATA_1C4C9_ ao sair do mapa com actionState=4), posicoes
(x,y,tile): (4,0,20) (12,0,21) (3,8,22) (20,8,22) (3,16,22) (20,16,22).
A entidade segue o Alex em x-4, y-3 por $04B0 frames.
Celula 32x32 com ancora (2,4): desenhar em (alexX-6, alexY-7).
"""
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from sms import parse_asm
from extract import decode_tile32, PAL_SPR, sms_rgb
from PIL import Image

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
ORIG = os.path.join(ROOT, 'akmw_orig', 'src')

labels, mem = parse_asm(os.path.join(ORIG, 'graphics', 'tiles.asm'))

off = labels['_DATA_1C4C9_']
tiles = []
for t in range(3):
    tiles.append(bytes(mem.get(off + t * 32 + k, 0) for k in range(32)))

pal_rgb = [sms_rgb(b) for b in PAL_SPR]
img = Image.new('P', (32, 32))
img.putpalette([c for rgb in pal_rgb for c in rgb] + [0] * (256 * 3 - 48))
pieces = [(4, 0, 0), (12, 0, 1), (3, 8, 2), (20, 8, 2), (3, 16, 2), (20, 16, 2)]
for (x, y, ti) in pieces:
    tp = decode_tile32(tiles[ti])
    for r in range(8):
        for c in range(8):
            v = tp[r][c]
            if v:
                img.putpixel((2 + x + c, 4 + y + r), v)
img.save(os.path.join(ROOT, 'res', 'barreira_capsula_b.png'))
print('res/barreira_capsula_b.png')
