#!/usr/bin/env python3
"""Fase 15 The Kingdom of Nibana Part 2: mapa/entidades/tileset.

Descriptor: 11 telas (_DATA_1AC6E_), metatilesTableA, spawn
($20,$88), musica base, tile updater updateSwampTiles.
Tileset: mainSet2 $4720 + mainSet5 $4920 + aditionalSet2 $4EC0
(como Village/City); caixas $4020 e saco/nuvem $44A0.
Loja tela 1 porta x=$50 (shopDoorsConfigs $50/$CC10, estoque
_DATA_1BE81_: Sukopako $200, Bracelete $100, Po $100 -- mesmos
blocos da loja das fases 1-2). Entidades: $3E escorpiao,
$2F sapo, $2C planta; tela 11 com Parplin $1F dado 7
(x=$B0,y=$80), revanche do Paper Head com 2a forma (dado impar).
Folha do Parplin estendida: + corpo $9395, cabeca $9387 e
feitico $974B (descritores do original, tiles do Parplin)."""
import os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from PIL import Image
from extract_levels import load_metatiles, parse_palette
from extract_sprites import parse_files, sms_rgb, ORIG, ROOT
from sms import parse_asm
from title import sms_tile_pixels
from extract import PAL_SPR
from sms import xrle
from title import decompress_title_tiles

SCREENS = ['_DATA_1AC84_', '_DATA_1ACB3_', '_DATA_1ACF0_', '_DATA_1AD25_',
           '_DATA_1AD58_', '_DATA_1AD94_', '_DATA_1ADD2_', '_DATA_1AE0D_',
           '_DATA_1AE64_', '_DATA_1AEA6_', '_DATA_1AF0D_']
W, H = 11 * 32, 24
# tipos port: 6 escorpiao ($3E), 7 sapo ($2F), 24 planta ($2C)
# (tela, tipo, x, y) dos screenDescriptors originais
ENTS = [(t, scr * 256 + x, y) for scr, t, x, y in [
    (2, 6, 0x50, 0x90), (2, 6, 0xA0, 0x90),
    (3, 7, 0x20, 0x70), (3, 6, 0x60, 0x50), (3, 6, 0x90, 0x80),
    (4, 6, 0x20, 0x90), (4, 6, 0x70, 0x90), (4, 7, 0xB0, 0x90),
    (4, 24, 0xD0, 0xA0),
    (5, 6, 0x78, 0x90), (5, 24, 0xA0, 0xA0), (5, 6, 0xE0, 0x90),
    (6, 6, 0x60, 0x90), (6, 6, 0xA0, 0x90), (6, 7, 0xF0, 0x60),
    (7, 6, 0x80, 0x40), (7, 6, 0x60, 0x90),
    (8, 6, 0x60, 0x90), (8, 24, 0xB0, 0xA0),
    (9, 7, 0xB0, 0x50), (9, 6, 0x20, 0x90),
]]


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
    out.save(os.path.join(ROOT, 'res', 'tiles_mt15.png'))
    return out


def build_parplin_sheet():
    labels, mem = parse_asm(os.path.join(ORIG, 'data.asm'))
    labels_s, mem_s = parse_asm(os.path.join(ORIG, 'data',
                                             'spriteDescriptors.asm'))
    pal_rgb = [sms_rgb(b) for b in PAL_SPR]
    off = labels['parplinTiles']
    raw = bytes(mem.get(off + i, 0) for i in range(690))
    bp, _used = decompress_title_tiles(raw)
    off = labels['battleTiles']
    raw = bytes(mem.get(off + i, 0) for i in range(2048))
    bp_battle, _used = decompress_title_tiles(raw)

    def frame_image(desc_addr):
        n = mem_s[desc_addr]
        ys = [mem_s[desc_addr + 2 + i] for i in range(n)]
        pairs = [(mem_s[desc_addr + 2 + n + 2 * i],
                  mem_s[desc_addr + 2 + n + 2 * i + 1]) for i in range(n)]
        img = Image.new('P', (48, 40), 0)
        img.putpalette([v for c in pal_rgb for v in c]
                       + [0] * (256 * 3 - 48))
        px = img.load()
        for i in range(n):
            x, t = pairs[i]
            if x >= 0x80:
                x -= 256
            if t >= 0x80:
                tp = sms_tile_pixels(bp_battle, t - 0x80 + 1)
            else:
                tp = sms_tile_pixels(bp, t - 0x20 + 1)
            for r in range(8):
                for c in range(8):
                    v = tp[r * 8 + c]
                    X, Y = 16 + x + c, ys[i] + r
                    if v and 0 <= X < 48 and 0 <= Y < 40:
                        px[X, Y] = v
        return img

    # danca0/1, conta0/1, joga0/1/2 + corpo $9395, cabeca $9387,
    # feitico $974B (2a forma, dado 7 impar)
    addrs = [0x92FC, 0x9316, 0x934D, 0x9330, 0x93A3, 0x93C9, 0x93EF,
             0x9395, 0x9387, 0x974B]
    sheet = Image.new('P', (480, 40), 0)
    sheet.putpalette([v for c in pal_rgb for v in c] + [0] * (256 * 3 - 48))
    for i, addr in enumerate(addrs):
        sheet.paste(frame_image(addr), (48 * i, 0))
    sheet.save(os.path.join(ROOT, 'res', 'parplin_sheet.png'))
    print('res/parplin_sheet.png')


def main():
    build_parplin_sheet()
    pal = [sms_rgb(b) for b in parse_palette('TheKingdomOfNibanaPart2Palette')[:16]]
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
    img.save('/tmp/nibana2.png')
    print('tiles usados', sorted(set(t for r in tiles for t in r)))
    flat_t = [tiles[y][x] for y in range(H) for x in range(W)]
    flat_a = [attrs[y][x] for y in range(H) for x in range(W)]
    def arr(name, vals):
        lines = ['    ' + ', '.join(str(v) for v in vals[i:i + 16]) + ','
                 for i in range(0, len(vals), 16)]
        return 'const u8 %s[%d] = {\n%s\n};\n' % (name, len(vals), '\n'.join(lines))
    with open(os.path.join(ROOT, 'src', 'level15_data.h'), 'w') as f:
        f.write('/* Gerado por tools/level15.py do original akmw (City of Radactian). */\n')
        f.write('#ifndef LEVEL15_DATA_H\n#define LEVEL15_DATA_H\n#include <genesis.h>\n#include "level1_data.h"\n')
        f.write('#define LEVEL15_W %d\n#define LEVEL15_H %d\n' % (W, H))
        f.write('#define LEVEL15_SPAWN_X 32\n#define LEVEL15_SPAWN_Y 136\n')
        f.write('extern const u8 level15_tiles[%d];\nextern const u8 level15_attrs[%d];\n'
                % (len(flat_t), len(flat_a)))
        f.write('extern const EntidadeSpawn level15_entidades[%d];\n#endif\n' % len(ENTS))
    with open(os.path.join(ROOT, 'src', 'level15_data.c'), 'w') as f:
        f.write('#include "level15_data.h"\n')
        f.write(arr('level15_tiles', flat_t))
        f.write(arr('level15_attrs', flat_a))
        f.write('\nconst EntidadeSpawn level15_entidades[%d] = {\n' % len(ENTS))
        for t, x, y in ENTS:
            f.write('    {%d, %d, %d},\n' % (t, x, y))
        f.write('};\n')
    print('level15_data:', len(ENTS), 'entidades; preview /tmp/nibana2.png')


if __name__ == '__main__':
    main()
