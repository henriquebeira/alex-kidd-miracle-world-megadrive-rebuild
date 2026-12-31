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
    # Bala do Peticopter/lancha: tile $10 carregado de _DATA_1DB29_
    # (initGameplayState/shop), descritor $84E8 -- NAO e o tile da
    # onda do bracelete (_DATA_1C3A9_, tiles $10/$11 espelhados).
    bala_tiles = get_tiles(labels_g, mem_g, '_DATA_1DB29_', 1)

    pal_rgb = [sms_rgb(b) for b in PAL_SPR]
    pal_index = {c: i for i, c in enumerate(pal_rgb)}

    sheet = Image.new('P', (128, 96))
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
        ((0, 2), bala_tiles, [(12, 12, 0)], (0, 0)),
    ]
    names = ['bracelete', 'vida', 'fantasma_esq0', 'fantasma_esq1',
             'fantasma_dir0', 'fantasma_dir1', 'shock_dir', 'shock_esq', 'bala']
    for (cx, cy), tiles, pieces, anchor in frames:
        img = render_cell(tiles, pieces, anchor)
        put(cx, cy, img)
    sheet.save(os.path.join(ROOT, 'res', 'items.png'))
    print('  res/items.png escrito (128x96, 9 frames)')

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

    # Icone da Capsula A (16x16): no pause original, copyPauseItemsToNametable
    # indexa pauseItemsDrawEntries invertido; a Capsula A usa a entry de
    # destino _RAM_CCF4_ (col 26, linha 19 = SMS x208,y152) com tiles
    # $D1-$D4. Na carga do mapa, tiles_magicCapsules vai pra VRAM $5980
    # (tile $CC) com $1C0 bytes, entao $D1-$D4 = _DATA_16FB1_ (o mesmo
    # desenho da loja, tiles $95-$98). Nao confundir com _DATA_17031_
    # (Capsula B, tiles $D5-$D8).
    capsula_a_tiles = get_tiles(labels_d, mem_d, '_DATA_16FB1_', 4)
    save_map_icon('icone_capsula.png', [
        (0, 0, capsula_a_tiles[0], False), (8, 0, capsula_a_tiles[1], False),
        (0, 8, capsula_a_tiles[2], False), (8, 8, capsula_a_tiles[3], False),
    ], pal_map, pal_pause)

    # Icone da Capsula B (16x16): tiles $D5-$D8 = _DATA_17031_
    capsula_b_tiles = get_tiles(labels_d, mem_d, '_DATA_17031_', 4)
    save_map_icon('icone_capsula_b.png', [
        (0, 0, capsula_b_tiles[0], False), (8, 0, capsula_b_tiles[1], False),
        (0, 8, capsula_b_tiles[2], False), (8, 8, capsula_b_tiles[3], False),
    ], pal_map, pal_pause)

    # Icone do Medalhao do Sol / Sunstone (16x16): tiles_sunStoneMedallion
    # (_DATA_17211_ sao os tiles do Peticopter, nao usar)
    sunstone_tiles = get_tiles(labels_g, mem_g, 'tiles_sunStoneMedallion', 4)
    save_map_icon('sunstone_icon.png', [
        (0, 0, sunstone_tiles[0], False), (8, 0, sunstone_tiles[1], False),
        (0, 8, sunstone_tiles[2], False), (8, 8, sunstone_tiles[3], False),
    ], pal_map, pal_pause)


    # Icone do Medalhao da Lua / Moonstone (16x16, m445): tiles
    # tiles_moonlightStoneMedalion, igual ao do Sol. No pause
    # original a Lua (5o item da RAM) usa a entry invertida
    # teleportPowderPauseDrawEntry, destino _RAM_CCD8_ (col 12,
    # linha 19 = SMS x96,y152), entre o Sol (x80) e o bracelete.
    moonstone_tiles = get_tiles(labels_g, mem_g, 'tiles_moonlightStoneMedalion', 4)
    save_map_icon('moonstone_icon.png', [
        (0, 0, moonstone_tiles[0], False), (8, 0, moonstone_tiles[1], False),
        (0, 8, moonstone_tiles[2], False), (8, 8, moonstone_tiles[3], False),
    ], pal_map, pal_pause)

    # Icone da Bola de Telepatia (16x16): no pause original ela usa a
    # entry invertida powerBraceletPauseDrawEntry (destino _RAM_CCE0_,
    # col 16, linha 19 = SMS x128,y152) com tiles $D9-$DC, que sao
    # tiles_telepathyBall carregados em VRAM $5B20.
    tele_tiles = get_tiles(labels_g, mem_g, 'tiles_telepathyBall', 4)
    save_map_icon('icone_telepatia.png', [
        (0, 0, tele_tiles[0], False), (8, 0, tele_tiles[1], False),
        (0, 8, tele_tiles[2], False), (8, 8, tele_tiles[3], False),
    ], pal_map, pal_pause)

    # Icone do Bastao de Voo (16x16): desenho da loja, tiles $90/$91
    # de tiles_magicCapsules (VRAM $5200 na loja), centrado.
    cane_tiles = get_tiles(labels_d, mem_d, 'tiles_magicCapsules', 2)
    save_map_icon('icone_bastao.png', [
        (4, 0, cane_tiles[0], False), (4, 8, cane_tiles[1], False),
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
