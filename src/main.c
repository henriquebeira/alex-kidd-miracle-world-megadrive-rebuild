/* AKMW Mega Drive — rebuild do zero. Marco 1: título + Parte 1 jogável.
 * Sem sprintf no loop, sem XGM2, sem stage select (não existe no original).
 * Posição 8.8 (32 bits). Um dono por paleta: PAL0 tiles, PAL1 Alex,
 * PAL2 inimigos, PAL3 texto do HUD. */
#include <genesis.h>
#include "level.h"
#include "player.h"
#include "enemies.h"
#include "palettes.h"
#include "sprites_data.h"

extern const SpriteDefinition spr_alex;
extern const TileSet ts_mt1;

/* Onigiri (objetivo): círculo branco 16x16, 4 tiles 8x8 (2x2).
 * Gerado por script: cada linha é um u32, pixel da esquerda no nibble alto. */
static const u32 goalTiles[32] = {
    0x00000000, 0x00000111, 0x00001111, 0x00011111,
    0x00111111, 0x01111111, 0x01111116, 0x01111166,
    0x00000000, 0x11100000, 0x11110000, 0x11111000,
    0x11111100, 0x11111110, 0x61111110, 0x66111110,
    0x01111166, 0x01111116, 0x01111111, 0x00111111,
    0x00011111, 0x00001111, 0x00000111, 0x00000000,
    0x66111110, 0x61111110, 0x11111110, 0x11111100,
    0x11111000, 0x11110000, 0x11100000, 0x00000000,
};

/* Paleta do texto (PAL3): branco nos índices 1 e 15. */
static const u16 pal_text[16] = {
    0x0000, 0x1CE7, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
    0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x1CE7,
};

typedef enum {
    ESTADO_TITULO,
    ESTADO_JOGANDO,
    ESTADO_FIM_FASE,
    ESTADO_FIM_JOGO
} EstadoJogo;

static EstadoJogo estado = ESTADO_TITULO;
static Jogador jog;
static Sprite *sprAlex = NULL;
static s16 camX = 0, camY = 0;
static u16 score = 0;
static u8 lives = 3;
static u8 goalVisible = 1;
static u16 hudScore = 0xFFFF;
static u8 hudLives = 0xFF;

/* Converte número em 6 dígitos decimais (sem sprintf, sem % ou /:
   a libgcc deste toolchain emite BSR.L 68020 em __divsi3/__modsi3,
   que trava o 68000). */
static void num6(u16 v, char *out)
{
    static const u16 pw[6] = {100000, 10000, 1000, 100, 10, 1};
    s16 i, d;
    for (i = 0; i < 6; i++)
    {
        d = 0;
        while (v >= pw[i])
        {
            v -= pw[i];
            d++;
        }
        out[i] = (char)('0' + d);
    }
    out[6] = 0;
}

static void hudDraw(void)
{
    char buf[24];
    char dig[8];
    u16 i;
    if (score == hudScore && lives == hudLives) return;
    hudScore = score;
    hudLives = lives;
    num6(score, dig);
    i = 0;
    buf[i++] = 'S'; buf[i++] = 'C'; buf[i++] = 'O'; buf[i++] = 'R'; buf[i++] = 'E';
    buf[i++] = ' ';
    buf[i++] = dig[0]; buf[i++] = dig[1]; buf[i++] = dig[2];
    buf[i++] = dig[3]; buf[i++] = dig[4]; buf[i++] = dig[5];
    buf[i++] = ' ';
    buf[i++] = ' ';
    buf[i++] = 'L'; buf[i++] = 'I'; buf[i++] = 'V'; buf[i++] = 'E'; buf[i++] = 'S';
    buf[i++] = ' ';
    buf[i++] = (char)('0' + lives);
    buf[i] = 0;
    VDP_drawTextBG(BG_B, buf, 1, 0);
}

static void cameraUpdate(void)
{
    s16 tx, ty;
    s16 ax = (s16)(pos_px(jog.x) + ALEX_W / 2);
    s16 ay = (s16)(pos_px(jog.y) + ALEX_H / 2);
    tx = ax - 160;
    ty = ay - 104;
    if (tx < 0) tx = 0;
    if (tx > CAM_MAX_X) tx = CAM_MAX_X;
    if (ty < 0) ty = 0;
    if (ty > CAM_MAX_Y) ty = CAM_MAX_Y;
    camX = tx;
    camY = ty;
}

static void alexSpriteUpdate(void)
{
    s16 sx, sy;
    s16 frame;
    u8 hflip = 0;

    if (!sprAlex) return;
    if (jog.estado == ALEX_MORTO)
    {
        SPR_setVisibility(sprAlex, HIDDEN);
        return;
    }

    if (jog.na_agua)
    {
        frame = jog.olhando_esquerda ? ALEX_AIR_L : ALEX_AIR_R;
    }
    else if (jog.socando)
    {
        frame = jog.olhando_esquerda ? ALEX_PUNCH_L : ALEX_PUNCH_R;
    }
    else if (jog.agachado)
    {
        frame = jog.olhando_esquerda ? ALEX_CROUCH_L : ALEX_CROUCH_R;
    }
    else if (!jog.no_chao)
    {
        frame = jog.olhando_esquerda ? ALEX_AIR_L : ALEX_AIR_R;
    }
    else if (jog.vel_x != 0)
    {
        if (jog.olhando_esquerda)
            frame = ALEX_WALK_L0 + jog.frame_anim;
        else
            frame = ALEX_WALK_R0 + jog.frame_anim;
    }
    else
    {
        frame = ALEX_IDLE_R;
        hflip = jog.olhando_esquerda;
    }

    /* O rescomp gera 4 animacoes de 4 frames (grade 4x4); o indice
     * plano vira anim = flat>>2, frame = flat&3 (sem divisao: o
     * __divsi3/__modsi3 do libgcc usa BSR.L de 68020 e crasha no 68000). */
    SPR_setAnimAndFrame(sprAlex, frame >> 2, frame & 3);
    SPR_setHFlip(sprAlex, hflip);
    sx = pos_px(jog.x) - camX - 8;
    sy = pos_px(jog.y) - camY - 4;
    SPR_setPosition(sprAlex, sx, sy);
    SPR_setVisibility(sprAlex, VISIBLE);
}

static void startLevel(void)
{
    s16 ctx, cty;
    levelReset();
    jogadorInit(&jog);
    inimigosInit();
    score = 0;
    lives = 3;
    goalVisible = 1;
    hudScore = 0xFFFF;
    hudLives = 0xFF;
    camX = 0;
    camY = 0;
    cameraUpdate();
    ctx = camX >> 3;
    cty = camY >> 3;
    levelDrawWindow(ctx, cty, goalVisible);
    VDP_setHorizontalScroll(BG_A, camX & 7);
    VDP_setVerticalScroll(BG_A, camY & 7);
    hudDraw();
    if (sprAlex) SPR_releaseSprite(sprAlex);
    sprAlex = SPR_addSprite(&spr_alex, 0, 0, TILE_ATTR(PAL1, 0, 0, 0));
    alexSpriteUpdate();
    estado = ESTADO_JOGANDO;
}

static void showTitle(void)
{
    VDP_clearPlane(BG_A, TRUE);
    VDP_clearPlane(BG_B, TRUE);
    VDP_setHorizontalScroll(BG_A, 0);
    VDP_setVerticalScroll(BG_A, 0);
    if (sprAlex)
    {
        SPR_releaseSprite(sprAlex);
        sprAlex = NULL;
    }
    inimigosRelease();
    VDP_drawText("ALEX KIDD", 14, 8);
    VDP_drawText("IN MIRACLE WORLD", 11, 10);
    VDP_drawText("MEGA DRIVE REBUILD", 10, 12);
    VDP_drawText("MARCO 1 - MT. ETERNAL 1", 8, 14);
    VDP_drawText("PRESS START", 14, 18);
    estado = ESTADO_TITULO;
}

int main(void)
{
    u16 botoes = 0, botoes_ant = 0, botoes_novos = 0;
    u16 timer_fim = 0;
    s16 ctx, cty, ltx, lty;

    VDP_setScreenWidth320();
    VDP_setScreenHeight224();
    SPR_init();

    PAL_setPalette(PAL0, pal_level1_bg, DMA);
    PAL_setPalette(PAL1, pal_level1_spr, DMA);
    PAL_setPalette(PAL2, pal_level1_spr, DMA);
    PAL_setPalette(PAL3, pal_text, DMA);
    VDP_setTextPalette(PAL3);

    VDP_loadTileSet(&ts_mt1, 0, DMA);
    VDP_loadTileData(goalTiles, GOAL_TILE_BASE, 4, DMA);

    showTitle();

    while (TRUE)
    {
        botoes = JOY_readJoypad(JOY_1);
        botoes_novos = botoes & (u16)~botoes_ant;
        botoes_ant = botoes;

        switch (estado)
        {
            case ESTADO_TITULO:
                if (botoes_novos & BUTTON_START)
                    startLevel();
                break;

            case ESTADO_JOGANDO:
                jogadorUpdate(&jog, botoes, botoes_novos);

                /* Morte: espera a animação, tira 1 vida, renasce ou fim. */
                if (jog.estado == ALEX_MORTO && jog.timer_morte == 0)
                {
                    if (lives > 0)
                    {
                        lives--;
                        hudDraw();
                    }
                    if (lives == 0)
                    {
                        VDP_drawText("GAME OVER", 15, 12);
                        timer_fim = 180;
                        estado = ESTADO_FIM_JOGO;
                    }
                    else
                    {
                        jogadorInit(&jog);
                        jog.timer_invencivel = 120;
                        cameraUpdate();
                        ctx = camX >> 3;
                        cty = camY >> 3;
                        levelDrawWindow(ctx, cty, goalVisible);
                    }
                }

                /* Caiu do mapa = morte. */
                if (pos_px(jog.y) > LEVEL_H_PX && jog.estado != ALEX_MORTO)
                {
                    jog.estado = ALEX_MORTO;
                    jog.timer_morte = 60;
                }

                cameraUpdate();
                ctx = camX >> 3;
                cty = camY >> 3;
                levelGetCamTile(&ltx, &lty);
                if (ctx != ltx || cty != lty)
                    levelDrawWindow(ctx, cty, goalVisible);
                VDP_setHorizontalScroll(BG_A, camX & 7);
                VDP_setVerticalScroll(BG_A, camY & 7);

                inimigosUpdate(&jog, camX, camY, &score);
                alexSpriteUpdate();
                hudDraw();

                /* Objetivo: onigiri. */
                if (goalVisible &&
                    pos_px(jog.x) < GOAL_X + 20 &&
                    pos_px(jog.x) + ALEX_W > GOAL_X - 4 &&
                    pos_px(jog.y) < GOAL_Y + 20 &&
                    pos_px(jog.y) + ALEX_H > GOAL_Y - 4)
                {
                    score += 1000;
                    goalVisible = 0;
                    hudDraw();
                    levelDrawWindow(ctx, cty, goalVisible);
                    VDP_drawText("STAGE CLEAR!", 14, 12);
                    timer_fim = 180;
                    estado = ESTADO_FIM_FASE;
                }
                break;

            case ESTADO_FIM_FASE:
                if (timer_fim > 0) timer_fim--;
                else showTitle();
                break;

            case ESTADO_FIM_JOGO:
                if (timer_fim > 0) timer_fim--;
                else showTitle();
                break;
        }

        SPR_update();
        SYS_doVBlankProcess();
    }

    return 0;
}
