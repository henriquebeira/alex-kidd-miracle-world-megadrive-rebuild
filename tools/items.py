#!/usr/bin/env python3
"""Extrai os sprites dos itens da caixa "?" e do shockwave do bracelete
a partir de lhsazevedo/akmw (akmw_orig/), sem copiar imagens de nenhum
outro repo.
"""
import os
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from sms import parse_asm
from extract import decode_tile32, PAL_SPR, sms_rgb
from PIL import Image

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
ORIG = os.path.join(ROOT, 'akmw_orig', 'src')


def revbits(b):
    r = 0
    for _ in range(8):
        r = (r << 1) | (b & 1)
        b >>= 1
    return r


def mirror_tile(t32):
    """Espelha um tile 4bpp horizontalmente."""
    return bytes(revbits(b) for b in t32)


def get_tiles(labels, mem, label, ntiles, mirror=False):
    off = labels[label]
    out = []
    for t in range(ntiles):
        data = bytes(mem.get(off + t * 32 + k, 0) for k in range(32))
        if mirror:
            data = mirror_tile(data)
        out.append(data)
    return out


def render_cell(tiles, pieces, anchor, cell=32):
    """pieces: [(x, y, tile_idx)]; tile 8x8. Retorna imagem RGBA cell x cell."""
    img = Image.new('RGBA', (cell, cell), (0, 0, 0, 0))
    pal_rgb = [sms_rgb(b) for b in PAL_SPR]
    for (x, y, ti) in pieces:
        tp = decode_tile32(tiles[ti])
        for r in range(8):
            for c in range(8):
                v = tp[r][c]
                if v == 0:
                    continue
                px, py = anchor[0] + x + c, anchor[1] + y + r
                if 0 <= px < cell and 0 <= py < cell:
                    img.putpixel((px, py), pal_rgb[v] + (255,))
    return img


def save_map_icon(filename, tiles_seq, pal_map, pal_pause):
    def nearest(rgb):
        return min(range(16),
                   key=lambda i: sum((a - b) ** 2
                                     for a, b in zip(rgb, pal_map[i])))

    icon = Image.new('P', (16, 16), 0)
    icon.putpalette([v for c in pal_map for v in c] + [0] * (256 * 3 - 48))
    for (x, y, tile_bytes, flip) in tiles_seq:
        tile = mirror_tile(tile_bytes) if flip else tile_bytes
        tp = decode_tile32(tile)
        for r in range(8):
            for c in range(8):
                v = tp[r][c]
                if v == 0:
                    continue
                icon.putpixel((x + c, y + r), nearest(pal_pause[v]))
    out_path = os.path.join(ROOT, 'res', filename)
    icon.save(out_path)
    print(f'  res/{filename} escrito (16x16)')


def main():
    labels_d, mem_d = parse_asm(os.path.join(ORIG, 'data.asm'))
    labels_g, mem_g = parse_asm(os.path.join(ORIG, 'graphics', 'tiles.asm'))

    brace_tiles = get_tiles(labels_d, mem_d, 'tiles_alexStates', 3)
    brace_tiles.append(get_tiles(labels_d, mem_d, '_DATA_170F1_', 1, mirror=True)[0])
    life_tiles = get_tiles(labels_d, mem_d, '_DATA_17191_', 4)
    ghost_tiles = get_tiles(labels_g, mem_g, '_DATA_1EFC9_', 7)
    ghost_tiles_m = [mirror_tile(t) for t in ghost_tiles]
    shock_l = get_tiles(labels_g, mem_g, '_DATA_1C3A9_', 1)[0]
    shock_r = mirror_tile(shock_l)

    pal_rgb = [sms_rgb(b) for b in PAL_SPR]
    pal_index = {c: i for i, c in enumerate(pal_rgb)}

    sheet = Image.new('P', (128, 64))
    sheet.putpalette([c for rgb in pal_rgb for c in rgb] + [0] * (256 * 3 - 48))

    def put(cell_x, cell_y, img):
        for y in range(32):
            for x in range(32):
                px = img.getpixel((x, y))
                if px[3] != 0:
                    sheet.putpixel((cell_x * 32 + x, cell_y * 32 + y), pal_index[px[:3]])

    frames = [
        ((0, 0), brace_tiles, [(0, 0, 0), (8, 0, 1), (0, 8, 2), (8, 8, 3)], (8, 8)),
        ((1, 0), life_tiles, [(0, 0, 0), (8, 0, 1), (0, 8, 2), (8, 8, 3)], (8, 8)),
        ((2, 0), ghost_tiles, [(1, 0, 0), (9, 0, 1), (2, 8, 2), (10, 8, 3)], (8, 8)),
        ((3, 0), ghost_tiles, [(0, 0, 4), (8, 0, 1), (1, 8, 5), (9, 8, 6)], (8, 8)),
        ((0, 1), ghost_tiles_m, [(7, 0, 0), (-1, 0, 1), (6, 8, 2), (-2, 8, 3)], (8, 8)),
        ((1, 1), ghost_tiles_m, [(8, 0, 4), (0, 0, 1), (7, 8, 5), (-1, 8, 6)], (8, 8)),
        ((2, 1), [shock_r], [(12, 12, 0)], (0, 0)),
        ((3, 1), [shock_l], [(12, 12, 0)], (0, 0)),
    ]
    names = ['bracelete', 'vida', 'fantasma_esq0', 'fantasma_esq1',
             'fantasma_dir0', 'fantasma_dir1', 'shock_dir', 'shock_esq']
    for (cx, cy), tiles, pieces, anchor in frames:
        img = render_cell(tiles, pieces, anchor)
        put(cx, cy, img)
    sheet.save(os.path.join(ROOT, 'res', 'items.png'))
    print('  res/items.png escrito (128x64, 8 frames)')

    with open(os.path.join(ORIG, 'engine', 'states', 'map', 'map.asm')) as f:
        txt = f.read()
    m = re.search(r'pauseMenuPalette:\s*\.db\s+([^\n]+(?:\n\.db\s+[^\n]+)?)', txt)
    pal_bytes = [int(t[1:], 16) for t in re.split(r'[,\s]+', m.group(1)) if t.startswith('$')]
    pal_pause = [sms_rgb(b) for b in pal_bytes[16:]]

    map_img = Image.open(os.path.join(ROOT, 'res', 'map_screen.png'))
    pal_map = [tuple(map_img.getpalette()[i * 3:i * 3 + 3]) for i in range(16)]

    # Icone do bracelete (16x16)
    save_map_icon('bracelet_icon.png', [
        (0, 0, brace_tiles[0], False), (8, 0, brace_tiles[1], False),
        (0, 8, brace_tiles[2], False), (8, 8, brace_tiles[2], True),
    ], pal_map, pal_pause)

    # Icone do po de teleporte (16x16)
    capsule_tiles = get_tiles(labels_d, mem_d, 'tiles_magicCapsules', 5)
    save_map_icon('po_icon.png', [
        (0, 0, capsule_tiles[2], False), (8, 0, capsule_tiles[2], True),
        (0, 8, capsule_tiles[3], False), (8, 8, capsule_tiles[4], False),
    ], pal_map, pal_pause)

    # Icone do Medalhao do Sol / Sunstone (16x16): _DATA_16F51_ (topo) e _DATA_16F71_[0] (base) espelhados
    sun_top = get_tiles(labels_d, mem_d, '_DATA_16F51_', 1)[0]
    sun_bot = get_tiles(labels_d, mem_d, '_DATA_16F71_', 1)[0]
    save_map_icon('sunstone_icon.png', [
        (0, 0, sun_top, False), (8, 0, sun_top, True),
        (0, 8, sun_bot, False), (8, 8, sun_bot, True),
    ], pal_map, pal_pause)

    item_defs = ('\n/* Itens (res/items.png, gerado por tools/items.py) */\n'
                 + ''.join('#define ITEM_%s %d\n' % (n.upper(), i)
                           for i, n in enumerate(names)))
    hdr = os.path.join(ROOT, 'src', 'sprites_data.h')
    with open(hdr) as f:
        txt = f.read()
    start = txt.find('/* Itens')
    if start >= 0:
        end = txt.find('#endif', start)
        txt = txt[:start] + item_defs.lstrip('\n') + '\n' + txt[end:]
    else:
        txt = txt.replace('#endif\n', item_defs + '\n#endif\n', 1)
    with open(hdr, 'w') as f:
        f.write(txt)
    print('  src/sprites_data.h: defines ITEM_* atualizados')


if __name__ == '__main__':
    main()
