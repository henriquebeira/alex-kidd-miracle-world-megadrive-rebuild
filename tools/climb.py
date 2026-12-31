#!/usr/bin/env python3
"""Frames 26/27/28 do Alex subindo escada (animacao _DATA_9188_ do
original: quadros _DATA_9191_/_DATA_91A6_/_DATA_9191_/_DATA_91BB_).
Preenche as celulas vazias do res/alex.png (barco ocupa 23-25)."""
import os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from PIL import Image
from extract_sprites import parse_files, sms_rgb, ROOT, desc_at, frame_tiles, render_sprite_frame
from extract_levels import parse_palette

def main():
    labels, mem = parse_files(['graphics/alexKidd.asm',
                               'data/alexFrameDescriptors.asm',
                               'data/spriteDescriptors.asm'])
    pal_rgb = [sms_rgb(b) for b in parse_palette('TheRadactianCastlePalette')[16:]]
    sheet = Image.open(os.path.join(ROOT, 'res', 'alex.png')).convert('P')
    if sheet.height < 256:
        new = Image.new('P', (128, 256))
        new.putpalette(sheet.getpalette())
        new.paste(sheet, (0, 0))
        sheet = new
    pal_index = {c: i for i, c in enumerate(pal_rgb)}
    for fi, label in [(26, '_DATA_9191_'), (27, '_DATA_91A6_'), (28, '_DATA_91BB_')]:
        d = desc_at(labels, mem, label)
        patterns = frame_tiles(d[0] - 0x80, mem)
        rgba, bbox = render_sprite_frame(d, patterns, pal_rgb)
        cx, cy = (fi % 4) * 32, (fi // 4) * 32
        for y in range(32):
            for x in range(32):
                px = rgba.getpixel((x, y))
                sheet.putpixel((cx + x, cy + y),
                               pal_index[px[:3]] if px[3] else 0)
        print(label, 'frame', fi, bbox)
    sheet.save(os.path.join(ROOT, 'res', 'alex.png'))

if __name__ == '__main__':
    main()
