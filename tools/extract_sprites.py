#!/usr/bin/env python3
"""Extracao de sprites do Alex e dos inimigos do original SMS."""
import os
from PIL import Image
from sms import parse_asm, resolve_labels, rw, z80_to_file

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
ORIG = os.path.join(ROOT, 'akmw_orig', 'src')

def sms_rgb(b):
    return ((b & 3) * 85, ((b >> 2) & 3) * 85, ((b >> 4) & 3) * 85)

def parse_files(files, consts=None):
    labels, mem = {}, {}
    for f in files:
        l, m = parse_asm(os.path.join(ORIG, f), consts)
        labels.update(l)
        mem.update(m)
    return labels, resolve_labels(labels, mem)

def decode_tile(data24):
    px = [[0] * 8 for _ in range(8)]
    for r in range(8):
        for c in range(8):
            bit = 7 - c
            v = (((data24[r * 3] >> bit) & 1) |
                 (((data24[r * 3 + 1] >> bit) & 1) << 1) |
                 (((data24[r * 3 + 2] >> bit) & 1) << 2))
            px[r][c] = v
    return px

def decode_tile32(data32):
    px = [[0] * 8 for _ in range(8)]
    for r in range(8):
        for c in range(8):
            bit = 7 - c
            v = 0
            for p in range(4):
                v |= ((data32[r * 4 + p] >> bit) & 1) << p
            px[r][c] = v
    return px

def frame_tiles(idx, mem, bank=4):
    w = rw(mem, 0x10000 + 2 * idx)
    off = z80_to_file(w, bank)
    count = mem[off]
    tiles = []
    for j in range(count):
        tw = rw(mem, off + 1 + 2 * j)
        toff = z80_to_file(tw, bank)
        tiles.append([mem.get(toff + k, 0) for k in range(24)])
    return tiles

def render_sprite_frame(desc, tile_patterns, pal_rgb, cell=32, anchor=(8, 4), decoder=None):
    if decoder is None:
        decoder = decode_tile
    n = desc[1]
    ys = desc[3:3 + n]
    pairs = desc[3 + n:3 + n + 2 * n]
    img = Image.new('RGBA', (cell, cell), (0, 0, 0, 0))
    minx = miny = 99
    maxx = maxy = -1
    for i in range(n):
        y = ys[i]
        if y >= 0x80:
            y -= 256
        x = pairs[2 * i]
        if x >= 0x80:
            x -= 256
        t = pairs[2 * i + 1]
        tp = decoder(tile_patterns[t])
        for r in range(8):
            for c in range(8):
                v = tp[r][c]
                if v == 0:
                    continue
                px, py = anchor[0] + x + c, anchor[1] + y + r
                if 0 <= px < cell and 0 <= py < cell:
                    img.putpixel((px, py), pal_rgb[v] + (255,))
                    minx = min(minx, px)
                    miny = min(miny, py)
                    maxx = max(maxx, px)
                    maxy = max(maxy, py)
    return img, (minx, miny, maxx, maxy)

def desc_at(labels, mem, label):
    off = labels[label]
    data = [mem[off + i] for i in range(48)]
    n = data[1]
    return data[:3 + n + 2 * n]

def build_alex_png(pal_spr):
    labels, mem = parse_files(['graphics/alexKidd.asm',
                               'data/alexFrameDescriptors.asm',
                               'data/spriteDescriptors.asm'])
    pal_rgb = [sms_rgb(b) for b in pal_spr]
    frames = [
        ('idle_r', 'alexIdleRightSpriteDescriptor'),
        ('walk_r0', '_DATA_8D6B_'), ('walk_r1', '_DATA_8D7D_'), ('walk_r2', '_DATA_8D92_'),
        ('walk_l0', '_DATA_8D2F_'), ('walk_l1', '_DATA_8D41_'), ('walk_l2', '_DATA_8D56_'),
        ('air_r', 'alexAirRightSpriteDescriptor'), ('air_l', 'alexAirLeftSpriteDescriptor'),
        ('punch_r', 'alexPunchingRightSpriteDescriptor'),
        ('punch_l', 'alexPunchingLeftSpriteDescriptor'),
        ('crouch_r', 'alexCrouchingRightSpriteDescriptor'),
        ('crouch_l', 'alexCrouchingLeftSpriteDescriptor'),
        ('swim_r0', '_DATA_8E25_'), ('swim_r1', '_DATA_8E37_'),
        ('swim_l0', '_DATA_8E01_'), ('swim_l1', '_DATA_8E13_'),
        ('dead0', '_DATA_90E3_'), ('dead1', '_DATA_90F8_'), ('dead2', '_DATA_910D_'),
        ('moto0', 'alexRidingMotorcycleFrame1SpriteDescriptor'),
        ('moto1', '_DATA_8F45_'), ('moto_air', '_DATA_8F60_'),
    ]
    sheet = Image.new('P', (128, 192))
    sheet.putpalette([c for rgb in pal_rgb for c in rgb] + [0] * (256 * 3 - 48))
    pal_index = {c: i for i, c in enumerate(pal_rgb)}
    info = {}
    for fi, (name, label) in enumerate(frames):
        d = desc_at(labels, mem, label)
        patterns = frame_tiles(d[0] - 0x80, mem)
        rgba, bbox = render_sprite_frame(d, patterns, pal_rgb)
        cx, cy = (fi % 4) * 32, (fi // 4) * 32
        for y in range(32):
            for x in range(32):
                px = rgba.getpixel((x, y))
                if px[3] != 0:
                    sheet.putpixel((cx + x, cy + y), pal_index[px[:3]])
        info[name] = {'frame': fi, 'collision': d[2], 'bbox': bbox, 'anchor': (8, 4)}
    sheet.save(os.path.join(ROOT, 'res', 'alex.png'))
    print('  res/alex.png: %d frames' % len(frames))
    return info

def build_enemies_png(pal_spr):
    labels, mem = parse_files(['graphics/tiles.asm',
                               'entities/monsterBirdLeft/sprites.asm',
                               'entities/monsterBirdRight/sprites.asm',
                               'entities/smallFishLeft/sprites.asm',
                               'entities/moneyBag/sprites.asm',
                               'data/spriteDescriptors.asm'])
    pal_rgb = [sms_rgb(b) for b in pal_spr]

    def patterns_at(label, ntiles):
        off = labels[label]
        return [[mem.get(off + t * 32 + k, 0) for k in range(32)] for t in range(ntiles)]

    def sprite_frame(label, base_tile):
        off = labels[label]
        n = mem[off]
        total = 2 + n + 2 * n
        data = [mem[off + i] for i in range(total)]
        ys = data[2:2 + n]
        pairs = data[2 + n:2 + n + 2 * n]
        desc = [0, n, data[1]] + ys
        for i in range(n):
            desc += [pairs[2 * i], pairs[2 * i + 1] - base_tile]
        return desc

    defs = [
        ('bird_l0', 'monsterbirdLeftSprite0Descriptor', 0x7D, '_DATA_1CA09_', 16, (8, 4)),
        ('bird_l1', 'monsterbirdLeftSprite1Descriptor', 0x7D, '_DATA_1CA09_', 16, (8, 4)),
        ('fish_l0', 'smallFishLeftSprite0Descriptor', 0x55, '_DATA_1EE09_', 8, (8, 8)),
        ('fish_l1', 'smallFishLeftSprite1Descriptor', 0x55, '_DATA_1EE09_', 8, (8, 8)),
        ('killer_l0', '_DATA_83B0_', 0x65, '_DATA_1D5E9_', 12, (6, 4)),
        ('killer_l1', '_DATA_83C4_', 0x65, '_DATA_1D5E9_', 12, (6, 4)),
        ('merman_l0', '_DATA_8216_', 0xAE, '_DATA_1CB89_', 18, (4, 0)),
        ('merman_l1', '_DATA_8239_', 0xAE, '_DATA_1CB89_', 18, (4, 0)),
        ('bubble_0', '_DATA_8261_', 0xAC, '_DATA_1CDC9_', 2, (12, 12)),
        ('bubble_1', '_DATA_8266_', 0xAC, '_DATA_1CDC9_', 2, (12, 12)),
        ('moneybag_big', 'bigMoneyBagSpriteDescriptor', 0x36, 'tiles_moneyBags', 8, (8, 8)),
        ('moneybag_small', 'smallMoneyBagSpriteDescriptor', 0x36, 'tiles_moneyBags', 8, (8, 8)),
        ('scorpion_l0', '_DATA_8270_', 0xA8, '_DATA_1CE09_', 6, (4, 8)),
        ('scorpion_l1', '_DATA_827B_', 0xA8, '_DATA_1CE09_', 6, (4, 8)),
        ('frog_still', '_DATA_854C_', 0x80, '_DATA_1DD49_', 8, (8, 12)),
        ('frog_jump', '_DATA_855A_', 0x80, '_DATA_1DD49_', 8, (8, 12)),
    ]
    sheet = Image.new('P', (128, 128))
    sheet.putpalette([c for rgb in pal_rgb for c in rgb] + [0] * (256 * 3 - 48))
    pal_index = {c: i for i, c in enumerate(pal_rgb)}
    info = {}
    tiles_cache = {}
    for fi, (name, label, base_tile, tlabel, ntiles, anchor) in enumerate(defs):
        if tlabel not in tiles_cache:
            tiles_cache[tlabel] = patterns_at(tlabel, ntiles)
        d = sprite_frame(label, base_tile)
        rgba, bbox = render_sprite_frame(d, tiles_cache[tlabel], pal_rgb,
                                         decoder=decode_tile32, anchor=anchor)
        cx, cy = (fi % 4) * 32, (fi // 4) * 32
        for y in range(32):
            for x in range(32):
                px = rgba.getpixel((x, y))
                if px[3] != 0:
                    sheet.putpixel((cx + x, cy + y), pal_index[px[:3]])
        info[name] = {'frame': fi, 'collision': d[2], 'bbox': bbox, 'anchor': anchor}
    sheet.save(os.path.join(ROOT, 'res', 'enemies.png'))
    print('  res/enemies.png: %d frames' % len(info))
    return info
