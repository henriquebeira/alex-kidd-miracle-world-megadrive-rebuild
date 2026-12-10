#ifndef PLAYER_H
#define PLAYER_H

#include <genesis.h>

/* Posição: 32 bits com 8 bits fracionários (pixels x256), como no original
 * SMS. 32 bits porque o mapa tem 768x1920 px (8.8 em 16 bits não cabe).
 * Velocidades são 16 bits no mesmo formato 8.8. */
typedef s32 pos_t;

/* Parte inteira (pixels) de uma posicao 8.8.
 * NAO escrever (s16)(p >> 8): o GCC -O1/-O2 otimiza isso para
 * `movew p+1` (word em endereco impar), que o 68000 nao aceita
 * (Address Error; no Mednafen le 0). Por bytes e seguro em qualquer
 * alinhamento; por isso a camera e o sprite do Alex ficavam em 0. */
static inline s16 pos_px(pos_t p)
{
    union { pos_t v; u8 b[4]; } u;
    u.v = p;
    return (s16)(((u16)u.b[1] << 8) | u.b[2]);
}

#define ALEX_W 12
#define ALEX_H 24

/* Física do original (constants/alex.asm), em 8.8. */
#define ALEX_ACCEL_CHAO 0x40
#define ALEX_ACCEL_AR 0x10
#define ALEX_VEL_MAX 0x200
#define ALEX_ATRITO_CHAO 0x20
#define ALEX_ATRITO_AR 0x08
#define ALEX_PULO_FORCA 0x200
#define ALEX_GRAVIDADE 0x40
#define ALEX_QUEDA_MAX 0x400
#define ALEX_PULO_TEMPO 22
#define ALEX_NADO_ACCEL 0x10
#define ALEX_NADO_MAX 0x100
#define ALEX_NADO_SOBE_ACCEL 0x20
#define ALEX_NADO_SOBE_MAX 0x180
#define ALEX_NADO_GRAVIDADE 0x10
#define ALEX_NADO_QUEDA_MAX 0x80
#define ALEX_SOCO_TEMPO 10

typedef enum {
    ALEX_NORMAL = 0,
    ALEX_NADANDO = 1,
    ALEX_MORTO = 2
} EstadoAlex;

typedef struct {
    pos_t x, y; /* canto superior esquerdo da caixa 12x24, em 8.8 */
    s16 vel_x, vel_y;
    EstadoAlex estado;
    u16 dinheiro;
    u8 tem_moto;
    u8 no_chao;
    u8 na_agua;
    u8 olhando_esquerda;
    u8 agachado;
    u8 socando;
    u16 timer_soco;
    u16 timer_pulo;
    u16 timer_invencivel;
    u16 timer_morte;
    u8 frame_anim;
    u16 timer_anim;
} Jogador;

void jogadorInit(Jogador *jog);
void jogadorUpdate(Jogador *jog, u16 botoes, u16 botoes_novos);
/* Caixa do soco (em pixels, coordenadas do mapa). Retorna 1 se o soco
 * está ativo. Usado para quebrar blocos e matar inimigos. */
u8 jogadorCaixaSoco(Jogador *jog, s16 *x, s16 *y, s16 *w, s16 *h);

#endif
