#!/usr/bin/env python3
"""Pipeline de extração: disassembly lhsazevedo/akmw (akmw_orig/) -> dados
do port Mega Drive (SGDK).

Gera, a partir do original (sem copiar arquivos dele para o repo):
  res/tiles_mt1.png   tileset da fase 1 (256 tiles 8x8, paleta do nível 1)
  res/alex.png        sprites do Alex (frames 32x32, paleta de sprites)
  res/enemies.png     sprites dos inimigos da fase 1 (frames 32x32)
  src/level1_data.h   mapa da fase 1 (tiles + atributos de colisão),
                      entidades por tela, spawn e objetivo
  src/sprites_data.h  tabelas de frames (Alex e inimigos)

Formatos do original (decifrados em 10/12):
- RLE de telas (tools/level-viewer/rle.js): byte 0 = fim; bit7=1 -> copia
  os próximos (byte&0x7F) bytes literais; bit7=0 -> repete o próximo byte
  (byte&0x7F) vezes. Cada tela = 192 metatiles (16x12).
- Metatile: 8 bytes = 4 tiles de (índice, atributo). Atributo: bit7 sólido,
  bit6 quebrável, bit5 porta de shop, bit1 hflip, bit2 vflip.
- Tiles SMS: 24 bytes = 3 planos x 8 linhas (1 byte por plano/linha);
  4o plano = 0. Pixel = bit(7-col) dos 3 bytes da linha.
- Descritor de sprite: [índice de tiles, nº de peças, colisão,
  offsets Y (n), pares (offset X, índice de tile) (n)]. O índice de tiles
  aponta para a tabela _DATA_10000_ (48 entradas; cada uma: nº de tiles +
  ponteiros para padrões de 24 bytes).
- Paleta SMS: byte = --BBGGRR (2 bits por canal); 8 bits: canal * 85.
- Fase 1 (Mt. Eternal parte 1): 12 telas únicas. Arranjo: coluna vertical
  telas 0-9 (topo->base) + telas 10 e 11 à direita da tela 9 (área de água).
  Mapa: 3 telas de largura x 10 de altura = 96x240 tiles.
  Spawn do Alex: (32, 88) no mapa (tela S0) — igual ao original
  (startingPositions.asm: $20,$58). Os pés ficam em y=112, topo da
  plataforma sólida da linha 14: ele nasce em pé, não cai.
  Objetivo: onigiri (rice ball) na tela 11, (224, 48).
"""
import os
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from sms import parse_asm, resolve_labels, rw, xrle, z80_to_file
from PIL import Image

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
ORIG = os.path.join(ROOT, 'akmw_orig', 'src')


def sms_rgb(b):
    return ((b & 3) * 85, ((b >> 2) & 3) * 85, ((b >> 4) & 3) * 85)


def parse_files(files, consts=None):
    labels, mem = {}, {}
    for f in files:
        l, m = parse_asm(os.path.join(ORIG, f), consts)
        labels.update(l)
        mem.update(m)
    return labels, resolve_labels(labels, mem)


def load_constants():
    """Todas as constantes NAME = $XX de constants/*.asm."""
    consts = {}
    for fn in sorted(os.listdir(os.path.join(ORIG, 'constants'))):
        if not fn.endswith('.asm'):
            continue
        with open(os.path.join(ORIG, 'constants', fn)) as f:
            for line in f:
                m = re.match(r'(\w+)\s+=\s+\$([0-9A-Fa-f]+)', line)
                if m:
                    consts[m.group(1)] = int(m.group(2), 16)
    return consts


# ---------------------------------------------------------------- paletas
def parse_palette(name):
    """Lê uma paleta de 32 bytes (2x16 cores) de data/palettes.asm."""
    with open(os.path.join(ORIG, 'data/palettes.asm')) as f:
        txt = f.read()
    sec = txt.split(name + ':')[1].split('\n\n')[0]
    vals = []
    for m in re.finditer(r'\.db\s+([^\n]+)', sec):
        for t in re.split(r'[,\s]+', m.group(1)):
            if t.startswith('$'):
                vals.append(int(t[1:], 16))
    assert len(vals) == 32, (name, len(vals))
    return vals


PAL_BG = parse_palette('mtEthernalStage1Palette')[:16]
PAL_SPR = parse_palette('mtEthernalStage1Palette')[16:]
PAL2_BG = parse_palette('MtEthernalStage2Palette')[:16]

# ---------------------------------------------------------------- metatiles
L_MT, M_MT = parse_files(['data/metatileNametableEntries.asm',
                          'data/metatileNametablePointers.asm'])
with open(os.path.join(ORIG, 'data/metatileNametablePointers.asm')) as f:
    txt = f.read()
sec = txt.split('metatilesTableA:')[1].split('metatilesTableB:')[0]
MT_NAMES = []
for m in re.finditer(r'\.dw\s+([^\n]+)', sec):
    for t in re.split(r'[,\s]+', m.group(1)):
        if t:
            MT_NAMES.append(t)
assert len(MT_NAMES) == 256
METATILES = []
for name in MT_NAMES:
    addr = L_MT[name]
    METATILES.append([M_MT.get(addr + j, 0) for j in range(8)])

# ---------------------------------------------------------------- telas da fase 1
L_LAY, M_LAY = parse_files(['data/levels/layouts.asm'])


def rle_at(addr):
    return xrle([M_LAY.get(addr + i, 0) for i in range(600)])


def level1_screens():
    base = L_LAY['_DATA_1800E_']
    screens = [z80_to_file(rw(M_LAY, base + 2 * i), 6) for i in range(10)]
    b = L_LAY['_DATA_18006_']
    for i in range(3):
        s = z80_to_file(rw(M_LAY, b + 2 * i), 6)
        if s not in screens:
            screens.append(s)
    assert len(screens) == 12, len(screens)
    return screens


# arranjo: tela -> (grid_x, grid_y); coluna 0 = telas 0-9, base estende p/ direita
SCREEN_POS = [(0, i) for i in range(10)] + [(1, 9), (2, 9)]
LEVEL_W_TILES = 3 * 32
LEVEL_H_TILES = 10 * 24


def build_level():
    screens = level1_screens()
    tiles = [[0] * LEVEL_W_TILES for _ in range(LEVEL_H_TILES)]
    attrs = [[0] * LEVEL_W_TILES for _ in range(LEVEL_H_TILES)]
    for si, s in enumerate(screens):
        dec = rle_at(s)
        assert len(dec) == 192, (si, len(dec))
        gx, gy = SCREEN_POS[si]
        for i, mt in enumerate(dec):
            mx, my = i % 16, i // 16
            e = METATILES[mt]
            for k in range(4):
                tx = gx * 32 + mx * 2 + (k % 2)
                ty = gy * 24 + my * 2 + (k // 2)
                tiles[ty][tx] = e[2 * k]
                attrs[ty][tx] = e[2 * k + 1]
    return tiles, attrs


# ---------------------------------------------------------------- fase 2
# Mt. Eternal parte 2: 18 telas em fila horizontal (descriptor:
# xScreenCount $11, scrollFlags $08 = só direita, metatilesTableA).
# Layouts: tabela _DATA_185C2_ (18 ponteiros, banco 6). Spawn (32,136)
# (startingPositions $20,$88). Loja na tela 1 (porta em x~96). Objetivo:
# Gooseka (entidade especial $84/$1D) na tela 18.
LEVEL2_W_TILES = 18 * 32
LEVEL2_H_TILES = 24


def build_level2():
    base = L_LAY['_DATA_185C2_']
    screens = [z80_to_file(rw(M_LAY, base + 2 * i), 6) for i in range(18)]
    tiles = [[0] * LEVEL2_W_TILES for _ in range(LEVEL2_H_TILES)]
    attrs = [[0] * LEVEL2_W_TILES for _ in range(LEVEL2_H_TILES)]
    for si, s in enumerate(screens):
        dec = rle_at(s)
        assert len(dec) == 192, (si, len(dec))
        for i, mt in enumerate(dec):
            mx, my = i % 16, i // 16
            e = METATILES[mt]
            for k in range(4):
                tx = si * 32 + mx * 2 + (k % 2)
                ty = my * 2 + (k // 2)
                tiles[ty][tx] = e[2 * k]
                attrs[ty][tx] = e[2 * k + 1]
    return tiles, attrs


def build_tileset2_png():
    """Tileset da fase 2 simulando os loads de VRAM do original
    (loadLevelTiles + loadMtEthernalStage2Tileset): saco/nuvem em
    $44A0 (tile 37), mainSet2 em $4720 (tile 57), aditionalSet2 em
    $4EC0 (tile 118), aditionalTileset3 em $47A0 (tile 61). Os .bin
    são RLE de 4 bitplanes (decompressTilesToVram)."""
    from title import decompress_title_tiles

    def load_bin(name):
        with open(os.path.join(ORIG, 'graphics', name), 'rb') as f:
            return f.read()

    vram = bytearray(0x4000)

    def vram_decompress(addr, data):
        bitplanes, _ = decompress_title_tiles(data)
        base = addr & 0x3FFF
        for p in range(4):
            for i, b in enumerate(bitplanes[p]):
                vram[base + i * 4 + p] = b

    vram_decompress(0x44A0, load_bin('bag_of_gold_coins_and_cloud.bin'))
    vram_decompress(0x4720, load_bin('mainSet2.bin'))
    vram_decompress(0x4EC0, load_bin('aditionalSet2.bin'))
    vram_decompress(0x47A0, load_bin('aditionalTileset3.bin'))

    pal_rgb = [sms_rgb(b) for b in PAL2_BG]
    out = Image.new('P', (256, 64))
    out.putpalette([c for rgb in pal_rgb for c in rgb] + [0] * (256 * 3 - 48))
    for t in range(256):
        sx, sy = (t % 32) * 8, (t // 32) * 8
        for r in range(8):
            for c in range(8):
                bit = 7 - c
                v = 0
                for p in range(4):
                    v |= ((vram[t * 32 + r * 4 + p] >> bit) & 1) << p
                out.putpixel((sx + c, sy + r), v)
    out.save(os.path.join(ROOT, 'res', 'tiles_mt2.png'))
    print('  res/tiles_mt2.png: 256 tiles, paleta nível 2')


# ---------------------------------------------------------------- tileset PNG
def build_tileset_png():
    src = Image.open(os.path.join(ROOT, 'akmw_orig', 'tools',
                                  'level-viewer', 'tiles.png')).convert('RGBA')
    # linhas 0-7 = tiles 0-255; paleta do nível 1
    pal_rgb = [sms_rgb(b) for b in PAL_BG]
    pal_index = {c: i for i, c in enumerate(pal_rgb)}
    out = Image.new('P', (256, 64))
    out.putpalette([c for rgb in pal_rgb for c in rgb] + [0] * (256 * 3 - 48))
    unmapped = {}
    for ty in range(8):
        for tx in range(32):
            for y in range(8):
                for x in range(8):
                    px = src.getpixel((tx * 8 + x, ty * 8 + y))
                    rgb = px[:3]
                    if rgb not in pal_index:
                        # cor fora da paleta: usa a mais próxima
                        best = min(range(16), key=lambda i: sum((a - b) ** 2 for a, b in zip(rgb, pal_rgb[i])))
                        unmapped[rgb] = pal_index[pal_rgb[best]]
                        idx = best
                    else:
                        idx = pal_index[rgb]
                    out.putpixel((tx * 8 + x, ty * 8 + y), idx)
    if unmapped:
        print('  [aviso] cores fora da paleta mapeadas p/ mais próxima:', unmapped)
    out.save(os.path.join(ROOT, 'res', 'tiles_mt1.png'))
    print('  res/tiles_mt1.png: 256 tiles, paleta nível 1')


# ---------------------------------------------------------------- sprites
def decode_tile(data24):
    px = [[0] * 8 for _ in range(8)]
    for r in range(8):
        for c in range(8):
            bit = 7 - c
            v = ((data24[r * 3] >> bit) & 1) | (((data24[r * 3 + 1] >> bit) & 1) << 1) | \
                (((data24[r * 3 + 2] >> bit) & 1) << 2)
            px[r][c] = v
    return px


def frame_tiles(idx, mem, bank=4):
    w = rw(mem, 0x10000 + 2 * idx)
    off = z80_to_file(w, bank)
    count = mem[off]
    tiles = []
    for j in range(count):
        tw = rw(mem, off + 1 + 2 * j)
        toff = z80_to_file(tw, bank)
        tiles.append([mem.get(toff + k, 0) for k in range(24)])
    return tiles


def decode_tile32(data32):
    """Tile SMS de 32 bytes: 4 planos, 4 bytes por linha."""
    px = [[0] * 8 for _ in range(8)]
    for r in range(8):
        for c in range(8):
            bit = 7 - c
            v = 0
            for p in range(4):
                v |= ((data32[r * 4 + p] >> bit) & 1) << p
            px[r][c] = v
    return px


def render_sprite_frame(desc, tile_patterns, pal_rgb, cell=32, anchor=(8, 4), decoder=None):
    """desc: [tilesIdx, n, collision, Y*n, (X, tile)*n]; tile_patterns: lista
    de padrões de 24 bytes. Retorna (imagem RGBA cell×cell, bbox)."""
    if decoder is None:
        decoder = decode_tile
    n = desc[1]
    ys = desc[3:3 + n]
    pairs = desc[3 + n:3 + n + 2 * n]
    img = Image.new('RGBA', (cell, cell), (0, 0, 0, 0))
    minx = miny = 99
    maxx = maxy = -1
    for i in range(n):
        y = ys[i]
        x = pairs[2 * i]
        if x >= 0x80:
            x -= 256
        t = pairs[2 * i + 1]
        tp = decoder(tile_patterns[t])
        for r in range(8):
            for c in range(8):
                v = tp[r][c]
                if v == 0:
                    continue
                px, py = anchor[0] + x + c, anchor[1] + y + r
                if 0 <= px < cell and 0 <= py < cell:
                    img.putpixel((px, py), pal_rgb[v] + (255,))
                    minx = min(minx, px)
                    miny = min(miny, py)
                    maxx = max(maxx, px)
                    maxy = max(maxy, py)
    return img, (minx, miny, maxx, maxy)


def desc_at(labels, mem, label):
    off = labels[label]
    data = [mem[off + i] for i in range(48)]
    n = data[1]
    return data[:3 + n + 2 * n]


def build_alex_png():
    labels, mem = parse_files(['graphics/alexKidd.asm',
                               'data/alexFrameDescriptors.asm',
                               'data/spriteDescriptors.asm'])
    pal_rgb = [sms_rgb(b) for b in PAL_SPR]
    frames = [
        ('idle_r', 'alexIdleRightSpriteDescriptor'),
        ('walk_r0', '_DATA_8D6B_'), ('walk_r1', '_DATA_8D7D_'), ('walk_r2', '_DATA_8D92_'),
        ('walk_l0', '_DATA_8D2F_'), ('walk_l1', '_DATA_8D41_'), ('walk_l2', '_DATA_8D56_'),
        ('air_r', 'alexAirRightSpriteDescriptor'), ('air_l', 'alexAirLeftSpriteDescriptor'),
        ('punch_r', 'alexPunchingRightSpriteDescriptor'),
        ('punch_l', 'alexPunchingLeftSpriteDescriptor'),
        ('crouch_r', 'alexCrouchingRightSpriteDescriptor'),
        ('crouch_l', 'alexCrouchingLeftSpriteDescriptor'),
        # Nado (alexSwimmingRight/LeftAnimationDescriptor: 2 frames cada).
        ('swim_r0', '_DATA_8E25_'), ('swim_r1', '_DATA_8E37_'),
        ('swim_l0', '_DATA_8E01_'), ('swim_l1', '_DATA_8E13_'),
        # Morte (alexDeadAnimationDescriptor: 3 frames do fantasma).
        ('dead0', '_DATA_90E3_'), ('dead1', '_DATA_90F8_'),
        ('dead2', '_DATA_910D_'),
        # Moto (alexRidingMotorcycleAnimationDescriptor: 2 frames +
        # frame no ar _DATA_8F60_).
        ('moto0', 'alexRidingMotorcycleFrame1SpriteDescriptor'),
        ('moto1', '_DATA_8F45_'),
        ('moto_air', '_DATA_8F60_'),
    ]
    # grade 4 colunas x 6 linhas de células 32x32 (23 frames)
    sheet = Image.new('P', (128, 192))
    sheet.putpalette([c for rgb in pal_rgb for c in rgb] + [0] * (256 * 3 - 48))
    info = {}
    for fi, (name, label) in enumerate(frames):
        d = desc_at(labels, mem, label)
        patterns = frame_tiles(d[0] - 0x80, mem)
        rgba, bbox = render_sprite_frame(d, patterns, pal_rgb)
        # converte RGBA -> indexado pela paleta de sprites
        pal_index = {c: i for i, c in enumerate(pal_rgb)}
        cx, cy = (fi % 4) * 32, (fi // 4) * 32
        for y in range(32):
            for x in range(32):
                px = rgba.getpixel((x, y))
                if px[3] == 0:
                    continue
                sheet.putpixel((cx + x, cy + y), pal_index[px[:3]])
        info[name] = {'frame': fi, 'collision': d[2], 'bbox': bbox,
                      'anchor': (8, 4)}
        print(f'  alex {name}: frame {fi}, colisão {d[2]}, bbox {bbox}')
    sheet.save(os.path.join(ROOT, 'res', 'alex.png'))
    print('  res/alex.png: %d frames' % len(frames))
    return info


def build_enemies_png():
    """Inimigos da fase 1: tiles de 32 bytes (4 planos) em graphics/tiles.asm.
    Descritores sem byte de indice: [n, colisao, Y*n, (X, tile)*n].
    Base de tile (VRAM $6000): passaro $7D, peixe $55, peixe assassino $64,
    merman $AE. Frames 8-11 (bolhas do merman e sacos de dinheiro) também
    são gerados aqui — antes eram colados à mão no PNG e se perdiam a
    cada regeneração (foi o que aconteceu em 11/12 ao corrigir as cores).
    Bolhas: tiles $AC/$AD (_DATA_1CDC9_, loadMermanBubblesTiles), 1 tile
    por frame, ancora (12,12) — 8x8 centralizado na célula 32x32.
    Sacos: tiles_moneyBags (8 tiles, base $36), ancora (8,8) — 16x16."""
    labels, mem = parse_files(['graphics/tiles.asm',
                               'entities/monsterBirdLeft/sprites.asm',
                               'entities/monsterBirdRight/sprites.asm',
                               'entities/smallFishLeft/sprites.asm',
                               'entities/moneyBag/sprites.asm',
                               'data/spriteDescriptors.asm'])
    pal_rgb = [sms_rgb(b) for b in PAL_SPR]

    def patterns_at(label, ntiles):
        off = labels[label]
        return [[mem.get(off + t * 32 + k, 0) for k in range(32)] for t in range(ntiles)]

    def sprite_frame(label, base_tile):
        off = labels[label]
        n = mem[off]
        total = 2 + n + 2 * n
        data = [mem[off + i] for i in range(total)]
        ys = data[2:2 + n]
        pairs = data[2 + n:2 + n + 2 * n]
        desc = [0, n, data[1]] + ys
        for i in range(n):
            desc += [pairs[2 * i], pairs[2 * i + 1] - base_tile]
        return desc

    # (nome, descritor, base, tiles_label, ntiles, ancora)
    defs = [
        ('bird_l0', 'monsterbirdLeftSprite0Descriptor', 0x7D, '_DATA_1CA09_', 16, (8, 4)),
        ('bird_l1', 'monsterbirdLeftSprite1Descriptor', 0x7D, '_DATA_1CA09_', 16, (8, 4)),
        ('fish_l0', 'smallFishLeftSprite0Descriptor', 0x55, '_DATA_1EE09_', 8, (8, 8)),
        ('fish_l1', 'smallFishLeftSprite1Descriptor', 0x55, '_DATA_1EE09_', 8, (8, 8)),
        ('killer_l0', '_DATA_83B0_', 0x65, '_DATA_1D5E9_', 12, (6, 4)),
        ('killer_l1', '_DATA_83C4_', 0x65, '_DATA_1D5E9_', 12, (6, 4)),
        ('merman_l0', '_DATA_8216_', 0xAE, '_DATA_1CB89_', 18, (4, 0)),
        ('merman_l1', '_DATA_8239_', 0xAE, '_DATA_1CB89_', 18, (4, 0)),
    ]
    sheet = Image.new('P', (128, 128))
    sheet.putpalette([c for rgb in pal_rgb for c in rgb] + [0] * (256 * 3 - 48))
    pal_index = {c: i for i, c in enumerate(pal_rgb)}
    info = {}
    tiles_cache = {}
    for fi, (name, label, base_tile, tlabel, ntiles, anchor) in enumerate(defs):
        if tlabel not in tiles_cache:
            tiles_cache[tlabel] = patterns_at(tlabel, ntiles)
        d = sprite_frame(label, base_tile)
        rgba, bbox = render_sprite_frame(d, tiles_cache[tlabel], pal_rgb,
                                         decoder=decode_tile32, anchor=anchor)
        cx, cy = (fi % 4) * 32, (fi // 4) * 32
        for y in range(32):
            for x in range(32):
                px = rgba.getpixel((x, y))
                if px[3] == 0:
                    continue
                sheet.putpixel((cx + x, cy + y), pal_index[px[:3]])
        info[name] = {'frame': fi, 'collision': d[2], 'bbox': bbox,
                      'anchor': anchor}
        print(f'  inimigo {name}: frame {fi}, colisao {d[2]}, bbox {bbox}')
    # Bolhas e sacos (frames 8-11, ver docstring): usam os mesmos
    # helpers; o descritor da bolha tem 1 tile e o do saco, 3-4 tiles.
    extra = [
        ('bubble_0', '_DATA_8261_', 0xAC, '_DATA_1CDC9_', 2, (12, 12)),
        ('bubble_1', '_DATA_8266_', 0xAC, '_DATA_1CDC9_', 2, (12, 12)),
        ('moneybag_big', 'bigMoneyBagSpriteDescriptor', 0x36,
         'tiles_moneyBags', 8, (8, 8)),
        ('moneybag_small', 'smallMoneyBagSpriteDescriptor', 0x36,
         'tiles_moneyBags', 8, (8, 8)),
        # Fase 2: escorpião (animação _DATA_826B_, tiles _DATA_1CE09_
        # base VRAM $A8) e sapo (parado _DATA_854C_, pulando _DATA_855A_,
        # tiles _DATA_1DD49_ base $80).
        ('scorpion_l0', '_DATA_8270_', 0xA8, '_DATA_1CE09_', 6, (4, 8)),
        ('scorpion_l1', '_DATA_827B_', 0xA8, '_DATA_1CE09_', 6, (4, 8)),
        ('frog_still', '_DATA_854C_', 0x80, '_DATA_1DD49_', 8, (8, 8)),
        ('frog_jump', '_DATA_855A_', 0x80, '_DATA_1DD49_', 8, (8, 8)),
    ]
    for fi, (name, label, base_tile, tlabel, ntiles, anchor) in \
            enumerate(extra, start=len(defs)):
        if tlabel not in tiles_cache:
            tiles_cache[tlabel] = patterns_at(tlabel, ntiles)
        d = sprite_frame(label, base_tile)
        rgba, bbox = render_sprite_frame(d, tiles_cache[tlabel], pal_rgb,
                                         decoder=decode_tile32, anchor=anchor)
        cx, cy = (fi % 4) * 32, (fi // 4) * 32
        for y in range(32):
            for x in range(32):
                px = rgba.getpixel((x, y))
                if px[3] == 0:
                    continue
                sheet.putpixel((cx + x, cy + y), pal_index[px[:3]])
        info[name] = {'frame': fi, 'collision': d[2], 'bbox': bbox,
                      'anchor': anchor}
        print(f'  extra {name}: frame {fi}, colisao {d[2]}, bbox {bbox}')
    sheet.save(os.path.join(ROOT, 'res', 'enemies.png'))
    print('  res/enemies.png: %d frames' % len(info))
    return info

# ---------------------------------------------------------------- entidades
def build_entities(stage='mtEthernalStage1', screen_pos=None, n_screens=12):
    """Lê os descritores de entidades de uma fase e retorna a lista por
    tela: (tipo, x, y) em pixels do mapa. Tipos vindos de constants.asm.
    Descritor: [contagem][tipo, Y, X, $00]*; $84 = entidade especial
    (sempre presente) antes da contagem."""
    if screen_pos is None:
        screen_pos = SCREEN_POS
    # tipos
    consts = load_constants()
    types = {v: k for k, v in consts.items() if k.startswith('ENTITY_')}
    L, M = parse_files(['data/levels/%s/screenDescriptors.asm' % stage], consts)
    if not L:
        # Arquivo sem comentarios "; Data from ..." (fase 2): enderecos
        # sequenciais a partir de 0.
        L, M = {}, {}
        addr = 0
        with open(os.path.join(ORIG, 'data/levels/%s/screenDescriptors.asm'
                               % stage)) as f:
            for line in f:
                line = line.split(';', 1)[0].strip()
                m = re.match(r'^([A-Za-z_][\w]*):$', line)
                if m:
                    L[m.group(1)] = addr
                    continue
                m = re.match(r'^\.db\s+(.+)$', line)
                if m:
                    for t in re.split(r'[,\s]+', m.group(1)):
                        if not t:
                            continue
                        M[addr] = (int(t[1:], 16) if t.startswith('$')
                                   else consts[t])
                        addr += 1
    with open(os.path.join(ORIG, 'data/levels/%s/screenDescriptorsPointers.asm' % stage)) as f:
        txt = f.read()
    ptrs = []
    for m in re.finditer(r'\.dw\s+([^\n]+)', txt):
        for t in re.split(r'[,\s]+', m.group(1)):
            if t:
                ptrs.append(t)
    assert len(ptrs) == n_screens, (stage, len(ptrs))
    out = []
    for si, label in enumerate(ptrs):
        off = L[label]
        p = off
        ents = []
        # marcador especial $84: entidade "sempre presente" antes da contagem
        if M[p] == 0x84:
            t = M[p + 1]
            y = M[p + 2]
            x = M[p + 3]
            ents.append((types.get(t, '0x%02X' % t), x, y))
            p += 5
        n = M[p]
        p += 1
        for _ in range(n):
            t = M[p]
            y = M[p + 1]
            x = M[p + 2]
            p += 4  # tipo, Y, X, $00
            ents.append((types.get(t, '0x%02X' % t), x, y))
        gx, gy = screen_pos[si]
        for (t, x, y) in ents:
            out.append({'screen': si, 'type': t,
                        'x': gx * 256 + x, 'y': gy * 192 + y})
    return out


# ---------------------------------------------------------------- saída C
def c_array(name, values, per_line=16):
    lines = []
    for i in range(0, len(values), per_line):
        lines.append('    ' + ', '.join(str(v) for v in values[i:i + per_line]) + ',')
    return 'const u8 %s[%d] = {\n%s\n};\n' % (name, len(values), '\n'.join(lines))


def md_color(sms_byte):
    """SMS --BBGGRR (2 bits/canal) -> MD RGB555 no formato do VDP
    (B<<9)|(G<<5)|(R<<1) (canal 0->0, senão 2v+1). O formato antigo
    ((B<<10)|(G<<5)|R) estava errado e deixava R e B embaralhados e
    mais escuros (ex.: branco virava ciano claro, camisa do Alex
    vermelho escuro)."""
    r = sms_byte & 3
    g = (sms_byte >> 2) & 3
    b = (sms_byte >> 4) & 3
    conv = lambda v: 0 if v == 0 else 2 * v + 1
    return (conv(b) << 9) | (conv(g) << 5) | (conv(r) << 1)


def main():
    os.makedirs(os.path.join(ROOT, 'res'), exist_ok=True)
    os.makedirs(os.path.join(ROOT, 'src'), exist_ok=True)
    print('== tileset ==')
    build_tileset_png()
    print('== alex ==')
    alex_info = build_alex_png()
    print('== inimigos ==')
    enemy_info = build_enemies_png()
    print('== nível 1 ==')
    tiles, attrs = build_level()
    flat_tiles = [tiles[y][x] for y in range(LEVEL_H_TILES) for x in range(LEVEL_W_TILES)]
    flat_attrs = [attrs[y][x] for y in range(LEVEL_H_TILES) for x in range(LEVEL_W_TILES)]
    solids = sum(1 for a in flat_attrs if a & 0x80)
    print(f'  mapa {LEVEL_W_TILES}x{LEVEL_H_TILES} tiles, {solids} sólidos')
    ents = build_entities()
    print(f'  entidades: {len(ents)}')
    for e in ents:
        print('   ', e)
    with open(os.path.join(ROOT, 'src', 'level1_data.h'), 'w') as f:
        f.write('/* Gerado por tools/extract.py a partir de lhsazevedo/akmw.\n'
                ' * Fase 1: Mt. Eternal parte 1. Mapa 96x240 tiles (3x10 telas).\n'
                ' * Arranjo: coluna 0 = telas S0-S9 (topo->base, poço vertical);\n'
                ' * telas S10, S11 à direita de S9 (área de água, linha 9).\n'
                ' * Spawn: tela S0 (32,88) — igual ao original\n'
                ' * (startingPositions.asm $20,$58); nasce em pé na\n'
                ' * plataforma (topo y=112, linha 14).\n'
                ' * Objetivo: onigiri em S11 (224,48) -> mapa (736,1776).\n'
                ' * Atributo por tile: bit7 sólido, bit6 quebrável, bit5 porta.\n'
                ' * Os arrays ficam em level1_data.c (extern aqui).\n'
                ' */\n')
        f.write('#ifndef LEVEL1_DATA_H\n#define LEVEL1_DATA_H\n\n')
        f.write('#include <genesis.h>\n\n')
        f.write('#define LEVEL1_W %d\n#define LEVEL1_H %d\n' % (LEVEL_W_TILES, LEVEL_H_TILES))
        f.write('#define LEVEL1_SPAWN_X %d\n#define LEVEL1_SPAWN_Y %d\n' % (32, 88))
        f.write('extern const u8 level1_tiles[%d];\n' % (LEVEL_W_TILES * LEVEL_H_TILES))
        f.write('extern const u8 level1_attrs[%d];\n' % (LEVEL_W_TILES * LEVEL_H_TILES))
        f.write('\ntypedef struct { u8 tipo; s16 x, y; } EntidadeSpawn;\n')
        f.write('/* tipos: 0=pássaro esq, 1=pássaro dir, 2=peixe pequeno,\n'
                ' * 3=peixe assassino, 4=merman, 5=onigiri (objetivo) */\n')
        type_map = {'ENTITY_MONSTERBIRD_LEFT': 0, 'ENTITY_MONSTERBIRD_RIGHT': 1,
                    'ENTITY_SMALL_FISH_LEFT': 2, 'ENTITY_KILLER_FISH_LEFT': 3,
                    'ENTITY_MERMAN': 4, 'ENTITY_RICE_BALL': 5}
        rows = []
        for e in ents:
            rows.append('    {%d, %d, %d},  /* tela %d: %s */' % (
                type_map.get(e['type'], 0), e['x'], e['y'], e['screen'], e['type']))
        f.write('extern const EntidadeSpawn level1_entidades[%d];\n' % len(rows))
        f.write('\n#endif\n')
    with open(os.path.join(ROOT, 'src', 'level1_data.c'), 'w') as f:
        f.write('/* Gerado por tools/extract.py. Dados da fase 1 (ver level1_data.h). */\n')
        f.write('#include "level1_data.h"\n\n')
        f.write(c_array('level1_tiles', flat_tiles))
        f.write(c_array('level1_attrs', flat_attrs))
        f.write('\nconst EntidadeSpawn level1_entidades[%d] = {\n%s\n};\n' % (
            len(rows), '\n'.join(rows)))
    print('  src/level1_data.h e src/level1_data.c escritos')
    print('== nível 2 ==')
    build_tileset2_png()
    tiles2, attrs2 = build_level2()
    flat2_tiles = [tiles2[y][x] for y in range(LEVEL2_H_TILES)
                   for x in range(LEVEL2_W_TILES)]
    flat2_attrs = [attrs2[y][x] for y in range(LEVEL2_H_TILES)
                   for x in range(LEVEL2_W_TILES)]
    ents2 = build_entities('mtEthernalStage2',
                           [(i, 0) for i in range(18)], 18)
    print(f'  mapa {LEVEL2_W_TILES}x{LEVEL2_H_TILES} tiles, '
          f'entidades: {len(ents2)}')
    for e in ents2:
        print('   ', e)
    type_map2 = {'ENTITY_FLAME_OR_SCORPION_LEFT': 6,
                 'ENTITY_MONSTER_FROG': 7, 'ENTITY_GOOSEKA': 8}
    rows2 = []
    for e in ents2:
        rows2.append('    {%d, %d, %d},  /* tela %d: %s */' % (
            type_map2.get(e['type'], 0), e['x'], e['y'],
            e['screen'], e['type']))
    with open(os.path.join(ROOT, 'src', 'level2_data.h'), 'w') as f:
        f.write('/* Gerado por tools/extract.py a partir de lhsazevedo/akmw.\n'
                ' * Fase 2: Mt. Eternal parte 2. Mapa 576x24 tiles\n'
                ' * (18 telas em fila horizontal, scroll so p/ direita).\n'
                ' * Spawn: (32,136) (startingPositions.asm $20,$88).\n'
                ' * Loja: tenda na tela 1, porta em x~96 (shopDoorsConfigs\n'
                ' * offset $60). Objetivo: Gooseka na tela 18 (4528,128).\n'
                ' * Atributo por tile: bit7 solido, bit6 quebravel, bit5 porta.\n'
                ' * Os arrays ficam em level2_data.c (extern aqui).\n'
                ' */\n')
        f.write('#ifndef LEVEL2_DATA_H\n#define LEVEL2_DATA_H\n\n')
        f.write('#include <genesis.h>\n')
        f.write('#include "level1_data.h" /* EntidadeSpawn */\n\n')
        f.write('#define LEVEL2_W %d\n#define LEVEL2_H %d\n'
                % (LEVEL2_W_TILES, LEVEL2_H_TILES))
        f.write('#define LEVEL2_SPAWN_X %d\n#define LEVEL2_SPAWN_Y %d\n'
                % (32, 136))
        f.write('extern const u8 level2_tiles[%d];\n' % len(flat2_tiles))
        f.write('extern const u8 level2_attrs[%d];\n' % len(flat2_attrs))
        f.write('/* tipos: 6=escorpiao, 7=sapo, 8=Gooseka (objetivo) */\n')
        f.write('extern const EntidadeSpawn level2_entidades[%d];\n'
                % len(rows2))
        f.write('\n#endif\n')
    with open(os.path.join(ROOT, 'src', 'level2_data.c'), 'w') as f:
        f.write('/* Gerado por tools/extract.py. Dados da fase 2 '
                '(ver level2_data.h). */\n')
        f.write('#include "level2_data.h"\n\n')
        f.write(c_array('level2_tiles', flat2_tiles))
        f.write(c_array('level2_attrs', flat2_attrs))
        f.write('\nconst EntidadeSpawn level2_entidades[%d] = {\n%s\n};\n'
                % (len(rows2), '\n'.join(rows2)))
    print('  src/level2_data.h e src/level2_data.c escritos')
    with open(os.path.join(ROOT, 'src', 'palettes.h'), 'w') as f:
        f.write('/* Gerado por tools/extract.py. Paletas SMS -> MD (RGB555).\n'
                ' * PAL0 = tiles do nível 1; PAL1/PAL2 = sprites (mesmas cores\n'
                ' * no SMS: Alex, inimigos e itens compartilham a paleta).\n'
                ' * Os arrays ficam em palettes.c (extern aqui).\n */\n')
        f.write('#ifndef PALETTES_H\n#define PALETTES_H\n\n')
        f.write('#include <genesis.h>\n\n')
        f.write('extern const u16 pal_level1_bg[16];\n')
        f.write('extern const u16 pal_level1_spr[16];\n')
        f.write('extern const u16 pal_level2_bg[16];\n')
        f.write('\n#endif\n')
    with open(os.path.join(ROOT, 'src', 'palettes.c'), 'w') as f:
        f.write('/* Gerado por tools/extract.py. Paletas (ver palettes.h). */\n')
        f.write('#include "palettes.h"\n\n')
        for name, pal in [('pal_level1_bg', PAL_BG), ('pal_level1_spr', PAL_SPR),
                          ('pal_level2_bg', PAL2_BG)]:
            f.write('const u16 %s[16] = { %s };\n' % (
                name, ', '.join('0x%04X' % md_color(b) for b in pal)))
    print('  src/palettes.h e src/palettes.c escritos')
    with open(os.path.join(ROOT, 'src', 'sprites_data.h'), 'w') as f:
        f.write('/* Gerado por tools/extract.py. Frames 32x32, âncora (8,4).\n'
                ' * Ordem dos frames no PNG = índice do frame no sprite SGDK.\n'
                ' * Os defines ITEM_* (res/items.png) são escritos por\n'
                ' * tools/items.py — rode-o depois do extract.py.\n */\n')
        f.write('#ifndef SPRITES_DATA_H\n#define SPRITES_DATA_H\n\n')
        f.write('/* Alex (res/alex.png) */\n')
        for name, d in alex_info.items():
            f.write('#define ALEX_%s %d  /* colisão %d */\n' % (
                name.upper(), d['frame'], d['collision']))
        f.write('\n/* Inimigos (res/enemies.png) */\n')
        for name, d in enemy_info.items():
            f.write('#define ENEMY_%s %d  /* colisão %d */\n' % (
                name.upper(), d['frame'], d['collision']))
        f.write('\n#endif\n')
    print('  src/sprites_data.h escrito')


if __name__ == '__main__':
    main()
