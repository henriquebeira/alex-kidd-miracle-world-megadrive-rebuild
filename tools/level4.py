#!/usr/bin/env python3
"""Fase 4 Ilha de St. Nurari (ilha secreta do ceu apos Lake Fathom):
extrai mapa/entidades/tileset do original akmw.

Layout theIslandOfStNurari: 8 telas (18AE8..18D7D) — as 5 primeiras
sao a fase normal (termina no castelo) e as 3 ultimas (piramide de
caixas estrela, sacos de dinheiro, bolas + onigiri) sao a area bonus
que o original abre com largura maior (bonus: layout $8AD6, width 7).
Tileset loadTheIslandOfStNurariTileset: mainSet4 em $4720 (tile 57),
caixas em $4020, saco/nuvem em $44A0 (tile 37). Paleta da ilha.
"""
import os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from PIL import Image
from extract_levels import load_metatiles, parse_palette
from extract_sprites import parse_files, sms_rgb, ORIG, ROOT
from sms import xrle
from title import decompress_title_tiles

SCREENS = ['_DATA_18AE8_', '_DATA_18B52_', '_DATA_18BC4_', '_DATA_18C42_',
           '_DATA_18C8D_', '_DATA_18CFB_', '_DATA_18D3A_', '_DATA_18D7D_']
W, H = 8 * 32, 24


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
    dec(0x4720, open(os.path.join(ORIG, 'graphics/mainSet4.bin'), 'rb').read())
    out = Image.new('P', (256, 64))
    out.putpalette([c for rgb in pal for c in rgb] + [0] * (768 - 48))
    for t in range(256):
        for y in range(8):
            for x in range(8):
                v = sum(((vram[t * 32 + y * 4 + p] >> (7 - x)) & 1) << p for p in range(4))
                out.putpixel(((t % 32) * 8 + x, (t // 32) * 8 + y), v)
    out.save(os.path.join(ROOT, 'res', 'tiles_mt4.png'))
    return out


def main():
    pal = [sms_rgb(b) for b in parse_palette('TheIslandOfStNurariPalette')[:16]]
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
            im = ts.crop(((t % 32) * 8, (t // 32) * 8, (t % 32) * 8 + 8, (t // 32) * 8 + 8)).convert('RGB')
            if a & 4: im = im.transpose(Image.FLIP_LEFT_RIGHT)
            if a & 2: im = im.transpose(Image.FLIP_TOP_BOTTOM)
            img.paste(im, (tx * 8, ty * 8))
    img.save('/tmp/ilha.png')
    # entidades (screenDescriptors da ilha + passaros da area bonus)
    # tipos port: 0 passaro, 6 escorpiao, 24 planta
    # Descritores originais: tipo, y, x (nessa ordem no loader).
    ents = [
        (24, 1 * 256 + 0xA8, 0xA8),         # $2C planta tela2 (m445: era 10 chama)
        (6, 2 * 256 + 0xE0, 0x98),          # $3E escorpiao tela3, no chao (+8: pes na linha solida, atras da grama c/ prioridade, igual ao Alex)
        (6, 3 * 256 + 0x30, 0x98),          # $3E tela4, no chao (+8 idem)
        (6, 3 * 256 + 0xB0, 0x41),          # $3E tela4 (sobre bolas; +9 p/ assentar no topo das bolas, y=$80)
        (0, 3 * 256 + 0xD8, 0x70),          # $2D passaro tela4
        (0, 5 * 256 + 0xA0, 0x38),          # passaro bonus tela6 (desc. lake part2)
        (0, 6 * 256 + 0xB0, 0x60),          # passaro bonus tela7 (sacos)
        (12, 7 * 256 + 0x70, 0x28),         # escorpiao dentro das bolas, andando sobre elas (lugar do passaro)
    ]
    # Topo da coluna (tx232,ty4) e a caixa ? da vida, igual ao
    # corte original; abaixo ficam as caixas estrela.
    tiles[4][232], tiles[4][233] = 5, 6
    tiles[5][232], tiles[5][233] = 7, 8
    flat_t = [tiles[y][x] for y in range(H) for x in range(W)]
    flat_a = [attrs[y][x] for y in range(H) for x in range(W)]
    def arr(name, vals):
        lines = ['    ' + ', '.join(str(v) for v in vals[i:i+16]) + ',' for i in range(0, len(vals), 16)]
        return 'const u8 %s[%d] = {\n%s\n};\n' % (name, len(vals), '\n'.join(lines))
    with open(os.path.join(ROOT, 'src', 'level4_data.h'), 'w') as f:
        f.write('/* Gerado por tools/level4.py do original akmw (Ilha de St. Nurari). */\n')
        f.write('#ifndef LEVEL4_DATA_H\n#define LEVEL4_DATA_H\n#include <genesis.h>\n#include "level1_data.h"\n')
        f.write('#define LEVEL4_W %d\n#define LEVEL4_H %d\n' % (W, H))
        f.write('#define LEVEL4_SPAWN_X 27 /* original $1B */\n#define LEVEL4_SPAWN_Y 144\n')
        f.write('extern const u8 level4_tiles[%d];\nextern const u8 level4_attrs[%d];\n' % (len(flat_t), len(flat_a)))
        f.write('extern const EntidadeSpawn level4_entidades[%d];\n#endif\n' % len(ents))
    with open(os.path.join(ROOT, 'src', 'level4_data.c'), 'w') as f:
        f.write('#include "level4_data.h"\n')
        f.write(arr('level4_tiles', flat_t)); f.write(arr('level4_attrs', flat_a))
        f.write('\nconst EntidadeSpawn level4_entidades[%d] = {\n' % len(ents))
        for t, x, y in ents: f.write('    {%d, %d, %d},\n' % (t, x, y))
        f.write('};\n')
    print('level4_data:', len(ents), 'entidades; preview /tmp/ilha.png')


if __name__ == '__main__':
    main()
