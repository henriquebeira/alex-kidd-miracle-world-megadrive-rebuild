#include "hud_map.h"

#define MAPA_SETA_X (0x4D + 32 - 4)
#define MAPA_SETA_Y (0x74 - 0x18 + 16 - 4)
#define MAPA_SACO_X (8 + 32 - 8)
#define MAPA_SACO_Y (152 + 16 - 8)
#define MAPA_VIDAS_X (8 + 32)
#define MAPA_VIDAS_Y (168 + 16)
#define MAPA_BRACELETE_X (112 + 32)
#define MAPA_BRACELETE_Y (152 + 16)
#define MAPA_PO_X (176 + 32)
#define MAPA_PO_Y (152 + 16)
#define MAPA_SETA_ITEM_X0 (0x74 + 32 - 4)
#define MAPA_SETA_ITEM_Y0 (0x8E + 16 - 4)
#define MAPA_SETA_ITEM_X_MIN (0x70 + 32 - 4)
#define MAPA_SETA_ITEM_X_MAX (0xE8 + 32 - 4)
#define MAPA_SETA_ITEM_Y_MIN (0x88 + 16 - 4)
#define MAPA_SETA_ITEM_Y_MAX (0x9C + 16 - 4)
#define MAPA_SETA_ITEM_VEL 2
#define MAX_DIGITOS_MAPA 14

static u16 hudScore = 0xFFFF;
static u8 hudLives = 0xFF;
static u32 hudDinheiro = 0xFFFFFFFF;

static Sprite *sprSeta = NULL;
static Sprite *sprSacoIcone = NULL;
static Sprite *sprCabeca = NULL;
static Sprite *sprScoreTxt = NULL;
static Sprite *sprDigitos[MAX_DIGITOS_MAPA];
static u16 nDigitosMapa = 0;

static Sprite *sprIconeBracelete = NULL;
static Sprite *sprIconePo = NULL;
static Sprite *sprSetaItem = NULL;
static s16 setaItemX = MAPA_SETA_ITEM_X0;
static s16 setaItemY = MAPA_SETA_ITEM_Y0;
static u16 timer_mapa = 0;

void hudResetCache(void)
{
    hudScore = 0xFFFF;
    hudLives = 0xFF;
    hudDinheiro = 0xFFFFFFFF;
}

void hudDraw(void)
{
    char buf[40];
    char dig[8];
    u16 i;

    if (estado != ESTADO_LOJA) return;
    if (score == hudScore && jog.vidas == hudLives && jog.dinheiro == hudDinheiro) return;

    hudScore = score;
    hudLives = jog.vidas;
    hudDinheiro = jog.dinheiro;
    num6(score, dig);

    i = 0;
    buf[i++] = 'S'; buf[i++] = 'C'; buf[i++] = 'O'; buf[i++] = 'R'; buf[i++] = 'E';
    buf[i++] = ' ';
    buf[i++] = dig[0]; buf[i++] = dig[1]; buf[i++] = dig[2];
    buf[i++] = dig[3]; buf[i++] = dig[4]; buf[i++] = dig[5];
    buf[i++] = ' '; buf[i++] = ' ';
    buf[i++] = 'L'; buf[i++] = 'I'; buf[i++] = 'V'; buf[i++] = 'E'; buf[i++] = 'S';
    buf[i++] = ' ';
    buf[i++] = (char)('0' + jog.vidas);
    buf[i++] = ' '; buf[i++] = ' ';
    buf[i++] = '$';
    num6(jog.dinheiro, dig);
    buf[i++] = dig[0]; buf[i++] = dig[1]; buf[i++] = dig[2];
    buf[i++] = dig[3]; buf[i++] = dig[4]; buf[i++] = dig[5];
    buf[i] = 0;
    VDP_drawTextBG(BG_B, buf, 1, 0);
}

static void mapaNumero(u32 v, s16 rightX, s16 y)
{
    char dig[8];
    s16 i, n;
    numPad(v, 6, dig);
    n = 6;
    while (n > 1 && dig[6 - n] == ' ') n--;
    for (i = 0; i < n; i++)
    {
        Sprite *s;
        if (nDigitosMapa >= MAX_DIGITOS_MAPA) return;
        s = SPR_addSprite(&spr_digitos, rightX - (n - i) * 8, y, TILE_ATTR(PAL2, 0, 0, 0));
        if (s) SPR_setAnimAndFrame(s, 0, dig[6 - n + i] - '0');
        sprDigitos[nDigitosMapa++] = s;
    }
}

void showMap(void)
{
    u16 i;

    if (sprAlex) SPR_setVisibility(sprAlex, HIDDEN);
    if (sprAlexSoco) SPR_setVisibility(sprAlexSoco, HIDDEN);
    inimigosSetVisible(HIDDEN);

    VDP_clearPlane(BG_A, TRUE);
    VDP_clearPlane(BG_B, TRUE);
    VDP_setHorizontalScroll(BG_A, 0);
    VDP_setVerticalScroll(BG_A, 0);
    PAL_setPalette(PAL0, img_mapa.palette->data, DMA);
    VDP_drawImageEx(BG_A, &img_mapa, TILE_ATTR_FULL(PAL0, FALSE, FALSE, FALSE, TILE_USER_INDEX), 0, 0, FALSE, TRUE);

    if (sprSeta) SPR_releaseSprite(sprSeta);
    sprSeta = SPR_addSprite(&spr_seta,
                            (lvl_atual == 2) ? (0x44 + 32 - 4) : MAPA_SETA_X,
                            (lvl_atual == 2) ? (0x64 - 0x18 + 16 - 4) : MAPA_SETA_Y,
                            TILE_ATTR(PAL2, 0, 0, 0));

    if (sprSacoIcone) SPR_releaseSprite(sprSacoIcone);
    sprSacoIcone = SPR_addSprite(&spr_enemies, MAPA_SACO_X, MAPA_SACO_Y, TILE_ATTR(PAL2, 0, 0, 0));
    if (sprSacoIcone)
        SPR_setAnimAndFrame(sprSacoIcone, ENEMY_MONEYBAG_BIG >> 2, ENEMY_MONEYBAG_BIG & 3);

    if (sprCabeca) SPR_releaseSprite(sprCabeca);
    sprCabeca = SPR_addSprite(&spr_cabeca, MAPA_VIDAS_X, MAPA_VIDAS_Y, TILE_ATTR(PAL2, 0, 0, 0));

    if (sprScoreTxt) SPR_releaseSprite(sprScoreTxt);
    sprScoreTxt = SPR_addSprite(&spr_score, 80 + 32, 176 + 16, TILE_ATTR(PAL2, 0, 0, 0));

    for (i = 0; i < nDigitosMapa; i++)
        if (sprDigitos[i]) SPR_releaseSprite(sprDigitos[i]);
    nDigitosMapa = 0;
    mapaNumero(jog.dinheiro, 80 + 32, 160 + 16);
    mapaNumero(jog.vidas, 48 + 32, 176 + 16);
    mapaNumero(score, 168 + 32, 176 + 16);

    if (sprIconeBracelete) { SPR_releaseSprite(sprIconeBracelete); sprIconeBracelete = NULL; }
    if (sprIconePo) { SPR_releaseSprite(sprIconePo); sprIconePo = NULL; }
    if (sprSetaItem) { SPR_releaseSprite(sprSetaItem); sprSetaItem = NULL; }

    if (jog.tem_bracelete)
        sprIconeBracelete = SPR_addSprite(&spr_icone_bracelete, MAPA_BRACELETE_X, MAPA_BRACELETE_Y, TILE_ATTR(PAL0, 0, 0, 0));
    if (jog.tem_po)
        sprIconePo = SPR_addSprite(&spr_icone_po, MAPA_PO_X, MAPA_PO_Y, TILE_ATTR(PAL0, 0, 0, 0));
    if (jog.tem_bracelete || jog.tem_po)
    {
        setaItemX = MAPA_SETA_ITEM_X0;
        setaItemY = MAPA_SETA_ITEM_Y0;
        sprSetaItem = SPR_addSprite(&spr_seta, setaItemX, setaItemY, TILE_ATTR(PAL2, 0, 0, 0));
    }

    timer_mapa = 0;
    estado = ESTADO_MAPA;
}

static void exitMap(void)
{
    s16 ctx, cty;
    u16 i;

    if (sprSeta) { SPR_releaseSprite(sprSeta); sprSeta = NULL; }
    if (sprSacoIcone) { SPR_releaseSprite(sprSacoIcone); sprSacoIcone = NULL; }
    if (sprCabeca) { SPR_releaseSprite(sprCabeca); sprCabeca = NULL; }
    if (sprScoreTxt) { SPR_releaseSprite(sprScoreTxt); sprScoreTxt = NULL; }
    for (i = 0; i < nDigitosMapa; i++)
        if (sprDigitos[i]) SPR_releaseSprite(sprDigitos[i]);
    nDigitosMapa = 0;
    if (sprIconeBracelete) { SPR_releaseSprite(sprIconeBracelete); sprIconeBracelete = NULL; }
    if (sprIconePo) { SPR_releaseSprite(sprIconePo); sprIconePo = NULL; }
    if (sprSetaItem) { SPR_releaseSprite(sprSetaItem); sprSetaItem = NULL; }

    VDP_clearPlane(BG_A, TRUE);
    VDP_clearPlane(BG_B, TRUE);
    carregarTilesNivel();

    ctx = camX >> 3;
    cty = camY >> 3;
    levelDrawWindow(ctx, cty, goalVisible);
    VDP_setHorizontalScroll(BG_A, -(camX & 7));
    VDP_setVerticalScroll(BG_A, camY & 7);

    hudResetCache();
    hudDraw();
    if (sprAlex) SPR_setVisibility(sprAlex, VISIBLE);
    inimigosSetVisible(VISIBLE);
    alexSpriteUpdate();
    estado = ESTADO_JOGANDO;
}

void mapUpdate(u16 botoes, u16 botoes_novos)
{
    timer_mapa++;
    if (sprSeta)
        SPR_setVisibility(sprSeta, ((timer_mapa >> 3) & 1) ? HIDDEN : VISIBLE);

    if (sprSetaItem)
    {
        if (botoes & BUTTON_LEFT) setaItemX -= MAPA_SETA_ITEM_VEL;
        if (botoes & BUTTON_RIGHT) setaItemX += MAPA_SETA_ITEM_VEL;
        if (botoes & BUTTON_UP) setaItemY -= MAPA_SETA_ITEM_VEL;
        if (botoes & BUTTON_DOWN) setaItemY += MAPA_SETA_ITEM_VEL;
        if (setaItemX < MAPA_SETA_ITEM_X_MIN) setaItemX = MAPA_SETA_ITEM_X_MIN;
        if (setaItemX > MAPA_SETA_ITEM_X_MAX) setaItemX = MAPA_SETA_ITEM_X_MAX;
        if (setaItemY < MAPA_SETA_ITEM_Y_MIN) setaItemY = MAPA_SETA_ITEM_Y_MIN;
        if (setaItemY > MAPA_SETA_ITEM_Y_MAX) setaItemY = MAPA_SETA_ITEM_Y_MAX;
        SPR_setPosition(sprSetaItem, setaItemX, setaItemY);

        if ((botoes_novos & (BUTTON_A | BUTTON_B)) && (jog.tem_bracelete || jog.tem_po))
        {
            s16 px = setaItemX + 8;
            s16 py = setaItemY + 8;
            if (jog.tem_bracelete && px >= MAPA_BRACELETE_X - 12 && px < MAPA_BRACELETE_X + 28 &&
                py >= MAPA_BRACELETE_Y - 12 && py < MAPA_BRACELETE_Y + 28)
            {
                jog.tem_bracelete = 0;
                jog.bracelete_ativo = 1;
                if (sprIconeBracelete) { SPR_releaseSprite(sprIconeBracelete); sprIconeBracelete = NULL; }
                XGM2_playPCM(sfx_powerup, sizeof(sfx_powerup), SOUND_PCM_CH3);
            }
            else if (jog.tem_po && px >= MAPA_PO_X - 12 && px < MAPA_PO_X + 28 &&
                     py >= MAPA_PO_Y - 12 && py < MAPA_PO_Y + 28)
            {
                jog.tem_po = 0;
                jog.timer_invencivel = 0x05FF;
                if (sprIconePo) { SPR_releaseSprite(sprIconePo); sprIconePo = NULL; }
                XGM2_playPCM(sfx_powerup, sizeof(sfx_powerup), SOUND_PCM_CH3);
            }
        }
    }

    if (botoes_novos & BUTTON_START)
        exitMap();
}
