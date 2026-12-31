#ifndef PLAYER_INTERNAL_H
#define PLAYER_INTERNAL_H

#include "player.h"

void playerProcessarCombate(Jogador *jog, u16 botoes_novos);
void playerAtualizarFisica(Jogador *jog, u16 botoes, u16 botoes_novos);
void playerFisicaReset(void);

#endif
