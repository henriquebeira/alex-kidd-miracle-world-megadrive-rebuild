#include "player_internal.h"
#include "level.h"
#include "enemies.h"
#include "resources.h"

static s16 abs16(s16 v)
{
    return (v < 0) ? -v : v;
}

static void destruirMoto(Jogador *jog)
{
    jog->montado = 0;
    jog->tem_moto = 0;
    jog->vel_x = -0x100;
    jog->vel_y = -0x280;
    jog->no_chao = 0;
    jog->timer_invencivel = 60;
    XGM2_playPCM(sfx_quebrar, sizeof(sfx_quebrar), SOUND_PCM_CH3);
}

static void processarColisaoMoto(Jogador *jog, s16 ax, s16 ay)
{
    static const s16 frente[2][2] = { {24, 4}, {24, 18} };
    u8 k;

    if (!jog->montado) return;

    if (jog->na_agua)
    {
        destruirMoto(jog);
        return;
    }

    for (k = 0; k < 2 && jog->montado; k++)
    {
        s16 fx = ax + frente[k][0];
        s16 fy = ay + frente[k][1];
        u8 attr = levelAttrAt(fx >> 3, fy >> 3);
        if ((attr & 0xC0) == 0xC0)
        {
            s16 mx = (fx >> 3) & ~1;
            s16 my = (fy >> 3) & ~1;
            u8 tile = levelTileAt(mx, my);
            levelBreakMetatile(mx, my);
            blocoQuebradoEfeito(mx, my, tile, jog, 0);
            XGM2_playPCM(sfx_quebrar, sizeof(sfx_quebrar), SOUND_PCM_CH3);
        }
        else if (attr & 0x80)
        {
            destruirMoto(jog);
            return;
        }
    }
}

static void atualizarVelocidades(Jogador *jog, u16 botoes, u16 botoes_novos, s16 ax, s16 ay)
{
    s16 accel, atrito, vel_max;

    jog->agachado = 0;
    if ((botoes & BUTTON_DOWN) && jog->no_chao && !jog->na_agua && !jog->socando &&
        !jog->montado)
        jog->agachado = 1;

    if (jog->na_agua)
    {
        accel = ALEX_NADO_ACCEL;
        atrito = ALEX_ATRITO_AR;
        vel_max = ALEX_NADO_MAX;
    }
    else if (jog->no_chao)
    {
        accel = ALEX_ACCEL_CHAO;
        atrito = ALEX_ATRITO_CHAO;
        vel_max = ALEX_VEL_MAX;
    }
    else
    {
        accel = ALEX_ACCEL_AR;
        atrito = ALEX_ATRITO_AR;
        vel_max = ALEX_VEL_MAX;
    }

    if (jog->montado)
    {
        jog->olhando_esquerda = 0;
        if (botoes & BUTTON_RIGHT)
        {
            jog->vel_x += 0x40;
            if (jog->vel_x > 0x400) jog->vel_x = 0x400;
        }
        else if (botoes & BUTTON_LEFT)
        {
            jog->vel_x -= 0x40;
            if (jog->vel_x < 0x100) jog->vel_x = 0x100;
        }
        else if (jog->vel_x < 0x100)
        {
            jog->vel_x = 0x100;
        }
    }
    else if (!jog->agachado && !jog->socando)
    {
        if (botoes & BUTTON_LEFT)
        {
            jog->vel_x -= accel;
            if (jog->vel_x < -vel_max) jog->vel_x = -vel_max;
            jog->olhando_esquerda = 1;
        }
        else if (botoes & BUTTON_RIGHT)
        {
            jog->vel_x += accel;
            if (jog->vel_x > vel_max) jog->vel_x = vel_max;
            jog->olhando_esquerda = 0;
        }
        else
        {
            if (jog->vel_x > 0)
            {
                jog->vel_x -= atrito;
                if (jog->vel_x < 0) jog->vel_x = 0;
            }
            else if (jog->vel_x < 0)
            {
                jog->vel_x += atrito;
                if (jog->vel_x > 0) jog->vel_x = 0;
            }
        }
    }
    else
    {
        if (jog->vel_x > 0)
        {
            jog->vel_x -= ALEX_ATRITO_CHAO;
            if (jog->vel_x < 0) jog->vel_x = 0;
        }
        else if (jog->vel_x < 0)
        {
            jog->vel_x += ALEX_ATRITO_CHAO;
            if (jog->vel_x > 0) jog->vel_x = 0;
        }
    }

    if (jog->na_agua)
    {
        if ((botoes & BUTTON_UP) &&
            levelWaterAtPx(ax + ALEX_W / 2, ay + 12))
        {
            jog->vel_y -= ALEX_NADO_SOBE_ACCEL;
            if (jog->vel_y < -ALEX_NADO_SOBE_MAX) jog->vel_y = -ALEX_NADO_SOBE_MAX;
        }
        else if (botoes & BUTTON_DOWN)
        {
            jog->vel_y += ALEX_NADO_SOBE_ACCEL;
            if (jog->vel_y > ALEX_NADO_SOBE_MAX) jog->vel_y = ALEX_NADO_SOBE_MAX;
        }
        else
        {
            if (lvl_atual == 1 && ay < WATER_LINE_Y - 4 &&
                jog->vel_y < 0)
            {
                jog->vel_y = 0;
                jog->y = (pos_t)(WATER_LINE_Y - 4) << 8;
            }
            if (jog->vel_y > -ALEX_NADO_QUEDA_MAX)
            {
                jog->vel_y -= ALEX_NADO_GRAVIDADE;
                if (jog->vel_y < -ALEX_NADO_QUEDA_MAX)
                    jog->vel_y = -ALEX_NADO_QUEDA_MAX;
            }
        }
        jog->no_chao = 0;
    }
    else
    {
        if ((botoes_novos & BUTTON_C) && jog->no_chao)
        {
            jog->vel_y = jog->montado
                ? (s16)(-0x240 - (jog->vel_x >> 1)) : -ALEX_PULO_FORCA;
            jog->timer_pulo = jog->montado ? 18 : ALEX_PULO_TEMPO;
            jog->no_chao = 0;
            XGM2_playPCM(sfx_pulo, sizeof(sfx_pulo), SOUND_PCM_CH1);
        }
        if ((botoes & BUTTON_C) && jog->timer_pulo > 0 && jog->vel_y < 0)
        {
            jog->vel_y = jog->montado
                ? (s16)(-0x240 - (jog->vel_x >> 1))
                : (s16)(-ALEX_PULO_FORCA + (abs16(jog->vel_x) >> 2));
            jog->timer_pulo--;
        }
        else
        {
            jog->timer_pulo = 0;
            jog->vel_y += ALEX_GRAVIDADE;
            if (jog->vel_y > ALEX_QUEDA_MAX) jog->vel_y = ALEX_QUEDA_MAX;
        }
    }
}

static void aplicarMovimentoEColisao(Jogador *jog, s16 ax, s16 ay)
{
    s32 nx, ny;
    s16 colW = jog->montado ? 24 : ALEX_W;

    nx = jog->x + jog->vel_x;
    {
        s16 nx_px = pos_px(nx);
        if (jog->vel_x > 0)
        {
            s16 rx = nx_px + colW + (jog->na_agua ? 6 : 0);
            s16 cy1 = jog->na_agua ? ay + 8 : ay + 2;
            s16 cy2 = jog->na_agua ? ay + 15 : ay + ALEX_H - 1;
            u8 hit1 = levelSolidAtPx(rx, cy1);
            u8 hit2 = levelSolidAtPx(rx, cy2);

            if (jog->na_agua && hit1 && !hit2)
                jog->y += 0x100;
            else if (jog->na_agua && hit2 && !hit1)
                jog->y -= 0x100;
            else if (hit1 || hit2)
            {
                nx = (((rx >> 3) << 3) - colW - (jog->na_agua ? 6 : 0)) << 8;
                jog->vel_x = 0;
            }
        }
        else if (jog->vel_x < 0)
        {
            s16 cy1 = jog->na_agua ? ay + 8 : ay + 2;
            s16 cy2 = jog->na_agua ? ay + 15 : ay + ALEX_H - 1;
            u8 hit1 = levelSolidAtPx(nx_px, cy1);
            u8 hit2 = levelSolidAtPx(nx_px, cy2);

            if (jog->na_agua && hit1 && !hit2)
                jog->y += 0x100;
            else if (jog->na_agua && hit2 && !hit1)
                jog->y -= 0x100;
            else if (hit1 || hit2)
            {
                nx = (((nx_px >> 3) + 1) << 3) << 8;
                jog->vel_x = 0;
            }
        }
    }

    if (lvl_atual == 1 && jog->vel_x > 0 && (ay + ALEX_H) < WATER_LINE_Y &&
        (ax + colW) <= SHAFT_RIGHT_X)
    {
        if (pos_px(nx) + colW > SHAFT_RIGHT_X)
        {
            nx = ((SHAFT_RIGHT_X - colW) << 8);
            jog->vel_x = 0;
        }
    }
    jog->x = nx;

    ax = pos_px(jog->x);
    ny = jog->y + jog->vel_y;
    {
        s16 ny_px = pos_px(ny);
        if (jog->vel_y > 0)
        {
            s16 alt = jog->na_agua ? 19 : ALEX_H;
            s16 by = ny_px + alt;
            if (levelSolidAtPx(ax + 2, by) || levelSolidAtPx(ax + colW - 2, by))
            {
                ny = (((by >> 3) << 3) - alt) << 8;
                jog->vel_y = 0;
                jog->no_chao = 1;
            }
            else
            {
                jog->no_chao = 0;
            }
        }
        else if (jog->vel_y < 0)
        {
            s16 topo = jog->na_agua ? ny_px + 4 : ny_px;
            if (levelSolidAtPx(ax + 2, topo) || levelSolidAtPx(ax + colW - 2, topo))
            {
                ny = ((((topo >> 3) + 1) << 3) - (jog->na_agua ? 4 : 0)) << 8;
                jog->vel_y = 0;
                jog->timer_pulo = 0;
            }
        }
    }
    jog->y = ny;

    if (jog->vel_y == 0 && !jog->na_agua)
    {
        ax = pos_px(jog->x);
        ay = pos_px(jog->y);
        if (!levelSolidAtPx(ax + 2, ay + ALEX_H + 1) &&
            !levelSolidAtPx(ax + colW - 2, ay + ALEX_H + 1))
            jog->no_chao = 0;
    }
}

void playerAtualizarFisica(Jogador *jog, u16 botoes, u16 botoes_novos)
{
    s16 ax = pos_px(jog->x);
    s16 ay = pos_px(jog->y);

    processarColisaoMoto(jog, ax, ay);
    atualizarVelocidades(jog, botoes, botoes_novos, ax, ay);
    aplicarMovimentoEColisao(jog, ax, ay);
}
