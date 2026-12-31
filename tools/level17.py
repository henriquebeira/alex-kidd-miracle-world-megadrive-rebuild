#!/usr/bin/env python3
"""Fase 17 Cragg Lake: mapa/entidades/tileset do original.

Descriptor: 1 coluna x 2 telas de gameplay + 2 telas do ending
(_DATA_1BC55_: lago, fundo do lago, sala azul da porta dos
medalhoes, sala do trono), empilhadas; metatilesTableB,
spawn ($10,$88), scroll so p/ baixo ($01), musica base, sem loja.
Tileset loadCraggLakeTileset: mainSet3 em $48A0 (a=3, hl=pointers-2 => entrada 2, mesmo set do Lake Fathom), level17MainSet
em $4AA0, level17AditionalSet em $4720, aditionalSet1 em $4F00;
caixas $4020 e saco/nuvem $44A0 (comuns).
Entidades (tela 2, descritor tipo,Y,X,dado): $4C y=$B8 x=$8C =
gatilho do final (coroa; gameState 8 = ending), $23 merman
y=$B8 x=$82, $30 peixe pequeno x4. Y global = 192 + Y da tela.
"""
import os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from PIL import Image
from extract_levels import parse_palette
from extract_sprites import parse_files, sms_rgb, ORIG, ROOT
from sms import xrle
from title import decompress_title_tiles
from level14 import load_metatiles_b

SCREENS = ['_DATA_1BC5D_', '_DATA_1BCAF_', '_DATA_1BD3B_', '_DATA_1BD72_']
W, H = 32, 4 * 24
# tipos port: 4 merman, 2 peixe pequeno (tela 2 = y +192)
ENTS = [(4, 0x82, 192 + 0xB8),
        (2, 0xB0, 192 + 0x10), (2, 0xC8, 192 + 0x38),
        (2, 0x80, 192 + 0x70), (2, 0x48, 192 + 0x50)]


def build_tileset_png(pal):
    vram = bytearray(0x4000)
    def dec(addr, data):
        bp, _ = decompress_title_tiles(data)
        base = addr & 0x3FFF
        for p in range(4):
            for i, b in enumerate(bp[p]):
                if base + i * 4 + p < len(vram):
                    vram[base + i * 4 + p] = b
    boxes = b''.join(open(os.path.join(ORIG, 'graphics/boxes', n), 'rb').read()
                      for n in ['skull.bin', 'question_mark.bin', 'star.bin',
                                'star_pink.bin', 'waves_pink.bin', 'fish_pink.bin',
                                'moon_pink.bin', 'skull_pink.bin', 'sun_pink.bin'])
    vram[0x20:0x20 + len(boxes)] = boxes
    dec(0x44A0, open(os.path.join(ORIG, 'graphics/bag_of_gold_coins_and_cloud.bin'), 'rb').read())
    # level17AditionalSet: dados inline em data.asm (nao e .bin)
    import re
    txt = open(os.path.join(ORIG, 'data.asm')).read()
    sec = txt.split('tiles_level17AditionalSet:')[1].split('\n\n')[0]
    dec(0x4720, bytes(int(v, 16) for v in re.findall(r'\$([0-9A-Fa-f]{2})', sec)))
    dec(0x48A0, open(os.path.join(ORIG, 'graphics/mainSet3.bin'), 'rb').read())
    dec(0x4AA0, open(os.path.join(ORIG, 'graphics/level17MainTileSet.bin'), 'rb').read())
    dec(0x4F00, open(os.path.join(ORIG, 'graphics/aditionalSet1.bin'), 'rb').read())
    out = Image.new('P', (256, 64))
    out.putpalette([c for rgb in pal for c in rgb] + [0] * (768 - 48))
    for t in range(256):
        for y in range(8):
            for x in range(8):
                v = sum(((vram[t * 32 + y * 4 + p] >> (7 - x)) & 1) << p for p in range(4))
                out.putpixel(((t % 32) * 8 + x, (t // 32) * 8 + y), v)
    # Tile 47 (livre no mapa): azul opaco p/ o vao da porta aberta.
    # No original o tile 0 mostra o fundo azul; no MD ele e
    # transparente e vazava o fundo marrom da sala (m323).
    # Indice 7 + attr $08 (PAL1) = azul saturado original.
    for y in range(8):
        for x in range(8):
            out.putpixel((15 * 8 + x, 8 + y), 7)
    out.save(os.path.join(ROOT, 'res', 'tiles_mt17.png'))
    return out


def main():
    pal = [sms_rgb(b) for b in parse_palette('CraggLakePalette')[:16]]
    print('paleta', pal)
    ts = build_tileset_png(pal)
    mt = load_metatiles_b()
    L, M = parse_files(['data/levels/layouts.asm'])
    tiles = [[0] * W for _ in range(H)]
    attrs = [[0] * W for _ in range(H)]
    for gy, label in enumerate(SCREENS):
        s = L[label]
        dec = xrle([M.get(s + i, 0) for i in range(600)])
        assert len(dec) >= 192, (label, len(dec))
        for i, m in enumerate(dec[:192]):
            e = mt[m]
            for k in range(4):
                tx = (i % 16) * 2 + (k % 2)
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
    img.save('/tmp/cragg.png')
    print('tiles usados', sorted(set(t for r in tiles for t in r)))
    print('attrs usados', sorted(set(a for r in attrs for a in r)))
    flat_t = [tiles[y][x] for y in range(H) for x in range(W)]
    flat_a = [attrs[y][x] for y in range(H) for x in range(W)]

    def arr(name, vals):
        lines = ['    ' + ', '.join(str(v) for v in vals[i:i + 16]) + ','
                 for i in range(0, len(vals), 16)]
        return 'const u8 %s[%d] = {\n%s\n};\n' % (name, len(vals), '\n'.join(lines))

    with open(os.path.join(ROOT, 'src', 'level17_data.h'), 'w') as f:
        f.write('/* Gerado por tools/level17.py do original akmw (Cragg Lake). */\n')
        f.write('#ifndef LEVEL17_DATA_H\n#define LEVEL17_DATA_H\n#include <genesis.h>\n#include "level1_data.h"\n')
        f.write('#define LEVEL17_W %d\n#define LEVEL17_H %d\n' % (W, H))
        f.write('#define LEVEL17_SPAWN_X 16\n#define LEVEL17_SPAWN_Y 136\n')
        f.write('extern const u8 level17_tiles[%d];\nextern const u8 level17_attrs[%d];\n'
                % (len(flat_t), len(flat_a)))
        f.write('extern const EntidadeSpawn level17_entidades[%d];\n#endif\n' % len(ENTS))
    with open(os.path.join(ROOT, 'src', 'level17_data.c'), 'w') as f:
        f.write('#include "level17_data.h"\n')
        f.write(arr('level17_tiles', flat_t))
        f.write(arr('level17_attrs', flat_a))
        f.write('\nconst EntidadeSpawn level17_entidades[%d] = {\n' % len(ENTS))
        for t, x, y in ENTS:
            f.write('    {%d, %d, %d},\n' % (t, x, y))
        f.write('};\n')
    print('level17_data ok; preview /tmp/cragg.png')


if __name__ == '__main__':
    main()
