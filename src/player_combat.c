#include "player_internal.h"
#include "level.h"
#include "enemies.h"
#include "resources.h"

u8 jogadorCaixaSoco(Jogador *jog, s16 *x, s16 *y, s16 *w, s16 *h)
{
    if (!jog->socando) return 0;
    if (jog->bracelete_ativo && !jog->na_agua) return 0;
    if (jog->olhando_esquerda)
        *x = pos_px(jog->x) - 16;
    else
        *x = pos_px(jog->x) + ALEX_W;
    *y = pos_px(jog->y) + 2;
    *w = 16;
    *h = 16;
    return 1;
}

static void socoQuebrar(Jogador *jog)
{
    s16 px, py, tx, ty, mx, my;
    u8 tile;
    if (!jog->socando) return;
    if (jog->bracelete_ativo && !jog->na_agua) return;

    px = pos_px(jog->x) + (jog->olhando_esquerda ? -7 : 23);
    py = pos_px(jog->y) + 12;
    tx = px >> 3;
    ty = py >> 3;
    if (!levelBreakableAt(tx, ty)) return;

    mx = tx & ~1;
    my = ty & ~1;
    tile = levelTileAt(mx, my);
    levelBreakMetatile(mx, my);
    blocoQuebradoEfeito(mx, my, tile, jog, 0);
    XGM2_playPCM(sfx_quebrar, sizeof(sfx_quebrar), SOUND_PCM_CH3);
}

void playerProcessarCombate(Jogador *jog, u16 botoes_novos)
{
    if ((botoes_novos & BUTTON_B) && !jog->socando && jog->timer_soco == 0 &&
        !jog->montado)
    {
        jog->socando = 1;
        jog->timer_soco = ALEX_SOCO_TEMPO;
        if (jog->bracelete_ativo && !jog->na_agua)
        {
            shockwaveSpawn(jog->olhando_esquerda
                               ? pos_px(jog->x) - 8 : pos_px(jog->x) + 16,
                           pos_px(jog->y) + 8, jog->olhando_esquerda);
            XGM2_playPCM(sfx_onda, sizeof(sfx_onda), SOUND_PCM_CH2);
        }
        else
        {
            XGM2_playPCM(sfx_soco, sizeof(sfx_soco), SOUND_PCM_CH2);
            socoQuebrar(jog);
        }
    }

    if (jog->timer_soco > 0)
    {
        jog->timer_soco--;
        if (jog->timer_soco == 0) jog->socando = 0;
    }
}
