#ifndef GAMEPLAY_H
#define GAMEPLAY_H

#include <genesis.h>

void cameraSync(void);
void cameraReset(void);
void cameraUpdate(void);
void alexSpriteUpdate(void);
void startLevel(u8 fase, u8 novoJogo);
void gameplayUpdate(u16 botoes, u16 botoes_novos);

#endif
