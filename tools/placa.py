#!/usr/bin/env python3
"""Placa de pedra/Hirotta Stone do original akmw.

- res/icone_placa.png: tiles_hirottaStone ($F4-$F7 no pause).
- res/placa_closeup.png: _DATA_15924_ + _DATA_15AD4_ +
  hirottaStoneCloseUpPalette (simbolos do puzzle).
- frame 51 de res/enemies.png: descritor _DATA_8065_ ($52 dado 3).
Rode depois de extract.py/level11.py.
"""
import os, re, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from PIL import Image
from sms import parse_asm
from title import decompress_title_tiles, sms_tile_pixels, md_rgb8
from extract import decode_tile32, PAL_SPR, sms_rgb
from extract_levels import parse_palette

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
ORIG = os.path.join(ROOT, 'akmw_orig', 'src')

def tiles(label, n=4):
    labels, mem = parse_asm(os.path.join(ORIG, 'graphics', 'tiles.asm'))
    off = labels[label]
    return [bytes(mem.get(off + t * 32 + k, 0) for k in range(32))
            for t in range(n)]

def main():
    stone = tiles('tiles_hirottaStone')
    # Icone do mapa: paleta de sprites da pausa -> paleta do mapa.
    with open(os.path.join(ORIG, 'engine', 'states', 'map', 'map.asm')) as f:
        txt = f.read()
    m = re.search(r'pauseMenuPalette:\s*\.db\s+([^\n]+(?:\n\.db\s+[^\n]+)?)', txt)
    pal_bytes = [int(t[1:], 16) for t in
                 re.findall(r'\$[0-9A-Fa-f]{2}', m.group(1))]
    pal_pause = [sms_rgb(b) for b in pal_bytes[16:]]
    map_img = Image.open(os.path.join(ROOT, 'res', 'map_screen.png'))
    pal_map = [tuple(map_img.getpalette()[i * 3:i * 3 + 3]) for i in range(16)]
    icon = Image.new('P', (16, 16), 0)
    icon.putpalette([v for c in pal_map for v in c] + [0] * (256 * 3 - 48))
    for ti, (x, y) in enumerate([(0, 0), (8, 0), (0, 8), (8, 8)]):
        tp = decode_tile32(stone[ti])
        for r in range(8):
            for c in range(8):
                v = tp[r][c]
                if v:
                    icon.putpixel((x + c, y + r), min(
                        range(16),
                        key=lambda i: sum((a - b) ** 2 for a, b in
                                          zip(pal_pause[v], pal_map[i]))))
    icon.save(os.path.join(ROOT, 'res', 'icone_placa.png'))

    # Sprite pegavel: cores da paleta de sprites de Nibana 1
    # mapeadas p/ PAL2 (paleta da folha enemies.png).
    pal_nibana = [sms_rgb(b) for b in
                  parse_palette('TheKingdomOfNibanaPart1Palette')[16:]]
    pal_sheet = [sms_rgb(b) for b in PAL_SPR]
    sheet = Image.open(os.path.join(ROOT, 'res', 'enemies.png')).convert('P')
    if sheet.height < 416:
        new = Image.new('P', (128, 416))
        new.putpalette(sheet.getpalette())
        new.paste(sheet, (0, 0))
        sheet = new
    cx, cy = 3 * 32, 12 * 32  # frame 51, ancora (8,4) como a carta
    for yy in range(32):
        for xx in range(32):
            sheet.putpixel((cx + xx, cy + yy), 0)
    for ti, (x, y) in enumerate([(0, 0), (8, 0), (0, 8), (8, 8)]):
        tp = decode_tile32(stone[ti])
        for r in range(8):
            for c in range(8):
                v = tp[r][c]
                if v:
                    sheet.putpixel((cx + 8 + x + c, cy + 4 + y + r), min(
                        range(1, 16),
                        key=lambda i: sum((a - b) ** 2 for a, b in
                                          zip(pal_nibana[v], pal_sheet[i]))))
    sheet.save(os.path.join(ROOT, 'res', 'enemies.png'))

    # Close-up dos simbolos: bloco 12x18 tiles em (col 9, linha 1)
    # da nametable SMS ($7892), tiles descomprimidos p/ tile 0.
    labels_n, mem_n = parse_asm(os.path.join(
        ORIG, 'data', 'nametables', 'hirotaStoneCloseUp.asm'))
    labels_g, mem_g = parse_asm(os.path.join(
        ORIG, 'graphics', 'hirotaStoneCloseUp.asm'))
    off = labels_g['_DATA_15AD4_']
    raw = bytes(mem_g.get(off + k, 0) for k in range(4096))
    bp, used = decompress_title_tiles(raw)
    with open(os.path.join(ORIG, 'data', 'hirottaStoneCloseUpPalette.asm')) as f:
        pal_txt = f.read()
    pal_close = [md_rgb8(int(t[1:], 16)) for t in
                 re.findall(r'\$[0-9A-Fa-f]{2}', pal_txt)[:16]]
    img = Image.new('RGB', (256, 192), pal_close[0])
    base = labels_n['_DATA_15924_']
    for row in range(18):
        for col in range(12):
            tile = mem_n.get(base + row * 24 + col * 2, 0)
            attr = mem_n.get(base + row * 24 + col * 2 + 1, 0)
            tp = sms_tile_pixels(bp, tile + 1)
            for r in range(8):
                rr = 7 - r if attr & 4 else r
                for c in range(8):
                    cc = 7 - c if attr & 2 else c
                    img.putpixel(((9 + col) * 8 + c, (1 + row) * 8 + r),
                                 pal_close[tp[rr * 8 + cc]])
    scr = Image.new('RGB', (320, 224), pal_close[0])
    scr.paste(img, (32, 16))
    colors = sorted(scr.getcolors(maxcolors=1000000), reverse=True)
    assert len(colors) <= 16, len(colors)
    pal16 = [c for _, c in colors]
    idx = {c: i for i, c in enumerate(pal16)}
    out = Image.new('P', (320, 224), 0)
    out.putpalette([v for c in pal16 for v in c] + [0] * (256 * 3 - 48))
    for y in range(224):
        for x in range(320):
            out.putpixel((x, y), idx[scr.getpixel((x, y))])
    out.save(os.path.join(ROOT, 'res', 'placa_closeup.png'))
    print('placa: icone, frame 51 e close-up (%d cores, %d bytes tiles)'
          % (len(colors), used))

if __name__ == '__main__':
    main()
