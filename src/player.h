#ifndef PLAYER_H
#define PLAYER_H

#include <genesis.h>

/* Posição: 16 bits com 8 bits fracionários (pixels x256), como no original SMS.
 * NÃO usar FIX32 do port antigo sem revisar: os números da física SMS
 * (ex.: moto vel. máx. $0400 = 4,0 px/frame) são neste formato. */
typedef s16 pos_t; /* x256 */

typedef enum {
    ALEX_NORMAL = 0,
    ALEX_NADANDO,
    ALEX_RIDING_MOTORCYCLE = 0x08, /* igual ao original */
    ALEX_NO_AR = 0x09
} EstadoAlex;

typedef struct {
    pos_t x, y;
    s16 vel_x, vel_y;
    EstadoAlex estado;
    u16 dinheiro;
    u8 tem_moto;
    u8 no_chao;
    u8 na_agua;
    u8 olhando_esquerda;
    u16 timer_invencivel;
} Jogador;

void jogadorInit(Jogador *jog);
void jogadorUpdate(Jogador *jog, u16 botoes, u16 botoes_novos);

#endif
