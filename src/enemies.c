#include "enemies_internal.h"

Inimigo inimigos[MAX_ENEMIES];
u16 inimigosCount = 0;

void enemyGeom(u8 tipo, s16 *anchorX, s16 *anchorY,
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
        case ENEMY_SCORPION:
            *anchorX = 4; *anchorY = 8;
            *boxX = 4; *boxY = 10; *boxW = 15; *boxH = 13;
            break;
        case ENEMY_FROG:
            *anchorX = 8; *anchorY = 12;
            *boxX = 8; *boxY = 12; *boxW = 15; *boxH = 15;
            break;
        default:
            *anchorX = 8; *anchorY = 4;
            *boxX = 12; *boxY = 6; *boxW = 16; *boxH = 12;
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
        case ENEMY_SCORPION: return ENEMY_SCORPION_L0;
        case ENEMY_FROG: return ENEMY_FROG_STILL;
        default: return ENEMY_BIRD_L0;
    }
}

u8 enemyBoxesOverlap(s16 ax, s16 ay, s16 aw, s16 ah,
                     s16 bx, s16 by, s16 bw, s16 bh)
{
    return (ax < bx + bw) && (ax + aw > bx) &&
           (ay < by + bh) && (ay + ah > by);
}

void inimigosInit(void)
{
    const EntidadeSpawn *ents = (lvl_atual == 2) ? level2_entidades : level1_entidades;
    u16 nEnts = (lvl_atual == 2)
        ? (u16)(sizeof(level2_entidades) / sizeof(level2_entidades[0]))
        : (u16)(sizeof(level1_entidades) / sizeof(level1_entidades[0]));
    u16 i;

    inimigosCount = 0;
    bolhasInit();
    dinheiroInit();
    itemInit();
    fantasmaInit();
    shockwaveInit();

    for (i = 0; i < nEnts; i++)
    {
        u8 tipo = ents[i].tipo;
        s16 ax, ay, bx, by, bw, bh;
        Inimigo *e;
        if (tipo == 5 || tipo == 8) continue;
        if (inimigosCount >= MAX_ENEMIES) break;
        e = &inimigos[inimigosCount++];
        enemyGeom(tipo, &ax, &ay, &bx, &by, &bw, &bh);
        e->x = ((pos_t)(ents[i].x - ax)) << 8;
        e->y = ((pos_t)(ents[i].y - ay)) << 8;
        e->baseY = e->y;
        e->tipo = tipo;
        e->ativo = 1;
        e->virado = (tipo == ENEMY_BIRD_R) ? 1 : 0;
        e->frame = 0;
        e->animTimer = 0;
        e->timerBolha = 0;
        e->bolhaIdx = 0;
        e->vel_y = 0;
        e->timer = 16;
        switch (tipo)
        {
            case ENEMY_FISH: e->vel_x = -0x60; break;
            case ENEMY_KILLER: e->vel_x = -0xA0; break;
            case ENEMY_MERMAN:
            case ENEMY_FROG: e->vel_x = 0; break;
            default: e->vel_x = (tipo == ENEMY_BIRD_R) ? 0x80 : -0x80; break;
        }
        e->spr = NULL;
    }
}

void inimigosRelease(void)
{
    u16 i;
    bolhasRelease();
    dinheiroRelease();
    itemRelease();
    fantasmaRelease();
    shockwaveRelease();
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

void inimigosSetVisible(u8 vis)
{
    u16 i;
    bolhasSetVisible(vis);
    dinheiroSetVisible(vis);
    itemSetVisible(vis);
    fantasmaSetVisible(vis);
    shockwaveSetVisible(vis);
    for (i = 0; i < inimigosCount; i++)
        if (inimigos[i].spr) SPR_setVisibility(inimigos[i].spr, vis);
}

void inimigosUpdate(Jogador *jog, s16 camX, s16 camY, u16 *score)
{
    u16 i;
    s16 alexX = pos_px(jog->x), alexY = pos_px(jog->y);
    s16 alexW = jog->montado ? 24 : ALEX_W;
    s16 px, py, pw, ph;
    u8 socoAtivo = jogadorCaixaSoco(jog, &px, &py, &pw, &ph);
    debrisUpdate(camX, camY);

    for (i = 0; i < inimigosCount; i++)
    {
        Inimigo *e = &inimigos[i];
        s16 ax, ay, bx, by, bw, bh, ex, ey;
        u16 naTela;

        if (!e->ativo)
        {
            if (e->spr) { SPR_releaseSprite(e->spr); e->spr = NULL; }
            continue;
        }

        ex = pos_px(e->x);
        ey = pos_px(e->y);
        naTela = (ex > camX - 64) && (ex < camX + 384) &&
                 (ey > camY - 64) && (ey < camY + 288);

        if (naTela && !e->spr)
        {
            s16 f = enemyBaseFrame(e->tipo);
            e->spr = SPR_addSprite(&spr_enemies, -32, -32, TILE_ATTR(PAL2, 0, 0, 0));
            if (e->spr)
            {
                SPR_setAnimAndFrame(e->spr, f >> 2, f & 3);
                SPR_setHFlip(e->spr, e->virado);
            }
        }
        else if (!naTela && e->spr)
        {
            SPR_releaseSprite(e->spr);
            e->spr = NULL;
        }

        if (naTela)
        {
            e->animTimer++;
            enemyGeom(e->tipo, &ax, &ay, &bx, &by, &bw, &bh);

            if (e->tipo == ENEMY_KILLER)
            {
                static const s16 ondaY[16] = {0,-3,-6,-8,-9,-8,-6,-3,0,3,6,8,9,8,6,3};
                e->y = e->baseY + (ondaY[(e->animTimer >> 2) & 15] << 8);
            }
            if (e->tipo == ENEMY_MERMAN)
            {
                static const s16 bob[16] = {0,-2,-4,-6,-7,-8,-7,-6,-4,-2,0,2,4,6,7,8};
                e->y = e->baseY + (bob[(e->animTimer >> 3) & 15] << 8);
                if (++e->timerBolha >= 192)
                {
                    u16 k;
                    e->timerBolha = 0;
                    XGM2_playPCM(sfx_bolhas, sizeof(sfx_bolhas), SOUND_PCM_CH2);
                    for (k = 0; k < 5; k++) bolhaSpawn(ex + 12, ey + 8, e->bolhaIdx++);
                }
            }
            else if (e->tipo == ENEMY_FROG)
            {
                if (e->vel_y == 0 && e->y == e->baseY)
                {
                    if (e->timer > 0) e->timer--;
                    else { e->vel_y = -0x180; e->timer = 16; }
                }
                else
                {
                    e->vel_y += 8;
                    e->y += e->vel_y;
                    if (e->vel_y > 0 && e->y >= e->baseY) { e->y = e->baseY; e->vel_y = 0; }
                }
            }
            else
            {
                pos_t nx = e->x + e->vel_x;
                s16 cx = pos_px(nx) + bx, cy = pos_px(e->y) + by;
                s16 frente = (e->vel_x > 0) ? (cx + bw) : cx;
                if (levelSolidAtPx(frente, cy + 2) ||
                    levelSolidAtPx(frente, cy + bh - 2) ||
                    (e->tipo == ENEMY_SCORPION && !levelSolidAtPx(frente, cy + bh + 2)))
                {
                    e->vel_x = -e->vel_x;
                    e->virado = !e->virado;
                    if (e->spr) SPR_setHFlip(e->spr, e->virado);
                }
                else e->x = nx;
            }

            if (e->spr)
            {
                s16 f = (e->tipo == ENEMY_FROG)
                    ? ((e->y != e->baseY) ? ENEMY_FROG_JUMP : ENEMY_FROG_STILL)
                    : (enemyBaseFrame(e->tipo) + ((e->animTimer >> 4) & 1));
                SPR_setAnimAndFrame(e->spr, f >> 2, f & 3);
            }

            ex = pos_px(e->x);
            ey = pos_px(e->y);
            if (jog->estado != ALEX_MORTO && jog->timer_invencivel == 0 &&
                enemyBoxesOverlap(alexX, alexY, alexW, ALEX_H, ex + bx, ey + by, bw, bh))
            {
                if (jog->montado)
                {
                    /* Moto atropela inimigos, mas quebra se bater na bola de fogo (tela >= 10 na fase 2) */
                    if (lvl_atual == 2 && e->tipo == ENEMY_SCORPION && ex >= 2560)
                    {
                        jog->montado = 0;
                        jog->tem_moto = 0;
                        jog->vel_x = -0x100;
                        jog->vel_y = -0x280;
                        jog->no_chao = 0;
                        jog->timer_invencivel = 60;
                        fumacaSpawn(alexX, alexY);
                        XGM2_playPCM(sfx_quebrar, sizeof(sfx_quebrar), SOUND_PCM_CH3);
                    }
                    else
                    {
                        e->ativo = 0;
                        if (e->spr) SPR_setVisibility(e->spr, HIDDEN);
                        *score += 200;
                        fumacaSpawn(ex, ey);
                        XGM2_playPCM(sfx_fumaca, sizeof(sfx_fumaca), SOUND_PCM_CH2);
                    }
                }
                else if (socoAtivo && enemyBoxesOverlap(px, py, pw, ph, ex + bx, ey + by, bw, bh))
                {
                    e->ativo = 0;
                    if (e->spr) SPR_setVisibility(e->spr, HIDDEN);
                    *score += 200;
                    fumacaSpawn(ex, ey);
                    XGM2_playPCM(sfx_fumaca, sizeof(sfx_fumaca), SOUND_PCM_CH2);
                }
                else
                {
                    jog->estado = ALEX_MORTO;
                    jog->timer_morte = 30;
                    jog->vel_y = -0x300;
                }
            }
            else if (socoAtivo && enemyBoxesOverlap(px, py, pw, ph, ex + bx, ey + by, bw, bh))
            {
                e->ativo = 0;
                if (e->spr) SPR_setVisibility(e->spr, HIDDEN);
                *score += 200;
                fumacaSpawn(ex, ey);
                XGM2_playPCM(sfx_fumaca, sizeof(sfx_fumaca), SOUND_PCM_CH2);
            }
        }

        if (e->spr)
        {
            if (naTela && e->ativo)
            {
                SPR_setPosition(e->spr, ex - camX, ey - camY + WIN_OFF_Y);
                SPR_setVisibility(e->spr, VISIBLE);
            }
            else SPR_setVisibility(e->spr, HIDDEN);
        }
    }

    bolhasUpdate(jog, camX, camY);
    dinheiroUpdate(jog, camX, camY);
itemUpdate(jog, camX, camY);
fantasmaUpdate(jog, camX, camY);
shockwaveUpdate(jog, camX, camY, score);
}
