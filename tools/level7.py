#!/usr/bin/env python3
"""Fase 7 Mt. Kave: mapa/entidades/tileset/sprites do original.

Layout mtKaveDescriptor: 9 telas (_DATA_1938F_.._DATA_1977A_).
Tileset loadMtKaveTileset: fill $46A0 c/ $0A (tiles $35-$38),
level7MainSet $4720; caixas $4020 e saco/nuvem $44A0 como nas outras.
Entidades (screenDescriptors, tipo/y/x/dado): $54 pedra rolante,
$20 morcego, $3E escorpiao (dado 0), $63 bloco invisivel (tela 3),
$4B nametable changer dado 2 (telas 4 e 6, listas $88), $52 bola
de telepatia dado 1 (tela 4), $1E Chokkinna (Scissors Head, tela 9,
x=$B0 y=$80). Sprites: morcego _DATA_8BC2_/_DATA_8BCA_ (tiles
$BA-$BD, loadBatTiles _DATA_1ED89_), pedra _DATA_858A_/_DATA_8598_
(tiles $B4-$B9, loadRollingRockTiles _DATA_1DEE9_), bola _DATA_80C5_
(tiles $7C-$7F, tiles_telepathyBall). Chokkinna: chokkinnaTilesA+B
p/ VRAM $6400 (tile $20), danca $92FC/$9316, contagem $941A/$943B,
joga $948E/$94B4/$94DA (chokkinnaThrowSpriteDescriptor).
"""
import os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from PIL import Image
from extract_levels import load_metatiles, parse_palette
from extract_sprites import parse_files, sms_rgb, ORIG, ROOT, decode_tile32, render_sprite_frame
from sms import xrle, parse_asm
from title import decompress_title_tiles, sms_tile_pixels
from extract import PAL_SPR

SCREENS = ['_DATA_1938F_', '_DATA_1941C_', '_DATA_19497_', '_DATA_19514_',
           '_DATA_195A7_', '_DATA_19633_', '_DATA_196A2_', '_DATA_19725_',
           '_DATA_1977A_']
W, H = 9 * 32, 24
# tipos port: 6 escorpiao, 18 morcego, 19 pedra, 20 bola telepatia
ENTS = [
    # tela 2: pedra, morcego
    (19, 1 * 256 + 0x60, 0x40), (18, 1 * 256 + 0xB8, 0x68),
    # tela 3: escorpiao, pedra, $63 invisivel (sem sprite; tratado
    # no gameplay: socar remove o metatile em _RAM_CC08_)
    (6, 2 * 256 + 0x18, 0x90), (19, 2 * 256 + 0xB0, 0x40),
    # tela 4: bola de telepatia, morcego
    (20, 3 * 256 + 0x30, 0xA0), (18, 3 * 256 + 0xE0, 0x88),
    # tela 5: chama circular $3D, escorpiao
    (15, 4 * 256 + 0x78, 0x60), (6, 4 * 256 + 0x60, 0x90),
    # tela 6: pedra
    (19, 5 * 256 + 0xB0, 0x50),
    # tela 7: escorpiao
    (6, 6 * 256 + 0x40, 0x50),
    # tela 8: escorpiao, morcego, escorpiao
    (6, 7 * 256 + 0x10, 0x90), (18, 7 * 256 + 0x90, 0x60),
    (6, 7 * 256 + 0xB0, 0x90),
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
    # fillVram $46A0, $80 bytes, byte $0A
    for i in range(0x80):
        vram[(0x46A0 & 0x3FFF) + i] = 0x0A
    dec(0x4720, open(os.path.join(ORIG, 'graphics/level7MainSet.bin'), 'rb').read())
    out = Image.new('P', (256, 64))
    out.putpalette([c for rgb in pal for c in rgb] + [0] * (768 - 48))
    for t in range(256):
        for y in range(8):
            for x in range(8):
                v = sum(((vram[t * 32 + y * 4 + p] >> (7 - x)) & 1) << p for p in range(4))
                out.putpixel(((t % 32) * 8 + x, (t // 32) * 8 + y), v)
    out.save(os.path.join(ROOT, 'res', 'tiles_mt7.png'))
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
    pal_rgb = [sms_rgb(b) for b in parse_palette('MtKavePalette')[16:]]
    sheet = Image.open(os.path.join(ROOT, 'res', 'enemies.png')).convert('P')
    if sheet.height < 320:
        new = Image.new('P', (128, 320))
        new.putpalette(sheet.getpalette())
        new.paste(sheet, (0, 0))
        sheet = new
    pal_index = {c: i for i, c in enumerate(pal_rgb)}
    # morcego tiles $BA-$BD; pedra $B4-$B9; bola $7C-$7F
    def pats(label, n):
        toff = labels[label]
        return [[mem.get(toff + t * 32 + k, 0) for k in range(32)]
                for t in range(n)]
    jobs = [(30, '_DATA_8BC2_', pats('_DATA_1ED89_', 4), 0xBA),
            (31, '_DATA_8BCA_', pats('_DATA_1ED89_', 4), 0xBA),
            (32, '_DATA_858A_', pats('_DATA_1DEE9_', 6), 0xB4),
            (33, '_DATA_8598_', pats('_DATA_1DEE9_', 6), 0xB4),
            (34, '_DATA_80C5_', pats('tiles_telepathyBall', 4), 0x7C)]
    for fi, label, p, base in jobs:
        rgba = render_desc(labels, mem, label, p, pal_rgb, base)
        cx, cy = (fi % 4) * 32, (fi // 4) * 32
        for y in range(32):
            for x in range(32):
                px = rgba.getpixel((x, y))
                sheet.putpixel((cx + x, cy + y),
                               pal_index[px[:3]] if px[3] else 0)
    sheet.save(os.path.join(ROOT, 'res', 'enemies.png'))


def build_chokkinna_sheet():
    labels, mem = parse_asm(os.path.join(ORIG, 'data.asm'))
    labels_s, mem_s = parse_asm(os.path.join(ORIG, 'data',
                                             'spriteDescriptors.asm'))
    pal_rgb = [sms_rgb(b) for b in PAL_SPR]
    off = labels['chokkinnaTilesA']
    raw = bytes(mem.get(off + i, 0) for i in range(577))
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

    # mesma ordem da folha do Gooseka: danca0/1, conta0/1, joga0/1/2;
    # + corpo sem cabeca $9480, cabeca $9472 e feitico $974B
    # (2a forma do Chokkinna, fases 7 e 12)
    addrs = [0x92FC, 0x9316, 0x941A, 0x943B, 0x948E, 0x94B4, 0x94DA,
             0x9480, 0x9472, 0x974B]
    sheet = Image.new('P', (480, 40), 0)
    sheet.putpalette([v for c in pal_rgb for v in c] + [0] * (256 * 3 - 48))
    for i, addr in enumerate(addrs):
        sheet.paste(frame_image(addr), (48 * i, 0))
    sheet.save(os.path.join(ROOT, 'res', 'chokkinna_sheet.png'))
    print('res/chokkinna_sheet.png')


def main():
    pal = [sms_rgb(b) for b in parse_palette('MtKavePalette')[:16]]
    ts = build_tileset_png(pal)
    mt = load_metatiles()
    L, M = parse_files(['data/levels/layouts.asm'])
    tiles = [[0] * W for _ in range(H)]
    attrs = [[0] * W for _ in range(H)]
    metas = [[0] * (W // 2) for _ in range(H // 2)]
    for gx, label in enumerate(SCREENS):
        s = L[label]
        dec = xrle([M.get(s + i, 0) for i in range(600)])
        assert len(dec) >= 192, (label, len(dec))
        for i, m in enumerate(dec[:192]):
            metas[i // 16][gx * 16 + i % 16] = m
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
    img.resize((W * 2, H * 2)).save('/tmp/kave.png')
    print('tiles usados', sorted(set(t for r in tiles for t in r)))
    for gy in range(12):
        print(gy, ' '.join('%02x' % metas[gy][gx] for gx in range(W // 2)))
    flat_t = [tiles[y][x] for y in range(H) for x in range(W)]
    flat_a = [attrs[y][x] for y in range(H) for x in range(W)]
    def arr(name, vals):
        lines = ['    ' + ', '.join(str(v) for v in vals[i:i + 16]) + ','
                 for i in range(0, len(vals), 16)]
        return 'const u8 %s[%d] = {\n%s\n};\n' % (name, len(vals), '\n'.join(lines))
    with open(os.path.join(ROOT, 'src', 'level7_data.h'), 'w') as f:
        f.write('/* Gerado por tools/level7.py do original akmw (Mt. Kave). */\n')
        f.write('#ifndef LEVEL7_DATA_H\n#define LEVEL7_DATA_H\n#include <genesis.h>\n#include "level1_data.h"\n')
        f.write('#define LEVEL7_W %d\n#define LEVEL7_H %d\n' % (W, H))
        f.write('#define LEVEL7_SPAWN_X 32\n#define LEVEL7_SPAWN_Y 136\n')
        f.write('extern const u8 level7_tiles[%d];\nextern const u8 level7_attrs[%d];\n'
                % (len(flat_t), len(flat_a)))
        f.write('extern const EntidadeSpawn level7_entidades[%d];\n#endif\n' % len(ENTS))
    with open(os.path.join(ROOT, 'src', 'level7_data.c'), 'w') as f:
        f.write('#include "level7_data.h"\n')
        f.write(arr('level7_tiles', flat_t))
        f.write(arr('level7_attrs', flat_a))
        f.write('\nconst EntidadeSpawn level7_entidades[%d] = {\n' % len(ENTS))
        for t, x, y in ENTS:
            f.write('    {%d, %d, %d},\n' % (t, x, y))
        f.write('};\n')
    append_enemy_sprites()
    build_chokkinna_sheet()
    print('level7_data:', len(ENTS), 'entidades; preview /tmp/kave.png')


if __name__ == '__main__':
    main()
