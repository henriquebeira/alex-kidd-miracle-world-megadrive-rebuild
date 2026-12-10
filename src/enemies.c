/* Inimigos da fase 1 — valores do original.
 * Pássaro: voa para a esquerda a -0,5 px/frame ($FF80), vira ao bater na
 * parede, anima a cada 16 frames. Peixes nadam para a esquerda.
 * Merman fica parado e balança na água. Tocar um inimigo mata o Alex;
 * o soco mata o inimigo (+200 pontos). */
#include "enemies.h"
#include "level.h"
#include "sprites_data.h"

extern const SpriteDefinition spr_enemies;

typedef struct {
    pos_t x, y; /* canto superior esquerdo da célula 32x32, em 8.8 */
    pos_t baseY;
    s16 vel_x;
    u8 tipo;
    u8 ativo;
    u8 virado;
    u8 frame;
    u16 animTimer;
    Sprite *spr;
} Inimigo;

static Inimigo inimigos[MAX_ENEMIES];
static u16 inimigosCount = 0;

/* Âncora da célula e caixa de colisão (relativas à célula 32x32). */
static void enemyGeom(u8 tipo, s16 *anchorX, s16 *anchorY,
                      s16 *boxX, s16 *boxY, s16 *boxW, s16 *boxH)
{
    switch (tipo)
    {
        case ENEMY_FISH:
            *anchorX = 8; *anchorY = 8;
            *boxX = 8; *boxY = 9; *boxW = 16; *boxH = 14;
            break;
        case ENEMY_KILLER:
            *anchorX = 6; *anchorY = 4;
            *boxX = 6; *boxY = 4; *boxW = 24; *boxH = 16;
            break;
        case ENEMY_MERMAN:
            *anchorX = 4; *anchorY = 0;
            *boxX = 5; *boxY = 0; *boxW = 21; *boxH = 32;
            break;
        default: /* pássaro */
            *anchorX = 8; *anchorY = 4;
            *boxX = 8; *boxY = 4; *boxW = 24; *boxH = 16;
            break;
    }
}

static s16 enemyBaseFrame(u8 tipo)
{
    switch (tipo)
    {
        case ENEMY_FISH: return ENEMY_FISH_L0;
        case ENEMY_KILLER: return ENEMY_KILLER_L0;
        case ENEMY_MERMAN: return ENEMY_MERMAN_L0;
        default: return ENEMY_BIRD_L0;
    }
}

static u8 boxesOverlap(s16 ax, s16 ay, s16 aw, s16 ah,
                       s16 bx, s16 by, s16 bw, s16 bh)
{
    return (ax < bx + bw) && (ax + aw > bx) &&
           (ay < by + bh) && (ay + ah > by);
}

void inimigosInit(void)
{
    u16 i;
    inimigosCount = 0;
    for (i = 0; i < sizeof(level1_entidades) / sizeof(level1_entidades[0]); i++)
    {
        u8 tipo = level1_entidades[i].tipo;
        s16 ax, ay, bx, by, bw, bh;
        Inimigo *e;
        if (tipo > ENEMY_MERMAN) continue; /* onigiri não é inimigo */
        if (inimigosCount >= MAX_ENEMIES) break;
        e = &inimigos[inimigosCount];
        enemyGeom(tipo, &ax, &ay, &bx, &by, &bw, &bh);
        e->x = ((pos_t)(level1_entidades[i].x - ax)) << 8;
        e->y = ((pos_t)(level1_entidades[i].y - ay)) << 8;
        e->baseY = e->y;
        e->tipo = tipo;
        e->ativo = 1;
        e->virado = (tipo == ENEMY_BIRD_R) ? 1 : 0;
        e->frame = 0;
        e->animTimer = 0;
        switch (tipo)
        {
            case ENEMY_FISH: e->vel_x = -0x60; break;
            case ENEMY_KILLER: e->vel_x = -0xA0; break;
            case ENEMY_MERMAN: e->vel_x = 0; break;
            default: e->vel_x = (tipo == ENEMY_BIRD_R) ? 0x80 : -0x80; break;
        }
        e->spr = SPR_addSprite(&spr_enemies, -32, -32,
                               TILE_ATTR(PAL2, 0, 0, 0));
        if (e->spr)
        {
            s16 f = enemyBaseFrame(tipo);
            SPR_setAnimAndFrame(e->spr, f >> 2, f & 3);
            SPR_setHFlip(e->spr, e->virado);
            SPR_setVisibility(e->spr, HIDDEN);
        }
        inimigosCount++;
    }
}

void inimigosRelease(void)
{
    u16 i;
    for (i = 0; i < inimigosCount; i++)
    {
        if (inimigos[i].spr)
        {
            SPR_releaseSprite(inimigos[i].spr);
            inimigos[i].spr = NULL;
        }
    }
    inimigosCount = 0;
}

void inimigosUpdate(Jogador *jog, s16 camX, s16 camY, u16 *score)
{
    u16 i;
    s16 alexX = pos_px(jog->x);
    s16 alexY = pos_px(jog->y);
    s16 px, py, pw, ph;
    u8 socoAtivo = jogadorCaixaSoco(jog, &px, &py, &pw, &ph);

    for (i = 0; i < inimigosCount; i++)
    {
        Inimigo *e = &inimigos[i];
        s16 ax, ay, bx, by, bw, bh;
        s16 ex, ey;
        s16 sx, sy;
        u8 naTela;

        if (!e->ativo)
        {
            if (e->spr) SPR_setVisibility(e->spr, HIDDEN);
            continue;
        }

        ex = pos_px(e->x);
        ey = pos_px(e->y);
        naTela = (ex > camX - 64) && (ex < camX + 320 + 64) &&
                 (ey > camY - 64) && (ey < camY + 224 + 64);

        if (naTela)
        {
            e->animTimer++;
            enemyGeom(e->tipo, &ax, &ay, &bx, &by, &bw, &bh);

            if (e->tipo == ENEMY_MERMAN)
            {
                /* Balança na água (+-3 px). */
                e->y = e->baseY + (((e->animTimer >> 5) & 1) ? (-3 << 8) : 0);
            }
            else
            {
                /* Anda/voa; vira ao bater na parede. */
                pos_t nx = e->x + e->vel_x;
                s16 cx = pos_px(nx) + bx;
                s16 cy = pos_px(e->y) + by;
                s16 frente = (e->vel_x > 0) ? (cx + bw) : cx;
                if (levelSolidAtPx(frente, cy + 2) ||
                    levelSolidAtPx(frente, cy + bh - 2))
                {
                    e->vel_x = -e->vel_x;
                    e->virado = !e->virado;
                    if (e->spr) SPR_setHFlip(e->spr, e->virado);
                }
                else
                {
                    e->x = nx;
                }
            }

            /* Animação (2 frames, 16 frames cada). */
            e->frame = (e->animTimer >> 4) & 1;
            if (e->spr)
            {
                s16 f = enemyBaseFrame(e->tipo) + e->frame;
                SPR_setAnimAndFrame(e->spr, f >> 2, f & 3);
            }

            /* Colisão com o Alex. */
            ex = pos_px(e->x);
            ey = pos_px(e->y);
            if (jog->estado != ALEX_MORTO && jog->timer_invencivel == 0 &&
                boxesOverlap(alexX, alexY, ALEX_W, ALEX_H,
                             ex + bx, ey + by, bw, bh))
            {
                if (socoAtivo && boxesOverlap(px, py, pw, ph,
                                              ex + bx, ey + by, bw, bh))
                {
                    /* Soco mata o inimigo. */
                    e->ativo = 0;
                    if (e->spr) SPR_setVisibility(e->spr, HIDDEN);
                    *score += 200;
                }
                else
                {
                    /* Tocar o inimigo mata o Alex. */
                    jog->estado = ALEX_MORTO;
                    jog->timer_morte = 90;
                    jog->vel_y = -0x300;
                }
            }
            else if (socoAtivo && boxesOverlap(px, py, pw, ph,
                                               ex + bx, ey + by, bw, bh))
            {
                e->ativo = 0;
                if (e->spr) SPR_setVisibility(e->spr, HIDDEN);
                *score += 200;
            }
        }

        /* Posiciona o sprite (ou esconde fora da tela). */
        if (e->spr)
        {
            if (naTela && e->ativo)
            {
                sx = ex - camX;
                sy = ey - camY;
                SPR_setPosition(e->spr, sx, sy);
                SPR_setVisibility(e->spr, VISIBLE);
            }
            else
            {
                SPR_setVisibility(e->spr, HIDDEN);
            }
        }
    }
}
