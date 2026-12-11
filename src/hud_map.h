#ifndef HUD_MAP_H
#define HUD_MAP_H

#include "game_state.h"

void hudResetCache(void);
void hudDraw(void);
void showMap(void);
void mapUpdate(u16 botoes, u16 botoes_novos);

#endif
