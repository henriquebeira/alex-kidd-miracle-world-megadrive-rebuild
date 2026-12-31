#!/usr/bin/env python3
"""Fase 11 The Radactian Castle: mapa/entidades/tileset do original.

Descritor: grade 5x4 telas, spawn tela 11 (linha 2, coluna 0) em
($20,$88) => global (32,520). Tileset: caixas $4020, saco/nuvem
$44A0, level11MainSet $4720 (loadTheIslandOfStNurariTileset).
Musica do castelo $84. Sem loja. Chefe: Gooseka ($1D, dado 3) na
tela 15; principe Egle ($51 dado 1) na tela 5, liberado socando
os dois changers $4B dado 1 (_RAM_C07F_ == 2).
Entidades: $2F sapo, $3E dado0 escorpiao / dado1 chama que anda,
$20 morcego, $57 chama parada, $52 dado5 vida / dado2 carta /
dado1 telepatia, $10/$11 blocos moveis de nametable ($14),
$16 armadilha de espinhos que avanca.
"""
import os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from PIL import Image
from extract_levels import load_metatiles, parse_palette
from extract_sprites import parse_files, sms_rgb, ORIG, ROOT, decode_tile32, render_sprite_frame
from sms import parse_asm
from sms import xrle
from title import decompress_title_tiles

ROWS = [
    ['_DATA_1A328_', '_DATA_1A328_', '_DATA_1A389_', '_DATA_1A3EE_', '_DATA_1A440_'],
    ['_DATA_1A498_', '_DATA_1A498_', '_DATA_1A51F_', '_DATA_1A566_', '_DATA_1A5D6_'],
    ['_DATA_1A63C_', '_DATA_1A6BE_', '_DATA_1A747_', '_DATA_1A7C2_', '_DATA_1A81F_'],
    ['_DATA_1A84E_', '_DATA_1A84E_', '_DATA_1A8AB_', '_DATA_1A91A_', '_DATA_1A985_'],
]
W, H = 5 * 32, 4 * 24
# tipos port: 6 escorpiao, 7 sapo, 10 chama que anda, 18 morcego,
# 20 telepatia, 26 chama parada, 27 vida, 28 carta, 29 principe
def S(screen, x, y):
    return ((screen - 1) % 5) * 256 + x, ((screen - 1) // 5) * 192 + y
ENTS = []
for tipo, scr, x, y in [
    (7, 2, 0x70, 0x40),
    (6, 3, 0x80, 0x40), (18, 3, 0x80, 0x20), (18, 3, 0x50, 0x70),
    (27, 4, 0xE0, 0x50), (10, 4, 0x60, 0x30), (10, 4, 0xB0, 0x30),
    (18, 4, 0x60, 0x78), (18, 4, 0xB0, 0x78),
    (29, 5, 0x48, 0x90),
    (10, 7, 0xA0, 0xA0), (18, 7, 0x90, 0x18),
    (18, 8, 0x18, 0x20), (28, 8, 0x10, 0x30),
    (10, 9, 0x28, 0xA0), (6, 9, 0x80, 0xA0),
    (18, 10, 0xC0, 0x18),
    (10, 13, 0xD8, 0xA0), (10, 13, 0x60, 0xA0), (10, 13, 0xA0, 0xA0),
    (10, 14, 0xD8, 0xA0), (10, 14, 0x60, 0xA0), (10, 14, 0xA0, 0xA0),
    (26, 17, 0x50, 0x50), (26, 17, 0xA0, 0x50), (26, 17, 0x20, 0xA0),
    (20, 17, 0x80, 0x90),
    (6, 18, 0x70, 0xA0),
    (10, 20, 0x40, 0x80), (10, 20, 0x80, 0x50),
    # blocos moveis $10 (tela 12) / $11 (tela 19) e armadilha $16 (tela 9)
    (30, 12, 0x20, 0x38), (30, 12, 0x40, 0x58), (30, 12, 0x60, 0x78),
    (30, 12, 0x80, 0x58), (30, 12, 0xA0, 0x38),
    (31, 19, 0x58, 0x28), (31, 19, 0xA8, 0x28),
    (32, 9, 0x20, 0x20),
    (10, 20, 0x50, 0x20), (10, 20, 0xA0, 0x80),
]:
    gx, gy = S(scr, x, y)
    ENTS.append((tipo, gx, gy))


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
    dec(0x4720, open(os.path.join(ORIG, 'graphics/level11MainSet.bin'), 'rb').read())
    out = Image.new('P', (256, 64))
    out.putpalette([c for rgb in pal for c in rgb] + [0] * (768 - 48))
    for t in range(256):
        for y in range(8):
            for x in range(8):
                v = sum(((vram[t * 32 + y * 4 + p] >> (7 - x)) & 1) << p for p in range(4))
                out.putpixel(((t % 32) * 8 + x, (t // 32) * 8 + y), v)
    out.save(os.path.join(ROOT, 'res', 'tiles_mt11.png'))
    return out

def append_enemy_sprites():
    """Frames 46 vida, 47 carta, 48 principe preso, 49/50 principe
    falando (descritores _DATA_8057_/_830B_/_8331_ do original;
    tiles letter $7100->$88, Egle $7180->$8C, vida _DATA_17191_)."""
    labels, mem = parse_files(['graphics/tiles.asm',
                               'data/spriteDescriptors.asm'])
    labels_d, mem_d = parse_asm(os.path.join(ORIG, 'data.asm'))
    pal_rgb = [sms_rgb(b) for b in parse_palette('TheRadactianCastlePalette')[16:]]
    sheet = Image.open(os.path.join(ROOT, 'res', 'enemies.png')).convert('P')
    if sheet.height < 416:
        new = Image.new('P', (128, 416))
        new.putpalette(sheet.getpalette())
        new.paste(sheet, (0, 0))
        sheet = new
    pal_index = {c: i for i, c in enumerate(pal_rgb)}
    def pats(label, n, src=None):
        lab, mm = src or (labels, mem)
        off = lab[label]
        return [[mm.get(off + t * 32 + k, 0) for k in range(32)]
                for t in range(n)]
    def render_desc(frame_label, patterns, tile_base, second=False,
                    anchor=(8, 4)):
        off = labels[frame_label]
        cnt = mem[off]
        size = 2 + cnt + 2 * cnt
        if second:
            off += size
        data = [mem.get(off + i, 0) for i in range(size)]
        desc = [0, cnt, data[1]] + data[2:2 + cnt]
        for i in range(cnt):
            desc += [data[2 + cnt + 2 * i],
                     data[2 + cnt + 2 * i + 1] - tile_base]
        rgba, bbox = render_sprite_frame(desc, patterns, pal_rgb,
                                         anchor=anchor,
                                         decoder=decode_tile32)
        print(frame_label, bbox)
        return rgba
    jobs = [
        (46, None, pats('_DATA_17191_', 4, (labels_d, mem_d)), 0),
        (47, '_DATA_8057_', pats('tiles_letter', 4), 0x88),
        (48, '_DATA_830B_', pats('_DATA_1D0C9_', 20), 0x8C),
        (49, '_DATA_8331_', pats('_DATA_1D0C9_', 20), 0x8C),
    ]
    for fi, label, patterns, base in jobs:
        if label is None:
            # vida: lifeSpriteDescriptor, tiles y 0/8 a partir da
            # entidade (spawn y=$50, chao em $60); ancora padrao
            # (8,4) igual aos outros itens -- (8,8) enterrava 4px.
            desc = [0, 4, 0, 0, 0, 8, 8, 0, 0, 8, 1, 0, 2, 8, 3]
            rgba, bbox = render_sprite_frame(desc, patterns, pal_rgb,
                                             anchor=(8, 4),
                                             decoder=decode_tile32)
            print('vida', bbox)
        else:
            # Principe: descritor ja ocupa y 0..31 (pes em 24..31);
            # ancora (8,4) cortava os pes fora da celula (m241).
            rgba = render_desc(label, patterns, base,
                               anchor=(8, 0) if fi >= 48 else (8, 4))
        cx, cy = (fi % 4) * 32, (fi // 4) * 32
        for y in range(32):
            for x in range(32):
                px = rgba.getpixel((x, y))
                sheet.putpixel((cx + x, cy + y),
                               pal_index[px[:3]] if px[3] else 0)
    # segundo frame do principe falando (_DATA_8331_ tem 2 frames)
    rgba = render_desc('_DATA_8331_', pats('_DATA_1D0C9_', 20), 0x8C,
                       second=True, anchor=(8, 0))
    fi = 50
    cx, cy = (fi % 4) * 32, (fi // 4) * 32
    for y in range(32):
        for x in range(32):
            px = rgba.getpixel((x, y))
            sheet.putpixel((cx + x, cy + y),
                           pal_index[px[:3]] if px[3] else 0)
    sheet.save(os.path.join(ROOT, 'res', 'enemies.png'))


def main():
    pal = [sms_rgb(b) for b in parse_palette('TheRadactianCastlePalette')[:16]]
    ts = build_tileset_png(pal)
    mt = load_metatiles()
    L, M = parse_files(['data/levels/layouts.asm'])
    tiles = [[0] * W for _ in range(H)]
    attrs = [[0] * W for _ in range(H)]
    for gy, row in enumerate(ROWS):
        for gx, label in enumerate(row):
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
    img.save('/tmp/castle.png')
    img.resize((W * 4, H * 4)).save('/tmp/castle_small.png')
    print('tiles usados', sorted(set(t for r in tiles for t in r)))
    print('attrs solidos/quebraveis', sorted(set(a for r in attrs for a in r)))
    flat_t = [tiles[y][x] for y in range(H) for x in range(W)]
    flat_a = [attrs[y][x] for y in range(H) for x in range(W)]
    def arr(name, vals):
        lines = ['    ' + ', '.join(str(v) for v in vals[i:i + 16]) + ','
                 for i in range(0, len(vals), 16)]
        return 'const u8 %s[%d] = {\n%s\n};\n' % (name, len(vals), '\n'.join(lines))
    with open(os.path.join(ROOT, 'src', 'level11_data.h'), 'w') as f:
        f.write('/* Gerado por tools/level11.py do original akmw (Radactian Castle). */\n')
        f.write('#ifndef LEVEL11_DATA_H\n#define LEVEL11_DATA_H\n#include <genesis.h>\n#include "level1_data.h"\n')
        f.write('#define LEVEL11_W %d\n#define LEVEL11_H %d\n' % (W, H))
        f.write('#define LEVEL11_SPAWN_X 32\n#define LEVEL11_SPAWN_Y 520\n')
        f.write('extern const u8 level11_tiles[%d];\nextern const u8 level11_attrs[%d];\n'
                % (len(flat_t), len(flat_a)))
        f.write('extern const EntidadeSpawn level11_entidades[%d];\n#endif\n' % len(ENTS))
    with open(os.path.join(ROOT, 'src', 'level11_data.c'), 'w') as f:
        f.write('#include "level11_data.h"\n')
        f.write(arr('level11_tiles', flat_t))
        f.write(arr('level11_attrs', flat_a))
        f.write('\nconst EntidadeSpawn level11_entidades[%d] = {\n' % len(ENTS))
        for t, x, y in ENTS:
            f.write('    {%d, %d, %d},\n' % (t, x, y))
        f.write('};\n')
    append_enemy_sprites()
    print('level11_data:', len(ENTS), 'entidades; preview /tmp/castle.png')


if __name__ == '__main__':
    main()
