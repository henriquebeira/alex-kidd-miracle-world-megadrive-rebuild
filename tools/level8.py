#!/usr/bin/env python3
"""Fase 8 The Blakwoods: mapa/entidades/tileset/sprites do original.

Layout theBlakwoodsDescriptor: 12 telas (_DATA_19808_.._DATA_19CFB_).
Tileset loadTheBlakwoodsTileset: aditionalSet2 $4EC0, level8MainSet
$46A0; caixas $4020 e saco/nuvem $44A0 como nas outras.
Entidades (screenDescriptors, tipo/y/x/dado): $20 morcego, $2A
macaco (joga folha $29), $25 urso chefe tela 12 (8 socos, vira
onigiri). Loja tela 1 porta x=$30: Sukopako $200, Capsula A $100,
Bastao de Voo $120 (_DATA_1BE5D_/_DATA_1BF6F_).
Sprites: macaco _DATA_8509_/_DATA_84F2_ (tiles $55-$60,
loadMonkeyTiles _DATA_1DB49_ + folha loadMonkeyLeafTiles
_DATA_1DCA9_), folha _DATA_851D_ (tile $60), urso _DATA_8A49_/
_8A87_ anda esq, _8ACB_/_8A87_ empina esq, _8B03_/_8B41_ anda dir,
_8B85_/_8B41_ empina dir (tiles $61+, loadGrizzlyBearTiles
_DATA_1E2A9_) em res/bear.png 48x48.
"""
import os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from PIL import Image
from extract_levels import load_metatiles, parse_palette
from extract_sprites import parse_files, sms_rgb, ORIG, ROOT, decode_tile32, render_sprite_frame
from sms import xrle
from title import decompress_title_tiles

SCREENS = ['_DATA_19808_', '_DATA_198A1_', '_DATA_19929_', '_DATA_199A1_',
           '_DATA_19A21_', '_DATA_19A63_', '_DATA_19ADE_', '_DATA_19B52_',
           '_DATA_19BCC_', '_DATA_19C2A_', '_DATA_19C90_', '_DATA_19CFB_']
W, H = 12 * 32, 24
# tipos port: 18 morcego, 21 macaco, 22 urso
ENTS = [
    (18, 1 * 256 + 0x90, 0x48),
    (18, 2 * 256 + 0x80, 0x40),
    (21, 3 * 256 + 0x55, 0x10),
    (18, 4 * 256 + 0xB0, 0x38),
    (18, 5 * 256 + 0x60, 0x70), (18, 5 * 256 + 0xC0, 0x28),
    (18, 6 * 256 + 0xA0, 0x80), (21, 6 * 256 + 0x5B, 0x10),
    (18, 8 * 256 + 0xB0, 0x20),
    (21, 9 * 256 + 0x28, 0x20),
    (21, 10 * 256 + 0x23, 0x10),
    (22, 11 * 256 + 0xD0, 0x70), (21, 11 * 256 + 0x48, 0x10),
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
    dec(0x4EC0, open(os.path.join(ORIG, 'graphics/aditionalSet2.bin'), 'rb').read())
    dec(0x46A0, open(os.path.join(ORIG, 'graphics/level8MainSet.bin'), 'rb').read())
    out = Image.new('P', (256, 64))
    out.putpalette([c for rgb in pal for c in rgb] + [0] * (768 - 48))
    for t in range(256):
        for y in range(8):
            for x in range(8):
                v = sum(((vram[t * 32 + y * 4 + p] >> (7 - x)) & 1) << p for p in range(4))
                out.putpixel(((t % 32) * 8 + x, (t // 32) * 8 + y), v)
    out.save(os.path.join(ROOT, 'res', 'tiles_mt8.png'))
    return out


def render_desc(labels, mem, frame_label, pats, pal_rgb, tile_base,
                cell=32, anchor=(8, 4)):
    off = labels[frame_label]
    cnt = mem[off]
    data = [mem.get(off + i, 0) for i in range(2 + cnt + 2 * cnt)]
    desc = [0, cnt, data[1]] + data[2:2 + cnt]
    for i in range(cnt):
        desc += [data[2 + cnt + 2 * i], data[2 + cnt + 2 * i + 1] - tile_base]
    rgba, bbox = render_sprite_frame(desc, pats, pal_rgb, cell=cell,
                                     anchor=anchor, decoder=decode_tile32)
    print(frame_label, bbox)
    return rgba


def append_enemy_sprites():
    labels, mem = parse_files(['graphics/tiles.asm', 'data/spriteDescriptors.asm'])
    pal_rgb = [sms_rgb(b) for b in parse_palette('TheBlakwoodsPalette')[16:]]
    sheet = Image.open(os.path.join(ROOT, 'res', 'enemies.png')).convert('P')
    pal_index = {c: i for i, c in enumerate(pal_rgb)}
    # macaco tiles $55-$5F crus + folha $60
    toff = labels['_DATA_1DB49_']
    pats = [[mem.get(toff + t * 32 + k, 0) for k in range(32)] for t in range(11)]
    loff = labels['_DATA_1DCA9_']
    pats.append([mem.get(loff + k, 0) for k in range(32)])
    jobs = [(35, '_DATA_8509_', pats, 0x55), (36, '_DATA_84F2_', pats, 0x55),
            (37, '_DATA_851D_', pats, 0x55)]
    for fi, label, p, base in jobs:
        rgba = render_desc(labels, mem, label, p, pal_rgb, base)
        cx, cy = (fi % 4) * 32, (fi // 4) * 32
        for y in range(32):
            for x in range(32):
                px = rgba.getpixel((x, y))
                sheet.putpixel((cx + x, cy + y),
                               pal_index[px[:3]] if px[3] else 0)
    sheet.save(os.path.join(ROOT, 'res', 'enemies.png'))
    # urso: 48x48, 6 frames (anda esq 0/1, empina esq, anda dir 0/1, empina dir)
    # _DATA_1E2A9_ e .incbin (parse_files nao le): bytes crus do arquivo
    bdata = open(os.path.join(ORIG, 'data/baserom_DATA_1E2A9_.inc'), 'rb').read()
    bpats = [[bdata[t * 32 + k] for k in range(32)] for t in range(87)]
    # frame 40x64: empinando, a ponta do facao sobe 16px acima
    # da cabeca (_DATA_8ACB_/_8B85_); recorte x por frame p/
    # caber a lamina inteira (offset compensado em enemies.c)
    bear40 = Image.new('P', (160, 128))
    bear40.putpalette(sheet.getpalette())
    crops = [0, 0, 8, 16, 16, 0]
    for fi, label in enumerate(['_DATA_8A49_', '_DATA_8A87_', '_DATA_8ACB_',
                                '_DATA_8B03_', '_DATA_8B41_', '_DATA_8B85_']):
        rgba = render_desc(labels, mem, label, bpats, pal_rgb, 0x61,
                           cell=128, anchor=(48, 48))
        for y in range(64):
            for x in range(40):
                px = rgba.getpixel((48 + crops[fi] + x, 32 + y))
                bear40.putpixel(((fi % 4) * 40 + x, (fi // 4) * 64 + y),
                                pal_index[px[:3]] if px[3] else 0)
    bear40.save(os.path.join(ROOT, 'res', 'bear40.png'))
    # folha sprite proprio 16x16: instanciar spr_enemies (FAST)
    # p/ folha com urso na tela estourava a alocacao e travava
    folha = Image.new('P', (16, 16))
    folha.putpalette(sheet.getpalette())
    for y in range(16):
        for x in range(16):
            folha.putpixel((x, y), sheet.getpixel((32 + x, 288 + y)))
    folha.save(os.path.join(ROOT, 'res', 'leaf.png'))
    macaco = Image.new('P', (64, 32))
    macaco.putpalette(sheet.getpalette())
    for fi, (sx, sy) in enumerate([(96, 256), (0, 288)]):
        for y in range(32):
            for x in range(32):
                macaco.putpixel((fi * 32 + x, y), sheet.getpixel((sx + x, sy + y)))
    macaco.save(os.path.join(ROOT, 'res', 'monkey.png'))


def main():
    pal = [sms_rgb(b) for b in parse_palette('TheBlakwoodsPalette')[:16]]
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
    img.resize((W * 2, H * 2)).save('/tmp/blakwoods.png')
    print('tiles usados', sorted(set(t for r in tiles for t in r)))
    flat_t = [tiles[y][x] for y in range(H) for x in range(W)]
    flat_a = [attrs[y][x] for y in range(H) for x in range(W)]
    def arr(name, vals):
        lines = ['    ' + ', '.join(str(v) for v in vals[i:i + 16]) + ','
                 for i in range(0, len(vals), 16)]
        return 'const u8 %s[%d] = {\n%s\n};\n' % (name, len(vals), '\n'.join(lines))
    with open(os.path.join(ROOT, 'src', 'level8_data.h'), 'w') as f:
        f.write('/* Gerado por tools/level8.py do original akmw (The Blakwoods). */\n')
        f.write('#ifndef LEVEL8_DATA_H\n#define LEVEL8_DATA_H\n#include <genesis.h>\n#include "level1_data.h"\n')
        f.write('#define LEVEL8_W %d\n#define LEVEL8_H %d\n' % (W, H))
        f.write('#define LEVEL8_SPAWN_X 32\n#define LEVEL8_SPAWN_Y 136\n')
        f.write('extern const u8 level8_tiles[%d];\nextern const u8 level8_attrs[%d];\n'
                % (len(flat_t), len(flat_a)))
        f.write('extern const EntidadeSpawn level8_entidades[%d];\n#endif\n' % len(ENTS))
    with open(os.path.join(ROOT, 'src', 'level8_data.c'), 'w') as f:
        f.write('#include "level8_data.h"\n')
        f.write(arr('level8_tiles', flat_t))
        f.write(arr('level8_attrs', flat_a))
        f.write('\nconst EntidadeSpawn level8_entidades[%d] = {\n' % len(ENTS))
        for t, x, y in ENTS:
            f.write('    {%d, %d, %d},\n' % (t, x, y))
        f.write('};\n')
    append_enemy_sprites()
    print('level8_data:', len(ENTS), 'entidades; preview /tmp/blakwoods.png')


if __name__ == '__main__':
    main()
