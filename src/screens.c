#include "screens.h"
#include "demo1_data.h"

extern const u16 pal_text[16];

static const Image *tituloEtapas[6] = {
    &img_titulo_stage0, &img_titulo_stage1, &img_titulo_stage2,
    &img_titulo_stage3, &img_titulo_stage4, &img_titulo_stage5
};

static const u16 tituloLogoCores[4] = { 0x000E, 0x00EE, 0x00A0, 0x00EE };
static const u8 tituloCenas[6][4] = {
    { 23, 1, 14, 9 }, { 15, 15, 16, 8 }, { 3, 1, 9, 10 },
    { 26, 8, 11, 14 }, { 3, 9, 14, 18 }, { 16, 21, 19, 5 }
};

static u16 tituloLogoIdx = 2;
static u16 tituloLogoTimer = 0;
static u16 tituloTimer = 0x01D0;
static u8 tituloLogoPasso = 0;
static u8 tituloCena = 0;
static u8 tituloCenaTimer = 0;
static u8 stageSelectAtivo = 0;
static u8 stageSelectFase = 1;

u8 demoAtiva = 0;
static u16 demoIdx = 0;
static u8 demoDuracao = 0;
static u16 demoBotoes = 0;

static u8 transFase = 1;
static u8 transNovoJogo = 1;
static u16 transTimer = 0;
static u8 transCol = 12;
static u8 transComendo = 0;
static Sprite *sprTransSeta = NULL;

static u8 continueContagem = 0;
static u8 continueFeito = 0;

static void tituloDesenharStageSelect(void)
{
    PAL_setColor(48 + 1, 0x0000);
    PAL_setColor(48 + 15, 0x0000);
    VDP_setTextPalette(PAL3);
    VDP_drawTextBG(BG_B, "  STAGE SELECT: PHASE 1  ", 7, 26);
    if (stageSelectFase == 2)
        VDP_drawTextBG(BG_B, "  STAGE SELECT: PHASE 2  ", 7, 26);
}

void showTitle(void)
{
    u8 i;
    (void)tituloEtapas;
    demoAtiva = 0;
    stageSelectAtivo = 0;
    stageSelectFase = 1;
    musicaAtual = 0;
    XGM2_stop();
    tituloTimer = 0x01D0;

    VDP_clearPlane(BG_A, TRUE);
    VDP_clearPlane(BG_B, TRUE);
    VDP_setHorizontalScroll(BG_A, 0);
    VDP_setVerticalScroll(BG_A, 0);
    VDP_setHorizontalScroll(BG_B, 0);
    VDP_setVerticalScroll(BG_B, 0);

    if (sprAlex) { SPR_releaseSprite(sprAlex); sprAlex = NULL; }
    if (sprAlexSoco) { SPR_releaseSprite(sprAlexSoco); sprAlexSoco = NULL; }
    if (sprGoal) { SPR_releaseSprite(sprGoal); sprGoal = NULL; }
    inimigosRelease();

    PAL_setPalette(PAL0, img_titulo.palette->data, DMA);
    PAL_setPalette(PAL3, pal_text, DMA);
    VDP_setTextPalette(PAL3);
    tituloLogoIdx = 16 + 1;
    PAL_setColor(tituloLogoIdx, tituloLogoCores[0]);
    tituloLogoTimer = 0;
    tituloLogoPasso = 0;

    VDP_drawImageEx(BG_A, &img_titulo, TILE_ATTR_FULL(PAL0, FALSE, FALSE, FALSE, TILE_USER_INDEX), 0, 0, FALSE, TRUE);

    PAL_setColor(32 + 1, img_titulo.palette->data[0]);
    VDP_loadTileData(img_tampa.tileset->tiles, TILE_USER_INDEX + 850, 1, DMA);
    tituloCena = 0;
    tituloCenaTimer = 32;

    for (i = 0; i < 6; i++)
        VDP_fillTileMapRect(BG_A,
            TILE_ATTR_FULL(PAL2, FALSE, FALSE, FALSE, TILE_USER_INDEX + 850),
            tituloCenas[i][0], tituloCenas[i][1], tituloCenas[i][2], tituloCenas[i][3]);

    VDP_drawImageEx(BG_B, &img_titulo_logo, TILE_ATTR_FULL(PAL1, TRUE, FALSE, FALSE, TILE_USER_INDEX + 860), 10, 3, FALSE, TRUE);
    tocarMusica(1);
    estado = ESTADO_TITULO;
}

void demoInterceptarControles(u16 *botoes, u16 *botoes_novos, u16 *botoesAtual)
{
    if (!demoAtiva) return;

    if (*botoes_novos & (BUTTON_B | BUTTON_START))
    {
        showTitle();
        return;
    }

    u16 ant = demoBotoes;
    if (demoDuracao > 0) demoDuracao--;
    if (demoDuracao == 0)
    {
        if (demo1Input[demoIdx] == 0)
        {
            showTitle();
            return;
        }
        else
        {
            u8 sms = demo1Input[demoIdx + 1];
            demoDuracao = demo1Input[demoIdx];
            demoIdx += 2;
            demoBotoes = 0;
            if (sms & 0x01) demoBotoes |= BUTTON_UP;
            if (sms & 0x02) demoBotoes |= BUTTON_DOWN;
            if (sms & 0x04) demoBotoes |= BUTTON_LEFT;
            if (sms & 0x08) demoBotoes |= BUTTON_RIGHT;
            if (sms & 0x10) demoBotoes |= BUTTON_C;
            if (sms & 0x20) demoBotoes |= BUTTON_B;
        }
    }

    if (demoAtiva)
    {
        *botoes = demoBotoes;
        *botoes_novos = *botoes & (u16)~ant;
        *botoesAtual = *botoes;
    }
}

void titleUpdate(u16 botoes_novos)
{
    if (tituloCena < 6 && --tituloCenaTimer == 0)
    {
        tituloCenaTimer = 32;
        VDP_setTileMapEx(BG_A, img_titulo.tilemap,
                         TILE_ATTR_FULL(PAL0, FALSE, FALSE, FALSE, TILE_USER_INDEX),
                         tituloCenas[tituloCena][0], tituloCenas[tituloCena][1],
                         tituloCenas[tituloCena][0], tituloCenas[tituloCena][1],
                         tituloCenas[tituloCena][2], tituloCenas[tituloCena][3], CPU);
        tituloCena++;
    }

    if (tituloCena >= 6 && ++tituloLogoTimer >= 3)
    {
        tituloLogoTimer = 0;
        tituloLogoPasso = (tituloLogoPasso + 1) & 3;
        PAL_setColor(tituloLogoIdx, tituloLogoCores[tituloLogoPasso]);
    }

    if (stageSelectAtivo)
    {
        if (botoes_novos & (BUTTON_UP | BUTTON_DOWN | BUTTON_LEFT | BUTTON_RIGHT))
        {
            stageSelectFase = (stageSelectFase == 1) ? 2 : 1;
            tituloDesenharStageSelect();
            XGM2_playPCM(sfx_texto, sizeof(sfx_texto), SOUND_PCM_CH2);
        }
        else if (botoes_novos & (BUTTON_START | BUTTON_B))
        {
            PAL_setPalette(PAL3, pal_text, DMA);
            showTransicao(stageSelectFase, 1);
        }
        return;
    }

    if ((botoesAtual & BUTTON_A) && (botoes_novos & BUTTON_START))
    {
        stageSelectAtivo = 1;
        stageSelectFase = 1;
        tituloDesenharStageSelect();
        XGM2_playPCM(sfx_powerup, sizeof(sfx_powerup), SOUND_PCM_CH3);
        return;
    }

    if ((botoes_novos & BUTTON_B) || ((botoes_novos & BUTTON_START) && !(botoesAtual & BUTTON_A)))
    {
        PAL_setPalette(PAL3, pal_text, DMA);
        showTransicao(1, 1);
    }
    else if (tituloTimer > 0)
    {
        tituloTimer--;
        if (tituloTimer == 0)
        {
            PAL_setPalette(PAL3, pal_text, DMA);
            demoAtiva = 1;
            demoIdx = 0;
            demoDuracao = 1;
            demoBotoes = 0;
            startLevel(2, 1);
            jog.tem_moto = 1;
            jog.montado = 1;
            jog.vel_x = 0x100;
        }
    }
}

void showTransicao(u8 fase, u8 novoJogo)
{
    transFase = fase;
    transNovoJogo = novoJogo;
    transTimer = 0;
    transCol = 12;
    transComendo = 0;

    if (sprAlex) SPR_setVisibility(sprAlex, HIDDEN);
    if (sprAlexSoco) SPR_setVisibility(sprAlexSoco, HIDDEN);
    if (sprGoal) SPR_setVisibility(sprGoal, HIDDEN);
    inimigosSetVisible(HIDDEN);

    VDP_clearPlane(BG_A, TRUE);
    VDP_clearPlane(BG_B, TRUE);
    VDP_setHorizontalScroll(BG_A, 0);
    VDP_setVerticalScroll(BG_A, 0);
    VDP_setHorizontalScroll(BG_B, 0);
    VDP_setVerticalScroll(BG_B, 0);

    PAL_setPalette(PAL0, img_mapa.palette->data, DMA);
    PAL_setPalette(PAL1, img_comendo0.palette->data, DMA);
    PAL_setPalette(PAL2, pal_level1_spr, DMA);

    VDP_drawImageEx(BG_A, &img_mapa, TILE_ATTR_FULL(PAL0, FALSE, FALSE, FALSE, TILE_USER_INDEX), 0, 0, FALSE, TRUE);
    VDP_fillTileMapRect(BG_A, TILE_ATTR_FULL(PAL0, FALSE, FALSE, FALSE, TILE_USER_INDEX), transCol, 2, 32 - transCol, 18);
    VDP_drawImageEx(BG_B, &img_comendo0, TILE_ATTR_FULL(PAL1, FALSE, FALSE, FALSE, TILE_USER_INDEX + 512), 31, 18, FALSE, TRUE);

    if (sprTransSeta) SPR_releaseSprite(sprTransSeta);
    sprTransSeta = SPR_addSprite(&spr_seta,
                                 (fase == 2) ? (0x44 + 32 - 4) : (0x4D + 32 - 4),
                                 (fase == 2) ? (0x64 + 16 - 28) : (0x74 + 16 - 28),
                                 TILE_ATTR(PAL2, 0, 0, 0));
    if (sprTransSeta) SPR_setVisibility(sprTransSeta, HIDDEN);

    tocarMusica(5);
    estado = ESTADO_TRANSICAO;
}

void transicaoUpdate(void)
{
    u8 comendo;
    transTimer++;

    if (transCol < 32 && (transTimer % 3) == 0)
    {
        VDP_setTileMapEx(BG_A, img_mapa.tilemap,
                         TILE_ATTR_FULL(PAL0, FALSE, FALSE, FALSE, TILE_USER_INDEX),
                         transCol, 2, transCol, 2, 1, 18, CPU);
        transCol++;
    }

    comendo = (transTimer / 25) & 1;
    if (comendo != transComendo)
    {
        transComendo = comendo;
        VDP_drawImageEx(BG_B, comendo ? &img_comendo1 : &img_comendo0,
                        TILE_ATTR_FULL(PAL1, FALSE, FALSE, FALSE, TILE_USER_INDEX + 512),
                        31, 18, FALSE, TRUE);
    }

    if (sprTransSeta && transCol >= 32)
        SPR_setVisibility(sprTransSeta, ((transTimer >> 3) & 1) ? HIDDEN : VISIBLE);

    if (transTimer >= 140)
    {
        if (sprTransSeta) { SPR_releaseSprite(sprTransSeta); sprTransSeta = NULL; }
        startLevel(transFase, transNovoJogo);
    }
}

void showGameOver(void)
{
    static const u16 pal_text_go[16] = {
        0x0000, 0x0EEE, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
        0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0EEE,
    };
    char dig[8];
    char buf[16];
    s16 i;

    if (sprAlex) SPR_setVisibility(sprAlex, HIDDEN);
    if (sprAlexSoco) SPR_setVisibility(sprAlexSoco, HIDDEN);
    if (sprGoal) SPR_setVisibility(sprGoal, HIDDEN);
    inimigosSetVisible(HIDDEN);

    VDP_clearPlane(BG_A, TRUE);
    VDP_clearPlane(BG_B, TRUE);
    VDP_setHorizontalScroll(BG_A, 0);
    VDP_setVerticalScroll(BG_A, 0);
    PAL_setPalette(PAL3, pal_text_go, DMA);
    VDP_setTextPalette(PAL3);

    VDP_drawText("GAME OVER", 15, 10);
    num6(score, dig);
    buf[0] = 'S'; buf[1] = 'C'; buf[2] = 'O'; buf[3] = 'R';
    buf[4] = 'E'; buf[5] = ' ';
    for (i = 0; i < 6; i++) buf[6 + i] = dig[i];
    buf[12] = 0;
    VDP_drawText(buf, 14, 12);

    tocarMusica(6);
    timer_fim = 192;
    continueContagem = 0;
    continueFeito = 0;
    estado = ESTADO_FIM_JOGO;
}

void gameOverUpdate(u16 botoes, u16 botoes_novos)
{
    if (continueFeito)
    {
        if (timer_fim > 0) timer_fim--;
        else { jog.vidas = 3; showTransicao(lvl_atual, 0); }
        return;
    }

    if ((botoes & BUTTON_UP) && (botoes_novos & BUTTON_B))
    {
continueContagem++;
if (continueContagem >= 8 && jog.dinheiro >= 400)
{
jog.dinheiro -= 400;
continueFeito = 1;
timer_fim = 180;
VDP_drawText("CONTINUE MODE", 13, 14);
XGM2_playPCM(sfx_powerup, sizeof(sfx_powerup), SOUND_PCM_CH3);
return;
}
}
else if (!(botoes & BUTTON_UP))
{
continueContagem = 0;
}
if (timer_fim > 0) timer_fim--;
else showTitle();
}
