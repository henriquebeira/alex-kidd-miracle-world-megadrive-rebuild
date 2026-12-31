#!/usr/bin/env python3
"""Peticopter do original: estacionado = tiles _DATA_17211_ (2x2,
loadPeticopterTiles); voando = descritores alexFlyingPeticopter*
(4 frames p/ cada lado, tiles do Alex via frame_tiles).
Folha 128x128, celulas 32x32: anim0 estacionado, anim1 direita, anim2 esquerda."""
import os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from PIL import Image
from sms import parse_asm
from extract_sprites import (parse_files, desc_at, frame_tiles, decode_tile,
                             decode_tile32, sms_rgb, ORIG, ROOT)
from nurari import PAL_SPR

def main():
    img = Image.new('P', (128, 128), 0)
    pal = [sms_rgb(b) for b in PAL_SPR]
    img.putpalette([c for rgb in pal for c in rgb] + [0] * (768 - 48))
    # estacionado: 4 tiles 2x2 em (8,8) da celula
    labels, mem = parse_asm(os.path.join(ORIG, 'data.asm'))
    off = labels['_DATA_17211_']
    for t in range(4):
        tile = decode_tile32([mem.get(off + t*32 + k, 0) for k in range(32)])
        for r in range(8):
            for c in range(8):
                if tile[r][c]:
                    img.putpixel((8 + (t % 2)*8 + c, 8 + (t // 2)*8 + r), tile[r][c])
    # voando: descritores do Alex, ancora (8,0)
    labels, mem = parse_files(['graphics/alexKidd.asm',
                               'data/alexFrameDescriptors.asm',
                               'data/spriteDescriptors.asm'])
    frames = [['alexFlyingPeticopterRightFrame0SpriteDescriptor', '_DATA_9035_',
               '_DATA_905C_', '_DATA_9080_'],
              ['alexFlyingPeticopterLeftFrame0SpriteDescriptor', '_DATA_8F9F_',
               '_DATA_8FC6_', '_DATA_8FEA_']]
    for anim, labs in enumerate(frames):
        for fi, lab in enumerate(labs):
            d = desc_at(labels, mem, lab)
            patterns = frame_tiles(d[0] - 0x80, mem)
            n = d[1]
            ys = d[3:3 + n]
            pairs = d[3 + n:3 + n + 2*n]
            for i in range(n):
                y = ys[i] - 256 if ys[i] >= 0x80 else ys[i]
                x = pairs[2*i] - 256 if pairs[2*i] >= 0x80 else pairs[2*i]
                tile = decode_tile(patterns[pairs[2*i + 1]])
                for r in range(8):
                    for c in range(8):
                        v = tile[r][c]
                        px, py = fi*32 + 8 + x + c, (anim + 1)*32 + y + r
                        if v and 0 <= px < 128 and 0 <= py < 128:
                            img.putpixel((px, py), v)
    img.save(os.path.join(ROOT, 'res', 'peticopter.png'))
    print('res/peticopter.png: estacionado + voo D/E')

if __name__ == '__main__':
    main()
