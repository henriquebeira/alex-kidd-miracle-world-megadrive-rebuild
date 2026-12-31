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
/* Caixa de dano: a do descritor original por estado
 * (jogadorCaixaDano, tabela _DATA_91D0_ do akmw). A antiga
 * 10x22 desde o canto da caixa 12x24 passava 6px abaixo do
 * sprite nadando (16px de altura visivel) e matava sem
 * encostar (foto do Henrique, m457). Terreno, coleta e pes
 * seguem 12x24. */

/* Física do original (constants/alex.asm), em 8.8. */
#define ALEX_ACCEL_CHAO 0x40
#define ALEX_ACCEL_AR 0x10
#define ALEX_VEL_MAX 0x200
#define ALEX_ATRITO_CHAO 0x20
#define ALEX_ATRITO_AR 0x08
#define ALEX_PULO_FORCA 0x200
#define ALEX_GRAVIDADE 0x40
#define ALEX_QUEDA_MAX 0x400
#define ALEX_PULO_TEMPO 28 /* original $16=22; +6 frames a 2px = +12px (metade do Alex), pedido do Henrique */
#define ALEX_NADO_ACCEL 0x10
#define ALEX_NADO_MAX 0x100
#define ALEX_NADO_SOBE_ACCEL 0x20
#define ALEX_NADO_SOBE_MAX 0x180
#define ALEX_NADO_GRAVIDADE 0x10
#define ALEX_NADO_QUEDA_MAX 0x100 /* empuxo sem direcao: bc=$FF00 no original */
#define ALEX_SOCO_TEMPO 10

/* Caixa "?": metatiles 1, 2 e 3 do original (tiles 1-12, attr $E0,
 * sólidos + quebráveis). Ao socar, o original usa
 * v_questionMarkBoxIndex sobre questionMarkBoxItems.asm (ciclo
 * [VIDA, BRACELETE, FANTASMA]); a fase 1 começa no índice 1, por
 * isso a 1ª caixa da fase 1 dá o bracelete. O tile do canto superior
 * esquerdo do metatile é 1, 5 ou 9. */
#define QBOX_TILE_TOP1 1
#define QBOX_TILE_TOP2 5
#define QBOX_TILE_TOP3 9
#define QBOX_INICIO_FASE1 1

typedef enum {
    ALEX_NORMAL = 0,
    ALEX_NADANDO = 1,
    ALEX_MORTO = 2
} EstadoAlex;

typedef struct {
    pos_t x, y; /* canto superior esquerdo da caixa 12x24, em 8.8 */
    s16 vel_x, vel_y;
    EstadoAlex estado;
    u32 dinheiro; /* BCD no original, teto 999999; aqui binário, teto 999999 */
    u16 vidas; /* vidas restantes; o HUD mostra 1 dígito (teto 9) */
    u16 tem_moto; /* comprou o Sukopako (original: v_alexActionState=7) */
    u16 montado;  /* pilotando a moto agora */
    u16 voando;   /* pilotando o Peticopter */
    u16 barco;    /* pilotando o barco (River) */
    u16 tem_po;   /* po de teleporte (v_hasTeleportPowder) */
    /* Bracelete (original: v_hasPowerBracelet): o Alex possui o
     * bracelete (ainda não usado). Sobrevive à morte (só o estado de
     * ação é resetado ao perder uma vida, baserom updateLifeLost). */
    u16 tem_bracelete;
    u16 tem_capsula; /* Capsula A (mini Alexes) */
    u16 tem_capsula_b; /* Capsula B (barreira) */
    u16 timer_capsula_b; /* barreira ativa: mata no contato */
    u16 tem_peticopter;
    u16 tem_bastao; /* Bastao de Voo (v_hasCaneOfFlight) */
    u16 tem_carta; /* carta p/ Nibana ($52 dado 2, v_hasLetterToNibana) */
    u16 tem_lua; /* Pedra da Lua ($52 dado 4, v_hasMoonstoneMedallion) */
    u16 tem_placa; /* placa de pedra ($52 dado 3, rei High Stone) */
    /* Bracelete ativo (original: v_alexActionState = $05,
     * ALEX_C054_POWER_BRACELET): o soco em terra dispara a onda de
     * choque em vez do soco corpo a corpo. Zera ao morrer e ao
     * entrar numa fase. */
    u16 bracelete_ativo;
    /* Índice da caixa "?" (original: v_questionMarkBoxIndex; a fase 1
     * começa em 1, questionMarkBoxIndexes.asm). */
    u16 indice_caixa;
    u16 no_chao;
    u16 na_agua;
    u16 olhando_esquerda;
    u16 agachado;
    u16 socando;
    u16 timer_soco;
    u16 timer_pulo;
    u16 timer_pedal; /* Peticopter: impulso de 7 frames por toque no C */
    u16 peti_anim_reset; /* Peticopter: frames/quadro da pedalada
                          * (original animationTimerResetValue) */
    u16 timer_invencivel;
    /* Po ativo (original: ALEX_C054_INVINCIBLE + v_invincibilityTimer
     * $05FF): separado do timer generico p/ so ele ciclar a cor da
     * roupa (paletteUpdaters.asm _LABEL_10B0_). */ 
    u16 timer_po_ativo;
    /* Bastao ativo (original: ALEX_C054_STATE_1 + invincibility
     * $05FF): voa com as setas a 1px/frame, balancando. */
    u16 timer_bastao;
    u16 timer_tremendo;
    u16 timer_morte;   /* congelamento pos-morte (30 frames) */
    u16 morte_sem_fantasma; /* caiu do mapa: sem animacao de fantasma */
    u16 subindo_escada; /* estado $0A do original (castelo) */
    u16 caindo_veiculo; /* perdeu Peticopter/barco: cai de frente (_DATA_9122_) */
    u16 timer_queda_som; /* frames restantes do $9B (3,30 s): pousar corta */
    u16 frame_anim;
    u16 timer_anim;
} Jogador;

void jogadorInit(Jogador *jog);
void jogadorUpdate(Jogador *jog, u16 botoes, u16 botoes_novos);
/* Caixa do soco (em pixels, coordenadas do mapa). Retorna 1 se o soco
 * está ativo. Usado para quebrar blocos e matar inimigos. */
u8 jogadorCaixaSoco(Jogador *jog, s16 *x, s16 *y, s16 *w, s16 *h);
/* Caixa que recebe dano (pixels, coordenadas do mapa), a do
 * descritor original do estado atual (_DATA_91D0_). */
void jogadorCaixaDano(Jogador *jog, s16 *x, s16 *y, s16 *w, s16 *h);

#endif
