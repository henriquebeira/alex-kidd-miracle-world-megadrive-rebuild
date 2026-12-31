#include "screens.h"
#include "demo_data.h"
#include "jp_text.h"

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
static s16 tituloLogoTimer = 0;
static u16 tituloTimer = 0x01D0;
static u8 tituloLogoPasso = 0;
static u8 tituloCena = 0;
static u8 tituloCenaTimer = 0;
static u8 stageSelectAtivo = 0;
static u8 stageSelectFase = 1;
static u8 tituloYContagem = 0;
static u8 tituloPatrineAtiva = 0;

u8 demoAtiva = 0;
static u8 demoAtual = 0; /* v_nextDemoIndex: 0 no boot, cicla 1..4 */
static const u8 *demoDados = demo1Input;
static u16 demoIdx = 0;
static u8 demoDuracao = 0;
static u16 demoBotoes = 0;

static u8 transFase = 1;
static u8 transNovoJogo = 1;
static u8 transBonusDinheiro = 0; /* stage select: +1000 p/ testar compras */
static u16 transTimer = 0;
static u8 transCol = 12;
static u8 transComendo = 0;
static Sprite *sprTransSeta = NULL;
static Sprite *sprTransCastelo = NULL;

static u8 continueContagem = 0;
static u8 continueFeito = 0;

static void tituloDesenharStageSelect(void)
{
    PAL_setColor(48 + 1, 0x0000);
    PAL_setColor(48 + 15, 0x0000);
    VDP_setTextPalette(PAL3);
    if (idiomaJapones)
    {
        static const char numeros[17] = {1,2,1,1,2,2,0,0,0,0,1,2,0,1,2,0,0};
        const char *txt = JP_STAGE[stageSelectFase - 1];
        u16 len = 0;
        char num[2];
        VDP_drawTextBG(BG_B, "                                        ", 0, 26);
        jpCarregarFonte(0);
        while (txt[len]) len++;
        jpDesenharTexto(txt, 6, 26);
        if (numeros[stageSelectFase - 1])
        {
            num[0] = (char)('0' + numeros[stageSelectFase - 1]);
            num[1] = 0;
            VDP_drawTextBG(BG_B, num, 6 + len + 1, 26);
        }
        return;
    }
    if (idiomaLatino)
    {
        VDP_drawTextBG(BG_B, "                                        ", 0, 26);
        brCarregarFonte(0);
        brDesenharTexto(idiomaEspanol ? ES_STAGE[stageSelectFase - 1] : idiomaFrances ? FR_STAGE[stageSelectFase - 1] : idiomaItaliano ? IT_STAGE[stageSelectFase - 1] : idiomaDeutsch ? DE_STAGE[stageSelectFase - 1] : BR_STAGE[stageSelectFase - 1], 6, 26);
        return;
    }
    if (stageSelectFase == 17)
        VDP_drawTextBG(BG_B, "  STAGE SELECT: CRAGG LAKE  ", 6, 26);
    else if (stageSelectFase == 16)
        VDP_drawTextBG(BG_B, "  STAGE SELECT: JANKEN      ", 6, 26);
    else if (stageSelectFase == 15)
        VDP_drawTextBG(BG_B, "  STAGE SELECT: NIBANA 2    ", 6, 26);
    else if (stageSelectFase == 14)
        VDP_drawTextBG(BG_B, "  STAGE SELECT: NIBANA 1    ", 6, 26);
    else if (stageSelectFase == 13)
        VDP_drawTextBG(BG_B, "  STAGE SELECT: SWAMP       ", 6, 26);
    else if (stageSelectFase == 12)
        VDP_drawTextBG(BG_B, "  STAGE SELECT: RADAXIAN 2    ", 6, 26);
    else if (stageSelectFase == 11)
        VDP_drawTextBG(BG_B, "  STAGE SELECT: RADAXIAN 1    ", 6, 26);
    else if (stageSelectFase == 10)
        VDP_drawTextBG(BG_B, "  STAGE SELECT: BINGOO      ", 6, 26);
    else if (stageSelectFase == 9)
        VDP_drawTextBG(BG_B, "  STAGE SELECT: RIVER       ", 6, 26);
    else if (stageSelectFase == 8)
        VDP_drawTextBG(BG_B, "  STAGE SELECT: BLAKWOODS   ", 6, 26);
    else if (stageSelectFase == 7)
        VDP_drawTextBG(BG_B, "  STAGE SELECT: MT KAVE     ", 6, 26);
    else if (stageSelectFase == 6)
        VDP_drawTextBG(BG_B, "  STAGE SELECT: NAMUI 2     ", 6, 26);
    else if (stageSelectFase == 5)
        VDP_drawTextBG(BG_B, "  STAGE SELECT: FATHOM 2    ", 6, 26);
    else if (stageSelectFase == 4)
        VDP_drawTextBG(BG_B, "  STAGE SELECT: NAMUI 1     ", 6, 26);
    else if (stageSelectFase == 3)
        VDP_drawTextBG(BG_B, "  STAGE SELECT: FATHOM 1    ", 6, 26);
    else if (stageSelectFase == 2)
        VDP_drawTextBG(BG_B, "  STAGE SELECT: ETERNAL 2   ", 6, 26);
    else
        VDP_drawTextBG(BG_B, "  STAGE SELECT: ETERNAL 1   ", 6, 26);
}

static void tituloMostrarPatrine(void)
{
    VDP_clearPlane(BG_A, TRUE);
    VDP_clearPlane(BG_B, TRUE);
    PAL_setPalette(PAL0, img_titulo_patrine.palette->data, DMA);
    VDP_setBackgroundColor(0);
    VDP_drawImageEx(BG_A, &img_titulo_patrine,
                    TILE_ATTR_FULL(PAL0, FALSE, FALSE, FALSE, TILE_USER_INDEX),
                    0, 0, FALSE, TRUE);
}

static void tituloRestaurarOriginal(void)
{
    u8 i;
    DMA_clearQueue();

    VDP_clearPlane(BG_A, TRUE);
    VDP_clearPlane(BG_B, TRUE);
    PAL_setPalette(PAL0, img_titulo.palette->data, DMA);
    PAL_setPalette(PAL1, img_titulo_logo.palette->data, DMA);
    PAL_setPalette(PAL3, pal_text, DMA);
    VDP_setTextPalette(PAL3);
    PAL_setColor(tituloLogoIdx, tituloLogoCores[tituloLogoPasso]);
    PAL_setColor(32 + 1, img_titulo.palette->data[0]);
    VDP_setBackgroundColor(0);

    VDP_drawImageEx(BG_A, &img_titulo,
                    TILE_ATTR_FULL(PAL0, FALSE, FALSE, FALSE, TILE_USER_INDEX),
                    0, 0, FALSE, TRUE);
    VDP_loadTileData(img_tampa.tileset->tiles, TILE_USER_INDEX + 850, 1, DMA);
    for (i = tituloCena; i < 6; i++)
        VDP_fillTileMapRect(BG_A,
            TILE_ATTR_FULL(PAL2, FALSE, FALSE, FALSE, TILE_USER_INDEX + 850),
            tituloCenas[i][0], tituloCenas[i][1], tituloCenas[i][2], tituloCenas[i][3]);

    VDP_drawImageEx(BG_B, &img_titulo_logo,
                    TILE_ATTR_FULL(PAL1, TRUE, FALSE, FALSE, TILE_USER_INDEX + 860),
                    10, 3, FALSE, TRUE);
    if (stageSelectAtivo) tituloDesenharStageSelect();
}

/* GAME OVER (9 letras) e CONTINUE MODE (13) tem largura impar:
 * na grade de tiles o centro fica 4px a esquerda do centro da
 * tela (320px), enquanto SCORE (12) centra exato. Desloca so
 * as linhas dessas frases 4px p/ direita (line scroll), p/ as
 * tres ficarem alinhadas no centro. Restaurar o modo plano ao
 * sair (titulo/transicao), senao a camera do jogo quebra. */
void gameOverCentralizar(u16 linhaGame, u16 linhaContinue)
{
    static s16 linhas[224];
    u16 i;
    for (i = 0; i < 224; i++) linhas[i] = 0;
    for (i = 0; i < 8; i++) linhas[linhaGame * 8 + i] = 4;
    if (linhaContinue < 28)
        for (i = 0; i < 8; i++) linhas[linhaContinue * 8 + i] = 4;
    VDP_setScrollingMode(HSCROLL_LINE, VSCROLL_PLANE);
    VDP_setHorizontalScrollLine(BG_A, 0, linhas, 224, DMA);
    VDP_setHorizontalScroll(BG_B, 0);
}

void scrollPlanoRestaurar(void)
{
    VDP_setScrollingMode(HSCROLL_PLANE, VSCROLL_PLANE);
}

void showTitle(void)
{
    u8 i;
    (void)tituloEtapas;
    demoAtiva = 0;
    stageSelectAtivo = 0;
    stageSelectFase = 1;
    tituloYContagem = 0;
    tituloPatrineAtiva = 0;
    musicaAtual = 0;
    XGM2_stop();
    tituloTimer = 0x01D0;
    scrollPlanoRestaurar();
    DMA_clearQueue(); /* DMA pendente do jogo nao sobrescreve a abertura (m372) */

    VDP_clearPlane(BG_A, TRUE);
    VDP_clearPlane(BG_B, TRUE);
    VDP_setHorizontalScroll(BG_A, 0);
    VDP_setVerticalScroll(BG_A, 0);
    VDP_setHorizontalScroll(BG_B, 0);
    VDP_setVerticalScroll(BG_B, 0);

    if (sprAlex) { SPR_releaseSprite(sprAlex); sprAlex = NULL; }
    if (sprAlexSoco) { SPR_releaseSprite(sprAlexSoco); sprAlexSoco = NULL; }
    if (sprPeti) { SPR_releaseSprite(sprPeti); sprPeti = NULL; }
    if (sprBarreira) { SPR_releaseSprite(sprBarreira); sprBarreira = NULL; }
    if (sprGoal) { SPR_releaseSprite(sprGoal); sprGoal = NULL; }
    gameplayResetRei(); /* placa do rei nao vaza p/ titulo */
    gameplayResetNurari(); /* velho do Peticopter nao vaza p/ titulo */
    gameplayResetCragg(); /* coroa/medalhoes nao vazam p/ titulo (m327) */
    inimigosRelease();

    PAL_setPalette(PAL0, img_titulo.palette->data, DMA);
    PAL_setPalette(PAL1, img_titulo_logo.palette->data, DMA);
    PAL_setPalette(PAL3, pal_text, DMA);
    VDP_setTextPalette(PAL3);
    tituloLogoIdx = 16 + 1;
    PAL_setColor(tituloLogoIdx, tituloLogoCores[0]);
    /* Original: apos a ultima foto (PUSH START) espera mais
     * TITLE_SCREEN_TILE_DURATION ($20) antes de piscar o logo
     * a cada 3 frames (handleInterruptTitleScreenState). */
    tituloLogoTimer = -29;
    tituloLogoPasso = 0;

    VDP_drawImageEx(BG_A, &img_titulo, TILE_ATTR_FULL(PAL0, FALSE, FALSE, FALSE, TILE_USER_INDEX), 0, 0, FALSE, TRUE);

    PAL_setColor(32 + 1, img_titulo.palette->data[0]);
    VDP_loadTileData(img_tampa.tileset->tiles, TILE_USER_INDEX + 850, 1, DMA);
    tituloCena = 0;
    tituloCenaTimer = 60; /* TITLE_SCREEN_DURATION $3C; depois $20 */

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

    /* Original: qualquer botao de fogo segurado volta ao titulo
     * (JOY_FIREA|JOY_FIREB = C|B aqui; START tambem sai). */
    if (*botoes & (BUTTON_B | BUTTON_C | BUTTON_START))
    {
        showTitle();
        return;
    }

    u16 ant = demoBotoes;
    if (demoDuracao > 0) demoDuracao--;
    if (demoDuracao == 0)
    {
        if (demoDados[demoIdx] == 0)
        {
            showTitle();
            return;
        }
        else
        {
            u8 sms = demoDados[demoIdx + 1];
            demoDuracao = demoDados[demoIdx];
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
    if (tituloPatrineAtiva)
    {
        if (botoes_novos & (u16)~BUTTON_Y)
        {
            tituloPatrineAtiva = 0;
            tituloYContagem = 0;
            tituloRestaurarOriginal();
        }
        return;
    }

    if (botoes_novos) tituloTimer = 0x01D0; /* apertar Y nao deixa a demo entrar */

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

    if ((botoes_novos & BUTTON_Y) && ++tituloYContagem >= 8)
    {
        tituloPatrineAtiva = 1;
        tituloMostrarPatrine();
        return;
    }

    if (stageSelectAtivo)
    {
        if (botoes_novos & (BUTTON_LEFT | BUTTON_RIGHT))
        {
            if (botoes_novos & BUTTON_LEFT)
                stageSelectFase = (stageSelectFase <= 1) ? 17 : stageSelectFase - 1;
            else
                stageSelectFase = (stageSelectFase >= 17) ? 1 : stageSelectFase + 1;
            tituloDesenharStageSelect();
            XGM2_playPCM(sfx_texto, sizeof(sfx_texto), SOUND_PCM_CH2);
        }
        else if (botoes_novos & (BUTTON_START | BUTTON_B))
        {
            PAL_setPalette(PAL3, pal_text, DMA);
            transBonusDinheiro = 1;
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
            /* Sequencia completa do original (updateDemoState):
             * demoAtual cicla 1..4, fases 2..5 (demoLevels),
             * cada uma com seu demoNInput; ao fim volta ao titulo
             * e a proxima espera entra na demo seguinte. */
            PAL_setPalette(PAL3, pal_text, DMA);
            demoAtual++;
            if (demoAtual >= 5) demoAtual = 1;
            demoDados = demoInputs[demoAtual - 1];
            demoAtiva = 1;
            demoIdx = 0;
            demoDuracao = 1;
            demoBotoes = 0;
            startLevel(demoFases[demoAtual - 1], 1);
            if (demoAtual == 1) /* fase 2: ja de moto, como original */
            {
                jog.tem_moto = 1;
                jog.montado = 1;
                jog.vel_x = 0x100;
            }
        }
    }
}

void showTransicao(u8 fase, u8 novoJogo)
{
    /* Original (levelCompleted/update.asm): ao passar de fase
     * audioEngine.reset + v_alexActionState = 0 -- o efeito do
     * item ativo (po/bengala) acaba ali e o loop $AB/$AA para.
     * No port o timer congela fora do gameplay e o loop PCM
     * (loop=TRUE) tocava sem parar na fase seguinte (relato do
     * Henrique, 27/12). Cortar aqui e no startLevel. */
    XGM2_stopPCM(SOUND_PCM_CH3);
    jog.timer_po_ativo = 0;
    jog.timer_bastao = 0;
    jog.timer_invencivel = 0;
    PAL_setColor(16 + 4, 0x000E);  /* roupa vermelha normal */
    PAL_setColor(16 + 14, 0x000E);

    transFase = fase;
    transNovoJogo = novoJogo;
    transTimer = 0;
    transCol = 12;
    transComendo = 0;

    if (sprAlex) SPR_setVisibility(sprAlex, HIDDEN);
    if (sprAlexSoco) SPR_setVisibility(sprAlexSoco, HIDDEN);
    if (sprPeti) SPR_setVisibility(sprPeti, HIDDEN);
    if (sprBarreira) SPR_setVisibility(sprBarreira, HIDDEN); /* onigiri voando: nao fica no mapa */
    if (sprGoal) SPR_setVisibility(sprGoal, HIDDEN);
    gameplayResetRei(); /* placa do rei nao vaza p/ mapa */
    gameplayResetNurari(); /* velho do Peticopter nao vaza p/ mapa */
    inimigosSetVisible(HIDDEN);
    scrollPlanoRestaurar();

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
                                 (fase == 17) ? (0xB4 + 32 - 4) : (fase == 16) ? (0xA4 + 32 - 4) : (fase == 15) ? (0x90 + 32 - 4) : (fase == 14) ? (0x70 + 32 - 4) : (fase == 13) ? (0xB8 + 32 - 4) : (fase == 12) ? (0xC0 + 32 - 4) : (fase == 11) ? (0xAD + 32 - 4) : (fase == 10) ? (0x9B + 32 - 4) : (fase == 9) ? (0x8D + 32 - 4) : (fase == 8) ? (0x7D + 32 - 4) : (fase == 7) ? (0x68 + 32 - 4) : (fase == 6) ? (0x70 + 32 - 4) : (fase == 5) ? (0x62 + 32 - 4) :
                                 (fase == 4) ? (0x5A + 32 - 4) :
                                 (fase == 3) ? (0x53 + 32 - 4) :
                                 (fase == 2) ? (0x44 + 32 - 4) : (0x4D + 32 - 4),
                                 (fase == 17) ? (0x70 + 16 - 28) : (fase == 16) ? (0x44 + 16 - 28) : (fase == 15) ? (0x6E + 16 - 28) : (fase == 14) ? (0x80 + 16 - 28) : (fase == 13) ? (0x45 + 16 - 28) : (fase == 12) ? (0x30 + 16 - 28) : (fase == 11) ? (0x2A + 16 - 28) : (fase == 10) ? (0x32 + 16 - 28) : (fase == 9) ? (0x25 + 16 - 28) : (fase == 8) ? (0x2A + 16 - 28) : (fase == 7) ? (0x30 + 16 - 28) : (fase == 6) ? (0x45 + 16 - 28) : (fase == 5) ? (0x4E + 16 - 28) :
                                 (fase == 4) ? (0x4E + 16 - 28) :
                                 (fase == 3) ? (0x5C + 16 - 28) :
                                 (fase == 2) ? (0x64 + 16 - 28) : (0x74 + 16 - 28),
                                 TILE_ATTR(PAL2, 0, 0, 0));
    if (sprTransSeta) SPR_setVisibility(sprTransSeta, HIDDEN);

    /* Castelo vermelho do Janken: entidade $58 separada do
     * pergaminho; original spawna so com v_level >= $10 (fase 16+)
     * em ($98,$50) apos o mapa revelar (levelStarting/update.asm).
     * MD: x +32 (mapa centrado), y -8 (mesmo offset da seta). */
    if (sprTransCastelo) { SPR_releaseSprite(sprTransCastelo); sprTransCastelo = NULL; }
    if (fase >= 16)
    {
        sprTransCastelo = SPR_addSprite(&spr_castelo_mapa, 0x98 + 32, 0x50 - 8,
                                        TILE_ATTR(PAL2, 0, 0, 0));
        if (sprTransCastelo) SPR_setVisibility(sprTransCastelo, HIDDEN);
    }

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
    if (sprTransCastelo && transCol >= 32)
        SPR_setVisibility(sprTransCastelo, VISIBLE);

    if (transTimer >= 140)
    {
        if (sprTransSeta) { SPR_releaseSprite(sprTransSeta); sprTransSeta = NULL; }
        if (sprTransCastelo) { SPR_releaseSprite(sprTransCastelo); sprTransCastelo = NULL; }
        /* apos a fase 17 (Cragg Lake) nao ha fase 18: volta
         * ao titulo (ending completo ainda nao implementado) */
        if (transFase >= 18) { showTitle(); return; }
        startLevel(transFase, transNovoJogo);
        if (transBonusDinheiro)
        {
            transBonusDinheiro = 0;
            jog.dinheiro += 1000;
            if (jog.dinheiro > 999999) jog.dinheiro = 999999;
            hudDinheiro = 0xFFFFFFFF;
        }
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
    if (sprPeti) SPR_setVisibility(sprPeti, HIDDEN);
    if (sprBarreira) SPR_setVisibility(sprBarreira, HIDDEN);
    if (sprGoal) SPR_setVisibility(sprGoal, HIDDEN);
    gameplayResetCragg(); /* coroa/medalhoes nao ficam grudados no game over (m327) */
    gameplayResetNurari(); /* velho do Peticopter nao fica no game over */
    inimigosSetVisible(HIDDEN);

    VDP_clearPlane(BG_A, TRUE);
    VDP_clearPlane(BG_B, TRUE);
    VDP_setHorizontalScroll(BG_A, 0);
    VDP_setVerticalScroll(BG_A, 0);
    /* Fundo preto do original: sem isso a cor 0 da paleta da
     * fase (azul do ceu etc.) vazava atras do GAME OVER. */
    PAL_setColor(0, 0x0000);
    VDP_setBackgroundColor(0);
    PAL_setPalette(PAL3, pal_text_go, DMA);
    VDP_setTextPalette(PAL3);

    if (idiomaLatino)
    {
        const char *tituloGO = idiomaEspanol ? "FIN DEL JUEGO" : idiomaFrances ? "FIN DE PARTIE" :
            idiomaItaliano ? "FINE DEL GIOCO" : idiomaDeutsch ? "SPIEL VORBEI" : "FIM DE JOGO";
        const char *rotuloGO = idiomaEspanol ? "PUNTOS: " : idiomaFrances ? "POINTS : " :
            idiomaItaliano ? "PUNTI: " : idiomaDeutsch ? "PUNKTE: " : "PONTOS: ";
        u16 lenT = 0, lenR = 0;
        while (tituloGO[lenT]) lenT++;
        while (rotuloGO[lenR]) lenR++;
        VDP_drawText(tituloGO, (40 - lenT) >> 1, 10);
        num6(score, dig);
        /* Sem copiar rotuloGO p/ buf (m439): o GCC otimizava a
         * copia em movew e "PONTOS: "/"PUNTOS: "/"PUNTI: " caem
         * em endereco impar -> Address Error no 68000 ao entrar
         * no GAME OVER em BR/ES/IT. Desenha rotulo e numero
         * lado a lado, mesmo visual. */
        VDP_drawText(rotuloGO, (40 - (lenR + 6)) >> 1, 12);
        VDP_drawText(dig, ((40 - (lenR + 6)) >> 1) + lenR, 12);
    }
    else
    {
        VDP_drawText("GAME OVER", 15, 10);
        num6(score, dig);
        buf[0] = 'S'; buf[1] = 'C'; buf[2] = 'O'; buf[3] = 'R';
        buf[4] = 'E'; buf[5] = ' ';
        for (i = 0; i < 6; i++) buf[6 + i] = dig[i];
        buf[12] = 0;
        VDP_drawText(buf, 14, 12);
    }
    gameOverCentralizar(10, 14);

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
        /* m445: continue NAO repoe as lojas (mascaras de vendidos ficam, como no original) */
        else { jog.vidas = 3; transBonusDinheiro = 0; showTransicao(lvl_atual, 0); }
        return;
    }

    if ((botoes & BUTTON_UP) && (botoes_novos & BUTTON_B))
    {
continueContagem++;
/* Excecao do Henrique (m436): 4x cima+B; original sao 8x. */
if (continueContagem >= 4 && jog.dinheiro >= 400)
{
jog.dinheiro -= 400;
continueFeito = 1;
timer_fim = 180;
{ const char *cont = idiomaFrances ? "CONTINUER" : idiomaItaliano ? "CONTINUA" :
    idiomaDeutsch ? "WEITER" : idiomaLatino ? "CONTINUAR" : "CONTINUE MODE";
  u16 lenC = 0; while (cont[lenC]) lenC++;
  VDP_drawText(cont, (40 - lenC) >> 1, 14); }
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
