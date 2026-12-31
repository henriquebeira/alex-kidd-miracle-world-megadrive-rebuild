#!/usr/bin/env python3
"""Fase 13 Swamp: mapa/entidades do original akmw.

swampDescriptor: 8 telas (_DATA_1AAB6_: AAC6 AB36 AB36 AB0F AB36
AAC6 AB0F AAC6), largura $FF = fase reversa: comeca na tela 7
(loadLevel @reverseLevel, currentScreen=7) e vai p/ a esquerda.
Spawn ($E8,$70) da tela 7, spawnState $09 = ja no Peticopter,
musica do Peticopter. Tileset loadMtEthernalStage2Tileset e
paleta MtEthernalStage2Palette reusados (tilesetLoaders/
palettePointers, entrada 13) = ts_mt2/pal_level2_bg da fase 2.
Entidades (screenDescriptors): $33 passaro p/ direita, $2C
planta, $44 onigiri na tela 0 em ($10,$70) = objetivo.
Sem loja (shopDoorsConfigs entrada 13 = $00)."""
import os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from PIL import Image
from extract_levels import load_metatiles, parse_palette
from extract_sprites import parse_files, sms_rgb, ROOT
from sms import xrle

SCREENS = ['_DATA_1AAC6_', '_DATA_1AB36_', '_DATA_1AB36_', '_DATA_1AB0F_',
           '_DATA_1AB36_', '_DATA_1AAC6_', '_DATA_1AB0F_', '_DATA_1AAC6_']
W, H = 8 * 32, 24
# tipos port: 1 passaro dir ($33), 24 planta ($2C); tela = indice
ENTS = [
    (1, 0 * 256 + 0x60, 0x20), (24, 0 * 256 + 0xB0, 0xA0),
    (1, 1 * 256 + 0x40, 0x18), (1, 1 * 256 + 0x68, 0x40),
    (1, 1 * 256 + 0x90, 0x60),
    (1, 2 * 256 + 0x40, 0x20), (1, 2 * 256 + 0xB0, 0x50),
    (24, 2 * 256 + 0x40, 0xA0), (24, 2 * 256 + 0x78, 0xA0),
    (24, 2 * 256 + 0xB0, 0xA0),
    (1, 3 * 256 + 0x80, 0x28), (24, 3 * 256 + 0xA0, 0xA0),
    (24, 3 * 256 + 0x48, 0xA0),
    (1, 4 * 256 + 0xD0, 0x20), (1, 4 * 256 + 0x80, 0x50),
    (24, 4 * 256 + 0x48, 0xA0), (24, 4 * 256 + 0xA8, 0xA0),
    (24, 5 * 256 + 0xB0, 0xA0), (24, 5 * 256 + 0x60, 0xA0),
    (24, 6 * 256 + 0xA0, 0xA0), (24, 6 * 256 + 0x48, 0xA0),
]


def main():
    pal = [sms_rgb(b) for b in parse_palette('MtEthernalStage2Palette')[:16]]
    ts = Image.open(os.path.join(ROOT, 'res', 'tiles_mt2.png'))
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
    img.save('/tmp/swamp.png')
    print('tiles usados', sorted(set(t for r in tiles for t in r)))
    flat_t = [tiles[y][x] for y in range(H) for x in range(W)]
    flat_a = [attrs[y][x] for y in range(H) for x in range(W)]

    def arr(name, vals):
        lines = ['    ' + ', '.join(str(v) for v in vals[i:i + 16]) + ','
                 for i in range(0, len(vals), 16)]
        return 'const u8 %s[%d] = {\n%s\n};\n' % (name, len(vals), '\n'.join(lines))

    with open(os.path.join(ROOT, 'src', 'level13_data.h'), 'w') as f:
        f.write('/* Gerado por tools/level13.py do original akmw (Swamp). */\n')
        f.write('#ifndef LEVEL13_DATA_H\n#define LEVEL13_DATA_H\n#include <genesis.h>\n#include "level1_data.h"\n')
        f.write('#define LEVEL13_W %d\n#define LEVEL13_H %d\n' % (W, H))
        f.write('#define LEVEL13_SPAWN_X %d\n#define LEVEL13_SPAWN_Y 112\n' % (7 * 256 + 0xE8))
        f.write('extern const u8 level13_tiles[%d];\nextern const u8 level13_attrs[%d];\n'
                % (len(flat_t), len(flat_a)))
        f.write('extern const EntidadeSpawn level13_entidades[%d];\n#endif\n' % len(ENTS))
    with open(os.path.join(ROOT, 'src', 'level13_data.c'), 'w') as f:
        f.write('#include "level13_data.h"\n')
        f.write(arr('level13_tiles', flat_t))
        f.write(arr('level13_attrs', flat_a))
        f.write('\nconst EntidadeSpawn level13_entidades[%d] = {\n' % len(ENTS))
        for t, x, y in ENTS:
            f.write('    {%d, %d, %d},\n' % (t, x, y))
        f.write('};\n')
    print('level13_data:', len(ENTS), 'entidades; preview /tmp/swamp.png')


if __name__ == '__main__':
    main()
