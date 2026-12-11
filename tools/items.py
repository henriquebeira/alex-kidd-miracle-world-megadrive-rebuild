#!/usr/bin/env python3
"""Extrai os sprites dos itens da caixa "?" e do shockwave do bracelete
a partir de lhsazevedo/akmw (akmw_orig/), sem copiar imagens de nenhum
outro repo.

Fontes (somente leitura) e o que cada uma prova:
- Caixa "?": metatiles 1, 2 e 3 (tiles 1-12, attr $E0); ao socar, o
  original usa v_questionMarkBoxIndex (fase 1 comeca em $01, em
  src/data/levels/questionMarkBoxIndexes.asm) sobre
  src/data/questionMarkBoxItems.asm = [LIFE, POWER_BRACELET, GHOST] em
  ciclo. A 1a caixa da fase 1 da o bracelete.
- Bracelete (ENTITY_POWER_BRACELET $4E):
  src/entities/powerBracelet/sprites.asm — descritor 4 tiles, codigos
  $32-$35, posicoes (0,0),(8,0),(0,8),(8,8); os tiles vem de
  tiles_alexStates (3 tiles, carregados em VRAM $6640 = tile $32) +
  _DATA_170F1_ espelhado (tile $35). Lifespan $F0 (240 frames).
  src/entities/powerBracelet/updater.asm — flutua parado; ao tocar o
  Alex: SOUND_POWERUP, v_hasPowerBracelet = 1.
- Vida extra (ENTITY_LIFE $4D): src/entities/life.asm — mesmo padrao
  (lifespan $F0, SOUND_POWERUP, v_lives + 1 BCD). Sprite:
  lifeSpriteDescriptor (src/data/spriteDescriptors.asm:813), 4 tiles
  codigos $2E-$31, de _DATA_17191_ (carregados em VRAM $65C0).
- Fantasma (ENTITY_GHOST $4F): src/entities/ghost/updater.asm —
  parado $80 (128) frames, depois persegue o Alex a 1,0 px/frame no
  eixo dominante (getVelocitiesToPursuitAlex, baserom.asm:3198); mata
  ao tocar; NAO chama isAlexAttackingEntity — nao morre com soco nem
  com shockwave; some fora da tela. Sprites:
  ghostLeftSprite0/1Descriptor e ghostRightSprite0/1Descriptor
  (src/entities/ghost/spritesLeft.asm, spritesRight.asm), 4 tiles
  cada, codigos $20-$26 (esquerda) e $27-$2D (direita, espelhados),
  de _DATA_1EFC9_ (carregados em VRAM $6400 + copia espelhada).
- Shockwave: baserom.asm _LABEL_48C5_ (acao 5, POWER_BRACELET) —
  soco dispara a onda: vel. $0400 (4,0 px/frame, 8.8), posicao
  Alex.x+16 / Alex.x-8, y = Alex.y+8, sprite $8093/$8098 (1 tile:
  $10/$11), SOUND_SHOCK_WAVE. Tiles de _DATA_1C3A9_ (carregados ao
  sair do mapa com o bracelete ativo, map.asm:130-140) + espelhado.
  src/entities/shockwave.asm — voa; quebra bloco quebravel ao tocar
  (bits 7+6 do attr) e continua; some em parede solida, x < 12 ou
  x >= 244, ou fora da tela. baserom.asm _LABEL_7D92_ — inimigos
  morrem ao tocar a onda (checkEntityCollision com v_entities.2).
- Icone do bracelete no mapa: na pausa, o original desenha o icone
  do item (2x2 tiles) na linha 19 do nametable. Pelo pareamento
  invertido de copyPauseItemsToNametable (map.asm:720; as flags de
  inventario sao percorridas em ordem e as entradas de desenho em
  ordem reversa), o bracelete (flag 7) usa a entrada
  "telepathyBallPauseDrawEntry" (src/data.asm): slot _RAM_CCDC_
  (linha 19, colunas 14-15) e tiles $DD,$DE,$DF,$DF com attr
  $E8/$E8/$E8/$EA (bit 3 = paleta de SPRITES do menu de pausa;
  bit 1 do ultimo = espelho horizontal, fechando o anel; bits 6+5
  = uso usePowerBracelet), que sao tiles_alexStates [0],[1],[2],[2
  espelhado] carregados em VRAM $5BA0 no estado de mapa. Com a
  paleta de sprites e o espelho, o icone fica identico ao bracelete
  em jogo (anel branco, vermelho e amarelo); com a paleta de fundo
  ele sai verde/amarelo.

Saidas:
- res/items.png: grade 4x2 de celulas 32x32 (paleta de sprites):
    linha 0: bracelete, vida extra, fantasma esq. frame 0, frame 1
    linha 1: fantasma dir. frame 0, frame 1, shockwave dir., esq.
- res/bracelet_icon.png: icone 16x16 do bracelete p/ o mapa,
  paletizado com a paleta da tela do mapa (res/map_screen.png).
"""
import os
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from sms import parse_asm
from extract import decode_tile32, PAL_SPR, sms_rgb
from PIL import Image

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
ORIG = os.path.join(ROOT, 'akmw_orig', 'src')


def revbits(b):
    r = 0
    for _ in range(8):
        r = (r << 1) | (b & 1)
        b >>= 1
    return r


def mirror_tile(t32):
    """Espelha um tile 4bpp horizontalmente (copyMirroredTiles...:
    inverte os bits de cada byte)."""
    return bytes(revbits(b) for b in t32)


def get_tiles(labels, mem, label, ntiles, mirror=False):
    off = labels[label]
    out = []
    for t in range(ntiles):
        data = bytes(mem.get(off + t * 32 + k, 0) for k in range(32))
        if mirror:
            data = mirror_tile(data)
        out.append(data)
    return out


def render_cell(tiles, pieces, anchor, cell=32):
    """pieces: [(x, y, tile_idx)]; tile 8x8. Retorna imagem RGBA cell x cell."""
    img = Image.new('RGBA', (cell, cell), (0, 0, 0, 0))
    pal_rgb = [sms_rgb(b) for b in PAL_SPR]
    for (x, y, ti) in pieces:
        tp = decode_tile32(tiles[ti])
        for r in range(8):
            for c in range(8):
                v = tp[r][c]
                if v == 0:
                    continue
                px, py = anchor[0] + x + c, anchor[1] + y + r
                if 0 <= px < cell and 0 <= py < cell:
                    img.putpixel((px, py), pal_rgb[v] + (255,))
    return img


def main():
    labels_d, mem_d = parse_asm(os.path.join(ORIG, 'data.asm'))
    labels_g, mem_g = parse_asm(os.path.join(ORIG, 'graphics', 'tiles.asm'))

    # ---- tiles
    brace_tiles = get_tiles(labels_d, mem_d, 'tiles_alexStates', 3)
    brace_tiles.append(get_tiles(labels_d, mem_d, '_DATA_170F1_', 1,
                                 mirror=True)[0])
    life_tiles = get_tiles(labels_d, mem_d, '_DATA_17191_', 4)
    ghost_tiles = get_tiles(labels_g, mem_g, '_DATA_1EFC9_', 7)
    ghost_tiles_m = [mirror_tile(t) for t in ghost_tiles]
    # Onda de choque: no original, ao sair do mapa com o bracelete ativo,
    # _DATA_1C3A9_ (1 tile) vai para VRAM $6200 = tile $10, e uma copia
    # espelhada vai para $6220 = tile $11 (map.asm:130-140). O descritor
    # $8093 (onda para a ESQUERDA, vel. $FC00) usa o tile $10 e o $8098
    # (onda para a DIREITA, vel. $0400) usa o tile $11 (_LABEL_48C5_).
    # Ou seja: o tile base e o da ESQUERDA, e o espelhado e o da DIREITA.
    shock_l = get_tiles(labels_g, mem_g, '_DATA_1C3A9_', 1)[0]
    shock_r = mirror_tile(shock_l)

    pal_rgb = [sms_rgb(b) for b in PAL_SPR]
    pal_index = {c: i for i, c in enumerate(pal_rgb)}

    # ---- res/items.png (grade 4x2, celulas 32x32)
    sheet = Image.new('P', (128, 64))
    sheet.putpalette([c for rgb in pal_rgb for c in rgb] + [0] * (256 * 3 - 48))

    def put(cell_x, cell_y, img):
        for y in range(32):
            for x in range(32):
                px = img.getpixel((x, y))
                if px[3] == 0:
                    continue
                sheet.putpixel((cell_x * 32 + x, cell_y * 32 + y),
                               pal_index[px[:3]])

    frames = [
        # (celula, tiles, pieces, anchor)
        ((0, 0), brace_tiles,
         [(0, 0, 0), (8, 0, 1), (0, 8, 2), (8, 8, 3)], (8, 8)),
        ((1, 0), life_tiles,
         [(0, 0, 0), (8, 0, 1), (0, 8, 2), (8, 8, 3)], (8, 8)),
        ((2, 0), ghost_tiles,
         [(1, 0, 0), (9, 0, 1), (2, 8, 2), (10, 8, 3)], (8, 8)),
        ((3, 0), ghost_tiles,
         [(0, 0, 4), (8, 0, 1), (1, 8, 5), (9, 8, 6)], (8, 8)),
        ((0, 1), ghost_tiles_m,
         [(7, 0, 0), (-1, 0, 1), (6, 8, 2), (-2, 8, 3)], (8, 8)),
        ((1, 1), ghost_tiles_m,
         [(8, 0, 4), (0, 0, 1), (7, 8, 5), (-1, 8, 6)], (8, 8)),
        ((2, 1), [shock_r], [(12, 12, 0)], (0, 0)),
        ((3, 1), [shock_l], [(12, 12, 0)], (0, 0)),
    ]
    names = ['bracelete', 'vida', 'fantasma_esq0', 'fantasma_esq1',
             'fantasma_dir0', 'fantasma_dir1', 'shock_dir', 'shock_esq']
    for (cx, cy), tiles, pieces, anchor in frames:
        img = render_cell(tiles, pieces, anchor)
        put(cx, cy, img)
        # bbox da arte (p/ conferir ancora/caixa de colisao)
        xs = [x for y in range(32) for x in range(32)
              if img.getpixel((x, y))[3]]
        ys = [y for y in range(32) for x in range(32)
              if img.getpixel((x, y))[3]]
        print('  frame %-14s celula (%d,%d) bbox x %d..%d y %d..%d'
              % (names[cx + cy * 4], cx, cy, min(xs), max(xs), min(ys), max(ys)))
    out = os.path.join(ROOT, 'res', 'items.png')
    sheet.save(out)
    print('  res/items.png escrito (128x64, 8 frames)')

    # ---- res/bracelet_icon.png (16x16, paleta do mapa)
    # Paleta de SPRITES do menu de pausa (pauseMenuPalette, map.asm:
    # 589-591, segunda metade): o attr $E8 dos tiles do icone tem o
    # bit 3 ligado = paleta de sprites, nao a de fundo. (Com a paleta
    # de fundo o icone saia verde/amarelo; no original ele e igual ao
    # bracelete em jogo: anel branco, vermelho e amarelo.)
    with open(os.path.join(ORIG, 'engine', 'states', 'map', 'map.asm')) as f:
        txt = f.read()
    m = re.search(r'pauseMenuPalette:\s*\.db\s+([^\n]+(?:\n\.db\s+[^\n]+)?)', txt)
    pal_bytes = [int(t[1:], 16) for t in re.split(r'[,\s]+', m.group(1))
                 if t.startswith('$')]
    assert len(pal_bytes) == 32, len(pal_bytes)
    pal_pause = [sms_rgb(b) for b in pal_bytes[16:]]
    # Paleta da tela do mapa (res/map_screen.png).
    map_img = Image.open(os.path.join(ROOT, 'res', 'map_screen.png'))
    pal_map = [tuple(map_img.getpalette()[i * 3:i * 3 + 3]) for i in range(16)]

    def nearest(rgb):
        return min(range(16),
                   key=lambda i: sum((a - b) ** 2
                                     for a, b in zip(rgb, pal_map[i])))

    icon = Image.new('P', (16, 16), 0)
    icon.putpalette([v for c in pal_map for v in c] + [0] * (256 * 3 - 48))
    # tiles [0],[1],[2],[2] de tiles_alexStates, posicoes (0,0),(8,0),
    # (0,8),(8,8); o ultimo vai ESPELHADO na horizontal (attr $EA =
    # $E8 + bit 1 de flip), fechando o anel igual ao item em jogo.
    for (x, y, ti, flip) in [(0, 0, 0, False), (8, 0, 1, False),
                             (0, 8, 2, False), (8, 8, 2, True)]:
        tile = mirror_tile(brace_tiles[ti]) if flip else brace_tiles[ti]
        tp = decode_tile32(tile)
        for r in range(8):
            for c in range(8):
                v = tp[r][c]
                if v == 0:
                    continue
                icon.putpixel((x + c, y + r), nearest(pal_pause[v]))
    out2 = os.path.join(ROOT, 'res', 'bracelet_icon.png')
    icon.save(out2)
    used = sorted(set(icon.getdata()))
    print('  res/bracelet_icon.png escrito (16x16, indices da paleta do mapa: %s)'
          % used)
    print('  cores do icone:', [pal_map[i] for i in used if i != 0])

    # ---- res/po_icon.png: icone do po de teleporte no mapa.
    # Pareamento invertido de copyPauseItemsToNametable: a flag do
    # po (indice 4) usa moonstoneMedallionPauseDrawEntry, slot
    # _RAM_CCEC_ (linha 19, colunas 22-23), tiles $CE,$CE(flip),$CF,
    # $D0 attr $A8. No mapa, tiles_magicCapsules vai p/ VRAM $5980
    # (tile $CC), entao sao os tiles [2],[2]espelhado,[3],[4].
    po_tiles = get_tiles(labels_d, mem_d, 'tiles_magicCapsules', 5)
    icon = Image.new('P', (16, 16), 0)
    icon.putpalette([v for c in pal_map for v in c] + [0] * (256 * 3 - 48))
    for (x, y, ti, flip) in [(0, 0, 2, False), (8, 0, 2, True),
                             (0, 8, 3, False), (8, 8, 4, False)]:
        tile = mirror_tile(po_tiles[ti]) if flip else po_tiles[ti]
        tp = decode_tile32(tile)
        for r in range(8):
            for c in range(8):
                v = tp[r][c]
                if v == 0:
                    continue
                icon.putpixel((x + c, y + r), nearest(pal_pause[v]))
    out3 = os.path.join(ROOT, 'res', 'po_icon.png')
    icon.save(out3)
    print('  res/po_icon.png escrito (16x16)')

    # ---- defines ITEM_* em src/sprites_data.h (o extract.py reescreve
    # esse arquivo sem os itens; por isso eles vivem aqui, e o workflow
    # roda items.py depois do extract.py). Idempotente: substitui a
    # seção antiga ou insere antes do #endif.
    item_defs = ('\n/* Itens (res/items.png, gerado por tools/items.py) */\n'
                 + ''.join('#define ITEM_%s %d\n' % (n.upper(), i)
                           for i, n in enumerate(names)))
    hdr = os.path.join(ROOT, 'src', 'sprites_data.h')
    with open(hdr) as f:
        txt = f.read()
    start = txt.find('/* Itens')
    if start >= 0:
        end = txt.find('#endif', start)
        txt = txt[:start] + item_defs.lstrip('\n') + '\n' + txt[end:]
    else:
        txt = txt.replace('#endif\n', item_defs + '\n#endif\n', 1)
    with open(hdr, 'w') as f:
        f.write(txt)
    print('  src/sprites_data.h: defines ITEM_* atualizados')


if __name__ == '__main__':
    main()
