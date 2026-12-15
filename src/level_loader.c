#include "screens.h"
#include "level.h"
#include "enemies.h"
#include "palettes.h"
#include "resources.h"

extern const u16 pal_text[16];

static const u32 goalTiles[32] = {
    0x00000110, 0x00001111, 0x00011111, 0x00111111,
    0x00111111, 0x01666666, 0x01666666, 0x11666666,
    0x11666666, 0x11666666, 0x11666666, 0x01666666,
    0x00066666, 0x00000000, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x10000000, 0x11000000,
    0x11000000, 0x66100000, 0x66100000, 0x66110000,
    0x66110000, 0x66110000, 0x66110000, 0x66100000,
    0x60000000, 0x00000000, 0x00000000, 0x00000000,
};

static const TileSet goalTileSet = {
    COMPRESSION_NONE,
    4,
    (u32 *)goalTiles
};

static const VDPSprite goalVdpSprite = {
    0, 0,
    SPRITE_SIZE(2, 2),
    0,
    0
};

static const VDPSprite *goalVdpSprites[1] = { &goalVdpSprite };

static const AnimationFrame goalFrame = {
    1,
    (VDPSprite **)goalVdpSprites,
    (TileSet *)&goalTileSet,
    NULL,
    0
};

static const AnimationFrame *goalFrames[1] = { &goalFrame };

static const Animation goalAnim = {
    1,
    0,
    (AnimationFrame **)goalFrames,
    NULL
};

static const Animation *goalAnims[1] = { &goalAnim };

static const SpriteDefinition sprGoalDef = {
    PAL1,
    16, 16,
    1,
    (Animation **)goalAnims,
    4
};

void carregarTilesNivel(void)
{
    PAL_setPalette(PAL0, (lvl_atual == 2) ? pal_level2_bg : pal_level1_bg, DMA);
    PAL_setPalette(PAL1, pal_level1_spr, DMA);
    PAL_setPalette(PAL2, pal_level1_spr, DMA);
    PAL_setPalette(PAL3, pal_text, DMA);
    VDP_loadTileSet((lvl_atual == 2) ? &ts_mt2 : &ts_mt1, 0, DMA);
    VDP_setHorizontalScroll(BG_B, 0);
    VDP_setVerticalScroll(BG_B, 0);
}

void startLevel(u8 fase, u8 novoJogo)
{
    u8 vidas_antes = jog.vidas, bracelete_antes = jog.tem_bracelete, po_antes = jog.tem_po;
    u32 dinheiro_antes = jog.dinheiro;

    levelSet(fase);
    jogadorInit(&jog);
    if (!novoJogo)
    {
        jog.vidas = vidas_antes; jog.dinheiro = dinheiro_antes;
        jog.tem_bracelete = bracelete_antes; jog.tem_po = po_antes;
    }
    else { score = 0; lojaVendidos = 0; }

    jog.indice_caixa = (fase == 2) ? 2 : 1;
    inimigosRelease();
    inimigosInit();
    goalVisible = 1;
    hudScore = 0xFFFF; hudLives = 0xFF; hudDinheiro = 0xFFFFFFFF;

    VDP_clearPlane(BG_A, TRUE);
    VDP_clearPlane(BG_B, TRUE);
    carregarTilesNivel();

    cameraReset();
    levelDrawWindow(camX >> 3, camY >> 3, goalVisible);
    VDP_setHorizontalScroll(BG_A, -camX);
    VDP_setVerticalScroll(BG_A, camY);
    hudDraw();

    if (sprAlex) SPR_releaseSprite(sprAlex);
    if (sprAlexSoco) SPR_releaseSprite(sprAlexSoco);
    if (sprGoal) SPR_releaseSprite(sprGoal);
    sprAlex = SPR_addSprite(&spr_alex, 0, 0, TILE_ATTR(PAL1, 0, 0, 0));
    sprAlexSoco = SPR_addSprite(&spr_alex_nado_soco, 0, 0, TILE_ATTR(PAL1, 0, 0, 0));
    sprGoal = SPR_addSprite(&sprGoalDef, 0, 0, TILE_ATTR(PAL1, 0, 0, 0));
    SPR_setVisibility(sprAlexSoco, HIDDEN);
    alexSpriteUpdate();
    goalSpriteUpdate();
    tocarMusica(2);
    estado = ESTADO_JOGANDO;
}

void respawnLevel(void)
{
    u8 br = jog.tem_bracelete, po = jog.tem_po, vd = jog.vidas;
    u32 dn = jog.dinheiro;

    jogadorInit(&jog);
    jog.tem_bracelete = br; jog.tem_po = po; jog.dinheiro = dn; jog.vidas = vd;
    jog.indice_caixa = (lvl_atual == 2) ? 2 : 1;
    jog.timer_invencivel = 120;

    VDP_clearPlane(BG_A, TRUE);
    levelReset();
    inimigosRelease();
    inimigosInit();
    cameraReset();
    levelDrawWindow(camX >> 3, camY >> 3, goalVisible);
    VDP_setHorizontalScroll(BG_A, -camX);
    VDP_setVerticalScroll(BG_A, camY);
    goalSpriteUpdate();
    tocarMusica(2);
}
