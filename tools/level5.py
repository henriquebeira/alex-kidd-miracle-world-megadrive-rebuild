#!/usr/bin/env python3
"""Fase 5 Lake Fathom Part 2: extrai mapa/entidades/tileset do original.

Layout (descriptor lakeFathomPart2): linha de cima 16 telas de voo
(_DATA_18DDA_: 4 padroes repetidos), linha de baixo 4 telas
submersas (_DATA_18DFA_). No port: grade 16x2 telas (512x48 tiles),
submersas embaixo das 4 ultimas; embaixo das 12 primeiras, agua
aberta (quem cai do Peticopter nada ate a parte submersa/fim).
Tileset loadLakeFathomPart2Tileset: loadMtEthernalTileset
(mainSet $4720, aditionalSet4 $4E60, aditionalSet1 $4F00) +
aditionalSet5 $4D00 + aditionalTileset3 $47A0. Caixas $4020 e
saco/nuvem $44A0 como nas outras fases. Paleta LakeFathomPart2.
"""
import os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from PIL import Image
from extract_levels import load_metatiles, parse_palette
from extract_sprites import parse_files, sms_rgb, ORIG, ROOT
from sms import xrle
from title import decompress_title_tiles
from level3 import db_section

TOP = ['_DATA_18E12_', '_DATA_18E32_', '_DATA_18E63_', '_DATA_18E93_'] * 4
BOT = ['_DATA_18ED3_', '_DATA_18F37_', '_DATA_18F8B_', '_DATA_18FED_']
W, H = 16 * 32, 2 * 24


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
    d4 = db_section('tiles_aditionalSet4')[:0xA0]
    vram[0xE60:0xE60 + len(d4)] = d4
    dec(0x4F00, open(os.path.join(ORIG, 'graphics/aditionalSet1.bin'), 'rb').read())
    dec(0x4D00, db_section('tiles_aditionalSet5'))
    dec(0x47A0, open(os.path.join(ORIG, 'graphics/aditionalTileset3.bin'), 'rb').read())
    out = Image.new('P', (256, 64))
    out.putpalette([c for rgb in pal for c in rgb] + [0] * (768 - 48))
    for t in range(256):
        for y in range(8):
            for x in range(8):
                v = sum(((vram[t * 32 + y * 4 + p] >> (7 - x)) & 1) << p for p in range(4))
                out.putpixel(((t % 32) * 8 + x, (t // 32) * 8 + y), v)
    # Ondulacao da superficie (136/137): fundo -> indice 15, que o
    # loader pinta de azul-escuro (igual a fase 3).
    for t in [136, 137]:
        for y in range(8):
            for x in range(8):
                px = ((t % 32) * 8 + x, (t // 32) * 8 + y)
                if out.getpixel(px) == 0:
                    out.putpixel(px, 15)
    out.save(os.path.join(ROOT, 'res', 'tiles_mt5.png'))
    return out


def append_flying_fish():
    """Peixe voador ($42): frames 24/25 da folha de inimigos,
    descritores _DATA_82BD_/_DATA_82CB_, tiles _DATA_1CEC9_ $9D.
    loadFlyingFishTiles carrega os 8 tiles normais ($95-$9C) e
    depois os mesmos espelhados ($9D-$A4); os descritores usam os
    espelhados, entao cada tile precisa ser espelhado aqui --
    sem isso o peixe sai partido ao meio."""
    from extract_sprites import decode_tile32, render_sprite_frame
    labels, mem = parse_files(['graphics/tiles.asm', 'data/spriteDescriptors.asm'])
    pal_rgb = [sms_rgb(b) for b in parse_palette('LakeFathomPart2Palette')[16:]]
    pal_index = {c: i for i, c in enumerate(pal_rgb)}
    sheet = Image.open(os.path.join(ROOT, 'res', 'enemies.png')).convert('P')
    if sheet.height < 224:
        new = Image.new('P', (128, 224))
        new.putpalette(sheet.getpalette())
        new.paste(sheet, (0, 0))
        sheet = new
    for fi, label in enumerate(['_DATA_82BD_', '_DATA_82CB_']):
        off = labels[label]
        cnt = mem[off]
        data = [mem.get(off + i, 0) for i in range(2 + cnt + 2 * cnt)]
        desc = [0, cnt, data[1]] + data[2:2 + cnt]
        for i in range(cnt):
            desc += [data[2 + cnt + 2 * i], data[2 + cnt + 2 * i + 1] - 0x9D]
        toff = labels['_DATA_1CEC9_']
        def revbits(b):
            r = 0
            for _ in range(8):
                r = (r << 1) | (b & 1)
                b >>= 1
            return r
        pats = [[revbits(mem.get(toff + t * 32 + k, 0)) for k in range(32)]
                for t in range(8)]
        rgba, bbox = render_sprite_frame(desc, pats, pal_rgb,
                                         decoder=decode_tile32, anchor=(8, 8))
        cx, cy = (fi % 4) * 32, 192
        for y in range(32):
            for x in range(32):
                px = rgba.getpixel((x, y))
                sheet.putpixel((cx + x, cy + y),
                               pal_index[px[:3]] if px[3] else 0)
        print('frame', 24 + fi, label, bbox)
    sheet.save(os.path.join(ROOT, 'res', 'enemies.png'))


def main():
    pal = [sms_rgb(b) for b in parse_palette('LakeFathomPart2Palette')[:16]]
    ts = build_tileset_png(pal)
    mt = load_metatiles()
    L, M = parse_files(['data/levels/layouts.asm'])
    # agua aberta embaixo das 12 primeiras telas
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
    img.resize((W * 2, H * 2)).save('/tmp/lake2.png')
    print('tiles usados', sorted(set(t for r in tiles for t in r)))
    print('attrs', sorted(set(a for r in attrs for a in r)))
    # entidades (screenDescriptors lakeFathomPart2): tipo, y, x
    # port: 0 passaro, 2 peixe pequeno, 3 killer, 13 peixe voador
    ents = []
    def add(t, gx, gy, x, y):
        ents.append((t, gx * 256 + x, gy * 192 + y))
    pat = [  # telas 1-3 repetem; tela 4 so o peixe voador
        [(0, 0xA0, 0x38), (13, 0xD0, 0xBF)],
        [(0, 0xB0, 0x60), (13, 0x70, 0xBF)],
        [(0, 0x60, 0x18), (13, 0xB0, 0xBF)],
        [(13, 0xB0, 0xBF)],
    ]
    for gx in range(15):
        for t, x, y in pat[gx % 4]:
            add(t, gx, 0, x, y)
    # submersas (telas 17-20) embaixo das 4 ultimas.
    # Tela 17: descritor original tem contagem $01 (so o peixe de
    # $88,$50); o segundo $30 da lista nao spawna -- com ele, um
    # peixe redondo aparecia no topo ao cair na agua.
    add(2, 12, 1, 0x50, 0x88)
    add(2, 13, 1, 0x88, 0x68); add(2, 13, 1, 0xC8, 0x28); add(2, 13, 1, 0x38, 0x18)
    add(2, 14, 1, 0xA8, 0x70); add(2, 14, 1, 0x58, 0x30); add(2, 14, 1, 0x70, 0x88)
    add(3, 15, 1, 0xC0, 0x28); add(2, 15, 1, 0x98, 0x78); add(2, 15, 1, 0x40, 0x58)
    flat_t = [tiles[y][x] for y in range(H) for x in range(W)]
    flat_a = [attrs[y][x] for y in range(H) for x in range(W)]
    def arr(name, vals):
        lines = ['    ' + ', '.join(str(v) for v in vals[i:i + 16]) + ','
                 for i in range(0, len(vals), 16)]
        return 'const u8 %s[%d] = {\n%s\n};\n' % (name, len(vals), '\n'.join(lines))
    with open(os.path.join(ROOT, 'src', 'level5_data.h'), 'w') as f:
        f.write('/* Gerado por tools/level5.py do original akmw (Lake Fathom Part 2). */\n')
        f.write('#ifndef LEVEL5_DATA_H\n#define LEVEL5_DATA_H\n#include <genesis.h>\n#include "level1_data.h"\n')
        f.write('#define LEVEL5_W %d\n#define LEVEL5_H %d\n' % (W, H))
        f.write('#define LEVEL5_SPAWN_X 32\n#define LEVEL5_SPAWN_Y 96\n')
        f.write('extern const u8 level5_tiles[%d];\nextern const u8 level5_attrs[%d];\n'
                % (len(flat_t), len(flat_a)))
        f.write('extern const EntidadeSpawn level5_entidades[%d];\n#endif\n' % len(ents))
    with open(os.path.join(ROOT, 'src', 'level5_data.c'), 'w') as f:
        f.write('#include "level5_data.h"\n')
        f.write(arr('level5_tiles', flat_t))
        f.write(arr('level5_attrs', flat_a))
        f.write('\nconst EntidadeSpawn level5_entidades[%d] = {\n' % len(ents))
        for t, x, y in ents:
            f.write('    {%d, %d, %d},\n' % (t, x, y))
        f.write('};\n')
    append_flying_fish()
    print('level5_data:', len(ents), 'entidades; preview /tmp/lake2.png')


if __name__ == '__main__':
    main()
