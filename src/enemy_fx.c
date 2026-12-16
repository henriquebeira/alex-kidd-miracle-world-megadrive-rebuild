#include "enemies_internal.h"

typedef struct {
    pos_t x, y;
    s16 vx, vy;
    u16 ativo;
    u16 fumaca;
    Sprite *spr;
} Debris;

static Debris debris[16];

static void debrisSpawn(s16 mx, s16 my)
{
    static const s16 v[4][2] = {{-128, -128}, {-128, 128}, {128, -128}, {128, 128}};
    u16 i, n = 0;

    for (i = 0; i < 16 && n < 4; i++)
    {
        Debris *d = &debris[i];
        if (d->ativo) continue;
        d->x = ((pos_t)(mx + (n & 1) * 8)) << 8;
        d->y = ((pos_t)(my + (n >> 1) * 8)) << 8;
        d->vx = v[n][0];
        d->vy = v[n][1];
        d->fumaca = 0;
        d->ativo = 40;
        if (d->spr) { SPR_releaseSprite(d->spr); d->spr = NULL; }
        d->spr = SPR_addSprite(&spr_debris, -32, -32, TILE_ATTR(PAL2, 0, 0, 0));
        n++;
    }
}

void fumacaSpawn(s16 mx, s16 my)
{
    u16 i;
    for (i = 0; i < 16; i++)
    {
        Debris *d = &debris[i];
        if (d->ativo) continue;
        d->x = ((pos_t)(mx - 4)) << 8;
        d->y = ((pos_t)(my - 4)) << 8;
        d->vx = 0;
        d->vy = 0;
        d->fumaca = 1;
        d->ativo = 32;
        if (d->spr) { SPR_releaseSprite(d->spr); d->spr = NULL; }
        d->spr = SPR_addSprite(&spr_fumaca, -32, -32, TILE_ATTR(PAL2, 0, 0, 0));
        if (d->spr) SPR_setVisibility(d->spr, VISIBLE);
        return;
    }
}

void debrisUpdate(s16 camX, s16 camY)
{
    u16 i;
    for (i = 0; i < 16; i++)
    {
        Debris *d = &debris[i];
        if (!d->ativo) continue;
        d->ativo--;
        if (!d->fumaca) d->vy += 0x30;
        d->x += d->vx;
        d->y += d->vy;
        if (d->spr)
        {
            if (d->ativo == 0) SPR_setVisibility(d->spr, HIDDEN);
            else
            {
                SPR_setVisibility(d->spr, VISIBLE);
                SPR_setPosition(d->spr, pos_px(d->x) - camX,
                                pos_px(d->y) - camY - 4 + WIN_OFF_Y);
            }
        }
    }
}

void blocoQuebradoEfeito(s16 mx, s16 my, u8 tile, Jogador *jog, u8 viaOnda)
{
    static const u8 ciclo[3] = {ITEM_TIPO_VIDA, ITEM_TIPO_BRACELETE, ITEM_TIPO_FANTASMA};

    debrisSpawn(mx * 8, my * 8);
    if (tile == QBOX_TILE_TOP3)
    {
        dinheiroSpawn(mx * 8, my * 8);
    }
    else if (tile == QBOX_TILE_TOP1)
    {
        if (!viaOnda) jog->timer_tremendo = 128;
    }
    else if (tile == QBOX_TILE_TOP2)
    {
        u8 tipo = ciclo[jog->indice_caixa % 3];
        jog->indice_caixa++;
        if (tipo == ITEM_TIPO_FANTASMA)
            fantasmaSpawnExterno(mx * 8, my * 8);
        else
            itemSpawn(tipo, mx * 8, my * 8);
    }
    else if (tile == 53)
    {
        dinheiroSpawn(mx * 8, my * 8);
    }
}
