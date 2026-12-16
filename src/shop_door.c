#include "shop_door.h"
#include "hud_map.h"

#define TILE_LOJA_PRETO      (TILE_USER_INDEX + 800)
#define TILE_LOJA_AZUL       (TILE_USER_INDEX + 801)
#define TILE_LOJA_FONTE_PRT  (TILE_USER_INDEX + 802)
#define TILE_LOJA_FONTE_AZL  (TILE_USER_INDEX + 898)

static const u32 tileSolidoCor1[8] = {
    0x11111111, 0x11111111, 0x11111111, 0x11111111,
    0x11111111, 0x11111111, 0x11111111, 0x11111111
};

static const u32 tileSolidoCor2[8] = {
    0x22222222, 0x22222222, 0x22222222, 0x22222222,
    0x22222222, 0x22222222, 0x22222222, 0x22222222
};

static s16 lojaX, lojaY;
static s16 lojaVelX, lojaVelY;
static u8 lojaNoChao, lojaEsquerda;
static u16 lojaTimerAnim;
static u8 lojaFrameAnim;
static u16 lojaCooldown;

static u8 portaSaindo = 0;
static u8 portaFase = 0;
static u16 portaTimer = 0;

static void portaDefinirMascaraTenda(u8 altaPrioridade)
{
    s16 tx, ty;
    for (ty = 15; ty <= 20; ty++)
    {
        for (tx = 8; tx <= 11; tx++)
        {
            u8 tile = levelTileAt(tx, ty);
            u8 attr = levelAttrAt(tx, ty);
            u16 cell = TILE_ATTR_FULL(PAL0, altaPrioridade, (attr >> 2) & 1, (attr >> 1) & 1, tile);
            VDP_setTileMapXY(BG_A, cell, (u16)(tx & 63), (u16)((ty + win_vram_y) & 31));
        }
    }
}

void iniciarEntradaPorta(void)
{
    portaSaindo = 0;
    portaFase = 0;
    portaTimer = 0;
    portaDefinirMascaraTenda(TRUE);
    estado = ESTADO_PORTA;
}

static const Image *lojaImagem(void)
{
    switch (lojaVendidos)
    {
        case 1: return &img_loja1;
        case 2: return &img_loja2;
        case 3: return &img_loja3;
        case 4: return &img_loja4;
        case 5: return &img_loja5;
        case 6: return &img_loja6;
        case 7: return &img_loja7;
        default: return &img_loja0;
    }
}

static void lojaPrepararFontes(void)
{
    u16 t, r, s;
    u32 bufPrt[8], bufAzl[8];

    VDP_loadTileData(tileSolidoCor1, TILE_LOJA_PRETO, 1, DMA);
    VDP_loadTileData(tileSolidoCor2, TILE_LOJA_AZUL, 1, DMA);

    for (t = 0; t < 96; t++)
    {
        u32 *src = (u32 *)(TILE_FONT_INDEX * 32 + t * 32);
        (void)src;
        for (r = 0; r < 8; r++)
        {
            u32 row = 0;
            u8 glyph = font_default[t * 8 + r];
            for (s = 0; s < 8; s++)
            {
                u32 pix = (glyph & (0x80 >> s)) ? 0xF : 0x1;
                row |= pix << ((7 - s) * 4);
            }
            bufPrt[r] = row;
            bufAzl[r] = (row & 0xFFFFFFFF);
            for (s = 0; s < 8; s++)
            {
                if (((bufAzl[r] >> (s * 4)) & 0xF) == 1)
                    bufAzl[r] = (bufAzl[r] & ~(0xFUL << (s * 4))) | (2UL << (s * 4));
            }
        }
        VDP_loadTileData(bufPrt, TILE_LOJA_FONTE_PRT + t, 1, CPU);
        VDP_loadTileData(bufAzl, TILE_LOJA_FONTE_AZL + t, 1, CPU);
    }
}

static void lojaDesenharTextoSolido(const char *str, u16 x, u16 y, u16 baseTile)
{
    u16 i = 0;
    while (str[i])
    {
        u8 c = (u8)str[i];
        u16 idx = (c >= 32 && c < 128) ? (c - 32) : 0;
        VDP_setTileMapXY(BG_B, TILE_ATTR_FULL(PAL3, TRUE, FALSE, FALSE, baseTile + idx), x + i, y);
        i++;
    }
}

static void lojaDesenharPrecos(void)
{
    static const char *nomesPrecos[3] = { "200", "100", "100" };
    static const u16 colPrecos[3] = { 14, 18, 22 };
    u8 k;

    VDP_setTextPalette(PAL3);
    for (k = 0; k < 3; k++)
    {
        if (lojaVendidos & (1 << k))
            VDP_drawTextBG(BG_B, "   ", colPrecos[k], 11);
        else
            VDP_drawTextBG(BG_B, nomesPrecos[k], colPrecos[k], 11);
    }
}

static void lojaDesenhar(void)
{
    const Image *img = lojaImagem();
    VDP_clearPlane(BG_A, TRUE);
    VDP_clearPlane(BG_B, TRUE);
    PAL_setPalette(PAL0, img->palette->data, DMA);
    PAL_setColor(48 + 1, 0x0000);
    PAL_setColor(48 + 2, img->palette->data[0]);
    PAL_setColor(48 + 15, 0x0EEE);
    lojaPrepararFontes();

    VDP_drawImageEx(BG_A, img, TILE_ATTR_FULL(PAL0, FALSE, FALSE, FALSE, 1), 0, 0, FALSE, TRUE);

    lojaDesenharPrecos();
    hudResetCache();
    hudDraw();
}

static void lojaMensagem(const char *linha1, const char *linha2)
{
    static const u16 zeros[40] = { 0 };
    u8 r;

    for (r = 4; r <= 7; r++)
        VDP_setTileMapDataRect(BG_B, zeros, 0, r, 40, 1, 40, DMA);

    if (linha1)
    {
        VDP_fillTileMapRect(BG_B, TILE_ATTR_FULL(PAL3, TRUE, FALSE, FALSE, TILE_LOJA_PRETO), 4, 4, 32, 4);
        lojaDesenharTextoSolido(linha1, 6, 5, TILE_LOJA_FONTE_PRT);
        if (linha2) lojaDesenharTextoSolido(linha2, 6, 6, TILE_LOJA_FONTE_PRT);
        XGM2_playPCM(sfx_texto, sizeof(sfx_texto), SOUND_PCM_CH2);
    }
}

static void lojaSpriteUpdate(void)
{
    s16 frame;
    if (!lojaNoChao)
        frame = lojaEsquerda ? ALEX_AIR_L : ALEX_AIR_R;
    else if (lojaVelX != 0)
        frame = (lojaEsquerda ? ALEX_WALK_L0 : ALEX_WALK_R0) + lojaFrameAnim;
    else
        frame = ALEX_IDLE_R;
    SPR_setAnimAndFrame(sprAlex, frame >> 2, frame & 3);
    SPR_setHFlip(sprAlex, (lojaVelX == 0 && lojaNoChao && lojaEsquerda) ? TRUE : FALSE);
    SPR_setPosition(sprAlex, 32 + lojaX - 8, 16 + lojaY - 4);
    SPR_setVisibility(sprAlex, VISIBLE);
}

static void enterShop(void)
{
    inimigosSetVisible(HIDDEN);
    VDP_setHorizontalScroll(BG_A, 0);
    VDP_setVerticalScroll(BG_A, 0);
    lojaX = 40;
    lojaY = 136;
    lojaVelX = 0;
    lojaVelY = 0;
    lojaNoChao = 1;
    lojaEsquerda = 0;
    lojaCooldown = 0;
    estado = ESTADO_LOJA;
    lojaDesenhar();
    lojaMensagem("WELCOME! PLEASE BUY", "THE THINGS THAT YOU LIKE.");
    lojaSpriteUpdate();
}

static void exitShop(void)
{
    s16 ctx, cty;
    jog.x = ((pos_t)96) << 8;
    jog.y = ((pos_t)136) << 8;
    jog.vel_x = 0;
    jog.vel_y = 0;
    jog.no_chao = 1;
    jog.olhando_esquerda = 0;
    if (jog.tem_moto && !jog.montado)
    {
        jog.montado = 1;
        jog.vel_x = 0x100;
    }

    VDP_clearPlane(BG_A, TRUE);
    VDP_clearPlane(BG_B, TRUE);
    carregarTilesNivel();
    cameraReset();

    ctx = camX >> 3;
    cty = camY >> 3;
    levelDrawWindow(ctx, cty, goalVisible);
    VDP_setHorizontalScroll(BG_A, -camX);
    VDP_setVerticalScroll(BG_A, camY);

    inimigosSetVisible(VISIBLE);
    alexSpriteUpdate();

    if (jog.montado)
    {
        estado = ESTADO_JOGANDO;
    }
    else
    {
        jog.x = ((pos_t)80) << 8;
        portaSaindo = 1;
        portaFase = 1;
        portaTimer = 33;
        portaDefinirMascaraTenda(TRUE);
        if (sprAlex) SPR_setVisibility(sprAlex, VISIBLE);
        alexSpriteUpdate();
        estado = ESTADO_PORTA;
    }
}

void portaUpdate(void)
{
    s16 ax = pos_px(jog.x);

    jog.timer_anim++;
    if ((jog.timer_anim & 7) == 0)
    {
        jog.frame_anim++;
        if (jog.frame_anim >= 3) jog.frame_anim = 0;
    }

    if (!portaSaindo)
    {
        if (portaFase == 0)
        {
            if (ax < 96) { jog.x += 0x80; jog.olhando_esquerda = 0; jog.vel_x = 0x80; }
            else if (ax > 96) { jog.x -= 0x80; jog.olhando_esquerda = 1; jog.vel_x = -0x80; }
            else { portaFase = 1; portaTimer = 33; jog.olhando_esquerda = 1; }
        }
        else
        {
            jog.x -= 0x80;
            jog.vel_x = -0x80;
            if (portaTimer > 0) portaTimer--;
            else
            {
                jog.vel_x = 0;
                portaDefinirMascaraTenda(FALSE);
                enterShop();
                return;
            }
        }
    }
    else
    {
        jog.x += 0x80;
        jog.vel_x = 0x80;
        jog.olhando_esquerda = 0;
        if (portaTimer > 0) portaTimer--;
        else
        {
            jog.vel_x = 0;
            portaDefinirMascaraTenda(FALSE);
            estado = ESTADO_JOGANDO;
        }
    }
    alexSpriteUpdate();
}

static void lojaComprar(u8 item)
{
    static const u16 precos[3] = { 200, 100, 100 };
    if (jog.dinheiro < precos[item])
    {
        lojaMensagem("YOU ARE SHORT OF MONEY,", "AREN'T YOU?");
        lojaCooldown = 90;
        return;
    }
    jog.dinheiro -= precos[item];
    lojaVendidos |= (u8)(1 << item);
    if (item == 0) jog.tem_moto = 1;
    else if (item == 1) jog.tem_bracelete = 1;
    else jog.tem_po = 1;
    XGM2_playPCM(sfx_powerup, sizeof(sfx_powerup), SOUND_PCM_CH2);
    lojaDesenhar();
    lojaMensagem("THANK YOU.", NULL);
    lojaCooldown = 90;
}

void lojaUpdate(u16 botoes, u16 botoes_novos)
{
    static const s16 itemX[3] = { 80, 112, 144 };
    u8 k;

    if (lojaCooldown > 0) lojaCooldown--;

    if ((botoes_novos & BUTTON_UP) && lojaX >= 32 && lojaX <= 56 && lojaNoChao)
    {
        exitShop();
        return;
    }

    if (botoes & BUTTON_LEFT)
    {
        lojaVelX -= 0x40;
        if (lojaVelX < -0x200) lojaVelX = -0x200;
        lojaEsquerda = 1;
    }
    else if (botoes & BUTTON_RIGHT)
    {
        lojaVelX += 0x40;
        if (lojaVelX > 0x200) lojaVelX = 0x200;
        lojaEsquerda = 0;
    }
    else
    {
        if (lojaVelX > 0) { lojaVelX -= 0x20; if (lojaVelX < 0) lojaVelX = 0; }
        else if (lojaVelX < 0) { lojaVelX += 0x20; if (lojaVelX > 0) lojaVelX = 0; }
    }

    if ((botoes_novos & BUTTON_C) && lojaNoChao)
    {
        lojaVelY = -0x200;
        lojaNoChao = 0;
        XGM2_playPCM(sfx_pulo, sizeof(sfx_pulo), SOUND_PCM_CH1);
    }
    if (!lojaNoChao)
    {
        if (!((botoes & BUTTON_C) && lojaVelY < 0)) lojaVelY += 0x40;
        if (lojaVelY > 0x400) lojaVelY = 0x400;
    }

    lojaX += lojaVelX >> 8;
    if (lojaX < 24) { lojaX = 24; lojaVelX = 0; }
    if (lojaX > 216) { lojaX = 216; lojaVelX = 0; }
    lojaY += lojaVelY >> 8;
    if (lojaY >= 136) { lojaY = 136; lojaVelY = 0; lojaNoChao = 1; }

    lojaTimerAnim++;
    if (lojaVelX != 0 && lojaNoChao && (lojaTimerAnim & 7) == 0)
    {
        lojaFrameAnim++;
        if (lojaFrameAnim >= 3) lojaFrameAnim = 0;
    }

    if (lojaCooldown == 0)
    {
        for (k = 0; k < 3; k++)
        {
if (lojaVendidos & (1 << k)) continue;
if (lojaX + ALEX_W > itemX[k] && lojaX < itemX[k] + 24 &&
lojaY < 104 && lojaY + ALEX_H > 80)
{
lojaComprar(k);
break;
}
}
}
lojaSpriteUpdate();
}
