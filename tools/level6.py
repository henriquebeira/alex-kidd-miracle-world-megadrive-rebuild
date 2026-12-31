#!/usr/bin/env python3
"""Fase 6 Village of Namui: mapa/entidades/tileset/sprites do original.

Layout theVillageOfNamuiDescriptor: 9 telas (_DATA_1905E_.._DATA_1932F_).
Tileset loadTheVillageOfNamuiTileset: mainSet2 $4720, mainSet5 $4920,
aditionalSet2 $4EC0; caixas $4020 e saco/nuvem $44A0 como nas outras.
Entidades (screenDescriptors, tipo/y/x/dado): $55 daruman, $3E
escorpiao (dado 0), $3D chama circular; tela 9: $46 touro (chefe,
8 socos) e $50 anciao (fala e spawna o onigiri).
Sprites: daruman _DATA_84A1_/_DATA_84C2_ (tiles $94-$9F,
loadDarumanTiles _DATA_1DA49_ + espelhados), anciao _DATA_802F_
(tiles $55-$5C, tiles_villageElder), touro _DATA_8453_ (tiles
$60-$76, loadOxTiles _DATA_1D769_ + espelhados) em res/ox.png.
"""
import os, re, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from PIL import Image
from extract_levels import load_metatiles, parse_palette
from extract_sprites import parse_files, sms_rgb, ORIG, ROOT, decode_tile32, render_sprite_frame
from sms import xrle
from title import decompress_title_tiles

SCREENS = ['_DATA_1905E_', '_DATA_19098_', '_DATA_19103_', '_DATA_1916A_',
           '_DATA_191C2_', '_DATA_19219_', '_DATA_19264_', '_DATA_192C1_',
           '_DATA_1932F_']
W, H = 9 * 32, 24
# tipos port: 6 escorpiao, 14 daruman, 15 chama circular, 16 touro, 17 anciao
ENTS = [
    (14, 1 * 256 + 0x90, 0x90),
    (14, 2 * 256 + 0xA0, 0x90), (6, 2 * 256 + 0xA0, 0x60),
    (6, 3 * 256 + 0xD0, 0x90),
    (14, 4 * 256 + 0xB0, 0x50), (6, 4 * 256 + 0xC0, 0x90),
    (14, 5 * 256 + 0x70, 0x90), (14, 5 * 256 + 0xA0, 0x40),
    (15, 5 * 256 + 0xE0, 0x78),
    (14, 6 * 256 + 0xE0, 0x40), (6, 6 * 256 + 0xA0, 0x90),
    (15, 6 * 256 + 0x90, 0x70),
    (14, 7 * 256 + 0x60, 0x90), (14, 7 * 256 + 0x80, 0x90),
    (14, 7 * 256 + 0xA0, 0x90),
    # anciao: original y=$88, mas o frame dele tem os pes 8px acima
    # dos do Alex (conteudo y1..24 vs y4..28 c/ desenho em jog.y-4);
    # +8 pra ficar no nivel do chao do Alex (y144, pes em 168).
    (16, 8 * 256 + 0xD0, 0x88), (17, 8 * 256 + 0xC1, 0x90),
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
    out.save(os.path.join(ROOT, 'res', 'tiles_mt6.png'))
    return out


def revbits(b):
    r = 0
    for _ in range(8):
        r = (r << 1) | (b & 1)
        b >>= 1
    return r


def sprite_frames(labels, mem, anim_label, tile_label, tile_base, n_tiles,
                  mirror_after=0):
    """Frames de um descritor de animacao; tiles crus 32B em tile_label,
    indice do descritor - tile_base. mirror_after: tiles espelhados
    logo apos os crus (copyMirroredTilesToVram)."""
    toff = labels[tile_label]
    pats = [[mem.get(toff + t * 32 + k, 0) for k in range(32)]
            for t in range(n_tiles)]
    if mirror_after:
        pats += [[revbits(b) for b in pats[t]] for t in range(mirror_after)]
    pal_rgb = [sms_rgb(b) for b in parse_palette('TheVillageOfNamuiPalette')[16:]]
    off = labels[anim_label]
    nframes = mem[off]
    frames = []
    for fi in range(nframes):
        foff = off + 1 + 2 * fi
        # ponteiro .dw resolvido por parse_files como offset no mem
        fptr = mem.get(foff, 0) | (mem.get(foff + 1, 0) << 8)
        # parse_asm guarda offsets de arquivo; procura o frame pelo
        # conteudo: usa labels dos _DATA_ conhecidos via mem direto
        frames.append(fptr)
    return pats, pal_rgb, frames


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
    pal_rgb = [sms_rgb(b) for b in parse_palette('TheVillageOfNamuiPalette')[16:]]
    sheet = Image.open(os.path.join(ROOT, 'res', 'enemies.png')).convert('P')
    if sheet.height < 256:
        new = Image.new('P', (128, 256))
        new.putpalette(sheet.getpalette())
        new.paste(sheet, (0, 0))
        sheet = new
    pal_index = {c: i for i, c in enumerate(pal_rgb)}
    # daruman: tiles $94-$99 crus + $9A-$9F espelhados (frames 26,27)
    toff = labels['_DATA_1DA49_']
    pats = [[mem.get(toff + t * 32 + k, 0) for k in range(32)] for t in range(6)]
    pats += [[revbits(b) for b in pats[t]] for t in range(6)]
    # anciao: tiles $55-$5C (frames 28,29). 256B: bin de 192B +
    # 64B de .db logo apos o INCBIN (parse_files nao le o bin, e o
    # anciao saia so um fragmento na porta da tenda).
    ebin = open(os.path.join(ORIG, 'graphics/village_elder.bin'), 'rb').read()
    asm = open(os.path.join(ORIG, 'graphics/tiles.asm')).read()
    tail = asm.split('village_elder.bin')[1]
    extra = bytes(int(v, 16) for v in
                  re.findall(r'\$([0-9A-Fa-f]{2})', tail)[:64])
    edata = ebin + extra
    epats = [[edata[t * 32 + k] for k in range(32)] for t in range(8)]
    jobs = [(26, '_DATA_84A6_', pats, 0x94), (27, '_DATA_84B4_', pats, 0x94),
            (28, None, epats, 0x55), (29, None, epats, 0x55)]
    for fi, label, p, base in jobs:
        if label:
            rgba = render_desc(labels, mem, label, p, pal_rgb, base)
        else:
            # _DATA_802F_: dois frames inline de 20 bytes
            off = labels['_DATA_802F_'] + (fi - 28) * 20
            cnt = mem[off]
            data = [mem.get(off + i, 0) for i in range(2 + cnt + 2 * cnt)]
            desc = [0, cnt, data[1]] + data[2:2 + cnt]
            for i in range(cnt):
                desc += [data[2 + cnt + 2 * i], data[2 + cnt + 2 * i + 1] - base]
            rgba, bbox = render_sprite_frame(desc, p, pal_rgb,
                                             anchor=(8, 0),
                                             decoder=decode_tile32)
            print('elder', fi, bbox)
        cx, cy = (fi % 4) * 32, (fi // 4) * 32
        for y in range(32):
            for x in range(32):
                px = rgba.getpixel((x, y))
                sheet.putpixel((cx + x, cy + y),
                               pal_index[px[:3]] if px[3] else 0)
    sheet.save(os.path.join(ROOT, 'res', 'enemies.png'))
    # touro: 48x32, 2 frames (tiles $60-$76 crus; descritor usa so crus)
    toff = labels['_DATA_1D769_']
    opats = [[mem.get(toff + t * 32 + k, 0) for k in range(32)] for t in range(23)]
    ox = Image.new('P', (96, 32))
    ox.putpalette(sheet.getpalette())
    for fi, label in enumerate(['_DATA_8458_', '_DATA_847E_']):
        rgba = render_desc(labels, mem, label, opats, pal_rgb, 0x60,
                           cell=48, anchor=(4, 4))
        for y in range(32):
            for x in range(48):
                px = rgba.getpixel((x, y))
                ox.putpixel((fi * 48 + x, y),
                            pal_index[px[:3]] if px[3] else 0)
    ox.save(os.path.join(ROOT, 'res', 'ox.png'))


def main():
    pal = [sms_rgb(b) for b in parse_palette('TheVillageOfNamuiPalette')[:16]]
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
    img.resize((W * 2, H * 2)).save('/tmp/vila.png')
    print('tiles usados', sorted(set(t for r in tiles for t in r)))
    flat_t = [tiles[y][x] for y in range(H) for x in range(W)]
    flat_a = [attrs[y][x] for y in range(H) for x in range(W)]
    def arr(name, vals):
        lines = ['    ' + ', '.join(str(v) for v in vals[i:i + 16]) + ','
                 for i in range(0, len(vals), 16)]
        return 'const u8 %s[%d] = {\n%s\n};\n' % (name, len(vals), '\n'.join(lines))
    with open(os.path.join(ROOT, 'src', 'level6_data.h'), 'w') as f:
        f.write('/* Gerado por tools/level6.py do original akmw (Village of Namui). */\n')
        f.write('#ifndef LEVEL6_DATA_H\n#define LEVEL6_DATA_H\n#include <genesis.h>\n#include "level1_data.h"\n')
        f.write('#define LEVEL6_W %d\n#define LEVEL6_H %d\n' % (W, H))
        f.write('#define LEVEL6_SPAWN_X 32\n#define LEVEL6_SPAWN_Y 136\n')
        f.write('extern const u8 level6_tiles[%d];\nextern const u8 level6_attrs[%d];\n'
                % (len(flat_t), len(flat_a)))
        f.write('extern const EntidadeSpawn level6_entidades[%d];\n#endif\n' % len(ENTS))
    with open(os.path.join(ROOT, 'src', 'level6_data.c'), 'w') as f:
        f.write('#include "level6_data.h"\n')
        f.write(arr('level6_tiles', flat_t))
        f.write(arr('level6_attrs', flat_a))
        f.write('\nconst EntidadeSpawn level6_entidades[%d] = {\n' % len(ENTS))
        for t, x, y in ENTS:
            f.write('    {%d, %d, %d},\n' % (t, x, y))
        f.write('};\n')
    append_enemy_sprites()
    print('level6_data:', len(ENTS), 'entidades; preview /tmp/vila.png')


if __name__ == '__main__':
    main()
