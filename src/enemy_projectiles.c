#include "enemies_internal.h"
#include "game_state.h"

extern u8 demoAtiva;

#define MAX_BOLHAS 10
#define MAX_DINHEIRO 4
#define DINHEIRO_TEMPO 240
/* Original: BCD $01/$02 na casa das dezenas (precos $10=$100,
 * $12=$120, $20=$200, $50=$500) -- saco pequeno 10, grande 20,
 * nao 100/200 como diz o comentario do disassembly. */
#define DINHEIRO_PEQUENO 10
#define DINHEIRO_GRANDE 20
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
    u16 bala;   /* 1 = bala do Peticopter/lancha, 0 = onda */
    u16 timer;  /* bala: vida $14; fumaca: $05 (entity0x02/04) */
    u16 fumaca; /* bala ja virou fumaca, so segurando o refire */
    Sprite *spr;
} Shockwave;

static Bolha bolhas[MAX_BOLHAS];
static SacoDinheiro sacos[MAX_DINHEIRO];
static u8 sacoSemeado = 0;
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
        if (!b->ativo) { if (b->spr) { SPR_releaseSprite(b->spr); b->spr = NULL; } continue; }
        b->timer++;
        b->x += b->vel_x;
        b->y += b->vel_y;
        bx = pos_px(b->x);
        by = pos_px(b->y);
        /* Margem igual a janela ativa dos inimigos (camX+384):
         * com +352 a bolha do merman perto da borda direita
         * sumia no spawn e parecia que ele nao disparava. */
        if (bx < camX - 64 || bx > camX + 384 || by < camY - 64 || by > camY + 288)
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
        { s16 danoX, danoY, danoW, danoH;
          jogadorCaixaDano(jog, &danoX, &danoY, &danoW, &danoH);
        if (jog->estado != ALEX_MORTO && jog->timer_invencivel == 0 &&
            enemyBoxesOverlap(danoX, danoY, danoW, danoH, bx, by, 8, 8))
        {
            jog->estado = ALEX_MORTO;
            jog->timer_morte = 30;
            jog->vel_y = -0x300;
            b->ativo = 0;
            if (b->spr) SPR_setVisibility(b->spr, HIDDEN);
        }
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
        /* Original (spawnEntityAt + updateMoneyBag): unknown6 =
         * r & $07; < 4 saco grande 20, >= 4 pequeno 10 --
         * sorteio 50/50, nao alternancia. Semente pelo relogio
         * no primeiro saco p/ variar entre partidas. */
        if (!sacoSemeado) { setRandomSeed((u16)getTick()); sacoSemeado = 1; }
        s->grande = (random() & 7) < 4;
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
        if (!s->ativo) { if (s->spr) { SPR_releaseSprite(s->spr); s->spr = NULL; } continue; }
        if (++s->timer >= DINHEIRO_TEMPO)
        {
            s->ativo = 0;
            if (s->spr) SPR_setVisibility(s->spr, HIDDEN);
            continue;
        }
        s->y = s->baseY + (((s->timer >> 4) & 1) ? (-2 << 8) : 0);
        bx = pos_px(s->x);
        by = pos_px(s->y);
        /* Margem igual a janela ativa dos inimigos (camX+384):
         * com +352 a bolha do merman perto da borda direita
         * sumia no spawn e parecia que ele nao disparava. */
        if (bx < camX - 64 || bx > camX + 384 || by < camY - 64 || by > camY + 288)
        {
            if (s->spr) SPR_setVisibility(s->spr, HIDDEN);
            continue;
        }
        if (s->spr)
        {
            SPR_setPosition(s->spr, bx - 8 - camX, by - 8 - camY + WIN_OFF_Y);
            SPR_setVisibility(s->spr, VISIBLE);
        }
        /* No Peticopter a caixa e a do veiculo (sprite 32x32 em
         * x-8,y), nao a do Alex a pe: saco encostando no veiculo
         * as vezes nao pegava. */
        if (jog->estado != ALEX_MORTO &&
            (jog->voando
                 ? enemyBoxesOverlap(alexX - 8, alexY, 32, 32, bx, by, 16, 16)
                 : enemyBoxesOverlap(alexX, alexY, ALEX_W, ALEX_H, bx, by, 16, 16)))
        {
            if (!demoAtiva) jog->dinheiro += s->grande ? DINHEIRO_GRANDE : DINHEIRO_PEQUENO; /* demo nao coleta */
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
        if (!it->ativo) { if (it->spr) { SPR_releaseSprite(it->spr); it->spr = NULL; } continue; }
        if (++it->timer >= ITEM_TEMPO)
        {
            it->ativo = 0;
            if (it->spr) SPR_setVisibility(it->spr, HIDDEN);
            continue;
        }
        it->y = it->baseY + (((it->timer >> 4) & 1) ? (-2 << 8) : 0);
        bx = pos_px(it->x);
        by = pos_px(it->y);
        /* Margem igual a janela ativa dos inimigos (camX+384):
         * com +352 a bolha do merman perto da borda direita
         * sumia no spawn e parecia que ele nao disparava. */
        if (bx < camX - 64 || bx > camX + 384 || by < camY - 64 || by > camY + 288)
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
            (jog->voando
                 ? enemyBoxesOverlap(alexX - 8, alexY, 32, 32, bx, by, 16, 16)
                 : enemyBoxesOverlap(alexX, alexY, ALEX_W, ALEX_H, bx, by, 16, 16)))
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
        if (f->spr)
        {
            SPR_setAnimAndFrame(f->spr, ITEM_FANTASMA_ESQ0 >> 2, ITEM_FANTASMA_ESQ0 & 3);
            SPR_setPosition(f->spr, mx - 8 - camX, my - 8 - camY + WIN_OFF_Y);
            SPR_setPriority(f->spr, TRUE); /* visivel ao lado do quadro do rei */
            SPR_setVisibility(f->spr, VISIBLE);
        }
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
        if (!f->ativo) { if (f->spr) { SPR_releaseSprite(f->spr); f->spr = NULL; } continue; }
        bx = pos_px(f->x);
        by = pos_px(f->y);
/* Original updateGhost: "Clear if offscreen" -- se
         * isOffScreenFlags != 0, destroyCurrentEntity. As flags
         * contam telas de 256x192 cruzadas: o fantasma so vive
         * na tela onde nasceu; Alex subindo a escada p/ outra
         * tela (ou saindo p/ tela vizinha) deixa o fantasma fora
         * da tela e ele e destruido, nao persegue entre telas. */
        {
            s16 ay = alexY + 12, gy = by + 8;
            while (ay >= 192) ay -= 192;
            while (gy >= 192) gy -= 192;
            if (((alexX + 12) >> 8) != ((bx + 8) >> 8) ||
                (alexY + 12 - ay) != (by + 8 - gy))
            {
                f->ativo = 0;
                if (f->spr) SPR_setVisibility(f->spr, HIDDEN);
                continue;
            }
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
{ s16 danoX, danoY, danoW, danoH;
  jogadorCaixaDano(jog, &danoX, &danoY, &danoW, &danoH);
if (jog->estado != ALEX_MORTO && jog->timer_invencivel == 0 && f->timerParado == 0 &&
enemyBoxesOverlap(danoX, danoY, danoW, danoH, bx, by, 16, 16))
{
jog->estado = ALEX_MORTO;
jog->timer_morte = 30;
jog->vel_y = -0x300;
}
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
onda.bala = 0;
onda.fumaca = 0;
onda.esquerda = esquerda;
if (!onda.spr) onda.spr = SPR_addSprite(&spr_items, -32, -32, TILE_ATTR(PAL2, 0, 0, 0));
if (onda.spr)
{
s16 f = esquerda ? ITEM_SHOCK_ESQ : ITEM_SHOCK_DIR;
SPR_setAnimAndFrame(onda.spr, f >> 2, f & 3);
}
}
/* Bala do Peticopter/lancha (original _LABEL_4453_ + entity0x02):
 * sprite proprio (tile $10 de _DATA_1DB29_, descritor $84E8, bolinha
 * redonda -- nao a crescente da onda do bracelete), vel. $0400,
 * vida de $14 frames e ao expirar/bater vira fumaca (entity0x04,
 * $05 frames, som $A9); so atira de novo depois da fumaca
 * (unknown8 bit0 limpo no fim da entity0x04). */
void balaSpawn(s16 x, s16 y, u8 esquerda)
{
onda.x = ((pos_t)x) << 8;
onda.y = ((pos_t)y) << 8;
onda.vel_x = esquerda ? -SHOCK_VEL : SHOCK_VEL;
onda.ativo = 1;
onda.bala = 1;
onda.fumaca = 0;
onda.timer = 20;
onda.esquerda = esquerda;
if (!onda.spr) onda.spr = SPR_addSprite(&spr_items, -32, -32, TILE_ATTR(PAL2, 0, 0, 0));
if (onda.spr) SPR_setAnimAndFrame(onda.spr, ITEM_BALA >> 2, ITEM_BALA & 3);
}
u8 balaAtiva(void) { return onda.ativo && onda.bala; }
static void balaVirarFumaca(s16 bx, s16 by)
{
onda.fumaca = 1;
onda.timer = 5;
onda.vel_x = 0;
if (onda.spr) SPR_setVisibility(onda.spr, HIDDEN);
fumacaSpawn(bx, by);
XGM2_playPCM(sfx_tiro_impacto, sizeof(sfx_tiro_impacto), SOUND_PCM_CH2);
}
void shockwaveInit(void) { onda.ativo = 0; onda.spr = NULL; }
void shockwaveUpdate(Jogador *jog, s16 camX, s16 camY, u16 *score)
{
s16 bx, by;
u16 i;
if (!onda.ativo) { if (onda.spr) { SPR_releaseSprite(onda.spr); onda.spr = NULL; } return; }
if (onda.fumaca)
{
if (--onda.timer == 0) onda.ativo = 0;
return;
}
onda.x += onda.vel_x;
bx = pos_px(onda.x);
by = pos_px(onda.y);
/* Limite na largura do Mega Drive (320), nao nos 244 do SMS:
 * no spawn do Swamp o Alex nasce na borda direita virado p/
 * direita e o tiro (x+16) ja nascia alem de 244, morrendo
 * antes de desenhar. Original: bala morre fora da tela. */
if (bx - camX < -8 || bx - camX >= 320 || by < camY - 32 || by > camY + 256)
{
if (onda.bala) balaVirarFumaca(bx, by);
else { onda.ativo = 0; if (onda.spr) SPR_setVisibility(onda.spr, HIDDEN); }
return;
}
/* Bala: vida $14 frames (entity0x02 unknown7); expirando vira
 * fumaca igual a bater. A onda do bracelete nao tem vida, so
 * morre na borda/bloco solido. */
if (onda.bala && --onda.timer == 0)
{
balaVirarFumaca(bx, by);
return;
}
if (levelBreakableAtPx(bx + 4, by + 4))
{
s16 tx = (bx + 4) >> 3, ty = (by + 4) >> 3;
s16 mx = tx & ~1, my = ty & ~1;
u8 tile = levelTileAt(mx, my);
levelBreakMetatile(tx, ty);
blocoQuebradoEfeito(mx, my, tile, jog, 1);
if (onda.bala) { balaVirarFumaca(bx, by); return; }
}
else if (levelSolidAtPx(bx + 4, by + 4))
{
if (onda.bala) balaVirarFumaca(bx, by);
else { onda.ativo = 0; if (onda.spr) SPR_setVisibility(onda.spr, HIDDEN); }
return;
}
for (i = 0; i < inimigosCount; i++)
{
Inimigo *e = &inimigos[i];
s16 ax, ay, ex, ey, bw, bh;
if (!e->ativo || e->tipo == ENEMY_PLANT || e->tipo == ENEMY_CLOUD || e->tipo == ENEMY_FLAME || e->tipo == ENEMY_CIRCFLAME || e->tipo == ENEMY_FLAME_STILL || e->tipo == ENEMY_LEAF || e->tipo == ENEMY_TELEPATHY || e->tipo == ENEMY_ELDER) continue;
enemyGeom(e->tipo, &ax, &ay, &ex, &ey, &bw, &bh);
ex = pos_px(e->x) + ex;
ey = pos_px(e->y) + ey;
if (enemyBoxesOverlap(bx, by, 8, 8, ex, ey, bw, bh))
{
/* Original (isAlexAttackingEntity, actionState 5 = bracelete,
 * _LABEL_7D92_ confere a onda entity2): urso/touro levam 1
 * dano dos 8 (unknown5, _LABEL_54DF_), nao morrem de um tiro.
 * A onda atravessa; a bala de veiculo morre no impacto. */
if (e->tipo == ENEMY_BEAR) { if (!e->timerBolha) inimigosUrsoSoco(e, score); }
else if (e->tipo == ENEMY_OX) { if (!e->timerBolha) inimigosTouroSoco(e, score); }
else
{
e->ativo = 0;
if (e->spr) SPR_setVisibility(e->spr, HIDDEN);
*score += inimigosPontos(e->tipo);
fumacaSpawn(ex, ey);
XGM2_playPCM(sfx_fumaca, sizeof(sfx_fumaca), SOUND_PCM_CH2);
}
if (onda.bala) { balaVirarFumaca(bx, by); return; }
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

/* Capsula A (original akmw entity0x05/06/09/0A): arremessada
 * +-1/-2, cai no chao, espera $0A frames e solta 8 mini Alexes,
 * um a cada $1E (30) frames, mas so existem 2 vagas (entidades
 * 2 e 3): com as duas ocupadas o gerador espera e tenta no
 * frame seguinte. Cada mini nasce mirando o primeiro inimigo
 * da tela a 2px/frame, ANDA no chao (sonda x+4/y+16; sem chao
 * cai, entity0x09 -> 0x0A) e mergulha no alvo ($A7, sobe a
 * -$300 com gravidade $40); ao pousar do mergulho segue reto
 * na mesma direcao -- mini so vai pra frente, da 1 dano e some
 * (m469, sem a re-mira da m467/m468). Sprite da capsula e
 * dos minis: tiles reais com indices
 * da paleta de sprites (tools/capsule_a.py), PAL1 como o Alex. */
typedef struct { pos_t x, y; s16 vel_x, vel_y; u16 ativo; u16 mergulho; u16 idade; s16 alvo; s16 telaX; Sprite *spr; } MiniAlex;
static MiniAlex minis[2]; /* entidades 2 e 3 do original */
static pos_t capsulaX, capsulaY;
static s16 capsulaVelX, capsulaVelY;
static u16 capsulaRestam, capsulaTimer, capsulaPousou, capsulaEsquerda;
static Sprite *capsulaSpr;
static u8 miniAlvoValido(Inimigo *e)
{
    return e->ativo && e->tipo != ENEMY_ELDER && e->tipo != ENEMY_FLAME &&
           e->tipo != ENEMY_CIRCFLAME && e->tipo != ENEMY_LEAF &&
           e->tipo != ENEMY_TELEPATHY && e->tipo != ENEMY_PLANT &&
           e->tipo != ENEMY_CLOUD;
}
void capsulaSpawn(s16 x, s16 y, u8 esquerda)
{
    capsulaX = ((pos_t)x) << 8;
    capsulaY = ((pos_t)(y + 4)) << 8;
    /* Arremesso do original (_LABEL_4641_): xSpeed +-1,
     * ySpeed -2, gravidade ate pousar. */
    capsulaVelX = esquerda ? -0x100 : 0x100;
    capsulaVelY = -0x200;
    capsulaRestam = 8;
    capsulaTimer = 10; /* unknown11 = $0A ao pousar */
    capsulaPousou = 0;
    capsulaEsquerda = esquerda;
    if (!capsulaSpr) capsulaSpr = SPR_addSprite(&spr_capsula_a, -32, -32, TILE_ATTR(PAL1, 0, 0, 0));
    /* Lancar a capsula: $90 do original (_LABEL_4641_), nao
     * powerup (m445). O powerup da selecao no mapa fica la. */
    XGM2_playPCM(sfx_capsula_lanca, sizeof(sfx_capsula_lanca), SOUND_PCM_CH3);
}
void capsulaCancelar(void)
{
    u8 i;
    capsulaRestam = 0;
    for (i = 0; i < 2; i++)
    {
        minis[i].ativo = 0;
        if (minis[i].spr) SPR_setVisibility(minis[i].spr, HIDDEN);
    }
    if (capsulaSpr) SPR_setVisibility(capsulaSpr, HIDDEN);
}
void capsulaInit(void) { u8 i; for (i = 0; i < 2; i++) { minis[i].ativo = 0; minis[i].spr = NULL; } capsulaRestam = 0; capsulaSpr = NULL; }
void capsulaRelease(void) { u8 i; for (i = 0; i < 2; i++) if (minis[i].spr) { SPR_releaseSprite(minis[i].spr); minis[i].spr = NULL; } if (capsulaSpr) { SPR_releaseSprite(capsulaSpr); capsulaSpr = NULL; } }
/* Restaurar sprites (fechar mapa/dialogo/loja) nao pode
 * ressuscitar a capsula ja encerrada: no original o $06 se
 * destroi ao soltar o 8o mini (destroyCurrentEntity, m471).
 * Mini morto idem: so quem esta ativo volta a aparecer. */
void capsulaSetVisible(u8 vis) { u8 i; for (i = 0; i < 2; i++) if (minis[i].spr) SPR_setVisibility(minis[i].spr, (vis == VISIBLE && minis[i].ativo) ? VISIBLE : HIDDEN); if (capsulaSpr) SPR_setVisibility(capsulaSpr, (vis == VISIBLE && capsulaRestam) ? VISIBLE : HIDDEN); }
static void miniNascer(s16 camX)
{
    u8 i;
    for (i = 0; i < 2; i++) if (!minis[i].ativo) break;
    if (i >= 2) return;
    {
        MiniAlex *m = &minis[i];
        u16 k;
        m->x = capsulaX;
        m->y = capsulaY;
        m->vel_y = 0;
        m->mergulho = 0;
        m->idade = 0;
        m->telaX = (s16)((pos_px(capsulaX) >> 8) << 8); /* tela original da capsula */
        m->alvo = -1;
        /* entity0x09: alvo = primeiro inimigo da tela; o mini
         * nasce virado pra ele a +-2px/frame. Sem alvo, vai
         * pro lado que o Alex olhava. */
        for (k = 0; k < inimigosCount; k++)
        {
            s16 ex = pos_px(inimigos[k].x);
            /* so entidades da tela da capsula existem no
             * original (slots 7-16 da tela atual); sem isso o
             * mini mirava darumans da tela anterior. */
            if (miniAlvoValido(&inimigos[k]) && (ex >> 8) == (pos_px(capsulaX) >> 8) &&
                ex - camX >= -32 && ex - camX < 352)
            { m->alvo = (s16)k; break; }
        }
        if (m->alvo >= 0)
            m->vel_x = (pos_px(inimigos[m->alvo].x) >= pos_px(m->x)) ? 0x200 : -0x200;
        else
            m->vel_x = capsulaEsquerda ? -0x200 : 0x200;
        m->ativo = 1;
        if (!m->spr) m->spr = SPR_addSprite(&spr_mini_alex, -32, -32, TILE_ATTR(PAL1, 0, 0, 0));
        if (m->spr) SPR_setAnimAndFrame(m->spr, m->vel_x < 0 ? 1 : 0, 0);
        /* Mini nasce: $A5 (entity0x06) */
        XGM2_playPCM(sfx_mini_nasce, sizeof(sfx_mini_nasce), SOUND_PCM_CH2);
    }
}
void capsulaUpdate(Jogador *jog, s16 camX, s16 camY, u16 *score)
{
    u8 i;
    (void)jog;
    /* Gerador (entity0x05 pousa, entity0x06 solta os minis) */
    if (capsulaRestam)
    {
        if (!capsulaPousou)
        {
            /* entity0x05: parede a frente para o avanco
             * (sonda y+6, x+14 direita / x+$42 esquerda, como
             * esta no original); gravidade $40 teto $400 e
             * pouso pela sonda x+4/y+16 (_LABEL_4944_). */
            if (levelSolidAtPx(pos_px(capsulaX) + (capsulaEsquerda ? 0x42 : 14),
                               pos_px(capsulaY) + 6))
                capsulaVelX = 0;
            capsulaVelY += 0x40;
            if (capsulaVelY > 0x400) capsulaVelY = 0x400;
            capsulaX += capsulaVelX;
            capsulaY += capsulaVelY;
            if (capsulaVelY > 0 &&
                levelSolidAtPx(pos_px(capsulaX) + 4, pos_px(capsulaY) + 16))
            {
                capsulaY = ((pos_t)((pos_px(capsulaY) + 16) & ~7) - 16) << 8;
                capsulaPousou = 1;
            }
        }
        else if (capsulaTimer > 1) capsulaTimer--;
        else if (!minis[0].ativo || !minis[1].ativo)
        {
            miniNascer(camX);
            capsulaRestam--;
            capsulaTimer = 30; /* $1E entre minis */
        }
        /* vagas ocupadas: tenta de novo no proximo frame */
        if (capsulaSpr)
        {
            if (capsulaRestam)
            {
                SPR_setPosition(capsulaSpr, pos_px(capsulaX) - camX,
                                pos_px(capsulaY) - camY + WIN_OFF_Y);
                SPR_setVisibility(capsulaSpr, VISIBLE);
            }
            else SPR_setVisibility(capsulaSpr, HIDDEN);
        }
    }
    for (i = 0; i < 2; i++)
    {
        MiniAlex *m = &minis[i];
        s16 bx, by;
        u16 k;
        if (!m->ativo) { if (m->spr) { SPR_releaseSprite(m->spr); m->spr = NULL; } continue; }
        bx = pos_px(m->x);
        by = pos_px(m->y);
        if (++m->idade >= 10) m->idade = 0;
        if (!m->mergulho)
        {
            /* entity0x09: andando no chao. Alvo sumiu, segue
             * reto; mergulha ($A7) com o alvo a 0..15px a
             * direita ou 1..48px a esquerda, como esta no
             * original (cp $10 / cp $D0). Sem chao na sonda
             * x+4/y+16, cai (0x0A com vel_y 0). */
            if (m->alvo >= 0 && !miniAlvoValido(&inimigos[m->alvo])) m->alvo = -1;
            if (m->alvo >= 0)
            {
                s16 dist = pos_px(inimigos[m->alvo].x) - bx;
                if ((m->vel_x > 0 && dist >= 0 && dist < 16) ||
                    (m->vel_x < 0 && dist < 0 && dist >= -48))
                {
                    m->mergulho = 1;
                    m->vel_y = -0x300;
                    XGM2_playPCM(sfx_mini_mergulha, sizeof(sfx_mini_mergulha), SOUND_PCM_CH1);
                }
            }
            if (!m->mergulho && !levelSolidAtPx(bx + 4, by + 16))
            {
                m->mergulho = 2; /* queda de beirada, sem mergulho */
                m->vel_y = 0;
            }
        }
        else
        {
            /* entity0x0A: gravidade $40, teto $400, pouso pela
             * sonda x+4/y+16; pousou, volta a andar (0x09) na
             * MESMA direcao (vel_x nunca muda depois do
             * nascimento): so pra frente, como no original. */
            m->vel_y += 0x40;
            if (m->vel_y > 0x400) m->vel_y = 0x400;
            m->y += m->vel_y;
            by = pos_px(m->y);
            if (m->vel_y > 0 && levelSolidAtPx(bx + 4, by + 16))
            {
                m->y = ((pos_t)((by + 16) & ~7) - 16) << 8;
                by = pos_px(m->y);
                m->vel_y = 0;
                m->mergulho = 0;
            }
        }
        m->x += m->vel_x;
        bx = pos_px(m->x);
        /* Some na borda da tela original (256px) onde a capsula
         * pousou, como a entidade $09/$0A fora da tela -- nao na
         * margem da camera do Mega: com o Alex parado na entrada
         * da arena do urso (camX 2696), o limite antigo de
         * camX+344 = 3040 apagava o mini 8px antes da caixa do
         * urso encostado na parede direita (3048..3072) e os
         * minis paravam de acertar (relato do Henrique, m472). */
        if (bx < m->telaX - 24 || bx >= m->telaX + 256 + 16 || by - camY >= 172)
        {
            m->ativo = 0;
            if (m->spr) SPR_setVisibility(m->spr, HIDDEN);
            continue;
        }
        for (k = 0; k < inimigosCount; k++)
        {
            Inimigo *e = &inimigos[k];
            s16 ax, ay, ex, ey, bw, bh;
            if (!miniAlvoValido(e)) continue;
            enemyGeom(e->tipo, &ax, &ay, &ex, &ey, &bw, &bh);
            ex += pos_px(e->x); ey += pos_px(e->y);
            /* Caixa do mini: descritor $90 = x+0, 8x15. */
            if (enemyBoxesOverlap(bx, by, 8, 15, ex, ey, bw, bh))
            {
                /* Urso recuando ($4A do original) nao confere
                 * ataque: o mini nao e consumido nem da dano,
                 * atravessa pra frente e some na borda.
                 * Boi: excecao do Henrique (m470) -- o mini da
                 * dano mesmo durante o recuo (64..36f), p/ cada
                 * um dos 8 minis contar 1 golpe e matar o boi.
                 * No original os estados $47/$49 nao conferem
                 * ataque e o mini que chega no recuo se perde;
                 * soco e onda do bracelete continuam sem dano
                 * no recuo, como no original. */
                if (e->tipo == ENEMY_BEAR && e->timerBolha) continue;
                if (e->tipo == ENEMY_MERMAN && e->_pad) continue;
                /* Original: mini da Capsula A conta como ataque
                 * (isAlexAttackingEntity, actionState 3,
                 * _LABEL_7D6E_): cada mini = 1 soco. Boi morre
                 * com 8 (entity0x46 battleDecision), urso com 8
                 * (entity0x4A unknown5), merman com 3. */
                if (e->tipo == ENEMY_OX) inimigosTouroSoco(e, score);
                else if (e->tipo == ENEMY_BEAR) inimigosUrsoSoco(e, score);
                else if (e->tipo == ENEMY_MERMAN) inimigosMermanSoco(e, score);
                else
                {
                    e->ativo = 0;
                    if (e->spr) SPR_setVisibility(e->spr, HIDDEN);
                    *score += inimigosPontos(e->tipo);
                    fumacaSpawn(ex, ey);
                    XGM2_playPCM(sfx_fumaca, sizeof(sfx_fumaca), SOUND_PCM_CH2);
                }
                m->ativo = 0;
                if (m->spr) SPR_setVisibility(m->spr, HIDDEN);
                break;
            }
        }
        if (m->ativo && m->spr)
        {
            /* Corrida de 2 quadros, troca a cada 5 frames
             * (animationTimerResetValue = $05). */
            SPR_setAnimAndFrame(m->spr, m->vel_x < 0 ? 1 : 0,
                                m->idade >= 5 ? 1 : 0);
            SPR_setPosition(m->spr, bx - camX, by - camY + WIN_OFF_Y);
            SPR_setVisibility(m->spr, VISIBLE);
        }
    }
}
