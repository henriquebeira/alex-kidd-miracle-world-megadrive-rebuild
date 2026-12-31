#!/usr/bin/env python3
"""Fase 14 The Kingdom of Nibana Part 1: mapa/tileset do original.

Descriptor: 2 telas (_DATA_1AB58_, _DATA_1ABE9_), metatilesTableB,
spawn ($20,$88), musica base, sem loja. Tileset
loadTheKingdomOfNibanaPart1Tileset: tiles_level11MainSet em $4720 (a=$0B) e
tiles_level14MainSet em $4DA0; caixas $4020 e saco/nuvem $44A0.
Entidades: tela 2 com onigiri $44 (y=$90,x=$C0, sempre presente)
e $53 (y=$90,x=$C0) = rei High Stone: dialogo kingHighStone
(com carta; da a placa de pedra $52 dado 3) ou
kingHighStoneNoLetter (sem carta). Tratados no gameplay."""
import os, sys, re
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from PIL import Image
from extract_levels import parse_palette
from extract_sprites import parse_files, sms_rgb, ORIG, ROOT
from sms import xrle
from title import decompress_title_tiles

SCREENS = ['_DATA_1AB58_', '_DATA_1ABE9_']
W, H = 2 * 32, 24
ENTS = []  # rei/onigiri tratados no gameplay (goal)


def load_metatiles_b():
    L, M = parse_files(['data/metatileNametableEntries.asm',
                        'data/metatileNametablePointers.asm'])
    with open(os.path.join(ORIG, 'data/metatileNametablePointers.asm')) as f:
        txt = f.read()
    sec = txt.split('metatilesTableB:')[1]
    names = []
    for m in re.finditer(r'\.dw\s+([^\n]+)', sec):
        for t in re.split(r'[,\s]+', m.group(1)):
            if t:
                names.append(t)
        if len(names) >= 256:
            break
    assert len(names) >= 256, len(names)
    return [[M.get(L[name] + j, 0) for j in range(8)] for name in names[:256]]


def build_tileset_png(pal):
    vram = bytearray(0x4000)
    def dec(addr, data):
        bp, _ = decompress_title_tiles(data)
        base = addr & 0x3FFF
        for p in range(4):
            for i, b in enumerate(bp[p]):
                if base + i * 4 + p < len(vram):
                    vram[base + i * 4 + p] = b
    boxes = b''.join(open(os.path.join(ORIG, 'graphics/boxes', n), 'rb').read()
                      for n in ['skull.bin', 'question_mark.bin', 'star.bin',
                                'star_pink.bin', 'waves_pink.bin', 'fish_pink.bin',
                                'moon_pink.bin', 'skull_pink.bin', 'sun_pink.bin'])
    vram[0x20:0x20 + len(boxes)] = boxes
    dec(0x44A0, open(os.path.join(ORIG, 'graphics/bag_of_gold_coins_and_cloud.bin'), 'rb').read())
    dec(0x4720, open(os.path.join(ORIG, 'graphics/level11MainSet.bin'), 'rb').read())
    dec(0x4DA0, open(os.path.join(ORIG, 'graphics/level14MainSet.bin'), 'rb').read())
    out = Image.new('P', (256, 64))
    out.putpalette([c for rgb in pal for c in rgb] + [0] * (768 - 48))
    for t in range(256):
        for y in range(8):
            for x in range(8):
                v = sum(((vram[t * 32 + y * 4 + p] >> (7 - x)) & 1) << p for p in range(4))
                out.putpixel(((t % 32) * 8 + x, (t // 32) * 8 + y), v)
    out.save(os.path.join(ROOT, 'res', 'tiles_mt14.png'))
    return out


def main():
    pal = [sms_rgb(b) for b in parse_palette('TheKingdomOfNibanaPart1Palette')[:16]]
    print('paleta', pal)
    ts = build_tileset_png(pal)
    mt = load_metatiles_b()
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
    img = img.resize((W * 16, H * 16), Image.NEAREST)
    img.save('/tmp/nibana1.png')
    print('tiles usados', sorted(set(t for r in tiles for t in r)))
    print('attrs usados', sorted(set(a for r in attrs for a in r)))
    flat_t = [tiles[y][x] for y in range(H) for x in range(W)]
    flat_a = [attrs[y][x] for y in range(H) for x in range(W)]

    def arr(name, vals):
        lines = ['    ' + ', '.join(str(v) for v in vals[i:i + 16]) + ','
                 for i in range(0, len(vals), 16)]
        return 'const u8 %s[%d] = {\n%s\n};\n' % (name, len(vals), '\n'.join(lines))

    with open(os.path.join(ROOT, 'src', 'level14_data.h'), 'w') as f:
        f.write('/* Gerado por tools/level14.py do original akmw (Nibana Part 1). */\n')
        f.write('#ifndef LEVEL14_DATA_H\n#define LEVEL14_DATA_H\n#include <genesis.h>\n#include "level1_data.h"\n')
        f.write('#define LEVEL14_W %d\n#define LEVEL14_H %d\n' % (W, H))
        f.write('#define LEVEL14_SPAWN_X 32\n#define LEVEL14_SPAWN_Y 136\n')
        f.write('extern const u8 level14_tiles[%d];\nextern const u8 level14_attrs[%d];\n'
                % (len(flat_t), len(flat_a)))
        f.write('/* sem level14_entidades: fase 14 nao tem spawn (m445) */\n#endif\n')
    with open(os.path.join(ROOT, 'src', 'level14_data.c'), 'w') as f:
        f.write('#include "level14_data.h"\n')
        f.write(arr('level14_tiles', flat_t))
        f.write(arr('level14_attrs', flat_a))
        f.write('\n/* m445: sem entidades de spawn (dummy removido) */\n')
    print('level14_data ok; preview /tmp/nibana1.png')


if __name__ == '__main__':
    main()
