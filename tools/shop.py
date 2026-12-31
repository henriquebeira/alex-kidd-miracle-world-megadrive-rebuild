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
  tiles_magicCapsules -> $5200 (inclui _DATA_16F51_.._DATA_17031_ até $5420),
  tiles_alexStates -> $5420 (inclui _DATA_170F1_ até $5500),
  _DATA_17291_ -> $5FE0 (copias cruas, respeitando .dsb via parse_asm)
- paleta PROPRIA da loja (_DATA_1F42_, 32 bytes em
  engine/states/shop/handleInterrupt.asm, copiada p/ CRAM $C000
  ao entrar) -- NAO e a paleta da fase; usar a da fase (m337)
  deixou piso verde e quadrado escuro atras dos itens na
  Blakwoods. Com a paleta certa sao <=15 cores: sem fusao.

Saidas (IMAGE do SGDK, 320x224, arte centrada em (32,16)):
  res/shop_<mascara>.png     mascara de vendidos (bit0=moto,
                             bit1=bracelete, bit2=po); 0 = os 3 itens
"""
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import extract as ex
from sms import parse_asm
from title import decompress_title_tiles
from PIL import Image

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
ORIG = os.path.join(ROOT, 'akmw_orig', 'src')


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


def build_nametable(sold, labels_d, mem_d, base='_DATA_1BE45_'):
    """sold: conjunto de indices de item vendidos (0=moto,1=bracelete,
    2=po). Item vendido nao e desenhado (original limpa a area)."""
    off_nt = labels_d['shopNametableEntries']
    nt_raw = bytes(mem_d.get(off_nt + i, 0) for i in range(900))
    nt = decompress_nametable(nt_raw)

    def copy_block(src_bytes, dst_addr, rows, cols_bytes):
        de = dst_addr - 0xC800
        i = 0
        for r in range(rows):
            for c in range(cols_bytes):
                if 0 <= de + r * 0x40 + c < len(nt):
                    nt[de + r * 0x40 + c] = src_bytes[i]
                i += 1

    off_shopkeeper = labels_d['_DATA_15800_']
    copy_block(bytes(mem_d.get(off_shopkeeper + i, 0) for i in range(64)), 0xCB08, 8, 8)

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
    off = labels[base]
    for k in range(3):
        if k in sold:
            continue
        e = [M.get(off + k * 4 + i, 0) for i in range(4)]
        dst = e[0] | (e[1] << 8)
        src = e[2] | (e[3] << 8)
        fsrc = 6 * 0x4000 + (src & 0x3FFF)
        copy_block(bytes(M.get(fsrc + i, 0) for i in range(18)), dst, 3, 6)
    return nt


def build_vram(labels_d, mem_d):
    vram = bytearray(0x4000)

    def vram_decompress(addr, data):
        bp, _ = decompress_title_tiles(bytes(data))
        base = addr & 0x3FFF
        for p in range(4):
            for i, b in enumerate(bp[p]):
                vram[base + i * 4 + p] = b

    def vram_raw_from_mem(vram_addr, rom_addr, length):
        base = vram_addr & 0x3FFF
        for i in range(length):
            if base + i < len(vram):
                vram[base + i] = mem_d.get(rom_addr + i, 0)

    with open(os.path.join(ORIG, 'data', 'shopInterior.bin'), 'rb') as f:
        vram_decompress(0x4520, f.read())

    off_15840 = labels_d['_DATA_15840_']
    vram_decompress(0x4E00, [mem_d.get(off_15840 + i, 0) for i in range(228)])

    # tiles_magicCapsules ($16F11) -> $5200..$541F (0x220 bytes: capsulas, medalhoes, bastao/po e topo da moto $9D-$A0)
    vram_raw_from_mem(0x5200, labels_d['tiles_magicCapsules'], 0x1C0)

    # tiles_alexStates ($170B1) -> $5420..$55FF (0x1E0 bytes: moto $A1-$A7 e itens)
    vram_raw_from_mem(0x5420, labels_d['tiles_alexStates'], 0x1E0)

    # _DATA_17291_ ($17291) -> $5FE0..$5FFF (0x20 bytes: ponto de interrogacao '?')
    vram_raw_from_mem(0x5FE0, labels_d['_DATA_17291_'], 0x20)

    return vram


def render(sold, vram, pal, pal_spr, labels_d, mem_d, base='_DATA_1BE45_'):
    nt = build_nametable(sold, labels_d, mem_d, base)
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
    # Com a paleta propria da loja (_DATA_1F42_) sao <=15 cores:
    # nenhuma fusao/aproximacao, cor exata do original.
    assert ncolors <= 16, ncolors
    idx = {c: pal16.index(c) for c in pal16}
    scr_p = Image.new('P', (320, 224), 0)
    scr_p.putpalette([v for c in pal16 for v in c] + [0] * (256 * 3 - 48))
    spx = scr_p.load()
    opx = scr.load()
    for y in range(224):
        for x in range(320):
            spx[x, y] = idx[opx[x, y]]
    return scr_p, ncolors


def main():
    labels_d, mem_d = parse_asm(os.path.join(ORIG, 'data.asm'))
    vram = build_vram(labels_d, mem_d)
    # fase 6 (Village of Namui): estoque _DATA_1BE51_ (Peticopter,
    # Capsula A, vida extra), imagens shop6_<mascara>.png
    variants = [('shop_%d.png' % mask,
                 {k for k in range(3) if mask & (1 << k)}, '_DATA_1BE45_')
                for mask in range(8)] + \
               [('shop6_%d.png' % mask,
                 {k for k in range(3) if mask & (1 << k)}, '_DATA_1BE51_')
                for mask in range(8)] + \
               [('shop8_%d.png' % mask,
                 {k for k in range(3) if mask & (1 << k)}, '_DATA_1BE5D_')
                for mask in range(8)] + \
               [('shop10_%d.png' % mask,
                 {k for k in range(3) if mask & (1 << k)}, '_DATA_1BE69_')
                for mask in range(8)] + \
               [('shop12_%d.png' % mask,
                 {k for k in range(3) if mask & (1 << k)}, '_DATA_1BE75_')
                for mask in range(8)] + \
               [('shop15_%d.png' % mask,
                 {k for k in range(3) if mask & (1 << k)}, '_DATA_1BE81_')
                for mask in range(8)]
    # _DATA_1F42_ (handleInterrupt.asm): paleta da loja, BG+sprites
    shop_pal = [0x30, 0x3F, 0x02, 0x03, 0x0F, 0x0B, 0x00, 0x06,
                0x25, 0x2A, 0x01, 0x2F, 0x3C, 0x0C, 0x08, 0x3C,
                0x30, 0x3F, 0x05, 0x0B, 0x03, 0x02, 0x00, 0x30,
                0x3C, 0x0C, 0x0F, 0x08, 0x3A, 0x36, 0x03, 0x0A]
    pal = [ex.sms_rgb(b) for b in shop_pal[:16]]
    pal_spr = [ex.sms_rgb(b) for b in shop_pal[16:]]
    for name, sold, base in variants:
        img, ncolors = render(sold, vram, pal, pal_spr, labels_d, mem_d, base)
        img.save(os.path.join(ROOT, 'res', name))
        print(f'  res/{name} escrito (320x224, {ncolors} cores)')


if __name__ == '__main__':
    main()

