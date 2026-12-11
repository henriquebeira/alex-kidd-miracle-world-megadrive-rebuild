#!/usr/bin/env python3
"""Renderiza o interior da loja original (256x192 -> 320x224 MD).

Simula os loads do original (_LABEL_1D04_ em
engine/states/shop/handleInterrupt.asm):
- shopNametableEntries (data.asm) via decompressNametable (RLE 2 passes)
- bloco _DATA_15800_ (lojista) em _RAM_CB08_ (nametable $C800+)
- estoque da loja das fases 1-2 (_DATA_1BE45_ em data/shop.asm):
  3 itens [dst, src] blocos 3x3 tiles: Sukopako (col 10),
  Power Bracelet (col 14), Teleport Powder (col 18), linha 10
- tiles: shopInterior.bin -> VRAM $4520, _DATA_15840_ -> $4E00,
  tiles_magicCapsules -> $5200, tiles_alexStates -> $5420,
  _DATA_17291_ -> $5FE0 (copias cruas)
- paleta _DATA_1F42_ = paleta da fase 2 (BG + sprites)

Saidas (IMAGE do SGDK, 320x224, arte centrada em (32,16)):
  res/shop_<mascara>.png     mascara de vendidos (bit0=moto,
                             bit1=bracelete, bit2=po); 0 = os 3 itens
"""
import os
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import extract as ex
from sms import parse_asm
from title import decompress_title_tiles
from PIL import Image

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
ORIG = os.path.join(ROOT, 'akmw_orig', 'src')


def db_after(label, path=None, maxn=4000):
    if path is None:
        path = os.path.join(ORIG, 'data.asm')
    txt = open(path).read()
    sec = txt.split(label + ':')[1]
    vals = []
    for line in sec.split('\n'):
        line = line.split(';', 1)[0].strip()
        m = re.match(r'^\.db\s+(.+)$', line)
        if m:
            for t in re.split(r'[,\s]+', m.group(1)):
                if t.startswith('$'):
                    vals.append(int(t[1:], 16))
                elif t:
                    return vals
            if len(vals) >= maxn:
                break
        elif vals and line.startswith('.INCLUDE'):
            break
    return vals


def decompress_nametable(data):
    out = bytearray(0x700)
    for pas in range(2):
        de = pas
        i = 0
        while True:
            a = data[i]
            i += 1
            if a == 0:
                break
            if a & 0x80:
                for _ in range(a & 0x7F):
                    out[de] = data[i]
                    i += 1
                    de += 2
            else:
                v = data[i]
                i += 1
                for _ in range(a):
                    out[de] = v
                    de += 2
        data = data[i:]
    return out


def build_nametable(sold):
    """sold: conjunto de indices de item vendidos (0=moto,1=bracelete,
    2=po). Item vendido nao e desenhado (original limpa a area)."""
    nt = decompress_nametable(db_after('shopNametableEntries'))

    def copy_block(src_bytes, dst_addr, rows, cols_bytes):
        de = dst_addr - 0xC800
        i = 0
        for r in range(rows):
            for c in range(cols_bytes):
                if 0 <= de + r * 0x40 + c < len(nt):
                    nt[de + r * 0x40 + c] = src_bytes[i]
                i += 1

    copy_block(db_after('_DATA_15800_')[:64], 0xCB08, 8, 8)

    labels, mem = parse_asm(os.path.join(ORIG, 'data', 'shop.asm'))
    M = {}
    for addr, v in mem.items():
        if isinstance(v, tuple):
            name = v[1]
            if name.startswith('_RAM_'):
                z80 = int(name[5:9], 16)
            elif name in labels:
                z80 = 0x8000 + (labels[name] % 0x4000)
            else:
                z80 = 0x8000 + (int(name[6:-1], 16) % 0x4000)
            M[addr] = (z80 & 0xFF) if v[0] == 'lbl_lo' else (z80 >> 8)
        else:
            M[addr] = v
    off = labels['_DATA_1BE45_']
    for k in range(3):
        if k in sold:
            continue
        e = [M.get(off + k * 4 + i, 0) for i in range(4)]
        dst = e[0] | (e[1] << 8)
        src = e[2] | (e[3] << 8)
        fsrc = 6 * 0x4000 + (src & 0x3FFF)
        copy_block(bytes(M.get(fsrc + i, 0) for i in range(18)), dst, 3, 6)
    return nt


def build_vram():
    vram = bytearray(0x4000)

    def vram_decompress(addr, data):
        bp, _ = decompress_title_tiles(bytes(data))
        base = addr & 0x3FFF
        for p in range(4):
            for i, b in enumerate(bp[p]):
                vram[base + i * 4 + p] = b

    def vram_raw(addr, data):
        base = addr & 0x3FFF
        for i, b in enumerate(data):
            if base + i < len(vram):
                vram[base + i] = b

    with open(os.path.join(ORIG, 'data', 'shopInterior.bin'), 'rb') as f:
        vram_decompress(0x4520, f.read())
    vram_decompress(0x4E00, db_after('_DATA_15840_')[:228])
    vram_raw(0x5200, db_after('tiles_magicCapsules', maxn=0x1C0)[:0x1C0])
    vram_raw(0x5420, db_after('tiles_alexStates', maxn=0x1E0)[:0x1E0])
    vram_raw(0x5FE0, db_after('_DATA_17291_')[:0x20])
    return vram


def render(sold, vram, pal, pal_spr):
    nt = build_nametable(sold)
    img = Image.new('RGB', (256, 192))
    for ty in range(24):
        for tx in range(32):
            lo = nt[(ty * 32 + tx) * 2]
            hi = nt[(ty * 32 + tx) * 2 + 1]
            t = lo | ((hi & 1) << 8)
            hflip = (hi >> 1) & 1
            vflip = (hi >> 2) & 1
            usepal = pal_spr if (hi >> 3) & 1 else pal
            for r in range(8):
                for c in range(8):
                    rr = 7 - r if vflip else r
                    cc = 7 - c if hflip else c
                    bit = 7 - cc
                    v = 0
                    for p in range(4):
                        v |= ((vram[t * 32 + rr * 4 + p] >> bit) & 1) << p
                    img.putpixel((tx * 8 + c, ty * 8 + r), usepal[v])
    scr = Image.new('RGB', (320, 224), pal[0])
    scr.paste(img, (32, 16))
    colors = sorted(scr.getcolors(maxcolors=1000000), reverse=True)
    pal16 = [c for _, c in colors]
    ncolors = len(pal16)
    # 18 cores (BG + sprites do lojista): funde os pares mais proximos
    # ate caber em 16 (uma paleta PAL0 no MD).
    remap = {c: c for c in pal16}
    while len(pal16) > 16:
        best = None
        for i in range(len(pal16)):
            for j in range(i + 1, len(pal16)):
                d = sum((a - b) ** 2 for a, b in zip(pal16[i], pal16[j]))
                if best is None or d < best[0]:
                    best = (d, i, j)
        _, i, j = best
        for c in remap:
            if remap[c] == pal16[j]:
                remap[c] = pal16[i]
        pal16.pop(j)
    idx = {c: pal16.index(remap[c]) for c in remap}
    scr_p = Image.new('P', (320, 224), 0)
    scr_p.putpalette([v for c in pal16 for v in c] + [0] * (256 * 3 - 48))
    spx = scr_p.load()
    opx = scr.load()
    for y in range(224):
        for x in range(320):
            spx[x, y] = idx[opx[x, y]]
    return scr_p, ncolors


def main():
    vram = build_vram()
    pal = [ex.sms_rgb(b) for b in ex.parse_palette('MtEthernalStage2Palette')[:16]]
    pal_spr = [ex.sms_rgb(b) for b in ex.parse_palette('MtEthernalStage2Palette')[16:]]
    # 8 variantes: mascara de vendidos (bit0=moto, bit1=bracelete,
    # bit2=po) no nome do arquivo.
    variants = [('shop_%d.png' % mask,
                 {k for k in range(3) if mask & (1 << k)})
                for mask in range(8)]
    for name, sold in variants:
        img, ncolors = render(sold, vram, pal, pal_spr)
        img.save(os.path.join(ROOT, 'res', name))
        print(f'  res/{name} escrito (320x224, {ncolors} cores)')


if __name__ == '__main__':
    main()
