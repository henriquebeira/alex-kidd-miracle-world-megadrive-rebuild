/* Gerado por tools/extract.py. Paletas SMS -> MD (RGB555).
 * PAL0 = tiles do nível 1; PAL1/PAL2 = sprites (mesmas cores
 * no SMS: Alex, inimigos e itens compartilham a paleta).
 * Os arrays ficam em palettes.c (extern aqui).
 */
#ifndef PALETTES_H
#define PALETTES_H

#include <genesis.h>

extern const u16 pal_level1_bg[16];
extern const u16 pal_level1_spr[16];
extern const u16 pal_level2_bg[16];

#endif
