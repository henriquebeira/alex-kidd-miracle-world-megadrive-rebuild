#!/usr/bin/env python3
"""Fase 3 Lake Fathom: extrai mapa/entidades/tileset do original akmw.

Layout (descriptor lakeFathom): linha de cima 6 telas, linha de baixo
2 telas (189AA, 18A46) — o caminho desce no fim e volta p/ esquerda
embaixo (scrollFlagsUpdater 657B: vertical=1, largura=1). No port o
mapa vira grade 6x2 telas (192x48 tiles), com as 4 telas de baixo à
esquerda vazias (água sólida) e as 2 de baixo à direita.
"""
import os, re, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from PIL import Image, ImageDraw
from extract_levels import load_metatiles, parse_palette
from extract_sprites import parse_files, sms_rgb, ORIG, ROOT
from sms import xrle, z80_to_file
from title import decompress_title_tiles

TOP = ['_DATA_18739_', '_DATA_187A8_', '_DATA_1880C_',
       '_DATA_18858_', '_DATA_188B7_', '_DATA_18935_']
BOT = ['_DATA_189AA_', '_DATA_18A46_']  # embaixo, à direita (col 4,5)
W, H = 6 * 32, 2 * 24


def db_section(name):
    txt = open(os.path.join(ORIG, 'data.asm')).read()
    sec = txt.split(name + ':')[1]
    out = []
    for line in sec.splitlines()[1:]:
        line = line.split(';')[0].strip()
        if not line:
            if out: break
            continue
        if not line.startswith('.db'):
            break
        out += [int(t[1:], 16) for t in re.split(r'[,\s]+', line[3:].strip()) if t.startswith('$')]
    return bytes(out)


def build_tileset_png(pal):
    vram = bytearray(0x4000)
    def dec(addr, data):
        bp, _ = decompress_title_tiles(data)
        base = addr & 0x3FFF
        for p in range(4):
            for i, b in enumerate(bp[p]):
                vram[base + i * 4 + p] = b
    # Caixas (caveira/?/estrela/...): initGameplayState carrega tiles_boxes
    # em $4020 (tiles 1-36) antes do tileset da fase; sem isso os tiles
    # 5-12 (?/estrela) ficam vazios = blocos azuis sólidos no mapa.
    boxes = b''.join(open(os.path.join(ORIG, 'graphics/boxes', n), 'rb').read()
                      for n in ['skull.bin', 'question_mark.bin', 'star.bin',
                                'star_pink.bin', 'waves_pink.bin', 'fish_pink.bin',
                                'moon_pink.bin', 'skull_pink.bin', 'sun_pink.bin'])
    vram[0x20:0x20 + len(boxes)] = boxes
    dec(0x48A0, open(os.path.join(ORIG, 'graphics/mainSet3.bin'), 'rb').read())
    dec(0x4D00, db_section('tiles_aditionalSet5'))
    d4 = db_section('tiles_aditionalSet4')[:0xA0]
    vram[0xE60:0xE60 + len(d4)] = d4
    dec(0x4F00, open(os.path.join(ORIG, 'graphics/aditionalSet1.bin'), 'rb').read())
    out = Image.new('P', (256, 64))
    out.putpalette([c for rgb in pal for c in rgb] + [0] * (768 - 48))
    for t in range(256):
        for y in range(8):
            for x in range(8):
                v = sum(((vram[t * 32 + y * 4 + p] >> (7 - x)) & 1) << p for p in range(4))
                out.putpixel(((t % 32) * 8 + x, (t // 32) * 8 + y), v)
    # Tiles da cabeca/braco do polvo (151-164, 167-168): o fundo
    # (indice 0) fica TRANSPARENTE no MD. A cabeca tem prioridade
    # sobre os sprites (attr bit4), entao o gomo do tentaculo aparece
    # atras dela onde o tile e transparente e some onde e cabeca.
    # Com fundo opaco azul o gomo era cortado num quadro em volta.
    # A agua atras vem do BG_B preenchido pelo loader.
    # Tiles do vaso (165-166, 169-170) e do vaso vazio (115-119):
    # fundo remapeado p/ o indice 15 (livre na PAL1), que o loader
    # pinta com o azul da agua. NAO usar o 12: ele e o lilas do corpo
    # do vaso ($3A) e remapear p/ ele deixava o vaso azul-ciano.
    # Tiles da ondulacao da superficie (136-137): o fundo (indice 0,
    # azul-escuro do ceu no original) e transparente no MD e a agua
    # do BG_B aparecia atras, achatando a onda. Remapeia p/ o indice
    # 15, que o loader pinta de azul-escuro na PAL0 (na PAL1 o 15 ja
    # e o azul da agua do vaso).
    for t in [136, 137]:
        for y in range(8):
            for x in range(8):
                px = ((t % 32) * 8 + x, (t // 32) * 8 + y)
                if out.getpixel(px) == 0:
                    out.putpixel(px, 15)
    for t in list(range(115, 120)) + [165, 166, 169, 170]:
        for y in range(8):
            for x in range(8):
                px = ((t % 32) * 8 + x, (t // 32) * 8 + y)
                if out.getpixel(px) == 0:
                    out.putpixel(px, 15)
    out.save(os.path.join(ROOT, 'res', 'tiles_mt3.png'))
    return out


def build_map(metatiles):
    L, M = parse_files(['data/levels/layouts.asm'])
    tiles = [[120] * W for _ in range(H)]
    attrs = [[0x80] * W for _ in range(H)]
    screens = [(i, 0, TOP[i]) for i in range(6)] + [(4, 1, BOT[0]), (5, 1, BOT[1])]
    for gx, gy, label in screens:
        s = L[label]
        dec = xrle([M.get(s + i, 0) for i in range(600)])
        assert len(dec) >= 192, (label, len(dec))
        for i, mt in enumerate(dec[:192]):
            e = metatiles[mt]
            for k in range(4):
                tx = gx * 32 + (i % 16) * 2 + (k % 2)
                ty = gy * 24 + (i // 16) * 2 + (k // 2)
                tiles[ty][tx] = e[2 * k]
                attrs[ty][tx] = e[2 * k + 1]
    return tiles, attrs


# telas de entidade (ordem do caminho) -> posicao na grade (col,linha)
# 1..6 cima esq->dir; 7 descida (col5 baixo); 8..11 volta embaixo dir->esq
ENT_POS = [(0,0),(1,0),(2,0),(3,0),(4,0),(5,0),(5,1),(5,1),(4,1),(4,1),(4,1)]

def main():
    pal = [sms_rgb(b) for b in parse_palette('LakeFathomPalette')[:16]]
    ts = build_tileset_png(pal)
    mt = load_metatiles()
    tiles, attrs = build_map(mt)
    # preview
    img = Image.new('RGB', (W * 8, H * 8), pal[0])
    for ty in range(H):
        for tx in range(W):
            t, a = tiles[ty][tx], attrs[ty][tx]
            im = ts.crop(((t % 32) * 8, (t // 32) * 8, (t % 32) * 8 + 8, (t // 32) * 8 + 8)).convert('RGB')
            if a & 4: im = im.transpose(Image.FLIP_LEFT_RIGHT)
            if a & 2: im = im.transpose(Image.FLIP_TOP_BOTTOM)
            img.paste(im, (tx * 8, ty * 8))
    d = ImageDraw.Draw(img)
    for gx in range(6):
        for gy in range(2):
            d.rectangle([gx*256, gy*192, gx*256+255, gy*192+191], outline=(255,255,0))
    img.resize((W*4, H*4)).save('/tmp/lake.png')
    print('tiles usados', sorted(set(t for r in tiles for t in r)))
    print('attrs', sorted(set(a for r in attrs for a in r)))
    # entidades cruas
    from extract_levels import load_constants
    consts = load_constants(); types = {v: k for k, v in consts.items() if k.startswith('ENTITY_')}
    txt = open(os.path.join(ORIG, 'data/levels/lakeFathom/screenDescriptors.asm')).read()
    for sec in re.split(r'\n(?=lakeFathom)', txt):
        if not sec.strip(): continue
        name = sec.split(':')[0]
        vals = [int(t[1:],16) for t in re.findall(r'\$[0-9A-Fa-f]+', sec.split(':',1)[1])]
        print(name, [hex(v) for v in vals], [types.get(v,'') for v in vals if v in types])

if __name__ == '__main__':
    main()

def write_data(tiles, attrs):
    # entidades: (tipo port, x, y) — telas top col0..5 desc1..6,
    # baixo col4 desc10, col5 desc11 (stride 5 do original)
    ents = []
    def add(t, gx, gy, x, y): ents.append((t, gx*256+x, gy*192+y))
    # desc2/col1 e desc5/col4: bracos do polvo (config 1 e 2, _DATA_7106_/7128_)
    for gx, x0 in [(1, 0x74), (4, 0x66)]:
        for i in range(8):
            add(11, gx, 0, x0 - 8*i, 0x98)
    # desc3/col2: cavalos-marinhos + peixe
    add(9,2,0,0x90,0x28); add(9,2,0,0x70,0x20); add(2,2,0,0xA0,0x70)
    # desc6/col5: peixes (onigiri de cima e decoracao atras da rocha)
    add(2,5,0,0xA0,0x90); add(3,5,0,0xB0,0x30)  # desc6: pequeno y=$90, grande y=$30
    # desc7+desc8/col4 baixo (labirinto da secreta): peixes pequenos
    # ($30) e grandes/killer ($2E) nas posicoes do original. A desc10
    # e passaros ($2D) + chamas ($3E), nao peixes: usar ela punha o
    # primeiro peixe preso dentro da pedra (1168,224).
    add(2,4,1,0xB0,0x10); add(2,4,1,0x80,0x90)   # pequenos desc7
    add(3,5,1,0x80,0x48); add(3,5,1,0xB0,0x68)   # grandes desc8 (tela da rampa)
    # sem fogo embaixo d'agua (tiles de chama nem carregam na fase)
    # desc11/col5 baixo: chamas (onigiri objetivo em 224,48)
    
    flat_t = [tiles[y][x] for y in range(H) for x in range(W)]
    flat_a = [attrs[y][x] for y in range(H) for x in range(W)]
    def arr(name, vals):
        lines = ['    ' + ', '.join(str(v) for v in vals[i:i+16]) + ',' for i in range(0, len(vals), 16)]
        return 'const u8 %s[%d] = {\n%s\n};\n' % (name, len(vals), '\n'.join(lines))
    with open(os.path.join(ROOT,'src','level3_data.h'),'w') as f:
        f.write('/* Gerado por tools/level3.py do original akmw (Lake Fathom). */\n')
        f.write('#ifndef LEVEL3_DATA_H\n#define LEVEL3_DATA_H\n#include <genesis.h>\n#include "level1_data.h"\n')
        f.write('#define LEVEL3_W %d\n#define LEVEL3_H %d\n' % (W,H))
        f.write('#define LEVEL3_SPAWN_X 64\n#define LEVEL3_SPAWN_Y 32\n')
        f.write('extern const u8 level3_tiles[%d];\nextern const u8 level3_attrs[%d];\n' % (len(flat_t),len(flat_a)))
        f.write('extern const EntidadeSpawn level3_entidades[%d];\n#endif\n' % len(ents))
    with open(os.path.join(ROOT,'src','level3_data.c'),'w') as f:
        f.write('#include "level3_data.h"\n')
        f.write(arr('level3_tiles', flat_t)); f.write(arr('level3_attrs', flat_a))
        f.write('\nconst EntidadeSpawn level3_entidades[%d] = {\n' % len(ents))
        for t,x,y in ents: f.write('    {%d, %d, %d},\n' % (t,x,y))
        f.write('};\n')
    print('level3_data:', len(ents), 'entidades')

def append_enemy_frames():
    from extract_sprites import decode_tile32, render_sprite_frame
    labels, mem = parse_files(['graphics/tiles.asm','data/spriteDescriptors.asm'])
    pal_spr = parse_palette('LakeFathomPalette')[16:]
    pal_rgb = [sms_rgb(b) for b in pal_spr]
    pal_index = {c:i for i,c in enumerate(pal_rgb)}
    defs = [('_DATA_8BF8_',0x90,'_DATA_1EF09_',6,(8,8)),
            ('_DATA_8C03_',0x90,'_DATA_1EF09_',6,(8,8)),
            ('_DATA_85AB_',0xA0,'_DATA_1DFA9_',8,(8,8)),
            ('_DATA_85B9_',0xA0,'_DATA_1DFA9_',8,(8,8)),
            ('_DATA_84E3_',0xBF,'_DATA_1DB09_',1,(12,12))]
    sheet = Image.open(os.path.join(ROOT,'res','enemies.png')).convert('P')
    if sheet.height < 192:
        new = Image.new("P",(128,192)); new.putpalette(sheet.getpalette()); new.paste(sheet,(0,0)); sheet = new
    for fi,(label,base,tlabel,n,anchor) in enumerate(defs):
        off = labels[label]; cnt = mem[off]
        data = [mem.get(off+i,0) for i in range(2+cnt+2*cnt)]
        desc = [0,cnt,data[1]] + data[2:2+cnt]
        for i in range(cnt): desc += [data[2+cnt+2*i], data[2+cnt+2*i+1]-base]
        toff = labels[tlabel]
        pats = [[mem.get(toff+t*32+k,0) for k in range(32)] for t in range(n)]
        rgba,bbox = render_sprite_frame(desc,pats,pal_rgb,decoder=decode_tile32,anchor=anchor)
        cx,cy = ((16+fi)%4)*32, ((16+fi)//4)*32
        for y in range(32):
            for x in range(32):
                px = rgba.getpixel((x,y))
                sheet.putpixel((cx+x,cy+y), pal_index[px[:3]] if px[3] else 0)
        print('frame',16+fi,label,bbox)
    sheet.save(os.path.join(ROOT,'res','enemies.png'))
