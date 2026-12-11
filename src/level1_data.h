/* Gerado por tools/extract.py a partir de lhsazevedo/akmw.
 * Fase 1: Mt. Eternal parte 1. Mapa 96x240 tiles (3x10 telas).
 * Arranjo: coluna 0 = telas S0-S9 (topo->base, poço vertical);
 * telas S10, S11 à direita de S9 (área de água, linha 9).
 * Spawn: tela S0 (32,88) — igual ao original
 * (startingPositions.asm $20,$58); nasce em pé na
 * plataforma (topo y=112, linha 14).
 * Objetivo: onigiri em S11 (224,48) -> mapa (736,1776).
 * Atributo por tile: bit7 sólido, bit6 quebrável, bit5 porta.
 * Os arrays ficam em level1_data.c (extern aqui).
 */
#ifndef LEVEL1_DATA_H
#define LEVEL1_DATA_H

#include <genesis.h>

#define LEVEL1_W 96
#define LEVEL1_H 240
#define LEVEL1_SPAWN_X 32
#define LEVEL1_SPAWN_Y 88
extern const u8 level1_tiles[23040];
extern const u8 level1_attrs[23040];

typedef struct { u8 tipo; s16 x, y; } EntidadeSpawn;
/* tipos: 0=pássaro esq, 1=pássaro dir, 2=peixe pequeno,
 * 3=peixe assassino, 4=merman, 5=onigiri (objetivo) */
extern const EntidadeSpawn level1_entidades[21];

#endif
