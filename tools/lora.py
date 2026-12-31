#!/usr/bin/env python3
"""Princesa Lora + Pedra da Lua do original akmw.
Lora: tiles _DATA_1C629_ ($72-$7F, loadPrincessLoraTiles $6E40),
descritor _DATA_815C_ usa $7A-$7F (pedra);
characterSpriteDescriptor tem 2 quadros normais ($72-$77 e
$72,$73,$78,$79,$76,$77 = boca mexendo falando). Pedra da Lua:
tiles_moonlightStoneMedalion ($6E-$71, $6DC0). Pedra do Sol:
tiles_sunStoneMedallion ($8C-$8F, loadSunStoneMedallionTiles
$7180) -- o sunstone_item.png antigo era outro sprite (azul),
nao o medalhao do sol (relato do Henrique na porta, m317)."""
import os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from PIL import Image
from extract_sprites import parse_files, decode_tile32, sms_rgb, ROOT
from extract import PAL_SPR

def main():
    labels, mem = parse_files(['graphics/tiles.asm'])
    pal = [sms_rgb(b) for b in PAL_SPR]
    def pats(label, n, skip=0):
        off = labels[label] + skip * 32
        return [decode_tile32([mem.get(off + t*32 + k, 0) for k in range(32)])
                for t in range(n)]
    # Lora 16x24 em celula 32x32, ancora (8,4) igual aos personagens
    img = Image.new('P', (96, 32), 0)
    img.putpalette([c for rgb in pal for c in rgb] + [0] * (768 - 48))
    # frame 0 pedra ($7A-$7F), 1 normal ($72-$77),
    # 2 boca aberta ($72,$73,$78,$79,$76,$77)
    for frame, idx in enumerate([[8,9,10,11,12,13], [0,1,2,3,4,5], [0,1,6,7,4,5]]):
     for ti, (x, y) in enumerate([(0,0),(8,0),(0,8),(8,8),(0,16),(8,16)]):
        tp = pats('_DATA_1C629_', 14)[idx[ti]]
        for r in range(8):
            for c in range(8):
                v = tp[r][c]
                if v: img.putpixel((frame * 32 + 8 + x + c, 4 + y + r), v)
    img.save(os.path.join(ROOT, 'res', 'lora.png'))
    # Pedra da Lua 16x16, ancora (8,8)
    img = Image.new('P', (32, 32), 0)
    img.putpalette([c for rgb in pal for c in rgb] + [0] * (768 - 48))
    for ti, (x, y) in enumerate([(0,0),(8,0),(0,8),(8,8)]):
        tp = pats('tiles_moonlightStoneMedalion', 4)[ti]
        for r in range(8):
            for c in range(8):
                v = tp[r][c]
                if v: img.putpixel((8 + x + c, 8 + y + r), v)
    img.save(os.path.join(ROOT, 'res', 'moonstone_item.png'))
    # Pedra do Sol 16x16, ancora (1,0) na celula 32x32 (posicao
    # ja usada na porta do Cragg: conteudo em +1,+0)
    img = Image.new('P', (32, 32), 0)
    img.putpalette([c for rgb in pal for c in rgb] + [0] * (768 - 48))
    for ti, (x, y) in enumerate([(0,0),(8,0),(0,8),(8,8)]):
        tp = pats('tiles_sunStoneMedallion', 4)[ti]
        for r in range(8):
            for c in range(8):
                v = tp[r][c]
                if v: img.putpixel((1 + x + c, y + r), v)
    img.save(os.path.join(ROOT, 'res', 'sunstone_item.png'))
    print('res/lora.png + res/moonstone_item.png + res/sunstone_item.png')

if __name__ == '__main__':
    main()
