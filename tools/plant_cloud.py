#!/usr/bin/env python3
"""Planta ($2C, descritor _DATA_856E_, 32x48) e nuvem/raio
($40/$41, _DATA_85D5_ + 20 descritores _DATA_8612_.._89C8_,
celula 32x176: o raio cresce 8px/frame ate y+168).
Folhas proprias: na folha de inimigos (celula 32x32) a planta
perdia a parte de baixo e o raio so tinha 4 frames curtos."""
import os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from PIL import Image
from extract_sprites import parse_files, decode_tile32, ROOT

LABELS, MEM = parse_files(['graphics/tiles.asm',
                           'data/spriteDescriptors.asm'])
PAL = Image.open(os.path.join(ROOT, 'res', 'enemies.png')).getpalette()

def tiles(label, n):
    off = LABELS[label]
    return [decode_tile32([MEM.get(off + t * 32 + k, 0)
                           for k in range(32)]) for t in range(n)]

def draw(img, ox, oy, label, pats, base):
    off = LABELS[label]
    n = MEM[off]
    ys = [MEM[off + 2 + i] for i in range(n)]
    pairs = [(MEM[off + 2 + n + 2 * i], MEM[off + 2 + n + 2 * i + 1])
             for i in range(n)]
    for i in range(n):
        x = pairs[i][0] - 256 if pairs[i][0] >= 0x80 else pairs[i][0]
        # y do descritor e sem sinal: o raio desce ate y+168;
        # tratar >=$80 como negativo cortava o raio em 128px.
        y = ys[i]
        tile = pats[pairs[i][1] - base]
        for r in range(8):
            for c in range(8):
                v = tile[r][c]
                px, py = ox + x + c, oy + y + r
                if v and 0 <= px < img.width and 0 <= py < img.height:
                    img.putpixel((px, py), v)

def main():
    plant = Image.new('P', (32, 48), 0)
    plant.putpalette(PAL)
    draw(plant, 0, 0, '_DATA_856E_', tiles('_DATA_1DE49_', 5), 0xBB)
    plant.save(os.path.join(ROOT, 'res', 'plant.png'))

    bolt = ['_DATA_8612_', '_DATA_8629_', '_DATA_8643_', '_DATA_8660_',
            '_DATA_8680_', '_DATA_86A3_', '_DATA_86C9_', '_DATA_86F2_',
            '_DATA_871E_', '_DATA_874D_', '_DATA_877F_', '_DATA_87B4_',
            '_DATA_87EC_', '_DATA_8827_', '_DATA_8865_', '_DATA_88A6_',
            '_DATA_88EA_', '_DATA_8931_', '_DATA_897B_', '_DATA_89C8_']
    cloud = Image.new('P', (32 * 21, 176), 0)
    cloud.putpalette(PAL)
    pats = tiles('_DATA_1E0C9_', 6) + tiles('_DATA_1E0A9_', 1)
    draw(cloud, 0, 0, '_DATA_85D5_', pats, 0x99)
    for i, lab in enumerate(bolt):
        draw(cloud, 32 * (i + 1), 0, lab, pats, 0x99)
    cloud.save(os.path.join(ROOT, 'res', 'cloud.png'))
    print('res/plant.png 32x48, res/cloud.png 672x176 (21 frames)')

if __name__ == '__main__':
    main()
