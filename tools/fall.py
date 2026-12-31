#!/usr/bin/env python3
"""Frame 29 do Alex caindo de frente (descritor _DATA_9122_ do
original, estado de queda ao perder Peticopter/barco _LABEL_389C_)."""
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
    pal_index = {c: i for i, c in enumerate(pal_rgb)}
    fi, label = 29, '_DATA_9122_'
    d = desc_at(labels, mem, label)
    rgba, bbox = render_sprite_frame(d, frame_tiles(d[0] - 0x80, mem), pal_rgb)
    cx, cy = (fi % 4) * 32, (fi // 4) * 32
    for y in range(32):
        for x in range(32):
            px = rgba.getpixel((x, y))
            sheet.putpixel((cx + x, cy + y), pal_index[px[:3]] if px[3] else 0)
    print(label, 'frame', fi, bbox)
    sheet.save(os.path.join(ROOT, 'res', 'alex.png'))

if __name__ == '__main__':
    main()
