#!/usr/bin/env python3
"""Fase 9 River: mapa/entidades/tileset/barco do original akmw.

Descriptor river: 16 telas de barco (_DATA_19D72_) + 4 submersas
(_DATA_19D92_), como Lake Fathom Part 2. Tileset loadRiverTileset:
fill $46A0, mainSet $4720, aditionalSet5 $4D00, aditionalSet1
$4F00, aditionalTileset3 $47A0. Spawn de barco (spawnState $01),
musica underwater, sem loja. Entidades: $2D passaro, $42 peixe
voador, $30 peixe pequeno, $23 merman, $44 onigiri (telas 16/20).
Barco: alexRidingBoatAnimationDescriptor (2 frames) + _DATA_9137_
(no ar), anexados a res/alex.png como frames 23/24/25.
"""
import os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from PIL import Image
from extract_levels import load_metatiles, parse_palette
from extract_sprites import (parse_files, sms_rgb, ORIG, ROOT, desc_at,
                             frame_tiles, decode_tile, render_sprite_frame)
from sms import xrle
from title import decompress_title_tiles
from level3 import db_section

TOP = ['_DATA_19DAA_', '_DATA_19DBF_', '_DATA_19DAA_', '_DATA_19DDC_',
       '_DATA_19DAA_', '_DATA_19E11_', '_DATA_19DBF_', '_DATA_19DF9_',
       '_DATA_19E11_', '_DATA_19E11_', '_DATA_19DBF_', '_DATA_19E36_',
       '_DATA_19E11_', '_DATA_19E36_', '_DATA_19E53_', '_DATA_19E6F_']
BOT = ['_DATA_19EA2_', '_DATA_19F1A_', '_DATA_19FA2_', '_DATA_1A006_']
W, H = 16 * 32, 2 * 24

# screenDescriptors river (tipo, y, x), respeitando a contagem:
# telas 6/12/14 tem entradas alem da contagem que nao spawnam.
# port: 0 passaro, 13 peixe voador, 2 peixe pequeno, 4 merman
ENTS = []
def add(t, gx, gy, y, x):
    ENTS.append((t, gx * 256 + x, gy * 192 + y))
add(0, 1, 0, 0x40, 0xB0)
add(13, 2, 0, 0xBF, 0x80); add(0, 2, 0, 0x50, 0xC0)
add(0, 3, 0, 0x60, 0x80); add(0, 3, 0, 0x40, 0xA0); add(13, 3, 0, 0xBF, 0xD0)
add(0, 4, 0, 0x30, 0xB0)
add(0, 5, 0, 0x50, 0x90)
add(13, 6, 0, 0xBF, 0x90); add(0, 6, 0, 0x60, 0xA0)
add(0, 7, 0, 0x50, 0xB0); add(13, 7, 0, 0xBF, 0x90)
add(0, 8, 0, 0x50, 0x80)
add(0, 9, 0, 0x48, 0x70)
add(13, 10, 0, 0xBF, 0xA0); add(0, 10, 0, 0x40, 0xB0)
add(0, 11, 0, 0x60, 0x80)
add(0, 12, 0, 0x40, 0xB0)
add(0, 13, 0, 0x70, 0xA0); add(13, 13, 0, 0xBF, 0xB0)
add(0, 14, 0, 0x40, 0xB0)
# submersas embaixo das 4 ultimas (telas 17-20)
add(2, 12, 1, 0x30, 0xB8); add(2, 12, 1, 0x80, 0xB8); add(2, 12, 1, 0x50, 0x60)
add(2, 13, 1, 0xA0, 0x70)
add(2, 14, 1, 0x40, 0x30); add(2, 14, 1, 0x60, 0x10); add(4, 14, 1, 0x78, 0x7C)
add(4, 15, 1, 0x60, 0x88)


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
    dec(0x4720, open(os.path.join(ORIG, 'graphics/mainTileset.bin'), 'rb').read())
    dec(0x4D00, db_section('tiles_aditionalSet5'))
    dec(0x4F00, open(os.path.join(ORIG, 'graphics/aditionalSet1.bin'), 'rb').read())
    dec(0x47A0, open(os.path.join(ORIG, 'graphics/aditionalTileset3.bin'), 'rb').read())
    out = Image.new('P', (256, 64))
    out.putpalette([c for rgb in pal for c in rgb] + [0] * (768 - 48))
    for t in range(256):
        for y in range(8):
            for x in range(8):
                v = sum(((vram[t * 32 + y * 4 + p] >> (7 - x)) & 1) << p for p in range(4))
                out.putpixel(((t % 32) * 8 + x, (t // 32) * 8 + y), v)
    for t in [136, 137]:  # ondulacao: fundo -> 15 (loader pinta azul-escuro)
        for y in range(8):
            for x in range(8):
                px = ((t % 32) * 8 + x, (t // 32) * 8 + y)
                if out.getpixel(px) == 0:
                    out.putpixel(px, 15)
    out.save(os.path.join(ROOT, 'res', 'tiles_mt9.png'))
    return out


def append_boat_frames():
    labels, mem = parse_files(['graphics/alexKidd.asm',
                               'data/alexFrameDescriptors.asm',
                               'data/spriteDescriptors.asm'])
    pal_rgb = [sms_rgb(b) for b in parse_palette('RiverPalette')[16:]]
    sheet = Image.open(os.path.join(ROOT, 'res', 'alex.png')).convert('P')
    if sheet.height < 224:
        new = Image.new('P', (128, 224))
        new.putpalette(sheet.getpalette())
        new.paste(sheet, (0, 0))
        sheet = new
    pal_index = {c: i for i, c in enumerate(pal_rgb)}
    for fi, label in enumerate(['alexRidingBoatFrame0SpriteDescriptor',
                                '_DATA_916D_', '_DATA_9137_'], start=23):
        d = desc_at(labels, mem, label)
        patterns = frame_tiles(d[0] - 0x80, mem)
        rgba, bbox = render_sprite_frame(d, patterns, pal_rgb)
        cx, cy = (fi % 4) * 32, (fi // 4) * 32
        for y in range(32):
            for x in range(32):
                sheet.putpixel((cx + x, cy + y), 0)
        for y in range(32):
            for x in range(32):
                px = rgba.getpixel((x, y))
                if px[3]:
                    sheet.putpixel((cx + x, cy + y), pal_index[px[:3]])
        print('barco frame', fi, label, bbox)
    sheet.save(os.path.join(ROOT, 'res', 'alex.png'))


def main():
    pal = [sms_rgb(b) for b in parse_palette('RiverPalette')[:16]]
    ts = build_tileset_png(pal)
    mt = load_metatiles()
    L, M = parse_files(['data/levels/layouts.asm'])
    tiles = [[120 + (x & 1) + 2 * (y & 1) for x in range(W)] for y in range(H)]
    attrs = [[0] * W for _ in range(H)]
    screens = [(i, 0, TOP[i]) for i in range(16)] + \
              [(12 + i, 1, BOT[i]) for i in range(4)]
    for gx, gy, label in screens:
        s = L[label]
        dec = xrle([M.get(s + i, 0) for i in range(600)])
        assert len(dec) >= 192, (label, len(dec))
        for i, m in enumerate(dec[:192]):
            e = mt[m]
            for k in range(4):
                tx = gx * 32 + (i % 16) * 2 + (k % 2)
                ty = gy * 24 + (i // 16) * 2 + (k // 2)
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
    img.resize((W * 2, H * 2)).save('/tmp/river.png')
    print('tiles usados', sorted(set(t for r in tiles for t in r)))
    print('attrs', sorted(set(a for r in attrs for a in r)))
    flat_t = [tiles[y][x] for y in range(H) for x in range(W)]
    flat_a = [attrs[y][x] for y in range(H) for x in range(W)]
    def arr(name, vals):
        lines = ['    ' + ', '.join(str(v) for v in vals[i:i + 16]) + ','
                 for i in range(0, len(vals), 16)]
        return 'const u8 %s[%d] = {\n%s\n};\n' % (name, len(vals), '\n'.join(lines))
    with open(os.path.join(ROOT, 'src', 'level9_data.h'), 'w') as f:
        f.write('/* Gerado por tools/level9.py do original akmw (River). */\n')
        f.write('#ifndef LEVEL9_DATA_H\n#define LEVEL9_DATA_H\n#include <genesis.h>\n#include "level1_data.h"\n')
        f.write('#define LEVEL9_W %d\n#define LEVEL9_H %d\n' % (W, H))
        f.write('#define LEVEL9_SPAWN_X 32\n#define LEVEL9_SPAWN_Y 144 /* original spawnRidingBoat: y=$90 */\n')
        f.write('extern const u8 level9_tiles[%d];\nextern const u8 level9_attrs[%d];\n'
                % (len(flat_t), len(flat_a)))
        f.write('extern const EntidadeSpawn level9_entidades[%d];\n#endif\n' % len(ENTS))
    with open(os.path.join(ROOT, 'src', 'level9_data.c'), 'w') as f:
        f.write('#include "level9_data.h"\n')
        f.write(arr('level9_tiles', flat_t))
        f.write(arr('level9_attrs', flat_a))
        f.write('\nconst EntidadeSpawn level9_entidades[%d] = {\n' % len(ENTS))
        for t, x, y in ENTS:
            f.write('    {%d, %d, %d},\n' % (t, x, y))
        f.write('};\n')
    append_boat_frames()
    print('level9_data:', len(ENTS), 'entidades; preview /tmp/river.png')


if __name__ == '__main__':
    main()
