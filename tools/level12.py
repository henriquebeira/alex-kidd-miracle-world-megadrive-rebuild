#!/usr/bin/env python3
"""Fase 12 The City of Radactian: mapa/entidades/tileset do original.

Layout theCityOfRadactianDescriptor: 3 telas
(_DATA_1A9CE_, _DATA_1AA1A_, _DATA_1AA88_). Tileset
loadTheVillageOfNamuiTileset: mainSet2 $4720, mainSet5 $4920,
aditionalSet2 $4EC0; caixas $4020 e saco/nuvem $44A0 como nas
outras. Musica base, spawn ($20,$88), loja tela 1 porta x=$50
(estoque _DATA_1BE75_: Capsula A $100, Capsula B $120, vida $500).
Entidades (screenDescriptors, tipo/y/x/dado): tela 2 com dois
escorpioes $3E (y=$90, x=$40/$70) e chama circular $3D
(y=$58, x=$C0); tela 3 com Chokkinna $1E dado 5 (x=$C0, y=$80),
revanche do Scissors Head.
"""
import os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from PIL import Image
from extract_levels import load_metatiles, parse_palette
from extract_sprites import parse_files, sms_rgb, ORIG, ROOT
from sms import xrle
from title import decompress_title_tiles

SCREENS = ['_DATA_1A9CE_', '_DATA_1AA1A_', '_DATA_1AA88_']
W, H = 3 * 32, 24
# tipos port: 6 escorpiao, 15 chama circular
ENTS = [
    (6, 1 * 256 + 0x40, 0x90),
    (6, 1 * 256 + 0x70, 0x90),
    (15, 1 * 256 + 0xC0, 0x58),
]


def build_tileset_png(pal):
    vram = bytearray(0x4000)
    def dec(addr, data):
        bp, _ = decompress_title_tiles(data)
        base = addr & 0x3FFF
        for p in range(4):
            for i, b in enumerate(bp[p]):
                vram[base + i * 4 + p] = b
    boxes = b''.join(open(os.path.join(ORIG, 'graphics/boxes', n), 'rb').read()
                      for n in ['skull.bin', 'question_mark.bin', 'star.bin',
                                'star_pink.bin', 'waves_pink.bin', 'fish_pink.bin',
                                'moon_pink.bin', 'skull_pink.bin', 'sun_pink.bin'])
    vram[0x20:0x20 + len(boxes)] = boxes
    dec(0x44A0, open(os.path.join(ORIG, 'graphics/bag_of_gold_coins_and_cloud.bin'), 'rb').read())
    dec(0x4720, open(os.path.join(ORIG, 'graphics/mainSet2.bin'), 'rb').read())
    dec(0x4920, open(os.path.join(ORIG, 'graphics/mainSet5.bin'), 'rb').read())
    dec(0x4EC0, open(os.path.join(ORIG, 'graphics/aditionalSet2.bin'), 'rb').read())
    out = Image.new('P', (256, 64))
    out.putpalette([c for rgb in pal for c in rgb] + [0] * (768 - 48))
    for t in range(256):
        for y in range(8):
            for x in range(8):
                v = sum(((vram[t * 32 + y * 4 + p] >> (7 - x)) & 1) << p for p in range(4))
                out.putpixel(((t % 32) * 8 + x, (t // 32) * 8 + y), v)
    out.save(os.path.join(ROOT, 'res', 'tiles_mt12.png'))
    return out


def main():
    pal = [sms_rgb(b) for b in parse_palette('TheCityOfRadactianPalette')[:16]]
    ts = build_tileset_png(pal)
    mt = load_metatiles()
    L, M = parse_files(['data/levels/layouts.asm'])
    tiles = [[0] * W for _ in range(H)]
    attrs = [[0] * W for _ in range(H)]
    for gx, label in enumerate(SCREENS):
        s = L[label]
        dec = xrle([M.get(s + i, 0) for i in range(600)])
        assert len(dec) >= 192, (label, len(dec))
        for i, m in enumerate(dec[:192]):
            e = mt[m]
            for k in range(4):
                tx = gx * 32 + (i % 16) * 2 + (k % 2)
                ty = (i // 16) * 2 + (k // 2)
                tiles[ty][tx] = e[2 * k]
                attrs[ty][tx] = e[2 * k + 1]
    img = Image.new('RGB', (W * 8, H * 8), pal[0])
    for ty in range(H):
        for tx in range(W):
            t, a = tiles[ty][tx], attrs[ty][tx]
            im = ts.crop(((t % 32) * 8, (t // 32) * 8,
                          (t % 32) * 8 + 8, (t // 32) * 8 + 8)).convert('RGB')
            if a & 4:
                im = im.transpose(Image.FLIP_LEFT_RIGHT)
            if a & 2:
                im = im.transpose(Image.FLIP_TOP_BOTTOM)
            img.paste(im, (tx * 8, ty * 8))
    img.save('/tmp/city.png')
    print('tiles usados', sorted(set(t for r in tiles for t in r)))
    flat_t = [tiles[y][x] for y in range(H) for x in range(W)]
    flat_a = [attrs[y][x] for y in range(H) for x in range(W)]
    def arr(name, vals):
        lines = ['    ' + ', '.join(str(v) for v in vals[i:i + 16]) + ','
                 for i in range(0, len(vals), 16)]
        return 'const u8 %s[%d] = {\n%s\n};\n' % (name, len(vals), '\n'.join(lines))
    with open(os.path.join(ROOT, 'src', 'level12_data.h'), 'w') as f:
        f.write('/* Gerado por tools/level12.py do original akmw (City of Radactian). */\n')
        f.write('#ifndef LEVEL12_DATA_H\n#define LEVEL12_DATA_H\n#include <genesis.h>\n#include "level1_data.h"\n')
        f.write('#define LEVEL12_W %d\n#define LEVEL12_H %d\n' % (W, H))
        f.write('#define LEVEL12_SPAWN_X 32\n#define LEVEL12_SPAWN_Y 136\n')
        f.write('extern const u8 level12_tiles[%d];\nextern const u8 level12_attrs[%d];\n'
                % (len(flat_t), len(flat_a)))
        f.write('extern const EntidadeSpawn level12_entidades[%d];\n#endif\n' % len(ENTS))
    with open(os.path.join(ROOT, 'src', 'level12_data.c'), 'w') as f:
        f.write('#include "level12_data.h"\n')
        f.write(arr('level12_tiles', flat_t))
        f.write(arr('level12_attrs', flat_a))
        f.write('\nconst EntidadeSpawn level12_entidades[%d] = {\n' % len(ENTS))
        for t, x, y in ENTS:
            f.write('    {%d, %d, %d},\n' % (t, x, y))
        f.write('};\n')
    print('level12_data:', len(ENTS), 'entidades; preview /tmp/city.png')


if __name__ == '__main__':
    main()
