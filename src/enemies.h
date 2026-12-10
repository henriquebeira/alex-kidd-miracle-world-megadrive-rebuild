#ifndef ENEMIES_H
#define ENEMIES_H

#include <genesis.h>
#include "player.h"

/* Tipos (ver level1_data.h): 0=pássaro, 1=pássaro dir, 2=peixe pequeno,
 * 3=peixe assassino, 4=merman, 5=onigiri (objetivo — não é inimigo). */
#define ENEMY_BIRD 0
#define ENEMY_BIRD_R 1
#define ENEMY_FISH 2
#define ENEMY_KILLER 3
#define ENEMY_MERMAN 4

#define MAX_ENEMIES 24

void inimigosInit(void);
void inimigosUpdate(Jogador *jog, s16 camX, s16 camY, u16 *score);
void inimigosRelease(void);

#endif
