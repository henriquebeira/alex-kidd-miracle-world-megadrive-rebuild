#include "enemies_internal.h"

#define MAX_BOLHAS 10
#define MAX_DINHEIRO 4
#define DINHEIRO_TEMPO 240
#define DINHEIRO_PEQUENO 100
#define DINHEIRO_GRANDE 200
#define MAX_ITENS 4
#define ITEM_TEMPO 240
#define MAX_FANTASMAS 2
#define FANTASMA_TEMPO_PARADO 128
#define FANTASMA_VEL_MAX 0x100
#define FANTASMA_VEL_MIN 0x40
#define SHOCK_VEL 0x400

typedef struct {
    pos_t x, y;
    s16 vel_x, vel_y;
    u16 ativo;
    u16 frame;
    u16 timer;
    Sprite *spr;
} Bolha;

typedef struct {
    pos_t x, y;
    pos_t baseY;
    u16 ativo;
    u16 grande;
    u16 timer;
    Sprite *spr;
} SacoDinheiro;

typedef struct {
    pos_t x, y;
    pos_t baseY;
    u16 ativo;
    u16 tipo;
    u16 timer;
    Sprite *spr;
} ItemCaixa;

typedef struct {
    pos_t x, y;
    u16 ativo;
    u16 virado;
    u16 frame;
    u16 timerParado;
    u16 timerAnim;
    Sprite *spr;
} Fantasma;

typedef struct {
    pos_t x, y;
    s16 vel_x;
    u16 ativo;
    u16 esquerda;
    Sprite *spr;
} Shockwave;

static Bolha bolhas[MAX_BOLHAS];
static SacoDinheiro sacos[MAX_DINHEIRO];
static u8 sacoAlternar = 0;
static ItemCaixa itens[MAX_ITENS];
static Fantasma fantasmas[MAX_FANTASMAS];
static Shockwave onda;

static const s16 bolhaVel[8][2] = {
    {-0x80, -0x80}, {0x80, -0x80}, {-0x80, -0x100}, {0x80, -0x100},
    {0x100, -0x80}, {-0x100, -0x80}, {0x40, -0x80}, {-0x40, -0x80},
};

void bolhaSpawn(s16 mx, s16 my, u8 idx)
{
    u16 i;
    for (i = 0; i < MAX_BOLHAS; i++)
    {
        Bolha *b = &bolhas[i];
        if (b->ativo) continue;
        b->x = ((pos_t)mx) << 8;
        b->y = ((pos_t)my) << 8;
        b->vel_x = bolhaVel[idx & 7][0];
        b->vel_y = bolhaVel[idx & 7][1];
        b->ativo = 1;
        b->frame = 0;
        b->timer = 0;
        if (!b->spr)
        {
            b->spr = SPR_addSprite(&spr_enemies, -32, -32, TILE_ATTR(PAL2, 0, 0, 0));
            if (b->spr) SPR_setAnimAndFrame(b->spr, ENEMY_BUBBLE_0 >> 2, ENEMY_BUBBLE_0 & 3);
        }
        return;
    }
}

void bolhasInit(void)
{
    u16 i;
    for (i = 0; i < MAX_BOLHAS; i++) { bolhas[i].ativo = 0; bolhas[i].spr = NULL; }
}

void bolhasUpdate(Jogador *jog, s16 camX, s16 camY)
{
    u16 i;
    s16 alexX = pos_px(jog->x), alexY = pos_px(jog->y);
    for (i = 0; i < MAX_BOLHAS; i++)
    {
        Bolha *b = &bolhas[i];
        s16 bx, by;
        if (!b->ativo) { if (b->spr) SPR_setVisibility(b->spr, HIDDEN); continue; }
        b->timer++;
        b->x += b->vel_x;
        b->y += b->vel_y;
        bx = pos_px(b->x);
        by = pos_px(b->y);
        if (bx < camX - 32 || bx > camX + 352 || by < camY - 32 || by > camY + 256)
        {
            b->ativo = 0;
            if (b->spr) SPR_setVisibility(b->spr, HIDDEN);
            continue;
        }
        b->frame = (b->timer >> 3) & 1;
        if (b->spr)
        {
            s16 f = b->frame ? ENEMY_BUBBLE_1 : ENEMY_BUBBLE_0;
            SPR_setAnimAndFrame(b->spr, f >> 2, f & 3);
            SPR_setPosition(b->spr, bx - 12 - camX, by - 12 - camY + WIN_OFF_Y);
            SPR_setVisibility(b->spr, VISIBLE);
        }
        if (jog->estado != ALEX_MORTO && jog->timer_invencivel == 0 &&
            enemyBoxesOverlap(alexX, alexY, ALEX_W, ALEX_H, bx, by, 8, 8))
        {
            jog->estado = ALEX_MORTO;
            jog->timer_morte = 30;
            jog->vel_y = -0x300;
            b->ativo = 0;
            if (b->spr) SPR_setVisibility(b->spr, HIDDEN);
        }
    }
}

void bolhasRelease(void)
{
    u16 i;
    for (i = 0; i < MAX_BOLHAS; i++)
    {
        if (bolhas[i].spr) { SPR_releaseSprite(bolhas[i].spr); bolhas[i].spr = NULL; }
        bolhas[i].ativo = 0;
    }
}

void bolhasSetVisible(u8 vis)
{
    u16 i;
    for (i = 0; i < MAX_BOLHAS; i++) if (bolhas[i].spr) SPR_setVisibility(bolhas[i].spr, vis);
}

void dinheiroSpawn(s16 mx, s16 my)
{
    u16 i;
    for (i = 0; i < MAX_DINHEIRO; i++)
    {
        SacoDinheiro *s = &sacos[i];
        if (s->ativo) continue;
        s->x = ((pos_t)mx) << 8;
        s->y = ((pos_t)my) << 8;
        s->baseY = s->y;
        s->ativo = 1;
        s->grande = sacoAlternar;
        sacoAlternar = !sacoAlternar;
        s->timer = 0;
        if (!s->spr) s->spr = SPR_addSprite(&spr_enemies, -32, -32, TILE_ATTR(PAL2, 0, 0, 0));
        if (s->spr)
        {
            s16 f = s->grande ? ENEMY_MONEYBAG_BIG : ENEMY_MONEYBAG_SMALL;
            SPR_setAnimAndFrame(s->spr, f >> 2, f & 3);
        }
        return;
    }
}

void dinheiroInit(void)
{
    u16 i;
    for (i = 0; i < MAX_DINHEIRO; i++) { sacos[i].ativo = 0; sacos[i].spr = NULL; }
}

void dinheiroUpdate(Jogador *jog, s16 camX, s16 camY)
{
    u16 i;
    s16 alexX = pos_px(jog->x), alexY = pos_px(jog->y);
    for (i = 0; i < MAX_DINHEIRO; i++)
    {
        SacoDinheiro *s = &sacos[i];
        s16 bx, by;
        if (!s->ativo) { if (s->spr) SPR_setVisibility(s->spr, HIDDEN); continue; }
        if (++s->timer >= DINHEIRO_TEMPO)
        {
            s->ativo = 0;
            if (s->spr) SPR_setVisibility(s->spr, HIDDEN);
            continue;
        }
        s->y = s->baseY + (((s->timer >> 4) & 1) ? (-2 << 8) : 0);
        bx = pos_px(s->x);
        by = pos_px(s->y);
        if (bx < camX - 32 || bx > camX + 352 || by < camY - 32 || by > camY + 256)
        {
            if (s->spr) SPR_setVisibility(s->spr, HIDDEN);
            continue;
        }
        if (s->spr)
        {
            SPR_setPosition(s->spr, bx - 8 - camX, by - 8 - camY + WIN_OFF_Y);
            SPR_setVisibility(s->spr, VISIBLE);
        }
        if (jog->estado != ALEX_MORTO &&
            enemyBoxesOverlap(alexX, alexY, ALEX_W, ALEX_H, bx, by, 16, 16))
        {
            jog->dinheiro += s->grande ? DINHEIRO_GRANDE : DINHEIRO_PEQUENO;
            if (jog->dinheiro > 999999) jog->dinheiro = 999999;
            XGM2_playPCM(sfx_moeda, sizeof(sfx_moeda), SOUND_PCM_CH3);
            s->ativo = 0;
            if (s->spr) SPR_setVisibility(s->spr, HIDDEN);
        }
    }
}

void dinheiroRelease(void)
{
    u16 i;
    for (i = 0; i < MAX_DINHEIRO; i++)
    {
        if (sacos[i].spr) { SPR_releaseSprite(sacos[i].spr); sacos[i].spr = NULL; }
        sacos[i].ativo = 0;
    }
}

void dinheiroSetVisible(u8 vis)
{
    u16 i;
    for (i = 0; i < MAX_DINHEIRO; i++) if (sacos[i].spr) SPR_setVisibility(sacos[i].spr, vis);
}

void itemSpawn(u8 tipo, s16 mx, s16 my)
{
    u16 i;
    for (i = 0; i < MAX_ITENS; i++)
    {
        ItemCaixa *it = &itens[i];
        if (it->ativo) continue;
        it->x = ((pos_t)mx) << 8;
        it->y = ((pos_t)my) << 8;
        it->baseY = it->y;
        it->ativo = 1;
        it->tipo = tipo;
        it->timer = 0;
        if (!it->spr) it->spr = SPR_addSprite(&spr_items, -32, -32, TILE_ATTR(PAL2, 0, 0, 0));
        if (it->spr)
        {
            s16 f = (tipo == ITEM_TIPO_BRACELETE) ? ITEM_BRACELETE : ITEM_VIDA;
            SPR_setAnimAndFrame(it->spr, f >> 2, f & 3);
        }
        return;
    }
}

void itemInit(void)
{
    u16 i;
    for (i = 0; i < MAX_ITENS; i++) { itens[i].ativo = 0; itens[i].spr = NULL; }
}

void itemUpdate(Jogador *jog, s16 camX, s16 camY)
{
    u16 i;
    s16 alexX = pos_px(jog->x), alexY = pos_px(jog->y);
    for (i = 0; i < MAX_ITENS; i++)
    {
        ItemCaixa *it = &itens[i];
        s16 bx, by;
        if (!it->ativo) { if (it->spr) SPR_setVisibility(it->spr, HIDDEN); continue; }
        if (++it->timer >= ITEM_TEMPO)
        {
            it->ativo = 0;
            if (it->spr) SPR_setVisibility(it->spr, HIDDEN);
            continue;
        }
        it->y = it->baseY + (((it->timer >> 4) & 1) ? (-2 << 8) : 0);
        bx = pos_px(it->x);
        by = pos_px(it->y);
        if (bx < camX - 32 || bx > camX + 352 || by < camY - 32 || by > camY + 256)
        {
            if (it->spr) SPR_setVisibility(it->spr, HIDDEN);
            continue;
        }
        if (it->spr)
        {
            SPR_setPosition(it->spr, bx - 8 - camX, by - 8 - camY + WIN_OFF_Y);
            SPR_setVisibility(it->spr, VISIBLE);
        }
        if (jog->estado != ALEX_MORTO &&
            enemyBoxesOverlap(alexX, alexY, ALEX_W, ALEX_H, bx, by, 16, 16))
        {
            if (it->tipo == ITEM_TIPO_BRACELETE) jog->tem_bracelete = 1;
            else if (jog->vidas < 9) jog->vidas++;
            XGM2_playPCM(sfx_powerup, sizeof(sfx_powerup), SOUND_PCM_CH3);
            it->ativo = 0;
            if (it->spr) SPR_setVisibility(it->spr, HIDDEN);
        }
    }
}

void itemRelease(void)
{
    u16 i;
    for (i = 0; i < MAX_ITENS; i++)
    {
        if (itens[i].spr) { SPR_releaseSprite(itens[i].spr); itens[i].spr = NULL; }
        itens[i].ativo = 0;
    }
}

void itemSetVisible(u8 vis)
{
    u16 i;
    for (i = 0; i < MAX_ITENS; i++) if (itens[i].spr) SPR_setVisibility(itens[i].spr, vis);
}

void fantasmaSpawnExterno(s16 mx, s16 my)
{
    u16 i;
    for (i = 0; i < MAX_FANTASMAS; i++)
    {
        Fantasma *f = &fantasmas[i];
        if (f->ativo) continue;
        f->x = ((pos_t)mx) << 8;
        f->y = ((pos_t)my) << 8;
        f->ativo = 1;
        f->virado = 1;
        f->frame = 0;
        f->timerParado = FANTASMA_TEMPO_PARADO;
        f->timerAnim = 0;
        if (!f->spr) f->spr = SPR_addSprite(&spr_items, -32, -32, TILE_ATTR(PAL2, 0, 0, 0));
        if (f->spr) SPR_setAnimAndFrame(f->spr, ITEM_FANTASMA_ESQ0 >> 2, ITEM_FANTASMA_ESQ0 & 3);
        return;
    }
}

void fantasmaInit(void)
{
    u16 i;
    for (i = 0; i < MAX_FANTASMAS; i++) { fantasmas[i].ativo = 0; fantasmas[i].spr = NULL; }
}

void fantasmaUpdate(Jogador *jog, s16 camX, s16 camY)
{
    u16 i;
    s16 alexX = pos_px(jog->x), alexY = pos_px(jog->y);
    for (i = 0; i < MAX_FANTASMAS; i++)
    {
        Fantasma *f = &fantasmas[i];
        s16 bx, by;
        if (!f->ativo) { if (f->spr) SPR_setVisibility(f->spr, HIDDEN); continue; }
        bx = pos_px(f->x);
        by = pos_px(f->y);
if (bx < camX - 32 || bx > camX + 352 || by < camY - 32 || by > camY + 256)
{
f->ativo = 0;
if (f->spr) SPR_setVisibility(f->spr, HIDDEN);
continue;
}
if (f->timerParado > 0) f->timerParado--;
else if (jog->estado != ALEX_MORTO)
{
s16 dx = (alexX + ALEX_W / 2) - (bx + 8);
s16 dy = (alexY + ALEX_H / 2) - (by + 8);
s16 vx = (dx < 0 ? -dx : dx) >= (dy < 0 ? -dy : dy) ? FANTASMA_VEL_MAX : FANTASMA_VEL_MIN;
s16 vy = (dx < 0 ? -dx : dx) >= (dy < 0 ? -dy : dy) ? FANTASMA_VEL_MIN : FANTASMA_VEL_MAX;
if (alexX + ALEX_W / 2 < bx + 8) vx = -vx;
if (alexY + ALEX_H / 2 < by + 8) vy = -vy;
f->x += vx;
f->y += vy;
bx = pos_px(f->x);
by = pos_px(f->y);
}
f->virado = (alexX < bx) ? 1 : 0;
if (++f->timerAnim >= 24) { f->timerAnim = 0; f->frame = !f->frame; }
if (f->spr)
{
s16 fr = f->virado
? (f->frame ? ITEM_FANTASMA_ESQ1 : ITEM_FANTASMA_ESQ0)
: (f->frame ? ITEM_FANTASMA_DIR1 : ITEM_FANTASMA_DIR0);
SPR_setAnimAndFrame(f->spr, fr >> 2, fr & 3);
SPR_setPosition(f->spr, bx - 8 - camX, by - 8 - camY + WIN_OFF_Y);
SPR_setVisibility(f->spr, VISIBLE);
}
if (jog->estado != ALEX_MORTO && jog->timer_invencivel == 0 && f->timerParado == 0 &&
enemyBoxesOverlap(alexX, alexY, ALEX_W, ALEX_H, bx, by, 16, 16))
{
jog->estado = ALEX_MORTO;
jog->timer_morte = 30;
jog->vel_y = -0x300;
}
}
}
void fantasmaRelease(void)
{
u16 i;
for (i = 0; i < MAX_FANTASMAS; i++)
{
if (fantasmas[i].spr) { SPR_releaseSprite(fantasmas[i].spr); fantasmas[i].spr = NULL; }
fantasmas[i].ativo = 0;
}
}
void fantasmaSetVisible(u8 vis)
{
u16 i;
for (i = 0; i < MAX_FANTASMAS; i++) if (fantasmas[i].spr) SPR_setVisibility(fantasmas[i].spr, vis);
}
void shockwaveSpawn(s16 x, s16 y, u8 esquerda)
{
onda.x = ((pos_t)x) << 8;
onda.y = ((pos_t)y) << 8;
onda.vel_x = esquerda ? -SHOCK_VEL : SHOCK_VEL;
onda.ativo = 1;
onda.esquerda = esquerda;
if (!onda.spr) onda.spr = SPR_addSprite(&spr_items, -32, -32, TILE_ATTR(PAL2, 0, 0, 0));
if (onda.spr)
{
s16 f = esquerda ? ITEM_SHOCK_ESQ : ITEM_SHOCK_DIR;
SPR_setAnimAndFrame(onda.spr, f >> 2, f & 3);
}
}
void shockwaveInit(void) { onda.ativo = 0; onda.spr = NULL; }
void shockwaveUpdate(Jogador *jog, s16 camX, s16 camY, u16 *score)
{
s16 bx, by;
u16 i;
if (!onda.ativo) { if (onda.spr) SPR_setVisibility(onda.spr, HIDDEN); return; }
onda.x += onda.vel_x;
bx = pos_px(onda.x);
by = pos_px(onda.y);
if (bx - camX < 12 || bx - camX >= 244 || by < camY - 32 || by > camY + 256)
{
onda.ativo = 0;
if (onda.spr) SPR_setVisibility(onda.spr, HIDDEN);
return;
}
if (levelBreakableAtPx(bx + 4, by + 4))
{
s16 tx = (bx + 4) >> 3, ty = (by + 4) >> 3;
s16 mx = tx & ~1, my = ty & ~1;
u8 tile = levelTileAt(mx, my);
levelBreakMetatile(tx, ty);
blocoQuebradoEfeito(mx, my, tile, jog, 1);
}
else if (levelSolidAtPx(bx + 4, by + 4))
{
onda.ativo = 0;
if (onda.spr) SPR_setVisibility(onda.spr, HIDDEN);
return;
}
for (i = 0; i < inimigosCount; i++)
{
Inimigo *e = &inimigos[i];
s16 ax, ay, ex, ey, bw, bh;
if (!e->ativo) continue;
enemyGeom(e->tipo, &ax, &ay, &ex, &ey, &bw, &bh);
ex = pos_px(e->x) + ex;
ey = pos_px(e->y) + ey;
if (enemyBoxesOverlap(bx, by, 8, 8, ex, ey, bw, bh))
{
e->ativo = 0;
if (e->spr) SPR_setVisibility(e->spr, HIDDEN);
*score += 200;
fumacaSpawn(ex, ey);
XGM2_playPCM(sfx_fumaca, sizeof(sfx_fumaca), SOUND_PCM_CH2);
}
}
if (onda.spr)
{
SPR_setPosition(onda.spr, bx - 12 - camX, by - 12 - camY + WIN_OFF_Y);
SPR_setVisibility(onda.spr, VISIBLE);
}
}
void shockwaveRelease(void)
{
if (onda.spr) { SPR_releaseSprite(onda.spr); onda.spr = NULL; }
onda.ativo = 0;
}
void shockwaveSetVisible(u8 vis)
{
if (onda.spr) SPR_setVisibility(onda.spr, vis);
}
