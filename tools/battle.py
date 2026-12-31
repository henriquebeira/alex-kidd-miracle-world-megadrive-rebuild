#!/usr/bin/env python3
"""Sprites da batalha de janken (Gooseka): tiles goosekaTiles
descomprimidos p/ VRAM $6400 (tile $20), descritores de animacao
opponentDancingAnimationDescriptor / goosekaOrParplinCounting /
goosekaThrowSpriteDescriptor (ponteiros Z80 em spriteDescriptors).
Saida: res/gooseka_<nome>.png 48x40 indexados pela paleta de
sprites, e res/alex_throw<n>.png (descritores _DATA_8E9D_/_DATA_8EBE_/
_DATA_8EDF_, tiles do Alex)."""
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from sms import parse_asm
from title import decompress_title_tiles, sms_tile_pixels
from extract import PAL_SPR, sms_rgb, frame_tiles, desc_at, render_sprite_frame, parse_files
from PIL import Image

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
ORIG = os.path.join(ROOT, 'akmw_orig', 'src')


def main():
    labels, mem = parse_asm(os.path.join(ORIG, 'data.asm'))
    labels_s, mem_s = parse_asm(os.path.join(ORIG, 'data',
                                             'spriteDescriptors.asm'))
    pal_rgb = [sms_rgb(b) for b in PAL_SPR]
    pal_index = {c: i for i, c in enumerate(pal_rgb)}

    # tiles do Gooseka (comprimidos, base $20)
    off = labels['goosekaTiles']
    raw = bytes(mem.get(off + i, 0) for i in range(690))
    bp, _used = decompress_title_tiles(raw)

    # battleTiles (prepareForBattle): VRAM $7000 = tile $80
    off = labels['battleTiles']
    raw = bytes(mem.get(off + i, 0) for i in range(2048))
    bp_battle, _used = decompress_title_tiles(raw)

    def frame_image(desc_addr, base_tile, bp_, cell=(48, 40),
                    anchor=(16, 0)):
        n = mem_s[desc_addr]
        ys = [mem_s[desc_addr + 2 + i] for i in range(n)]
        pairs = [(mem_s[desc_addr + 2 + n + 2 * i],
                  mem_s[desc_addr + 2 + n + 2 * i + 1]) for i in range(n)]
        img = Image.new('P', cell, 0)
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
                tp = sms_tile_pixels(bp_, t - base_tile + 1)
            for r in range(8):
                for c in range(8):
                    v = tp[r * 8 + c]
                    X, Y = anchor[0] + x + c, anchor[1] + ys[i] + r
                    if v and 0 <= X < cell[0] and 0 <= Y < cell[1]:
                        px[X, Y] = v
        return img

    frames = [('danca0', 0x92FC), ('danca1', 0x9316),
              ('conta0', 0x934D), ('conta1', 0x9330),
              ('throw0', 0x93A3), ('throw1', 0x93C9),
              ('throw2', 0x93EF)]
    for name, addr in frames:
        img = frame_image(addr, 0x20, bp)
        img.save(os.path.join(ROOT, 'res', 'gooseka_%s.png' % name))
        print('  res/gooseka_%s.png' % name)

    # Maos do Alex (pedra/tesoura/papel): descritores com indice de
    # tiles do Alex, como em extract.build_alex_png.
    labels_all, mem_all = parse_files(['graphics/alexKidd.asm',
                                       'data/alexFrameDescriptors.asm',
                                       'data/spriteDescriptors.asm'])
    # Balao de pensamento (drawThoughtClouds): nametable _DATA_92A8_
    # 4x4 tiles $80-$8B de battleTiles, centro $1F em branco.
    img = Image.new('P', (32, 32), 0)
    img.putpalette([v for c in pal_rgb for v in c]
                   + [0] * (256 * 3 - 48))
    px = img.load()
    layout = [[0, 1, 2, 3], [4, None, None, 5],
              [6, None, None, 7], [8, 9, 10, 11]]
    for gy in range(4):
        for gx in range(4):
            ti = layout[gy][gx]
            if ti is None:
                # centro $1F: no original e o miolo branco do balao
                for r in range(8):
                    for c in range(8):
                        px[gx * 8 + c, gy * 8 + r] = 1
                continue
            tp = sms_tile_pixels(bp_battle, ti + 1)
            for r in range(8):
                for c in range(8):
                    v = tp[r * 8 + c]
                    if v:
                        px[gx * 8 + c, gy * 8 + r] = v
    img.save(os.path.join(ROOT, 'res', 'nuvem.png'))
    print('  res/nuvem.png')

    # Icones da escolha no balao (entidade $0B, descritores
    # _DATA_92C8_/_DATA_92D6_/_DATA_92E4_, tiles $8C-$97).
    for i, addr in enumerate([0x92C8, 0x92D6, 0x92E4]):
        img = frame_image(addr, 0x80, bp_battle, cell=(24, 24),
                          anchor=(0, 0))
        img.save(os.path.join(ROOT, 'res', 'mao%d.png' % i))
        print('  res/mao%d.png' % i)

    # Alex parado (frame 0 da folha) p/ a cena da batalha.
    sheet = Image.open(os.path.join(ROOT, 'res', 'alex.png'))
    sheet.crop((0, 0, 32, 32)).save(os.path.join(ROOT, 'res',
                                                 'alex_idle.png'))
    print('  res/alex_idle.png')

    for i, label in enumerate(['_DATA_8E9D_', '_DATA_8EBE_',
                               '_DATA_8EDF_']):
        d = desc_at(labels_all, mem_all, label)
        patterns = frame_tiles(d[0] - 0x80, mem_all)
        rgba, bbox = render_sprite_frame(d, patterns, pal_rgb,
                                         cell=32, anchor=(8, 4))
        img = Image.new('P', (32, 32), 0)
        img.putpalette([v for c in pal_rgb for v in c]
                       + [0] * (256 * 3 - 48))
        px = img.load()
        for y in range(32):
            for x in range(32):
                p = rgba.getpixel((x, y))
                if p[3]:
                    px[x, y] = pal_index[p[:3]]
        img.save(os.path.join(ROOT, 'res', 'alex_throw%d.png' % i))
        print('  res/alex_throw%d.png bbox %s' % (i, bbox))

    # Folha do Alex na batalha: celula 48x32 (a mao jogada passa dos
    # 32px e era cortada), quadros parado/joga0-2/estatua.
    sheet_bat = Image.new('P', (336, 32), 0)
    sheet_bat.putpalette([v for c in pal_rgb for v in c]
                         + [0] * (256 * 3 - 48))
    idle = Image.open(os.path.join(ROOT, 'res', 'alex_idle.png'))
    sheet_bat.paste(idle, (0, 0))
    for i, label in enumerate(['_DATA_8E9D_', '_DATA_8EBE_',
                               '_DATA_8EDF_']):
        d = desc_at(labels_all, mem_all, label)
        patterns = frame_tiles(d[0] - 0x80, mem_all)
        rgba, bbox = render_sprite_frame(d, patterns, pal_rgb,
                                         cell=64, anchor=(8, 4))
        img = Image.new('P', (48, 32), 0)
        img.putpalette(sheet_bat.getpalette())
        px = img.load()
        for y in range(32):
            for x in range(48):
                p = rgba.getpixel((x, y))
                if p[3]:
                    px[x, y] = pal_index[p[:3]]
        sheet_bat.paste(img, (48 * (i + 1), 0))
    # Estatua original do Alex: ALEX_BATTLE_STATUE usa o
    # descritor _DATA_90D1_ (alexHandler_39B4), nao o idle
    # recolorido.
    d = desc_at(labels_all, mem_all, '_DATA_90D1_')
    patterns = frame_tiles(d[0] - 0x80, mem_all)
    rgba, bbox = render_sprite_frame(d, patterns, pal_rgb,
                                     cell=64, anchor=(8, 4))
    estatua = Image.new('P', (48, 32), 0)
    estatua.putpalette(sheet_bat.getpalette())
    px = estatua.load()
    for y in range(32):
        for x in range(48):
            p = rgba.getpixel((x, y))
            if p[3]:
                px[x, y] = pal_index[p[:3]]
    sheet_bat.paste(estatua, (192, 0))
    # Danca (_DATA_8CE6_: _DATA_8E88_ + parado) e contagem
    # (_DATA_8D2A_: _DATA_8E73_ + _DATA_8E88_): quadros 5 e 6.
    for i, label in enumerate(['_DATA_8E88_', '_DATA_8E73_']):
        d = desc_at(labels_all, mem_all, label)
        patterns = frame_tiles(d[0] - 0x80, mem_all)
        rgba, bbox = render_sprite_frame(d, patterns, pal_rgb,
                                         cell=64, anchor=(8, 4))
        img = Image.new('P', (48, 32), 0)
        img.putpalette(sheet_bat.getpalette())
        px = img.load()
        for y in range(32):
            for x in range(48):
                p = rgba.getpixel((x, y))
                if p[3]:
                    px[x, y] = pal_index[p[:3]]
        sheet_bat.paste(img, (48 * (i + 5), 0))
    sheet_bat.save(os.path.join(ROOT, 'res', 'alex_batalha_sheet.png'))
    print('  res/alex_batalha_sheet.png')


if __name__ == '__main__':
    main()
