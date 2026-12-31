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
    /* Bonus da ilha comeca na tela 6 (piramide, x=1280): a camera
     * nao pode mostrar a tela 5 (caverna do fim da ilha normal),
     * que nao existe na area bonus/secreta do original. */
    if (lvl_atual == 4 && bonusIlha && tx < 1280) tx = 1280;
    if (lvl_atual == 17) tx = 0; /* mapa 256px: camera X travada, sem faixa azul */
    else if (tx > CAM_MAX_X) tx = CAM_MAX_X;
    if (ty < 0) ty = 0;
    /* Na secreta a camera nao sobe p/ a parte de cima da fase. */
    if (lvl_atual == 3 && secretaAtiva && ty < 96) ty = 96;
    if (ty > CAM_MAX_Y) ty = CAM_MAX_Y;
    if (lvl_atual == 17) ty = (craggEtapa == 0) ? (ty > 176 ? 176 : ty) : (craggEtapa == 1 || craggEtapa == 3) ? 384 : 576;
    /* Fase 5 submersa: camera travada na tela de baixo. */
    if ((lvl_atual == 5 || lvl_atual == 9) && pos_px(jog.y) >= 192) ty = CAM_MAX_Y;
    if (lvl_atual == 2 || lvl_atual == 4) ty = 0;
    camX_fp = ((pos_t)tx << 8);
    camY_fp = ((pos_t)ty << 8);
    cameraSync();
}

void cameraUpdate(void)
{
    if (jog.estado == ALEX_MORTO) { cameraSync(); return; }
    s16 ax = pos_px(jog.x), ay = pos_px(jog.y);
    s16 camMaxX = (lvl_atual == 17) ? 0 : (lvl_atual != 1) ? CAM_MAX_X : ((camY >= CAM_Y_AGUA) ? CAM_MAX_X : 0);
    s16 alvoX = ax - 144, alvoY = ay - 96;
    if (alvoX < 0) alvoX = 0;
    if (lvl_atual == 4 && bonusIlha && alvoX < 1280) alvoX = 1280;
    if (alvoX > camMaxX) alvoX = camMaxX;
    if (jog.na_agua || lvl_atual == 11 || lvl_atual == 16 || lvl_atual == 13 || alvoX > camX) /* 13 reversa: camera volta p/ esquerda */ camX_fp = (pos_t)alvoX << 8; /* castelo: volta p/ esquerda/cima */
    if (lvl_atual != 2 && lvl_atual != 4)
    {
        if (alvoY < 0) alvoY = 0;
        if (lvl_atual == 3 && secretaAtiva && alvoY < 96) alvoY = 96;
        /* Fase 5 submersa: camera travada na tela de baixo,
         * sem subir p/ as telas de voo ao nadar p/ cima. */
        if ((lvl_atual == 5 || lvl_atual == 9) && ay >= 192) alvoY = CAM_MAX_Y;
        if (alvoY > CAM_MAX_Y) alvoY = CAM_MAX_Y;
        if (lvl_atual == 17) alvoY = (craggEtapa == 0) ? (alvoY > 176 ? 176 : alvoY) : (craggEtapa == 1 || craggEtapa == 3) ? 384 : 576;
        if (jog.na_agua || lvl_atual == 11 || lvl_atual == 16 || alvoY > camY) camY_fp = (pos_t)alvoY << 8;
    }
    cameraSync();
}

void goalSpriteUpdate(void)
{
    if (!sprGoal) return;
    if (!goalVisible || lvl_atual == 2 || lvl_atual == 7 || lvl_atual == 10 || lvl_atual == 11 || lvl_atual == 15 || lvl_atual == 16 || lvl_atual == 17 ||
        (lvl_atual == 3 && secretaAtiva))
    {
        SPR_setVisibility(sprGoal, HIDDEN);
        return;
    }

    /* Fase 5 tem dois onigiris: o do voo (tela 16) e o submerso
     * (tela 20); mostra o da parte onde a camera esta. */
    s16 gx = (lvl_atual == 5 && camY > 80) ? 4032 : (lvl_atual == 9 && camY > 80) ? 4000 : lvl_goal_x;
    s16 gy = (lvl_atual == 5 && camY > 80) ? 224 : (lvl_atual == 9 && camY > 80) ? 272 : lvl_goal_y;
    s16 sx = gx - camX;
    s16 sy = gy - camY + WIN_OFF_Y;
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
        if (sprBarreira) SPR_setVisibility(sprBarreira, HIDDEN);
        if (sprAlexSoco) SPR_setVisibility(sprAlexSoco, HIDDEN);
        /* Morte de Peticopter (ex.: lama do Swamp): o sprite do
         * veiculo e separado do Alex/fantasma; sem esconder aqui
         * ele ficava parado no lugar da morte (Henrique, 22/12). */
        if (sprPeti) SPR_setVisibility(sprPeti, HIDDEN);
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

    /* Barreira da Capsula B (original entity0x08, descritor
     * $8CD2): arco ao redor do Alex, segue em x-4/y-3 enquanto
     * o timer ($04B0) dura. Celula 32x32 ancora (2,4). */
    if (sprBarreira)
    {
        if (jog.timer_capsula_b > 0 && jog.estado != ALEX_MORTO)
        {
            SPR_setPosition(sprBarreira, pos_px(jog.x) - camX - 6,
                            pos_px(jog.y) - camY - 7 + WIN_OFF_Y);
            SPR_setVisibility(sprBarreira, VISIBLE);
        }
        else
            SPR_setVisibility(sprBarreira, HIDDEN);
    }

    if (jog.voando)
    {
        SPR_setVisibility(sprAlex, HIDDEN);
        if (sprAlexSoco) SPR_setVisibility(sprAlexSoco, HIDDEN);
        if (sprPeti)
        {
            SPR_setAnimAndFrame(sprPeti, jog.olhando_esquerda ? 2 : 1,
                                jog.frame_anim & 3);
            SPR_setPosition(sprPeti, pos_px(jog.x) - camX - 8,
                            pos_px(jog.y) - camY + WIN_OFF_Y);
            SPR_setVisibility(sprPeti, VISIBLE);
        }
        return;
    }
    if (sprPeti) SPR_setVisibility(sprPeti, HIDDEN);
    if (jog.barco)
        frame = jog.no_chao ? (ALEX_BOAT0 + (jog.frame_anim & 1)) : ALEX_BOAT_AIR;
    else if (jog.montado)
        frame = jog.no_chao ? (ALEX_MOTO0 + (jog.frame_anim & 1)) : ALEX_MOTO_AIR;
    else if (jog.socando && jog.na_agua && sprAlexSoco)
    {
        SPR_setVisibility(sprAlex, HIDDEN);
        SPR_setAnimAndFrame(sprAlexSoco, 0, 0);
        SPR_setHFlip(sprAlexSoco, jog.olhando_esquerda);
        /* Corpo parado igual ao quadro de nado (original _DATA_8E5E_:
         * mesmos tiles do corpo + tile do punho); so o punho sai.
         * Antes -16/-8 deslocava o corpo inteiro p/ tras/cima. */
        SPR_setPosition(sprAlexSoco, pos_px(jog.x) - camX - 8, pos_px(jog.y) - camY - 4 + WIN_OFF_Y);
        SPR_setVisibility(sprAlexSoco, VISIBLE);
        return;
    }
    else if (jog.subindo_escada)
    {
        static const u8 escadaFrames[4] = { ALEX_CLIMB0, ALEX_CLIMB1, ALEX_CLIMB0, ALEX_CLIMB2 };
        frame = escadaFrames[jog.frame_anim & 3]; /* de costas, _DATA_9188_ */
    }
    else if (jog.na_agua)
    {
        /* Original updateAlexSwiming: segurar o botao 1 (C)
         * troca o timer da animacao de $14 p/ $0A (2x). */
        u8 f = (botoesAtual & (BUTTON_UP | BUTTON_C)) ? ((jog.timer_anim >> 3) & 1) : ((jog.timer_anim >> 4) & 1);
        frame = jog.olhando_esquerda ? (f ? ALEX_SWIM_L1 : ALEX_SWIM_L0) : (f ? ALEX_SWIM_R1 : ALEX_SWIM_R0);
    }
    else if (jog.caindo_veiculo && !jog.no_chao) frame = ALEX_FALL; /* _DATA_9122_: de frente, bracos p/ cima */
    else if (jog.socando) frame = jog.olhando_esquerda ? ALEX_PUNCH_L : ALEX_PUNCH_R; /* inclusive voando de bengala (original punch) */
    else if (jog.timer_bastao) { frame = ALEX_IDLE_R; hflip = jog.olhando_esquerda; } /* bengala: idle em pe voando; roupa pisca magenta/branco */
    else if (jog.agachado) frame = jog.olhando_esquerda ? ALEX_CROUCH_L : ALEX_CROUCH_R;
    else if (!jog.no_chao) frame = jog.olhando_esquerda ? ALEX_AIR_L : ALEX_AIR_R;
    else if (jog.vel_x != 0)
        /* Ciclo original 0,1,0,2 (m445) */
        frame = (jog.olhando_esquerda ? ALEX_WALK_L0 : ALEX_WALK_R0) +
                ((jog.frame_anim == 3) ? 2 : (jog.frame_anim & 1));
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
    char buf[16], dig[8];
    u16 i = 0, k;
    if (estado != ESTADO_LOJA) return;
    if (jog.dinheiro == hudDinheiro) return;
    hudDinheiro = jog.dinheiro;

    buf[i++] = '#';
    buf[i++] = ' ';
    numPad(jog.dinheiro, 6, dig);
    for (k = 0; k < 6; k++) buf[i++] = dig[k];
    buf[i] = 0;

    VDP_fillTileMapRect(BG_B, TILE_ATTR_FULL(PAL3, TRUE, FALSE, FALSE, TILE_USER_INDEX + 801), 4, 24, 10, 1);
    /* Simbolo do dinheiro (baum) exato do original: tile $FF da loja
       (_DATA_17291_ em akmw_orig/src/data.asm, carregado em $5FE0),
       branco sobre o azul da loja; fecha embaixo com $3C. */
    {
        static const u8 baum[8] = { 0x00, 0x66, 0xFF, 0x66, 0xFF, 0x66, 0x66, 0x3C };
        u32 tileBaum[8];
        u16 r, s;
        for (r = 0; r < 8; r++)
        {
            u32 row = 0;
            for (s = 0; s < 8; s++)
                row |= (u32)(((baum[r] >> (7 - s)) & 1) ? 0xF : 0x2) << ((7 - s) * 4);
            tileBaum[r] = row;
        }
        VDP_loadTileData(tileBaum, TILE_USER_INDEX + 994, 1, CPU);
        VDP_setTileMapXY(BG_B, TILE_ATTR_FULL(PAL3, TRUE, FALSE, FALSE, TILE_USER_INDEX + 994), 5, 24);
    }
    for (k = 1; buf[k]; k++)
    {
        u8 c = (u8)buf[k];
        u16 idx = (c >= 32 && c < 128) ? (c - 32) : 0;
        VDP_setTileMapXY(BG_B, TILE_ATTR_FULL(PAL3, TRUE, FALSE, FALSE, TILE_USER_INDEX + 898 + idx), 5 + k, 24);
    }
}
