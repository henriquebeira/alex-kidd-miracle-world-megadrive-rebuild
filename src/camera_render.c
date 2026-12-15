#include "screens.h"
#include "level.h"
#include "sprites_data.h"

#define CAM_X_DIR        136
#define CAM_X_ESQ        96
#define CAM_X_AGUA_DIR   128
#define CAM_X_AGUA_ESQ   80
#define CAM_Y_DESCE      80
#define CAM_Y_AGUA       1520

static void cameraSync(void)
{
    camX = pos_px(camX_fp);
    camY = pos_px(camY_fp);
}

void cameraReset(void)
{
    s16 tx = pos_px(jog.x) - 136;
    s16 ty = pos_px(jog.y) - 96;
    if (tx < 0) tx = 0;
    if (tx > CAM_MAX_X) tx = CAM_MAX_X;
    if (ty < 0) ty = 0;
    if (ty > CAM_MAX_Y) ty = CAM_MAX_Y;
    if (lvl_atual == 2) ty = 0;
    camX_fp = ((pos_t)tx << 8);
    camY_fp = ((pos_t)ty << 8);
    cameraSync();
}

void cameraUpdate(void)
{
    if (jog.estado == ALEX_MORTO)
    {
        cameraSync();
        return;
    }

    s16 ax = pos_px(jog.x);
    s16 ay = pos_px(jog.y);
    s16 sx = ax - camX;
    s16 sy = ay - camY + WIN_OFF_Y;
    s16 camMaxX = (lvl_atual == 2) ? CAM_MAX_X : ((camY >= CAM_Y_AGUA) ? CAM_MAX_X : 0);
    s16 limDir = jog.na_agua ? CAM_X_AGUA_DIR : CAM_X_DIR;
    s16 limEsq = jog.na_agua ? CAM_X_AGUA_ESQ : CAM_X_ESQ;

    if (jog.vel_x > 0 && sx >= limDir && camX < camMaxX)
    {
        pos_t passo_x = jog.vel_x;
        if (sx > limDir + 8) passo_x += (pos_t)(sx - (limDir + 8)) << 5;
        camX_fp += passo_x;
        if (camX_fp > ((pos_t)camMaxX << 8)) camX_fp = ((pos_t)camMaxX << 8);
    }
    else if (lvl_atual == 1 && jog.vel_x < 0 && sx < limEsq && camX > 0)
    {
        pos_t passo_x = jog.vel_x;
        if (sx < limEsq - 8) passo_x -= (pos_t)((limEsq - 8) - sx) << 5;
        camX_fp += passo_x;
        if (camX_fp < 0) camX_fp = 0;
    }

    if (lvl_atual == 1 && jog.vel_y > 0 && sy > (jog.na_agua ? 112 : CAM_Y_DESCE) && camY < CAM_MAX_Y)
    {
        pos_t passo_y = jog.vel_y;
        s16 ref_y = jog.na_agua ? 112 : 96;
        if (sy > ref_y) passo_y += (pos_t)(sy - ref_y) << 6;
        camY_fp += passo_y;
        if (camY_fp > ((pos_t)CAM_MAX_Y << 8)) camY_fp = ((pos_t)CAM_MAX_Y << 8);
    }

    if (lvl_atual == 1 && jog.na_agua && jog.vel_y < 0 && sy < 56 && camY > CAM_Y_AGUA)
    {
        camY_fp += jog.vel_y;
        if (camY_fp < ((pos_t)CAM_Y_AGUA << 8)) camY_fp = ((pos_t)CAM_Y_AGUA << 8);
    }

    cameraSync();
}

void goalSpriteUpdate(void)
{
    if (!sprGoal) return;
    if (!goalVisible || lvl_atual != 1)
    {
        SPR_setVisibility(sprGoal, HIDDEN);
        return;
    }

    s16 sx = lvl_goal_x - camX;
    s16 sy = lvl_goal_y - camY + WIN_OFF_Y;
    if (sx < -16 || sx >= 320 || sy < -16 || sy >= 224)
    {
        SPR_setVisibility(sprGoal, HIDDEN);
        return;
    }

    SPR_setPosition(sprGoal, sx, sy);
    SPR_setVisibility(sprGoal, VISIBLE);
}

void alexSpriteUpdate(void)
{
    s16 sx, sy, frame;
    u8 hflip = 0;

    if (!sprAlex) return;
    if (jog.estado == ALEX_MORTO)
    {
        if (sprAlexSoco) SPR_setVisibility(sprAlexSoco, HIDDEN);
        if (jog.morte_sem_fantasma) { SPR_setVisibility(sprAlex, HIDDEN); return; }
        sx = pos_px(jog.x) - camX - 8;
        sy = pos_px(jog.y) - camY - 4 + WIN_OFF_Y;
        SPR_setPosition(sprAlex, sx, sy);
        if (jog.timer_morte == 0)
        {
            static u8 f_frame = 0, f_timer = 0;
            if (++f_timer >= 5) { f_timer = 0; if (++f_frame >= 3) f_frame = 0; }
            frame = ALEX_DEAD0 + f_frame;
            SPR_setAnimAndFrame(sprAlex, frame >> 2, frame & 3);
            SPR_setHFlip(sprAlex, FALSE);
        }
        SPR_setVisibility(sprAlex, VISIBLE);
        return;
    }

    if (jog.montado)
        frame = jog.no_chao ? (ALEX_MOTO0 + (jog.frame_anim & 1)) : ALEX_MOTO_AIR;
    else if (jog.socando && jog.na_agua && sprAlexSoco)
    {
        SPR_setVisibility(sprAlex, HIDDEN);
        SPR_setAnimAndFrame(sprAlexSoco, 0, 0);
        SPR_setHFlip(sprAlexSoco, jog.olhando_esquerda);
        SPR_setPosition(sprAlexSoco, pos_px(jog.x) - camX - 16, pos_px(jog.y) - camY - 8 + WIN_OFF_Y);
        SPR_setVisibility(sprAlexSoco, VISIBLE);
        return;
    }
    else if (jog.na_agua)
    {
        u8 f = (botoesAtual & BUTTON_UP) ? ((jog.timer_anim >> 3) & 1) : ((jog.timer_anim >> 4) & 1);
        frame = jog.olhando_esquerda ? (f ? ALEX_SWIM_L1 : ALEX_SWIM_L0) : (f ? ALEX_SWIM_R1 : ALEX_SWIM_R0);
    }
    else if (jog.socando) frame = jog.olhando_esquerda ? ALEX_PUNCH_L : ALEX_PUNCH_R;
    else if (jog.agachado) frame = jog.olhando_esquerda ? ALEX_CROUCH_L : ALEX_CROUCH_R;
    else if (!jog.no_chao) frame = jog.olhando_esquerda ? ALEX_AIR_L : ALEX_AIR_R;
    else if (jog.vel_x != 0) frame = (jog.olhando_esquerda ? ALEX_WALK_L0 : ALEX_WALK_R0) + jog.frame_anim;
    else { frame = ALEX_IDLE_R; hflip = jog.olhando_esquerda; }

    if (sprAlexSoco) SPR_setVisibility(sprAlexSoco, HIDDEN);
    SPR_setAnimAndFrame(sprAlex, frame >> 2, frame & 3);
    SPR_setHFlip(sprAlex, hflip);
    sx = pos_px(jog.x) - camX - 8 + ((jog.timer_tremendo > 0) ? ((jog.timer_tremendo & 1) ? 1 : -1) : 0);
    sy = pos_px(jog.y) - camY - 4 + WIN_OFF_Y;
    SPR_setPosition(sprAlex, sx, sy);
    SPR_setVisibility(sprAlex, VISIBLE);
}

void hudDraw(void)
{
    char buf[40], dig[8];
    u16 i = 0;
    if (estado != ESTADO_LOJA) return;
    if (score == hudScore && jog.vidas == hudLives && jog.dinheiro == hudDinheiro) return;
    hudScore = score; hudLives = jog.vidas; hudDinheiro = jog.dinheiro;

    num6(score, dig);
    buf[i++] = 'S'; buf[i++] = 'C'; buf[i++] = 'O'; buf[i++] = 'R'; buf[i++] = 'E'; buf[i++] = ' ';
    for (u8 k = 0; k < 6; k++) buf[i++] = dig[k];
    buf[i++] = ' '; buf[i++] = ' ';
    buf[i++] = 'L'; buf[i++] = 'I'; buf[i++] = 'V'; buf[i++] = 'E'; buf[i++] = 'S'; buf[i++] = ' ';
    buf[i++] = (char)('0' + jog.vidas);
    buf[i++] = ' '; buf[i++] = ' '; buf[i++] = '$';
    num6(jog.dinheiro, dig);
    for (u8 k = 0; k < 6; k++) buf[i++] = dig[k];
    buf[i] = 0;
    VDP_drawTextBG(BG_B, buf, 1, 0);
}
