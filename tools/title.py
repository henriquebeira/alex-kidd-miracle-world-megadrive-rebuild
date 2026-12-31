#!/usr/bin/env python3
"""Renderiza a tela de título original de Alex Kidd (256x192) a partir de
lhsazevedo/akmw (akmw_orig/), sem copiar imagens de nenhum outro repo.

Fontes (somente leitura):
- src/data/titleScreen.bin: tiles 4bpp comprimidos com "Phantasy Star RLE"
  (ver src/engine/decompressTilesToVram.asm). Os tiles descomprimidos
  começam no tile SMS 1 (VRAM $0020); o tile SMS N é o tile de índice N-1
  do fluxo descomprimido.
- src/data/nametables/title.asm: blocos de nametable (logo topo/base,
  5 cenas, PUSH START), cada um com (tile, atributo) por célula.
- src/engine/states/title/loadTitleScreenState.asm e
  src/engine/states/title/handleInterrupt.asm: endereços de VRAM onde
  cada bloco é copiado (o logo é desenhado ao carregar; as cenas são
  desenhadas em ciclo pelo timer — o resultado final acumula todas).
- src/engine/states/title/handleInterrupt.asm: titleScreenPalette
  (32 bytes; os 16 primeiros são a paleta BG).

Posições (endereço VRAM com o bit de comando $4000 mascarado;
nametable base $3800; entrada = (addr - $3800) // 2; grade 32 colunas):
  logo topo:    $788E -> ( 7, 2),  6 linhas x 14 colunas
  logo base:    $79DA -> (13, 7),  7 linhas x 13 colunas
  underwater:   $7828 -> (20, 0),  7 linhas x 12 colunas
  barco:        $7B98 -> (12,14),  6 linhas x 14 colunas
  árvore:       $7800 -> ( 0, 0),  8 linhas x  7 colunas
  peticopter:   $79F4 -> (26, 7), 12 linhas x  6 colunas
  janken:       $7A00 -> ( 0, 8), 16 linhas x 12 colunas
  push start:   $7D1A -> (13,20),  3 linhas x 17 colunas

Ordem de desenho: logo (carga) e depois as cenas na ordem do timer
(underwater, barco, árvore, peticopter, janken, push start); o último
a desenhar vence nas sobreposições (só há uma: coluna 20 do logo
topo x coluna 0 do quadro underwater).

Saída: res/title.png (256x192, 16 cores).
"""
import os
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from sms import parse_asm
from PIL import Image

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
ORIG = os.path.join(ROOT, 'akmw_orig', 'src')


def decompress_title_tiles(data):
    """Phantasy Star RLE (decompressTilesToVram.asm): 4 bitplanes; cada um
    é uma sequência de blocos até o byte de controle 0. bit7=1: os
    próximos (ctrl&0x7F) bytes são literais; bit7=0: repete o próximo
    byte (ctrl&0x7F) vezes. Retorna a lista dos 4 bitplanes (bytes)."""
    bitplanes = []
    pos = 0
    for _ in range(4):
        bp = bytearray()
        while True:
            ctrl = data[pos]
            pos += 1
            if ctrl == 0:
                break
            n = ctrl & 0x7F
            if ctrl & 0x80:
                bp += data[pos:pos + n]
                pos += n
            else:
                bp += bytes([data[pos]]) * n
                pos += 1
        bitplanes.append(bytes(bp))
    return bitplanes, pos


def sms_tile_pixels(bitplanes, tile_index):
    """Tile SMS (índice 1-based no fluxo: tile 1 = primeiro do fluxo).
    Retorna 64 valores de pixel (8x8, 0..15)."""
    t = tile_index - 1
    px = []
    for r in range(8):
        b = [bitplanes[k][t * 8 + r] for k in range(4)]
        for c in range(8):
            bit = 7 - c
            v = 0
            for k in range(4):
                v |= ((b[k] >> bit) & 1) << k
            px.append(v)
    return px


def md_rgb8(sms_byte):
    """SMS --BBGGRR (2 bits/canal) -> RGB 8 bits arredondado para o valor
    que o rescomp converte de volta no mesmo MD RGB555 (md_color em
    tools/extract.py: canal 0->0, senão 2v+1)."""
    def conv(v):
        m = (0, 2, 5, 7)[v]
        return (m * 255 + 3) // 7
    r = conv(sms_byte & 3)
    g = conv((sms_byte >> 2) & 3)
    b = conv((sms_byte >> 4) & 3)
    return (r, g, b)


# bloco: (label, endereço VRAM, linhas, colunas)
BLOCKS = [
    ('logoTopNametable', 0x788E, 6, 14),
    ('logoBottomNametable', 0x79DA, 7, 13),
    ('titleUnderwaterFrameNametable', 0x7828, 7, 12),
    ('titleBoatFrameNametable', 0x7B98, 6, 14),
    ('titleTreeFrameNametable', 0x7800, 8, 7),
    ('titlePeticopterFrameNametable', 0x79F4, 12, 6),
    ('titleJankenFrameNametable', 0x7A00, 16, 12),
    ('titlePushStartFrameNametable', 0x7D1A, 3, 17),
]


def render_title_sprites(pal_spr_rgb):
    """As 5 entidades estáticas da tela de título (createTitleEntities
    em src/engine/states/title/createEntities.asm). Os 4 Alex usam os
    descritores normais ([tilesIdx, n, colisão, Y*n, (X,tile)*n]) e os
    padrões de tiles de Alex (_DATA_10000_), como em tools/extract.py.
    A figura do Janken usa um descritor cru em $961A (dentro dos dados
    de jankenCountingAnimationDescriptor, formato processado
    [count, colisão, Y*n, (X,tile)*n]) e os tiles de janken.bin
    (decomprimidos p/ VRAM $6400; tile $20+k = tile k do conjunto).
    Retorna [(imagem RGBA 32x32, x, y)] — x,y = canto da célula 32x32
    (âncora (8,4) alinhada na posição da entidade)."""
    from extract import (parse_files, desc_at, frame_tiles,
                         render_sprite_frame)
    labels, mem = parse_files(['graphics/alexKidd.asm',
                               'data/alexFrameDescriptors.asm',
                               'data/spriteDescriptors.asm'])
    # entidades: (rótulo do descritor, x, y) — createEntities.asm
    sprites = [
        ('alexFlyingPeticopterLeftFrame0SpriteDescriptor', 0xDC, 0x46),
        ('alexRidingBoatFrame0SpriteDescriptor', 0x70, 0x7C),
        ('alexAirRightSpriteDescriptor', 0x18, 0x4F),
        ('_DATA_8E01_', 0xC9, 0x0C),  # Alex nadando (frame 0)
    ]
    out = []
    for label, ex, ey in sprites:
        d = desc_at(labels, mem, label)
        patterns = frame_tiles(d[0] - 0x80, mem)
        rgba, bbox = render_sprite_frame(d, patterns, pal_spr_rgb,
                                         cell=40)
        out.append((rgba, ex - 8, ey - 4))
        print(f'  sprite título {label}: entidade ({ex},{ey}), bbox {bbox}')
    # Janken (figura grande, 21 peças, tiles de janken.bin)
    with open(os.path.join(ORIG, 'graphics', 'janken.bin'), 'rb') as f:
        jraw = f.read()
    jbp, jused = decompress_title_tiles(jraw)
    nj = len(jbp[0]) // 8
    base = 0x961A
    n = mem[base]
    ys = [mem[base + 2 + i] for i in range(n)]
    pairs = [mem[base + 2 + n + i] for i in range(2 * n)]
    jimg = Image.new('RGBA', (64, 64), (0, 0, 0, 0))
    for i in range(n):
        y = ys[i]
        x = pairs[2 * i]
        t = pairs[2 * i + 1]
        tp = sms_tile_pixels(jbp, t - 0x20 + 1)
        for r in range(8):
            for c in range(8):
                v = tp[r * 8 + c]
                if v == 0:
                    continue
                jimg.putpixel((x + c, y + r), pal_spr_rgb[v] + (255,))
    out.append((jimg, 0x30, 0x77))
    print(f'  sprite título Janken: entidade (48,119), {n} peças, '
          f'{nj} tiles janken, {jused} bytes consumidos')
    return out


def main():
    # Repo completo (m477/1.1): nao regenerar por cima dos assets
    # commitados (ver guard em tools/extract.py).
    if not os.environ.get('FORCE_EXTRACT'):
        hdr = os.path.join(ROOT, 'src', 'sprites_data.h')
        if os.path.exists(hdr) and 'ALEX_CLIMB0' in open(hdr).read():
            print('  repo completo detectado: pulando title.py '
                  '(FORCE_EXTRACT=1 forca a regeneracao)')
            return
    # ---- tiles
    with open(os.path.join(ORIG, 'data', 'titleScreen.bin'), 'rb') as f:
        raw = f.read()
    bitplanes, used = decompress_title_tiles(raw)
    n = len(bitplanes[0])
    assert all(len(b) == n for b in bitplanes), [len(b) for b in bitplanes]
    assert n % 8 == 0, n
    ntiles = n // 8
    print(f'  titleScreen.bin: {len(raw)} bytes -> {ntiles} tiles '
          f'(SMS 1..{ntiles}), {used} bytes consumidos')
    assert ntiles >= 0xC6, ntiles  # logo usa até o tile $C6

    # ---- nametables
    labels, mem = parse_asm(os.path.join(ORIG, 'data', 'nametables', 'title.asm'))
    grid = [[(0, 0)] * 32 for _ in range(24)]
    for label, vram, rows, cols in BLOCKS:
        addr = labels[label]
        data = [mem.get(addr + i, 0) for i in range(rows * cols * 2)]
        assert len(data) == rows * cols * 2
        base_col = ((vram & 0x3FFF) - 0x3800) // 2 % 32
        base_row = ((vram & 0x3FFF) - 0x3800) // 2 // 32
        for i in range(rows * cols):
            tile = data[2 * i]
            attr = data[2 * i + 1]
            x = base_col + i % cols
            y = base_row + i // cols
            grid[y][x] = (tile, attr)
        print(f'  {label}: ({base_col},{base_row}) {rows}x{cols}')

    # ---- paleta (16 cores BG)
    with open(os.path.join(ORIG, 'engine', 'states', 'title',
                           'handleInterrupt.asm')) as f:
        txt = f.read()
    m = re.search(r'titleScreenPalette:\s*\.db\s+([^\n]+)', txt)
    pal4 = [int(t[1:], 16) for t in re.split(r'[,\s]+', m.group(1)) if t.startswith('$')]
    labels2, mem2 = parse_asm(os.path.join(ORIG, 'engine', 'states', 'title',
                                            'handleInterrupt.asm'))
    a28 = labels2['_DATA_8CA_']
    pal = pal4 + [mem2[a28 + i] for i in range(28)]
    assert len(pal) == 32, len(pal)
    pal_bg = pal[:16]
    print('  paleta BG:', ' '.join('%02X' % b for b in pal_bg))

    # ---- renderiza 256x192 (BG) e compõe as sprites do título
    pal_rgb = [md_rgb8(b) for b in pal_bg]
    img = Image.new('P', (256, 192), 0)
    img.putpalette([c for rgb in pal_rgb for c in rgb] + [0] * (256 * 3 - 48))
    px = img.load()
    for ty in range(24):
        for tx in range(32):
            tile, attr = grid[ty][tx]
            if tile == 0:
                continue
            tp = sms_tile_pixels(bitplanes, tile)
            hflip = attr & 0x02
            vflip = attr & 0x04
            for r in range(8):
                rr = 7 - r if vflip else r
                for c in range(8):
                    cc = 7 - c if hflip else c
                    px[tx * 8 + c, ty * 8 + r] = tp[rr * 8 + cc]
    # sprites: paleta de sprites do título (bytes 16..31 de titleScreenPalette)
    pal_spr = pal[16:32]
    pal_spr_rgb = [md_rgb8(b) for b in pal_spr]
    print('  paleta SPR:', ' '.join('%02X' % b for b in pal_spr))
    rgb = img.convert('RGB')
    for rgba, x, y in render_title_sprites(pal_spr_rgb):
        rgb.paste(rgba, (x, y), rgba)
    out = os.path.join(ROOT, 'res', 'title.png')
    rgb.save(out)
    print('  res/title.png escrito (%s)' % out)
    # ---- tela 320x224 p/ o MD (IMAGE do SGDK): título 256x192
    # centrado em (32,16), fundo = cor 0 da paleta BG (backdrop SMS).
    # Só 16 cores únicas (BG e SPR se sobrepõem após o arredondamento
    # p/ RGB555) — cabe numa única paleta PAL0.
    scr = Image.new('RGB', (320, 224), pal_rgb[0])
    scr.paste(rgb, (32, 16))
    # Pedido do Henrique (18/12, revisado): linha original intacta
    # "(c) SEGA 1986" e, na linha abaixo, "HBEIRA 2026" alinhado
    # (HBEIRA sob "(c) SEGA", 2026 sob "1986"), com os glifos
    # originais da tela (letras de PUSH START BUTTON / SEGA, digitos
    # de 1986; 0 = O, 2 no mesmo estilo). Preto, como o original.
    glifos = {}
    fontes = {'P': (136, 176), 'U': (144, 176), 'S': (152, 176),
              'H': (160, 176), 'T': (184, 176), 'A': (192, 176),
              'R': (200, 176), 'B': (224, 176), 'O': (256, 176),
              '(c)': (160, 192),
              '1': (216, 192), '9': (224, 192), '8': (232, 192),
              '6': (240, 192)}
    for ch, (gx, gy) in fontes.items():
        glifos[ch] = scr.crop((gx, gy, gx + 8, gy + 8))
    # SEGA azul: glifos da linha original (c) SEGA 1986
    for ch, gx in [('S', 176), ('E', 184), ('G', 192), ('A', 200)]:
        glifos['~' + ch] = scr.crop((gx, 192, gx + 8, 200))
    # 'I' de MIRACLE pode nao ser do mesmo tamanho; usa barra do '1'
    # sem a bandeira: coluna central do digito 8
    preto = None
    for yy in range(192, 200):
        for xx in range(232, 240):
            if scr.getpixel((xx, yy)) != pal_rgb[0]:
                preto = scr.getpixel((xx, yy))
    dois = Image.new('RGB', (8, 8), pal_rgb[0])
    for r, linha in enumerate(['........', '.#####..', '##...##.',
                               '.....##.', '....##..', '...##...',
                               '..##....', '#######.']):
        for c, v in enumerate(linha):
            if v == '#':
                dois.putpixel((c, r), preto)
    glifos['2'] = dois
    glifos['0'] = glifos['O']
    # E preto = E azul do SEGA recolorido; I no mesmo estilo
    epreto = Image.new('RGB', (8, 8), pal_rgb[0])
    for yy in range(8):
        for xx in range(8):
            if glifos['~E'].getpixel((xx, yy)) != pal_rgb[0]:
                epreto.putpixel((xx, yy), preto)
    glifos['E'] = epreto
    iglifo = Image.new('RGB', (8, 8), pal_rgb[0])
    for r, linha_i in enumerate(['........', '.#####..', '...##...',
                                 '...##...', '...##...', '...##...',
                                 '...##...', '.#####..']):
        for c, v in enumerate(linha_i):
            if v == '#':
                iglifo.putpixel((c, r), preto)
    glifos['I'] = iglifo
    # linha original "(c) SEGA 1986" (y=192, x=160..248) fica intacta;
    # so desenha a linha nova embaixo (y=200), mesmo x inicial
    x = 160
    for ch in 'HBEIRA 2026':
        if ch != ' ':
            g = glifos[ch]
            for yy in range(8):
                for xx in range(8):
                    p = g.getpixel((xx, yy))
                    if p != pal_rgb[0]:
                        scr.putpixel((x + xx, 200 + yy), p)
        x += 8
    colors = sorted(scr.getcolors(maxcolors=1000000), reverse=True)
    assert len(colors) <= 16, len(colors)
    pal16 = [c for _, c in colors]
    # cor 0 = fundo (a mais frequente), para o rescomp usar como backdrop
    idx = {c: i for i, c in enumerate(pal16)}
    scr_p = Image.new('P', (320, 224), 0)
    scr_p.putpalette([v for c in pal16 for v in c] + [0] * (256 * 3 - 48))
    spx = scr_p.load()
    opx = scr.load()
    for y in range(224):
        for x in range(320):
            spx[x, y] = idx[opx[x, y]]
    out2 = os.path.join(ROOT, 'res', 'title_screen.png')
    scr_p.save(out2)
    # Overlay com o logo COMPLETO (vermelho que cicla + sombra
    # verde + contorno preto), renderizado so dos blocos
    # logoTop/logoBottom do original: as tampas das cenas (BG_A)
    # cobriam a sombra/contorno no inicio e as bordas das letras
    # ficavam esquisitas ate as cenas abrirem (m333). O ciclo de
    # cores roda no indice 1 de uma paleta separada e nao pisca
    # o vermelho do personagem nas fotinhas.
    # indices SMS do logo: 1=preto, 2=vermelho, 4=verde claro,
    # 5=verde escuro -> overlay: 1=vermelho, 2=preto, 3/4=verdes.
    logo = Image.new('P', (168, 112), 0)
    logo.putpalette([0, 0, 0, 255, 0, 0, 0, 0, 0,
                     0, 255, 0, 0, 182, 0] + [0] * (256 * 3 - 15))
    lpx = logo.load()
    mapa = {2: 1, 1: 2, 4: 3, 5: 4}
    for label, vram, rows, cols in BLOCKS[:2]:
        addr = labels[label]
        data = [mem.get(addr + i, 0) for i in range(rows * cols * 2)]
        bc = ((vram & 0x3FFF) - 0x3800) // 2 % 32
        br = ((vram & 0x3FFF) - 0x3800) // 2 // 32
        for i in range(rows * cols):
            tile, attr = data[2 * i], data[2 * i + 1]
            if not tile:
                continue
            tp = sms_tile_pixels(bitplanes, tile)
            for r in range(8):
                for c in range(8):
                    rr = 7 - r if attr & 0x04 else r
                    cc = 7 - c if attr & 0x02 else c
                    v = tp[rr * 8 + cc]
                    if v in mapa:
                        # SMS (x,y) -> MD (x+32,y+16) -> overlay (80,24)
                        lx = bc * 8 + (i % cols) * 8 + c - 48
                        ly = br * 8 + (i // cols) * 8 + r - 8
                        if 0 <= lx < 168 and 0 <= ly < 112:
                            lpx[lx, ly] = mapa[v]
    logo.save(os.path.join(ROOT, 'res', 'title_logo.png'))
    print('  res/title_logo.png escrito (overlay do logo)')
    print(f'  res/title_screen.png escrito (320x224, {len(colors)} cores)')
    cenas = [(24, 2, 12, 7), (14, 16, 16, 6), (4, 2, 7, 8),
             (27, 9, 9, 12), (4, 10, 12, 16), (16, 22, 19, 4)]
    for k in range(6):
        st = scr_p.copy()
        sp = st.load()
        for (cx, cy, cw, ch) in cenas[k:]:
            for yy in range(cy * 8, (cy + ch) * 8):
                for xx in range(cx * 8, (cx + cw) * 8):
                    sp[xx, yy] = 0
        st.save(os.path.join(ROOT, 'res', 'title_stage%d.png' % k))
    print('  res/title_stage0..5.png escritos')
    # estatísticas de uso de tiles (para dimensionar o VRAM no MD)
    usados = sorted({t for row in grid for (t, a) in row if t})
    print(f'  tiles referenciados: {len(usados)}, máx ${usados[-1]:02X}')


if __name__ == '__main__':
    main()
