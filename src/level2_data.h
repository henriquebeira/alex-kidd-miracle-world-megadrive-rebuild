/* Gerado por tools/extract.py a partir de lhsazevedo/akmw.
 * Fase 2: Mt. Eternal parte 2. Mapa 576x24 tiles
 * (18 telas em fila horizontal, scroll so p/ direita).
 * Spawn: (32,136) (startingPositions.asm $20,$88).
 * Loja: tenda na tela 1, porta em x~96 (shopDoorsConfigs
 * offset $60). Objetivo: Gooseka na tela 18 (4528,128).
 * Atributo por tile: bit7 solido, bit6 quebravel, bit5 porta.
 * Os arrays ficam em level2_data.c (extern aqui).
 */
#ifndef LEVEL2_DATA_H
#define LEVEL2_DATA_H

#include <genesis.h>
#include "level1_data.h" /* EntidadeSpawn */

#define LEVEL2_W 576
#define LEVEL2_H 24
#define LEVEL2_SPAWN_X 32
#define LEVEL2_SPAWN_Y 136
extern const u8 level2_tiles[13824];
extern const u8 level2_attrs[13824];
/* tipos: 6=escorpiao, 7=sapo, 8=Gooseka (objetivo) */
extern const EntidadeSpawn level2_entidades[36];

#endif
