#!/usr/bin/env python3
"""Extracao de tilesets, layouts RLE e entidades das fases do original SMS."""
import os
import re
from PIL import Image
from sms import rw, xrle, z80_to_file
from title import decompress_title_tiles
from extract_sprites import ORIG, ROOT, parse_files, sms_rgb

SCREEN_POS_1 = [(0, i) for i in range(10)] + [(1, 9), (2, 9)]
LEVEL1_W_TILES = 3 * 32
LEVEL1_H_TILES = 10 * 24

LEVEL2_W_TILES = 18 * 32
LEVEL2_H_TILES = 24


def load_constants():
    consts = {}
    for fn in sorted(os.listdir(os.path.join(ORIG, 'constants'))):
        if not fn.endswith('.asm'):
            continue
        with open(os.path.join(ORIG, 'constants', fn)) as f:
            for line in f:
                m = re.match(r'(\w+)\s+=\s+\$([0-9A-Fa-f]+)', line)
                if m:
                    consts[m.group(1)] = int(m.group(2), 16)
    return consts


def parse_palette(name):
    with open(os.path.join(ORIG, 'data/palettes.asm')) as f:
        txt = f.read()
    sec = txt.split(name + ':')[1].split('\n\n')[0]
    vals = []
    for m in re.finditer(r'\.db\s+([^\n]+)', sec):
        for t in re.split(r'[,\s]+', m.group(1)):
            if t.startswith('$'):
                vals.append(int(t[1:], 16))
    assert len(vals) == 32, (name, len(vals))
    return vals


def load_metatiles():
    L_MT, M_MT = parse_files(['data/metatileNametableEntries.asm',
                              'data/metatileNametablePointers.asm'])
    with open(os.path.join(ORIG, 'data/metatileNametablePointers.asm')) as f:
        txt = f.read()
    sec = txt.split('metatilesTableA:')[1].split('metatilesTableB:')[0]
    mt_names = []
    for m in re.finditer(r'\.dw\s+([^\n]+)', sec):
        for t in re.split(r'[,\s]+', m.group(1)):
            if t:
                mt_names.append(t)
    assert len(mt_names) == 256
    return [[M_MT.get(L_MT[name] + j, 0) for j in range(8)] for name in mt_names]


def build_level1(metatiles):
    L_LAY, M_LAY = parse_files(['data/levels/layouts.asm'])
    base = L_LAY['_DATA_1800E_']
    screens = [z80_to_file(rw(M_LAY, base + 2 * i), 6) for i in range(10)]
    b = L_LAY['_DATA_18006_']
    for i in range(3):
        s = z80_to_file(rw(M_LAY, b + 2 * i), 6)
        if s not in screens:
            screens.append(s)
    tiles = [[0] * LEVEL1_W_TILES for _ in range(LEVEL1_H_TILES)]
    attrs = [[0] * LEVEL1_W_TILES for _ in range(LEVEL1_H_TILES)]
    for si, s in enumerate(screens):
        dec = xrle([M_LAY.get(s + i, 0) for i in range(600)])
        gx, gy = SCREEN_POS_1[si]
        for i, mt in enumerate(dec):
            mx, my = i % 16, i // 16
            e = metatiles[mt]
            for k in range(4):
                tx = gx * 32 + mx * 2 + (k % 2)
                ty = gy * 24 + my * 2 + (k // 2)
                tiles[ty][tx] = e[2 * k]
                attrs[ty][tx] = e[2 * k + 1]
    return tiles, attrs


def build_level2(metatiles):
    L_LAY, M_LAY = parse_files(['data/levels/layouts.asm'])
    base = L_LAY['_DATA_185C2_']
    screens = [z80_to_file(rw(M_LAY, base + 2 * i), 6) for i in range(18)]
    tiles = [[0] * LEVEL2_W_TILES for _ in range(LEVEL2_H_TILES)]
    attrs = [[0] * LEVEL2_W_TILES for _ in range(LEVEL2_H_TILES)]
    for si, s in enumerate(screens):
        dec = xrle([M_LAY.get(s + i, 0) for i in range(600)])
        for i, mt in enumerate(dec):
            mx, my = i % 16, i // 16
            e = metatiles[mt]
            for k in range(4):
                tx = si * 32 + mx * 2 + (k % 2)
                ty = my * 2 + (k // 2)
                tiles[ty][tx] = e[2 * k]
                attrs[ty][tx] = e[2 * k + 1]
    return tiles, attrs


def build_tileset1_png(pal_bg):
    src = Image.open(os.path.join(ROOT, 'akmw_orig', 'tools',
                                  'level-viewer', 'tiles.png')).convert('RGBA')
    pal_rgb = [sms_rgb(b) for b in pal_bg]
    pal_index = {c: i for i, c in enumerate(pal_rgb)}
    out = Image.new('P', (256, 64))
    out.putpalette([c for rgb in pal_rgb for c in rgb] + [0] * (256 * 3 - 48))
    for ty in range(8):
        for tx in range(32):
            for y in range(8):
                for x in range(8):
                    rgb = src.getpixel((tx * 8 + x, ty * 8 + y))[:3]
                    if rgb not in pal_index:
                        idx = min(range(16), key=lambda i: sum((a - b) ** 2 for a, b in zip(rgb, pal_rgb[i])))
                    else:
                        idx = pal_index[rgb]
                    out.putpixel((tx * 8 + x, ty * 8 + y), idx)
    out.save(os.path.join(ROOT, 'res', 'tiles_mt1.png'))
    print('  res/tiles_mt1.png: 256 tiles, paleta nível 1')


def build_tileset2_png(pal2_bg):
    def load_bin(name):
        with open(os.path.join(ORIG, 'graphics', name), 'rb') as f:
            return f.read()

    vram = bytearray(0x4000)

    def vram_decompress(addr, data):
        bitplanes, _ = decompress_title_tiles(data)
        base = addr & 0x3FFF
        for p in range(4):
            for i, b in enumerate(bitplanes[p]):
                vram[base + i * 4 + p] = b

    vram_decompress(0x44A0, load_bin('bag_of_gold_coins_and_cloud.bin'))
    vram_decompress(0x4720, load_bin('mainSet2.bin'))
    vram_decompress(0x4EC0, load_bin('aditionalSet2.bin'))
    vram_decompress(0x47A0, load_bin('aditionalTileset3.bin'))

    pal_rgb = [sms_rgb(b) for b in pal2_bg]
    out = Image.new('P', (256, 64))
    out.putpalette([c for rgb in pal_rgb for c in rgb] + [0] * (256 * 3 - 48))
    for t in range(256):
        sx, sy = (t % 32) * 8, (t // 32) * 8
        for r in range(8):
            for c in range(8):
                bit = 7 - c
                v = 0
                for p in range(4):
                    v |= ((vram[t * 32 + r * 4 + p] >> bit) & 1) << p
                out.putpixel((sx + c, sy + r), v)
    out.save(os.path.join(ROOT, 'res', 'tiles_mt2.png'))
    print('  res/tiles_mt2.png: 256 tiles, paleta nível 2')


def build_entities(stage='mtEthernalStage1', screen_pos=None, n_screens=12):
    if screen_pos is None:
        screen_pos = SCREEN_POS_1
    consts = load_constants()
    types = {v: k for k, v in consts.items() if k.startswith('ENTITY_')}
    L, M = parse_files(['data/levels/%s/screenDescriptors.asm' % stage], consts)
    if not L:
        L, M = {}, {}
        addr = 0
        with open(os.path.join(ORIG, 'data/levels/%s/screenDescriptors.asm' % stage)) as f:
            for line in f:
                line = line.split(';', 1)[0].strip()
                m = re.match(r'^([A-Za-z_][\w]*):$', line)
                if m:
                    L[m.group(1)] = addr
                    continue
                m = re.match(r'^\.db\s+(.+)$', line)
                if m:
                    for t in re.split(r'[,\s]+', m.group(1)):
                        if t:
                            M[addr] = (int(t[1:], 16) if t.startswith('$') else consts[t])
                            addr += 1
    with open(os.path.join(ORIG, 'data/levels/%s/screenDescriptorsPointers.asm' % stage)) as f:
        txt = f.read()
    ptrs = []
    for m in re.finditer(r'\.dw\s+([^\n]+)', txt):
        for t in re.split(r'[,\s]+', m.group(1)):
            if t:
                ptrs.append(t)
    assert len(ptrs) == n_screens, (stage, len(ptrs))
    out = []
    for si, label in enumerate(ptrs):
        p = L[label]
        ents = []
        if M[p] == 0x84:
            ents.append((types.get(M[p + 1], '0x%02X' % M[p + 1]), M[p + 3], M[p + 2]))
            p += 5
        n = M[p]
        p += 1
        for _ in range(n):
            ents.append((types.get(M[p], '0x%02X' % M[p]), M[p + 2], M[p + 1]))
            p += 4
        gx, gy = screen_pos[si]
        for (t, x, y) in ents:
            out.append({'screen': si, 'type': t, 'x': gx * 256 + x, 'y': gy * 192 + y})
    return out
