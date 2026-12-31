#!/usr/bin/env python3
"""Saint Nurari do original: tiles _DATA_1CFC9_ ($95-$9C, loadStNurariTiles
em $72A0) + descritores _DATA_82DE_/_DATA_82F2_ (animacao _DATA_82D9_).
Formato do descritor de entidade: n, colisao, ys[n], pares (x, tile)[n]."""
import os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from PIL import Image
from extract_sprites import parse_files, decode_tile32, sms_rgb, ROOT

PAL_SPR = [0x30,0x3F,0x05,0x0B,0x03,0x02,0x00,0x30,
           0x3C,0x0C,0x0F,0x08,0x3A,0x36,0x03,0x0A]

def main():
    labels, mem = parse_files(['graphics/tiles.asm', 'data/spriteDescriptors.asm'])
    toff = labels['_DATA_1CFC9_']
    patterns = [decode_tile32([mem.get(toff + t*32 + k, 0) for k in range(32)])
                for t in range(8)]
    img = Image.new('P', (64, 32), 0)
    pal = [sms_rgb(b) for b in PAL_SPR]
    img.putpalette([c for rgb in pal for c in rgb] + [0] * (768 - 48))
    for frame in range(2):
        off = labels['_DATA_82DE_'] + frame * 20
        n = mem[off]
        ys = [mem[off + 2 + i] for i in range(n)]
        for i in range(n):
            x = mem[off + 2 + n + 2*i]
            tile = mem[off + 2 + n + 2*i + 1] - 0x95
            for r in range(8):
                for c in range(8):
                    v = patterns[tile][r][c]
                    if v:
                        img.putpixel((frame*32 + x + c, ys[i] + r), v)
    img.save(os.path.join(ROOT, 'res', 'saint_nurari.png'))
    print('res/saint_nurari.png: 2 frames')

if __name__ == '__main__':
    main()
