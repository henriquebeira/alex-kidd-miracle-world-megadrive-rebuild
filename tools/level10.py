#!/usr/bin/env python3
"""Fase 10 Bingoo Lowland: mapa/entidades/tileset/sprites do original.

Layout bingooLowlandDescriptor: 15 telas (_DATA_1A08A_.._DATA_1A28F_).
Tileset loadBingooLowlandTileset: fill $46A0, mainSet2 $4720,
aditionalSet2 $4EC0; caixas $4020 e saco/nuvem $44A0 como nas outras.
Musica base, spawn ($20,$88), loja tela 1 porta x=$70 (estoque
_DATA_1BE69_: Peticopter $200, Capsula B $120, Telepatia $100).
Entidades: $3E escorpiao, $2C planta (sobe/desce $40 frames,
ySpeed -$80), $40 nuvem escura (vira $41 raio apos 16 frames,
anim 20 frames + SOUND_LIGHTNING), $57 chama parada (anim 16f),
$3D chama circular, $1F Parplin (Paper Head, tela 15 x=$B0 y=$80,
dado 6). Sprites: planta _DATA_856E_ (tiles $BB-$BF,
loadPlantTiles _DATA_1DE49_), chama _DATA_85AB_/_85B9_ (tiles
$A0-$A7, loadFlameTiles _DATA_1DFA9_), nuvem _DATA_85D5_ (tiles
$99-$9E, loadDarkCloudTiles _DATA_1E0C9_) + raio _DATA_8612_..
(tiles $9F, loadLightningTiles _DATA_1E0A9_). Parplin: parplinTiles
p/ VRAM $6400 (tile $20), mesma danca/contagem/joga do Gooseka
(opponentSettings), jogadas parplinThrows.
"""
import os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from PIL import Image
from extract_levels import load_metatiles, parse_palette
from extract_sprites import parse_files, sms_rgb, ORIG, ROOT, decode_tile32, render_sprite_frame
from sms import xrle, parse_asm
from title import decompress_title_tiles, sms_tile_pixels
from extract import PAL_SPR

SCREENS = ['_DATA_1A08A_', '_DATA_1A0BF_', '_DATA_1A0F2_', '_DATA_1A128_',
           '_DATA_1A143_', '_DATA_1A169_', '_DATA_1A1DE_', '_DATA_1A1EB_',
           '_DATA_1A201_', '_DATA_1A209_', '_DATA_1A243_', '_DATA_1A258_',
           '_DATA_1A26B_', '_DATA_1A27A_', '_DATA_1A28F_']
W, H = 15 * 32, 24
# tipos port: 6 escorpiao, 15 chama circular, 24 planta, 25 nuvem, 26 chama
ENTS = [
    (6, 1 * 256 + 0x88, 0x50), (6, 1 * 256 + 0xC0, 0x50),
    (24, 2 * 256 + 0x30, 0xA0), (24, 2 * 256 + 0x90, 0xA0),
    (25, 3 * 256 + 0xC0, 0x10), (24, 3 * 256 + 0x38, 0xA0),
    (24, 3 * 256 + 0x80, 0xA0), (24, 3 * 256 + 0xC8, 0xA0),
    (25, 4 * 256 + 0x38, 0x10),
    (6, 5 * 256 + 0xE0, 0x90),
    (25, 6 * 256 + 0x80, 0x20), (6, 6 * 256 + 0x30, 0x90),
    (6, 6 * 256 + 0xC0, 0x90),
    (25, 7 * 256 + 0xC0, 0x20), (6, 7 * 256 + 0x60, 0x90),
    (6, 7 * 256 + 0xC0, 0x90),
    (25, 8 * 256 + 0xA0, 0x10), (26, 8 * 256 + 0x30, 0x80),
    (26, 8 * 256 + 0xC0, 0x90),
    (25, 9 * 256 + 0xB0, 0x20), (15, 9 * 256 + 0x70, 0x78),
    (26, 10 * 256 + 0x40, 0x90), (15, 10 * 256 + 0xA0, 0x78),
    (15, 11 * 256 + 0x80, 0x78), (15, 11 * 256 + 0xC0, 0x78),
    (25, 12 * 256 + 0x20, 0x10), (26, 12 * 256 + 0x60, 0x80),
    (15, 12 * 256 + 0xA0, 0x58), (26, 12 * 256 + 0xE0, 0x60),
    (25, 13 * 256 + 0xC0, 0x20), (15, 13 * 256 + 0x28, 0x38),
    (15, 13 * 256 + 0x80, 0x40), (15, 13 * 256 + 0xB0, 0x50),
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
    dec(0x4EC0, open(os.path.join(ORIG, 'graphics/aditionalSet2.bin'), 'rb').read())
    out = Image.new('P', (256, 64))
    out.putpalette([c for rgb in pal for c in rgb] + [0] * (768 - 48))
    for t in range(256):
        for y in range(8):
            for x in range(8):
                v = sum(((vram[t * 32 + y * 4 + p] >> (7 - x)) & 1) << p for p in range(4))
                out.putpixel(((t % 32) * 8 + x, (t // 32) * 8 + y), v)
    out.save(os.path.join(ROOT, 'res', 'tiles_mt10.png'))
    return out


def render_desc(labels, mem, frame_label, pats, pal_rgb, tile_base):
    off = labels[frame_label]
    cnt = mem[off]
    data = [mem.get(off + i, 0) for i in range(2 + cnt + 2 * cnt)]
    desc = [0, cnt, data[1]] + data[2:2 + cnt]
    for i in range(cnt):
        desc += [data[2 + cnt + 2 * i], data[2 + cnt + 2 * i + 1] - tile_base]
    rgba, bbox = render_sprite_frame(desc, pats, pal_rgb, anchor=(8, 4),
                                     decoder=decode_tile32)
    print(frame_label, bbox)
    return rgba


def append_enemy_sprites():
    labels, mem = parse_files(['graphics/tiles.asm', 'data/spriteDescriptors.asm'])
    pal_rgb = [sms_rgb(b) for b in parse_palette('BingooLowlandPalette')[16:]]
    sheet = Image.open(os.path.join(ROOT, 'res', 'enemies.png')).convert('P')
    if sheet.height < 384:
        new = Image.new('P', (128, 384))
        new.putpalette(sheet.getpalette())
        new.paste(sheet, (0, 0))
        sheet = new
    pal_index = {c: i for i, c in enumerate(pal_rgb)}
    def pats(label, n):
        toff = labels[label]
        return [[mem.get(toff + t * 32 + k, 0) for k in range(32)]
                for t in range(n)]
    # planta 38; chama 39/40; nuvem 41; raio 42-45 (desc 0/6/12/19)
    cloud_pats = pats('_DATA_1E0C9_', 6) + pats('_DATA_1E0A9_', 1)
    jobs = [(38, '_DATA_856E_', pats('_DATA_1DE49_', 5), 0xBB),
            (39, '_DATA_85AB_', pats('_DATA_1DFA9_', 8), 0xA0),
            (40, '_DATA_85B9_', pats('_DATA_1DFA9_', 8), 0xA0),
            (41, '_DATA_85D5_', cloud_pats, 0x99),
            (42, '_DATA_8612_', cloud_pats, 0x99),
            (43, '_DATA_86C9_', cloud_pats, 0x99),
            (44, '_DATA_87EC_', cloud_pats, 0x99),
            (45, '_DATA_89C8_', cloud_pats, 0x99)]
    # labels dos descritores de raio conferidos na tabela _DATA_85EA_
    for fi, label, p, base in jobs:
        if label not in labels:
            print('SEM LABEL', label)
            continue
        rgba = render_desc(labels, mem, label, p, pal_rgb, base)
        cx, cy = (fi % 4) * 32, (fi // 4) * 32
        for y in range(32):
            for x in range(32):
                px = rgba.getpixel((x, y))
                sheet.putpixel((cx + x, cy + y),
                               pal_index[px[:3]] if px[3] else 0)
    sheet.save(os.path.join(ROOT, 'res', 'enemies.png'))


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

    # mesma ordem da folha do Gooseka: danca0/1, conta0/1, joga0/1/2
    addrs = [0x92FC, 0x9316, 0x934D, 0x9330, 0x93A3, 0x93C9, 0x93EF]
    sheet = Image.new('P', (336, 40), 0)
    sheet.putpalette([v for c in pal_rgb for v in c] + [0] * (256 * 3 - 48))
    for i, addr in enumerate(addrs):
        sheet.paste(frame_image(addr), (48 * i, 0))
    sheet.save(os.path.join(ROOT, 'res', 'parplin_sheet.png'))
    print('res/parplin_sheet.png')


def main():
    pal = [sms_rgb(b) for b in parse_palette('BingooLowlandPalette')[:16]]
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
    img.resize((W * 2, H * 2)).save('/tmp/bingoo.png')
    print('tiles usados', sorted(set(t for r in tiles for t in r)))
    flat_t = [tiles[y][x] for y in range(H) for x in range(W)]
    flat_a = [attrs[y][x] for y in range(H) for x in range(W)]
    def arr(name, vals):
        lines = ['    ' + ', '.join(str(v) for v in vals[i:i + 16]) + ','
                 for i in range(0, len(vals), 16)]
        return 'const u8 %s[%d] = {\n%s\n};\n' % (name, len(vals), '\n'.join(lines))
    with open(os.path.join(ROOT, 'src', 'level10_data.h'), 'w') as f:
        f.write('/* Gerado por tools/level10.py do original akmw (Bingoo Lowland). */\n')
        f.write('#ifndef LEVEL10_DATA_H\n#define LEVEL10_DATA_H\n#include <genesis.h>\n#include "level1_data.h"\n')
        f.write('#define LEVEL10_W %d\n#define LEVEL10_H %d\n' % (W, H))
        f.write('#define LEVEL10_SPAWN_X 32\n#define LEVEL10_SPAWN_Y 136\n')
        f.write('extern const u8 level10_tiles[%d];\nextern const u8 level10_attrs[%d];\n'
                % (len(flat_t), len(flat_a)))
        f.write('extern const EntidadeSpawn level10_entidades[%d];\n#endif\n' % len(ENTS))
    with open(os.path.join(ROOT, 'src', 'level10_data.c'), 'w') as f:
        f.write('#include "level10_data.h"\n')
        f.write(arr('level10_tiles', flat_t))
        f.write(arr('level10_attrs', flat_a))
        f.write('\nconst EntidadeSpawn level10_entidades[%d] = {\n' % len(ENTS))
        for t, x, y in ENTS:
            f.write('    {%d, %d, %d},\n' % (t, x, y))
        f.write('};\n')
    append_enemy_sprites()
    build_parplin_sheet()
    print('level10_data:', len(ENTS), 'entidades; preview /tmp/bingoo.png')


if __name__ == '__main__':
    main()
