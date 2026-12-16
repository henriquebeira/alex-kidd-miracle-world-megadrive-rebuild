#ifndef ENEMIES_H
#define ENEMIES_H

#include <genesis.h>
#include "player.h"

/* Tipos (ver level1_data.h/level2_data.h): 0=pássaro, 1=pássaro dir,
 * 2=peixe pequeno, 3=peixe assassino, 4=merman, 5=onigiri (objetivo),
 * 6=escorpião, 7=sapo, 8=Gooseka (objetivo). */
#define ENEMY_BIRD 0
#define ENEMY_BIRD_R 1
#define ENEMY_FISH 2
#define ENEMY_KILLER 3
#define ENEMY_MERMAN 4
#define ENEMY_SCORPION 6
#define ENEMY_FROG 7

#define MAX_ENEMIES 48

void inimigosInit(void);
void inimigosUpdate(Jogador *jog, s16 camX, s16 camY, u16 *score);
void inimigosRelease(void);
void inimigosSetVisible(u8 vis);
void dinheiroSpawn(s16 x, s16 y);
void fantasmaSpawnExterno(s16 mx, s16 my);

#define ITEM_TIPO_VIDA 0
#define ITEM_TIPO_BRACELETE 1
#define ITEM_TIPO_FANTASMA 2

void blocoQuebradoEfeito(s16 mx, s16 my, u8 tile, Jogador *jog, u8 viaOnda);
void shockwaveSpawn(s16 x, s16 y, u8 esquerda);

#endif
