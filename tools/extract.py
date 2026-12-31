#!/usr/bin/env python3
"""Pipeline de extracao: disassembly lhsazevedo/akmw (akmw_orig/) -> dados
do port Mega Drive (SGDK).
"""
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from extract_sprites import (
    ROOT, build_alex_png, build_enemies_png, decode_tile, decode_tile32,
    desc_at, frame_tiles, parse_files, render_sprite_frame, sms_rgb,
)
from extract_levels import (
    LEVEL1_H_TILES, LEVEL1_W_TILES, LEVEL2_H_TILES, LEVEL2_W_TILES,
    build_entities, build_level1, build_level2,
    build_tileset1_png, build_tileset2_png, load_metatiles, parse_palette,
)

PAL_BG = parse_palette('mtEthernalStage1Palette')[:16]
PAL_SPR = parse_palette('mtEthernalStage1Palette')[16:]
PAL2_BG = parse_palette('MtEthernalStage2Palette')[:16]
PAL3_SPR = parse_palette('LakeFathomPalette')[16:]


def c_array(name, values, per_line=16):
    lines = []
    for i in range(0, len(values), per_line):
        lines.append('    ' + ', '.join(str(v) for v in values[i:i + per_line]) + ',')
    return 'const u8 %s[%d] = {\n%s\n};\n' % (name, len(values), '\n'.join(lines))


def md_color(sms_byte):
    r = sms_byte & 3
    g = (sms_byte // 4) & 3
    b = (sms_byte // 16) & 3
    conv = lambda v: (0, 2, 5, 7)[v]  # SMS 0/87/174/255 = MD 0/4/A/E
    return (conv(b) * 512) + (conv(g) * 32) + (conv(r) * 2)


def map_stage1_entity(tname):
    mapping = {
        'ENTITY_MONSTERBIRD_LEFT': 0,
        'ENTITY_MONSTERBIRD_RIGHT': 1,
        'ENTITY_SMALL_FISH_LEFT': 2,
        'ENTITY_KILLER_FISH_LEFT': 3,
        'ENTITY_MERMAN': 4,
        'ENTITY_RICE_BALL': 5,
    }
    return mapping.get(tname, 0)


def map_stage2_entity(tname):
    if 'GOOSEKA' in tname:
        return 8
    if 'FROG' in tname:
        return 7
    if 'SCORPION' in tname or 'FLAME' in tname:
        return 6
    if 'MONSTERBIRD_RIGHT' in tname:
        return 1
    return 0


def write_level1(metatiles):
    tiles, attrs = build_level1(metatiles)
    flat_tiles = [tiles[y][x] for y in range(LEVEL1_H_TILES) for x in range(LEVEL1_W_TILES)]
    flat_attrs = [attrs[y][x] for y in range(LEVEL1_H_TILES) for x in range(LEVEL1_W_TILES)]
    ents = build_entities()
    rows = ['    {%d, %d, %d},  /* tela %d: %s */' % (
        map_stage1_entity(e['type']), e['x'], e['y'], e['screen'], e['type']) for e in ents]

    with open(os.path.join(ROOT, 'src', 'level1_data.h'), 'w') as f:
        f.write('#ifndef LEVEL1_DATA_H\n#define LEVEL1_DATA_H\n\n#include <genesis.h>\n\n')
        f.write('#define LEVEL1_W %d\n#define LEVEL1_H %d\n' % (LEVEL1_W_TILES, LEVEL1_H_TILES))
        f.write('#define LEVEL1_SPAWN_X 32\n#define LEVEL1_SPAWN_Y 88\n')
        f.write('extern const u8 level1_tiles[%d];\n' % len(flat_tiles))
        f.write('extern const u8 level1_attrs[%d];\n\n' % len(flat_attrs))
        f.write('typedef struct { u8 tipo; s16 x, y; } EntidadeSpawn;\n')
        f.write('extern const EntidadeSpawn level1_entidades[%d];\n\n#endif\n' % len(rows))

    with open(os.path.join(ROOT, 'src', 'level1_data.c'), 'w') as f:
        f.write('#include "level1_data.h"\n\n')
        f.write(c_array('level1_tiles', flat_tiles))
        f.write(c_array('level1_attrs', flat_attrs))
        f.write('\nconst EntidadeSpawn level1_entidades[%d] = {\n%s\n};\n' % (len(rows), '\n'.join(rows)))
    print('  src/level1_data.h e src/level1_data.c escritos')


def write_level2(metatiles):
    build_tileset2_png(PAL2_BG)
    tiles2, attrs2 = build_level2(metatiles)
    flat2_tiles = [tiles2[y][x] for y in range(LEVEL2_H_TILES) for x in range(LEVEL2_W_TILES)]
    flat2_attrs = [attrs2[y][x] for y in range(LEVEL2_H_TILES) for x in range(LEVEL2_W_TILES)]
    ents2 = build_entities('mtEthernalStage2', [(i, 0) for i in range(18)], 18)
    rows2 = ['    {%d, %d, %d},  /* tela %d: %s */' % (
        map_stage2_entity(e['type']), e['x'], e['y'], e['screen'], e['type']) for e in ents2]

    with open(os.path.join(ROOT, 'src', 'level2_data.h'), 'w') as f:
        f.write('#ifndef LEVEL2_DATA_H\n#define LEVEL2_DATA_H\n\n#include <genesis.h>\n')
        f.write('#include "level1_data.h"\n\n')
        f.write('#define LEVEL2_W %d\n#define LEVEL2_H %d\n' % (LEVEL2_W_TILES, LEVEL2_H_TILES))
        f.write('#define LEVEL2_SPAWN_X 32\n#define LEVEL2_SPAWN_Y 136\n')
        f.write('extern const u8 level2_tiles[%d];\n' % len(flat2_tiles))
        f.write('extern const u8 level2_attrs[%d];\n' % len(flat2_attrs))
        f.write('extern const EntidadeSpawn level2_entidades[%d];\n\n#endif\n' % len(rows2))

    with open(os.path.join(ROOT, 'src', 'level2_data.c'), 'w') as f:
        f.write('#include "level2_data.h"\n\n')
        f.write(c_array('level2_tiles', flat2_tiles))
        f.write(c_array('level2_attrs', flat2_attrs))
        f.write('\nconst EntidadeSpawn level2_entidades[%d] = {\n%s\n};\n' % (len(rows2), '\n'.join(rows2)))
    print('  src/level2_data.h e src/level2_data.c escritos')


def main():
    # Repo completo (m477/1.1): este extrator e da epoca dos marcos 1-2 e
    # sobrescreveria arquivos que evoluiram depois (sprites_data.h sem
    # ALEX_BOAT*/ALEX_CLIMB*/ALEX_FALL e sem inimigos das fases 3+,
    # palettes.c so fases 1-2, alex.png/enemies.png menores), quebrando
    # o build do Actions. Com o repo completo, nao regenerar.
    if not os.environ.get('FORCE_EXTRACT'):
        hdr = os.path.join(ROOT, 'src', 'sprites_data.h')
        if os.path.exists(hdr) and 'ALEX_CLIMB0' in open(hdr).read():
            print('  repo completo detectado: pulando extract.py '
                  '(FORCE_EXTRACT=1 forca a regeneracao)')
            return
    os.makedirs(os.path.join(ROOT, 'res'), exist_ok=True)
    os.makedirs(os.path.join(ROOT, 'src'), exist_ok=True)

    metatiles = load_metatiles()
    build_tileset1_png(PAL_BG)
    alex_info = build_alex_png(PAL_SPR)
    enemy_info = build_enemies_png(PAL_SPR)
    write_level1(metatiles)
    write_level2(metatiles)

    with open(os.path.join(ROOT, 'src', 'palettes.h'), 'w') as f:
        f.write('#ifndef PALETTES_H\n#define PALETTES_H\n\n#include <genesis.h>\n\n')
        f.write('extern const u16 pal_level1_bg[16];\n')
        f.write('extern const u16 pal_level1_spr[16];\n')
        f.write('extern const u16 pal_level2_bg[16];\n')
        f.write('extern const u16 pal_level3_spr[16];\n\n#endif\n')

    with open(os.path.join(ROOT, 'src', 'palettes.c'), 'w') as f:
        f.write('#include "palettes.h"\n\n')
        for name, pal in [('pal_level1_bg', PAL_BG), ('pal_level1_spr', PAL_SPR), ('pal_level2_bg', PAL2_BG), ('pal_level3_spr', PAL3_SPR)]:
            f.write('const u16 %s[16] = { %s };\n' % (
                name, ', '.join('0x%04X' % md_color(b) for b in pal)))

    with open(os.path.join(ROOT, 'src', 'sprites_data.h'), 'w') as f:
        f.write('#ifndef SPRITES_DATA_H\n#define SPRITES_DATA_H\n\n')
        for name, d in alex_info.items():
            f.write('#define ALEX_%s %d  /* colisão %d */\n' % (name.upper(), d['frame'], d['collision']))
        f.write('\n')
        for name, d in enemy_info.items():
            f.write('#define ENEMY_%s %d  /* colisão %d */\n' % (name.upper(), d['frame'], d['collision']))
        f.write('\n#endif\n')
    print('  src/palettes.* e src/sprites_data.h escritos')


if __name__ == '__main__':
    main()
