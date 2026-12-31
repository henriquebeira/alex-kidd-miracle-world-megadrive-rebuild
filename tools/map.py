#!/usr/bin/env python3
"""Renderiza a tela de mapa/pausa original de Alex Kidd (256x192) a partir de
lhsazevedo/akmw (akmw_orig/), sem copiar imagens de nenhum outro repo.

Fontes (somente leitura):
- src/graphics/map.bin: tiles 4bpp comprimidos com "Phantasy Star RLE"
  (ver src/engine/decompressTilesToVram.asm), como em tools/title.py.
  Descomprimidos p/ VRAM $0000 (o endereco $4000 no codigo traz o bit
  de escrita do VDP), entao o tile N da nametable e o tile N do fluxo.
- src/engine/states/map/map.asm (initMapState): o pergaminho do mapa
  sao 24 colunas x 18 linhas desenhadas em v_nametable+8 (linha 0,
  coluna 4). Coluna 0 vem de chokkinnaTilesB (src/data.asm); colunas
  1..23 de mapParchmentColumns[1..23] (src/data/nametables/map.asm).
  Cada coluna tem 18 pares (tile, attr); attr: bits 0-1 = bits 8-9 do
  tile, bit 2 = hflip, bit 3 = vflip.
- src/engine/states/map/map.asm: pauseMenuPalette (32 bytes; os 16
  primeiros sao a paleta BG).
- A seta do mapa (ENTITY_ARROW, src/entities/arrow/): posicao por fase
  em src/data/mapArrowPositions.asm (17 entradas x,y); no estado de
  mapa, y = tabela - $18 (o pergaminho fica 3 linhas acima do que no
  level-starting). A seta pisca: frame 0 = tile $41 (seta), frame 1 =
  tile $40 (em branco, VRAM $2800 limpa). O tile da seta e tiles_arrow
  (src/graphics/tiles.asm, 32 bytes = 1 tile 4bpp).
- O HUD embaixo do pergaminho (vidas, dinheiro, score) NAO vai para o
  PNG: e desenhado em tempo de execucao no rebuild com texto/sprites.

Saidas: res/map_preview.png (256x192) e res/map_screen.png (320x224,
16 cores, pronto p/ IMAGE do SGDK), e res/map_arrow.png (seta 8x8).
"""
import os
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from sms import parse_asm
from title import decompress_title_tiles, sms_tile_pixels, md_rgb8
from extract import decode_tile32, PAL_SPR
from PIL import Image

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
ORIG = os.path.join(ROOT, 'akmw_orig', 'src')


def main():
    # Repo completo (m477/1.1): nao regenerar por cima dos assets
    # commitados (ver guard em tools/extract.py).
    if not os.environ.get('FORCE_EXTRACT'):
        hdr = os.path.join(ROOT, 'src', 'sprites_data.h')
        if os.path.exists(hdr) and 'ALEX_CLIMB0' in open(hdr).read():
            print('  repo completo detectado: pulando map.py '
                  '(FORCE_EXTRACT=1 forca a regeneracao)')
            return
    # ---- tiles do mapa
    with open(os.path.join(ORIG, 'graphics', 'map.bin'), 'rb') as f:
        raw = f.read()
    bitplanes, used = decompress_title_tiles(raw)
    n = len(bitplanes[0])
    assert all(len(b) == n for b in bitplanes), [len(b) for b in bitplanes]
    assert n % 8 == 0, n
    ntiles = n // 8
    print(f'  map.bin: {len(raw)} bytes -> {ntiles} tiles, {used} bytes consumidos')

    # ---- colunas do pergaminho
    labels, mem = parse_asm(os.path.join(ORIG, 'data', 'nametables', 'map.asm'))
    labels_d, mem_d = parse_asm(os.path.join(ORIG, 'data.asm'))
    # coluna 0: mapParchmentColumns[0]. (O codigo diz chokkinnaTilesB,
    # mas com Mapper_Slot2=$85 o endereco Z80 $9E75 le o banco 5, ou
    # seja, _DATA_15E75_ = mapParchmentColumns[0]; chokkinnaTilesB e
    # o mesmo endereco Z80 no banco 4. Os bytes de chokkinnaTilesB
    # seriam graficos de tile, nao nametable — e referenciam tiles
    # alem dos 156 do stream.)
    base = labels['mapParchmentColumns']
    cols = []
    for i in range(0, 24):
        lo = mem.get(base + 2 * i, 0)
        if isinstance(lo, tuple):
            ptr = labels[lo[1]]
        else:
            ptr = lo | (mem.get(base + 2 * i + 1, 0) << 8)
        cols.append([mem.get(ptr + j, 0) for j in range(36)])
    print(f'  colunas: {len(cols)} (mapParchmentColumns[0..23])')

    grid = [[(0, 0)] * 32 for _ in range(24)]
    max_tile = 0
    for ci, col in enumerate(cols):
        for r in range(18):
            # tile = 1o byte (0..255); attr: bit 1 = hflip, bit 2 = vflip
            # (os attrs do pergaminho sao so $00/$02/$04/$06)
            tile = col[2 * r]
            attr = col[2 * r + 1]
            grid[r][4 + ci] = (tile, attr)
            max_tile = max(max_tile, tile)
    print(f'  maior tile referenciado: ${max_tile:03X} (stream tem {ntiles})')
    assert max_tile < ntiles, (max_tile, ntiles)

    # ---- paleta (pauseMenuPalette em map.asm)
    with open(os.path.join(ORIG, 'engine', 'states', 'map', 'map.asm')) as f:
        txt = f.read()
    m = re.search(r'pauseMenuPalette:\s*\.db\s+([^\n]+(?:\n\.db\s+[^\n]+)?)', txt)
    pal_bytes = [int(t[1:], 16) for t in re.split(r'[,\s]+', m.group(1)) if t.startswith('$')]
    assert len(pal_bytes) == 32, len(pal_bytes)
    pal_bg = pal_bytes[:16]
    pal_spr = pal_bytes[16:32]
    print('  paleta BG :', ' '.join('%02X' % b for b in pal_bg))
    print('  paleta SPR:', ' '.join('%02X' % b for b in pal_spr))

    # ---- renderiza 256x192
    pal_rgb = [md_rgb8(b) for b in pal_bg]
    img = Image.new('P', (256, 192), 0)
    img.putpalette([c for rgb in pal_rgb for c in rgb] + [0] * (256 * 3 - 48))
    px = img.load()
    for ty in range(24):
        for tx in range(32):
            tile, attr = grid[ty][tx]
            if tile == 0:
                continue
            tp = sms_tile_pixels(bitplanes, tile + 1)
            hflip = attr & 0x02
            vflip = attr & 0x04
            for r in range(8):
                rr = 7 - r if vflip else r
                for c in range(8):
                    cc = 7 - c if hflip else c
                    px[tx * 8 + c, ty * 8 + r] = tp[rr * 8 + cc]
    rgb = img.convert('RGB')
    out = os.path.join(ROOT, 'res', 'map_preview.png')
    rgb.save(out)
    print(f'  res/map_preview.png escrito ({out})')

    # ---- tela 320x224 p/ o MD (como o titulo): mapa 256x192 centrado
    # em (32,16), fundo = cor 0 da paleta BG.
    scr = Image.new('RGB', (320, 224), pal_rgb[0])
    scr.paste(rgb, (32, 16))
    colors = sorted(scr.getcolors(maxcolors=1000000), reverse=True)
    print(f'  cores unicas na tela 320x224: {len(colors)}')
    assert len(colors) <= 16, len(colors)
    pal16 = [c for _, c in colors]
    idx = {c: i for i, c in enumerate(pal16)}
    scr_p = Image.new('P', (320, 224), 0)
    scr_p.putpalette([v for c in pal16 for v in c] + [0] * (256 * 3 - 48))
    spx = scr_p.load()
    opx = scr.load()
    for y in range(224):
        for x in range(320):
            spx[x, y] = idx[opx[x, y]]
    out2 = os.path.join(ROOT, 'res', 'map_screen.png')
    scr_p.save(out2)
    print(f'  res/map_screen.png escrito (320x224, {len(colors)} cores)')

    # ---- seta do mapa (tiles_arrow, 1 tile 4bpp, paleta SPR)
    with open(os.path.join(ORIG, 'graphics', 'tiles.asm')) as f:
        ttxt = f.read()
    m2 = re.search(r'tiles_arrow:\s*\.db\s+([^\n]+(?:\n\.db\s+[^\n]+)?)', ttxt)
    ab = [int(t[1:], 16) for t in re.split(r'[,\s]+', m2.group(1)) if t.startswith('$')]
    assert len(ab) == 32, len(ab)
    pal_spr_rgb = [md_rgb8(b) for b in pal_spr]
    arr = Image.new('RGBA', (8, 8), (0, 0, 0, 0))
    # tile SMS de 32 bytes: 4 planos, 4 bytes por linha (decode_tile32
    # em tools/extract.py) — NAO 4 planos de 8 bytes.
    for r in range(8):
        for c in range(8):
            bit = 7 - c
            v = 0
            for k in range(4):
                v |= ((ab[r * 4 + k] >> bit) & 1) << k
            if v:
                arr.putpixel((c, r), pal_spr_rgb[v] + (255,))
    arr_big = arr.resize((64, 64), Image.NEAREST)
    arr_big.save(os.path.join(ROOT, 'res', 'map_arrow_preview.png'))
    # Sprite 16x16 p/ o SGDK (seta 8x8 em (4,4)), desenhado com PAL2
    # (pal_level1_spr): os indices do tile (1 = branco, 6 = preto) sao
    # os mesmos na paleta de sprites da pausa e na da fase 1, entao o
    # contorno fica preto como no original (antes era vermelho escuro
    # da paleta do mapa e a seta sumia no pergaminho).
    pal_spr_md = [md_rgb8(b) for b in PAL_SPR]
    arr16 = Image.new('P', (16, 16), 0)
    arr16.putpalette([v for c in pal_spr_md for v in c] + [0] * (256 * 3 - 48))
    apx = arr16.load()
    for r in range(8):
        for c in range(8):
            bit = 7 - c
            v = 0
            for k in range(4):
                v |= ((ab[r * 4 + k] >> bit) & 1) << k
            if v:
                apx[4 + c, 4 + r] = v
    arr16.save(os.path.join(ROOT, 'res', 'map_arrow.png'))
    print('  res/map_arrow.png escrito (indices PAL2: branco 1, preto 6)')

    # ---- icone de vidas: tiles $E4-$E7 do nametable da pausa
    # (pauseLivesIconNametableEntries, attr $08 = paleta de sprites).
    # No estado de mapa, tiles_alexStates e carregado em VRAM $5BA0
    # (tile $DD, 480 bytes): $E4 = offset 224 = _DATA_17191_, os
    # mesmos tiles do item de vida extra em jogo. Indices 1-7 tem as
    # mesmas cores na paleta da pausa e na da fase 1 -> PAL2 exata.
    off = labels_d['_DATA_17191_']
    life_tiles = [bytes(mem_d.get(off + t * 32 + k, 0) for k in range(32))
                  for t in range(4)]
    head = Image.new('P', (16, 16), 0)
    head.putpalette([v for c in pal_spr_md for v in c] + [0] * (256 * 3 - 48))
    hpx = head.load()
    for (x, y, ti) in [(0, 0, 0), (8, 0, 1), (0, 8, 2), (8, 8, 3)]:
        tp = decode_tile32(life_tiles[ti])
        for r in range(8):
            for c in range(8):
                if tp[r][c]:
                    hpx[x + c, y + r] = tp[r][c]
    head.save(os.path.join(ROOT, 'res', 'alex_head.png'))
    print('  res/alex_head.png escrito (icone de vidas = tiles do 1up)')

    # ---- texto "Score" do rodape: tiles_pauseScoreText (comprimido,
    # 4 tiles $FC-$FF, attr $08 = paleta de sprites; letras indice 1
    # = branco, fundo indice 6 = preto -> transparente aqui).
    labels_s, mem_s = parse_asm(os.path.join(ORIG, 'graphics', 'score.asm'))
    off = labels_s['tiles_pauseScoreText']
    raw = bytes(mem_s.get(off + k, 0) for k in range(105))
    bp, _used = decompress_title_tiles(raw)
    score_img = Image.new('P', (32, 8), 0)
    score_img.putpalette([v for c in pal_spr_md for v in c] + [0] * (256 * 3 - 48))
    spx2 = score_img.load()
    for t in range(4):
        tp = sms_tile_pixels(bp, t + 1)
        for i, v in enumerate(tp):
            if v == 1:
                spx2[t * 8 + (i % 8), i // 8] = 1
    score_img.save(os.path.join(ROOT, 'res', 'score_text.png'))
    print('  res/score_text.png escrito ("Score" 32x8, branco idx 1)')

    # ---- digitos do rodape: tiles_numbers (1bpp, digitos 0-9),
    # brancos (indice 1) como no original (load1bppTiles + attr $08).
    labels_n, mem_n = parse_asm(os.path.join(ORIG, 'graphics',
                                             '1bppCharacters.asm'))
    off = labels_n['tiles_numbers']
    dig = Image.new('P', (80, 8), 0)
    dig.putpalette([v for c in pal_spr_md for v in c] + [0] * (256 * 3 - 48))
    dpx = dig.load()
    for d in range(10):
        for r in range(8):
            byte = mem_n.get(off + d * 8 + r, 0)
            for c in range(8):
                if byte & (0x80 >> c):
                    dpx[d * 8 + c, r] = 1
    dig.save(os.path.join(ROOT, 'res', 'digits.png'))
    print('  res/digits.png escrito (digitos 0-9, 80x8, branco idx 1)')
    print('  pixels da seta (valores 0-15 por linha, decode_tile32):')
    for r in range(8):
        row = []
        for c in range(8):
            bit = 7 - c
            v = 0
            for k in range(4):
                v |= ((ab[r * 4 + k] >> bit) & 1) << k
            row.append(v)
        print('   ', ' '.join('%X' % v for v in row))



    # ---- Castelo vermelho do Janken no mapa (entidade $58): NAO faz
    # parte do pergaminho — e sprite separado (tiles_jankensCastle,
    # 320 bytes = 10 tiles $42-$4B, descritor
    # jankensCastleSpriteDescriptor 32x24), spawnado so com
    # v_level >= $10 (fase 16+) em ($98,$50) na transicao
    # (levelStarting/update.asm) e ($98,$38) no mapa de pausa
    # (map.asm; pergaminho 24px acima la). Indices na paleta de
    # sprites da pausa = PAL2 do rebuild (identica salvo o indice 0).
    sec = ttxt.split('tiles_jankensCastle:')[1].split('_DATA_1C3A9_')[0]
    cdata = []
    for line in sec.splitlines():
        line = line.strip()
        if line.startswith('.dsb'):
            n_, v_ = [x.strip() for x in line[4:].split(',')]
            cdata += [int(v_[1:], 16)] * int(n_)
        elif line.startswith('.db'):
            cdata += [int(t[1:], 16) for t in re.split(r'[,\s]+', line[3:])
                      if t.startswith('$')]
    assert len(cdata) == 320, len(cdata)
    labels_c, mem_c = parse_asm(os.path.join(
        ORIG, 'entities', 'jankensCastle', 'sprites.asm'))
    off = labels_c['jankensCastleSpriteDescriptor']
    n = mem_c[off]
    ys = [mem_c[off + 2 + i] for i in range(n)]
    pairs = [(mem_c[off + 2 + n + 2 * i], mem_c[off + 2 + n + 2 * i + 1])
             for i in range(n)]
    castle = Image.new('P', (32, 24), 0)
    castle.putpalette([v for c in pal_spr_md for v in c]
                      + [0] * (256 * 3 - 48))
    cpx = castle.load()
    for (x, t), y in zip(pairs, ys):
        tp = decode_tile32(bytes(cdata[(t - 0x42) * 32:(t - 0x42) * 32 + 32]))
        for r in range(8):
            for c in range(8):
                if tp[r][c]:
                    cpx[x + c, y + r] = tp[r][c]
    castle.save(os.path.join(ROOT, 'res', 'map_castle.png'))
    print('  res/map_castle.png escrito (castelo do Janken 32x24, PAL2)')

    # ---- Alex comendo onigiri (tela de inicio de fase, entidade $62
    # updateEntity0x62: posicao SMS ($D8,$80), animacao _DATA_9750_
    # com 2 frames _DATA_9755_/_DATA_9799_, timer $19; tiles
    # tiles_AlexKiddEatingRiceBall descomprimidos p/ VRAM $6C00 =
    # tile de sprite $60). Descritor sem indice: [n, colisao, Y*n,
    # (X, tile)*n]. Saida: 2 imagens 64x48 indexadas pela paleta de
    # sprites da fase (PAL1/PAL2), desenhadas como IMAGE no BG_B.
    with open(os.path.join(ORIG, 'graphics',
                           'alexKiddEatingRiceBall.bin'), 'rb') as f:
        raw = f.read()
    bp, _used = decompress_title_tiles(raw)
    labels_e, mem_e = parse_asm(os.path.join(ORIG, 'data',
                                             'spriteDescriptors.asm'))
    for fi, label in enumerate(['_DATA_9755_', '_DATA_9799_']):
        off = labels_e[label]
        n = mem_e[off]
        ys = [mem_e[off + 2 + i] for i in range(n)]
        pairs = [(mem_e[off + 2 + n + 2 * i],
                  mem_e[off + 2 + n + 2 * i + 1]) for i in range(n)]
        img = Image.new('P', (64, 48), 0)
        img.putpalette([v for c in pal_spr_md for v in c]
                       + [0] * (256 * 3 - 48))
        ipx = img.load()
        for i in range(n):
            x, t = pairs[i]
            if x >= 0x80:
                x -= 256
            tp = sms_tile_pixels(bp, t - 0x60 + 1)
            for r in range(8):
                for c in range(8):
                    v = tp[r * 8 + c]
                    px_, py_ = x + c, ys[i] + r
                    if v and 0 <= px_ < 64 and 0 <= py_ < 48:
                        ipx[px_, py_] = v
        out = os.path.join(ROOT, 'res', 'alex_comendo%d.png' % fi)
        img.save(out)
        print('  res/alex_comendo%d.png escrito (frame %d, %d tiles)'
              % (fi, fi, n))


if __name__ == '__main__':
    main()
