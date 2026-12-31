#!/usr/bin/env python3
"""Fase 16 Janken's Castle: mapa/entidades/tileset do original.

Descriptor: grade 7x6 telas (_DATA_1AF35_ linhas), metatilesTableB,
spawn tela 8 (linha1,col0) em ($20,$88) => global (32,328), musica
do castelo $84, sem loja. Tileset loadJankensCastleTileset:
level16MainSet em $4720 + aditionalSet1 em $4F00; caixas $4020 e
saco/nuvem $44A0. Chefe Janken ($1C dado 1) tela 14 y=$98,x=$C0.
Descritor de entidade do original: tipo, Y, X, dado (igual fase 11).
Entidades conhecidas: $2F sapo, $3E escorpiao(dado0)/chama(dado1),
$57 chama parada, $2C planta, $16 armadilha. Blocos $88, changers
$12/$13, princesa $51, puzzle $15 e itens $52 ficam p/ depois."""
import os, sys, re
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from PIL import Image
from extract_levels import parse_palette
from extract_sprites import parse_files, sms_rgb, ORIG, ROOT
from sms import parse_asm, xrle
from title import sms_tile_pixels, decompress_title_tiles
from extract import PAL_SPR
from level14 import load_metatiles_b

COLS, ROWS = 7, 6
W, H = COLS * 32, ROWS * 24
# tipos port: 6 escorpiao, 7 sapo, 10 chama que anda, 24 planta,
# 26 chama parada, 32 armadilha $16
def S(screen, x, y):
    return ((screen - 1) % COLS) * 256 + x, ((screen - 1) // COLS) * 192 + y
ENTS = []
for tipo, scr, x, y in [
    (7,3,0x80,0xA0),(7,3,0x60,0xA0),(7,3,0xA0,0x50),
    (7,5,0x48,0xA0),(6,5,0x80,0xA0),(6,5,0x80,0x60),(6,5,0x90,0x20),
    (10,6,0x90,0x70),(26,6,0xD8,0x30),(7,6,0xB0,0x40),(10,6,0xB0,0x70),
    (32,9,0x7C,0x90),(6,11,0xC0,0x90),(32,12,0x7C,0x90),
    (6,13,0x60,0xA0),(7,13,0xC0,0x50),(10,13,0x90,0xA0),(10,13,0xC0,0xA0),
    (32,17,0xCC,0x50),(26,17,0x60,0xA0),(26,17,0xA0,0xA0),(26,17,0xD0,0xA0),(26,17,0xA0,0x50),
    (26,18,0x10,0xA0),
    (26,21,0x90,0xA0),(26,21,0x70,0xA0),(10,21,0x50,0x50),
    (10,24,0x60,0xA0),(32,24,0x68,0x70),
    (32,25,0x28,0x90),(26,25,0x70,0xA0),
    (24,26,0x50,0x68),(24,26,0x80,0x48),(24,26,0xA0,0x88),(24,26,0xD0,0x58),
    (24,27,0x20,0xA8),(24,27,0x50,0x58),(24,27,0x90,0x78),
    (26,30,0xC0,0x60),
    (10,31,0xC0,0x60),
    (24,33,0xC8,0x60),(24,33,0x90,0x60),(24,33,0x48,0x60),(24,33,0x18,0x60),
    (6,37,0x80,0xA0),(7,37,0x70,0x30),(7,37,0xA0,0x60),(7,37,0xB0,0x80),
    (6,38,0x98,0x70),(32,38,0xB8,0x20),(6,38,0x50,0x60),
    (6,39,0x78,0x30),(10,39,0x40,0xA0),(10,39,0xB0,0xA0),
    (7,41,0xB0,0x80),
    (10,42,0x68,0x80),(6,42,0xA0,0xA0),
    # m270 auditoria: $12 coluna movel (33), $13 barra movel (34),
    # $54 pedra (19), $52 dado5 vida (27), $52 dado7 po (35)
    (33,4,0x24,0x28),(33,4,0xB4,0x28),(34,4,0x34,0x38),
    (33,20,0x44,0x28),(33,20,0xD4,0x28),(34,20,0x54,0x38),
    (19,11,0x98,0x40),(27,21,0xD0,0x40),(35,12,0x80,0x40),
    (10,6,0xD0,0x70),  # m430 auditoria: chama tela 6 que faltava
]:
    gx, gy = S(scr, x, y)
    ENTS.append((tipo, gx, gy))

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
    dec(0x4720, open(os.path.join(ORIG, 'graphics/level16MainSet.bin'), 'rb').read())
    dec(0x4F00, open(os.path.join(ORIG, 'graphics/aditionalSet1.bin'), 'rb').read())
    out = Image.new('P', (256, 64))
    out.putpalette([c for rgb in pal for c in rgb] + [0] * (768 - 48))
    for t in range(256):
        for y in range(8):
            for x in range(8):
                v = sum(((vram[t * 32 + y * 4 + p] >> (7 - x)) & 1) << p for p in range(4))
                out.putpixel(((t % 32) * 8 + x, (t // 32) * 8 + y), v)
    out.save(os.path.join(ROOT, 'res', 'tiles_mt16.png'))
    return out

def build_janken_sheet():
    labels, mem = parse_asm(os.path.join(ORIG, 'data.asm'))
    labels_s, mem_s = parse_asm(os.path.join(ORIG, 'data', 'spriteDescriptors.asm'))
    pal_rgb = [sms_rgb(b) for b in PAL_SPR]
    raw = open(os.path.join(ORIG, 'graphics/janken.bin'), 'rb').read()
    bp, _ = decompress_title_tiles(raw)
    off = labels['battleTiles']
    raw = bytes(mem.get(off + i, 0) for i in range(2048))
    bp_battle, _ = decompress_title_tiles(raw)
    def frame_image(desc_addr):
        n = mem_s[desc_addr]
        ys = [mem_s[desc_addr + 2 + i] for i in range(n)]
        pairs = [(mem_s[desc_addr + 2 + n + 2 * i], mem_s[desc_addr + 2 + n + 2 * i + 1]) for i in range(n)]
        img = Image.new('P', (48, 48), 0)
        img.putpalette([v for c in pal_rgb for v in c] + [0] * (256 * 3 - 48))
        px = img.load()
        for i in range(n):
            x, t = pairs[i]
            if x >= 0x80: x -= 256
            tp = sms_tile_pixels(bp_battle, t - 0x80 + 1) if t >= 0x80 else sms_tile_pixels(bp, t - 0x20 + 1)
            for r in range(8):
                for c in range(8):
                    v = tp[r * 8 + c]
                    X, Y = 16 + x + c, ys[i] + r
                    if v and 0 <= X < 48 and 0 <= Y < 48:
                        px[X, Y] = v
        return img
    # danca0/1, conta0/1, joga0/1/2 + dummy + petrificado original
    # (frame 8): descritor de luta $961A com os tiles de
    # _DATA_12AFE_, copiados pela jankenPetrificationTable em
    # grupos, linha a linha (4 bytes por tile/grupo). Nao e
    # recoloracao do frame 0.
    addrs = [0x950A, 0x954B, 0x95D3, 0x958C, 0x965B, 0x96AB, 0x96FB, 0x965B]
    # + frames 9-13: petrificacao progressiva (grupos 1-5 da
    # jankenPetrificationTable ja copiados, resto ainda normal)
    sheet = Image.new('P', (672, 48), 0)
    sheet.putpalette([v for c in pal_rgb for v in c] + [0] * (256 * 3 - 48))
    for i, addr in enumerate(addrs):
        sheet.paste(frame_image(addr), (48 * i, 0))
    groups = [[0x20, 0x21, 0x22], [0x23, 0x24, 0x25],
              [0x5D, 0x5E, 0x5F, 0x60], [0x61, 0x62, 0x63, 0x64],
              [0x65, 0x66, 0x67, 0x68], [0x46, 0x69, 0x34]]
    src = labels['_DATA_12AFE_']
    pos = 0
    pet_tiles = {}
    for group in groups:
        raw = {t: bytearray(32) for t in group}
        for row in range(8):
            for t in group:
                raw[t][row * 4:row * 4 + 4] = bytes(
                    mem.get(src + pos + k, 0) for k in range(4))
                pos += 4
        pet_tiles.update(raw)
    assert pos == 672 and len(pet_tiles) == 21
    desc = 0x961A
    n = mem_s[desc]
    ys = [mem_s[desc + 2 + i] for i in range(n)]
    pairs = [(mem_s[desc + 2 + n + 2 * i],
              mem_s[desc + 3 + n + 2 * i]) for i in range(n)]
    def pet_image(replaced):
        pet = Image.new('P', (48, 48), 0)
        pet.putpalette(sheet.getpalette())
        for i, (x, t) in enumerate(pairs):
            if x >= 0x80:
                x -= 256
            if t in replaced:
                tile = pet_tiles[t]
                tp = [sum(((tile[r * 4 + p] >> (7 - c)) & 1) << p
                          for p in range(4))
                      for r in range(8) for c in range(8)]
            else:
                tp = sms_tile_pixels(bp, t - 0x20 + 1)
            for r in range(8):
                for c in range(8):
                    v = tp[r * 8 + c]
                    X, Y = 16 + x + c, ys[i] + r
                    if v and 0 <= X < 48 and 0 <= Y < 48:
                        pet.putpixel((X, Y), v)
        return pet
    sheet.paste(pet_image(set(pet_tiles)), (384, 0))
    replaced = set()
    for gi, group in enumerate(groups[:5]):
        replaced.update(group)
        sheet.paste(pet_image(replaced), (48 * (9 + gi), 0))
    sheet.save(os.path.join(ROOT, 'res', 'janken_sheet.png'))
    print('res/janken_sheet.png')

def main():
    build_janken_sheet()
    pal = [sms_rgb(b) for b in parse_palette('JankensCastlePalette')[:16]]
    print('paleta', pal)
    ts = build_tileset_png(pal)
    mt = load_metatiles_b()
    L, M = parse_files(['data/levels/layouts.asm'])
    # linhas: tabela _DATA_1AF35_ -> 6 tabelas de 7 telas
    with open(os.path.join(ORIG, 'data/levels/layouts.asm')) as f:
        txt = f.read()
    def dw_list(label):
        sec = txt.split(label + ':')[1]
        m = re.search(r'\.dw\s+([^\n]+)', sec)
        return m.group(1).split()
    screens = []
    for row_label in dw_list('_DATA_1AF35_'):
        screens += dw_list(row_label)
    assert len(screens) == 42, screens
    tiles = [[0] * W for _ in range(H)]
    attrs = [[0] * W for _ in range(H)]
    # Telas fora do castelo (mapa SMS em branco): linha0 cols0-1 e
    # linhas2-5 col0. No original o layout delas repete a 1a tela real
    # da linha (nunca aparece na tela de 256px do SMS, scroll travado
    # na tela); no Mega (320px) a copia aparecia e "quadrava" o
    # castelo. Deixa vazio (tile 0) e solido p/ nao entrar no vazio.
    void = {0, 1, 14, 21, 28, 35}
    for si, label in enumerate(screens):
        if si in void:
            gx0, gy0 = (si % COLS) * 32, (si // COLS) * 24
            for ty in range(gy0, gy0 + 24):
                for tx in range(gx0, gx0 + 32):
                    attrs[ty][tx] = 0x80
            continue
        s = L[label]
        dec = xrle([M.get(s + i, 0) for i in range(600)])
        assert len(dec) >= 192, (label, len(dec))
        gx0, gy0 = (si % COLS) * 32, (si // COLS) * 24
        for i, m in enumerate(dec[:192]):
            e = mt[m]
            for k in range(4):
                tx = gx0 + (i % 16) * 2 + (k % 2)
                ty = gy0 + (i // 16) * 2 + (k // 2)
                tiles[ty][tx] = e[2 * k]
                attrs[ty][tx] = e[2 * k + 1]
    img = Image.new('RGB', (W * 8, H * 8), pal[0])
    for ty in range(H):
        for tx in range(W):
            t, a = tiles[ty][tx], attrs[ty][tx]
            im = ts.crop(((t % 32) * 8, (t // 32) * 8, (t % 32) * 8 + 8, (t // 32) * 8 + 8)).convert('RGB')
            if a & 4: im = im.transpose(Image.FLIP_LEFT_RIGHT)
            if a & 2: im = im.transpose(Image.FLIP_TOP_BOTTOM)
            img.paste(im, (tx * 8, ty * 8))
    img.save('/tmp/janken_castle.png')
    print('tiles usados', sorted(set(t for r in tiles for t in r)))
    flat_t = [tiles[y][x] for y in range(H) for x in range(W)]
    flat_a = [attrs[y][x] for y in range(H) for x in range(W)]
    def arr(name, vals):
        lines = ['    ' + ', '.join(str(v) for v in vals[i:i + 16]) + ',' for i in range(0, len(vals), 16)]
        return 'const u8 %s[%d] = {\n%s\n};\n' % (name, len(vals), '\n'.join(lines))
    with open(os.path.join(ROOT, 'src', 'level16_data.h'), 'w') as f:
        f.write('/* Gerado por tools/level16.py do original akmw (Janken Castle). */\n')
        f.write('#ifndef LEVEL16_DATA_H\n#define LEVEL16_DATA_H\n#include <genesis.h>\n#include "level1_data.h"\n')
        f.write('#define LEVEL16_W %d\n#define LEVEL16_H %d\n' % (W, H))
        f.write('#define LEVEL16_SPAWN_X 32\n#define LEVEL16_SPAWN_Y 328\n')
        f.write('extern const u8 level16_tiles[%d];\nextern const u8 level16_attrs[%d];\n' % (len(flat_t), len(flat_a)))
        f.write('extern const EntidadeSpawn level16_entidades[%d];\n#endif\n' % len(ENTS))
    with open(os.path.join(ROOT, 'src', 'level16_data.c'), 'w') as f:
        f.write('#include "level16_data.h"\n')
        f.write(arr('level16_tiles', flat_t))
        f.write(arr('level16_attrs', flat_a))
        f.write('\nconst EntidadeSpawn level16_entidades[%d] = {\n' % len(ENTS))
        for t, x, y in ENTS:
            f.write('    {%d, %d, %d},\n' % (t, x, y))
        f.write('};\n')
    print('level16_data:', len(ENTS), 'entidades; preview /tmp/janken_castle.png')

if __name__ == '__main__':
    main()
