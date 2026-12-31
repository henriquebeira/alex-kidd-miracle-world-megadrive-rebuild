#include "shop_door.h"
#include "hud_map.h"
#include "jp_text.h"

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
static u8 *lojaMascara(void) { return (lvl_atual == 15) ? &lojaVendidos15 : (lvl_atual == 12) ? &lojaVendidos12 : (lvl_atual == 10) ? &lojaVendidos10 : (lvl_atual == 8) ? &lojaVendidos8 : (lvl_atual == 6) ? &lojaVendidos6 : &lojaVendidos; }
static u8 portaFase = 0;
static u16 portaTimer = 0;

static void portaDefinirMascaraTenda(u8 altaPrioridade)
{
    /* Original (updateAlexReachingDoor): ao chegar na porta pede
     * nametableChange $81, que poe prioridade nos tiles da porta
     * p/ o Alex cruzar ATRAS dela (handleShopDoorNametableChange,
     * 2x4 tiles a partir do ponteiro da fase). Na tenda (fase 2)
     * sao tx 8-11/ty 15-20; na casa da vila (fase 6, porta
     * x=$90, ponteiro $CC20) sao so tx 16-17/ty 16-19, as 2
     * colunas a ESQUERDA da porta -- cobrir a frente toda
     * (15-19) escondia o Alex ja na porta, sem animacao de
     * entrar; ele tem que ficar visivel no vao da porta e
     * sumir andando p/ tras da parede, igual a tenda. */
    s16 tx, ty;
    /* Blakwoods (fase 8, porta x=$30, ponteiro $CC08): tx 4-5,
     * ty 16-19, as 2 colunas a esquerda da porta da tenda. */
    /* Bingoo (fase 10, porta x=$70, ponteiro $CC18): tx 12-13, ty 16-19. */
    /* City of Radactian (fase 12, porta tela 2 x=$50, ponteiro
     * $C9D0): tx 40-41, ty 7-10, sobre a plataforma. */
    s16 tx0 = (lvl_atual == 15) ? 40 : (lvl_atual == 12) ? 40 : (lvl_atual == 10) ? 12 : (lvl_atual == 8) ? 4 : (lvl_atual == 6) ? 16 : 8;
    s16 tx1 = (lvl_atual == 15) ? 41 : (lvl_atual == 12) ? 41 : (lvl_atual == 10) ? 13 : (lvl_atual == 8) ? 5 : (lvl_atual == 6) ? 17 : 11;
    s16 ty0 = (lvl_atual == 12) ? 7 : (lvl_atual == 15 || lvl_atual == 10 || lvl_atual == 8 || lvl_atual == 6) ? 16 : 15;
    s16 ty1 = (lvl_atual == 12) ? 10 : (lvl_atual == 15 || lvl_atual == 10 || lvl_atual == 8 || lvl_atual == 6) ? 19 : 20;
    for (ty = ty0; ty <= ty1; ty++)
    {
        for (tx = tx0; tx <= tx1; tx++)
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
    /* Mascara so ao CHEGAR na porta (original pede $81 no
     * @reachedDoor), senao some atras da parede a caminho. */
    estado = ESTADO_PORTA;
}

static const Image *lojaImagem(void)
{
    if (lvl_atual == 15)
    {
        switch (lojaVendidos15)
        {
            case 1: return &img_shop15_1;
            case 2: return &img_shop15_2;
            case 3: return &img_shop15_3;
            case 4: return &img_shop15_4;
            case 5: return &img_shop15_5;
            case 6: return &img_shop15_6;
            case 7: return &img_shop15_7;
            default: return &img_shop15_0;
        }
    }
    if (lvl_atual == 12)
    {
        switch (lojaVendidos12)
        {
            case 1: return &img_shop12_1;
            case 2: return &img_shop12_2;
            case 3: return &img_shop12_3;
            case 4: return &img_shop12_4;
            case 5: return &img_shop12_5;
            case 6: return &img_shop12_6;
            case 7: return &img_shop12_7;
            default: return &img_shop12_0;
        }
    }
    if (lvl_atual == 10)
    {
        switch (lojaVendidos10)
        {
            case 1: return &img_shop10_1;
            case 2: return &img_shop10_2;
            case 3: return &img_shop10_3;
            case 4: return &img_shop10_4;
            case 5: return &img_shop10_5;
            case 6: return &img_shop10_6;
            case 7: return &img_shop10_7;
            default: return &img_shop10_0;
        }
    }
    if (lvl_atual == 8)
    {
        switch (lojaVendidos8)
        {
            case 1: return &img_shop8_1;
            case 2: return &img_shop8_2;
            case 3: return &img_shop8_3;
            case 4: return &img_shop8_4;
            case 5: return &img_shop8_5;
            case 6: return &img_shop8_6;
            case 7: return &img_shop8_7;
            default: return &img_shop8_0;
        }
    }
    if (lvl_atual == 6)
    {
        switch (lojaVendidos6)
        {
            case 1: return &img_shop6_1;
            case 2: return &img_shop6_2;
            case 3: return &img_shop6_3;
            case 4: return &img_shop6_4;
            case 5: return &img_shop6_5;
            case 6: return &img_shop6_6;
            case 7: return &img_shop6_7;
            default: return &img_shop6_0;
        }
    }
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

    {
        static u32 fontBuf[96 * 8];
        TileSet fonte = { COMPRESSION_NONE, 96, fontBuf };
        unpackTileSet(&font_default, &fonte);
        for (t = 0; t < 96; t++)
        {
        for (r = 0; r < 8; r++)
        {
            u32 row = 0;
            u32 glyphRow = fontBuf[t * 8 + r];
            for (s = 0; s < 8; s++)
            {
                u32 pix = ((glyphRow >> ((7 - s) * 4)) & 0xF) ? 0xF : 0x1;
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
}

static void lojaDesenharTextoSolido(const char *str, u16 x, u16 y, u16 baseTile)
{
    u16 i = 0, col = 0;
    while (str[i])
    {
        s16 acento = brAcentoIndice(str + i);
        u16 tile;
        if (acento >= 0)
        {
            tile = JP_TILE_BASE + (u16)acento;
            i += 2;
        }
        else
        {
            u8 c = (u8)str[i++];
            tile = baseTile + ((c >= 32 && c < 128) ? c - 32 : 0);
        }
        VDP_setTileMapXY(BG_B, TILE_ATTR_FULL(PAL3, TRUE, FALSE, FALSE, tile), x + col, y);
        col++;
    }
}

static void lojaDesenharPrecos(void)
{
    static const char *nomesPrecos[3] = { "200", "100", "100" };
    static const char *nomesPrecos6[3] = { "200", "100", "500" };
    static const char *nomesPrecos8[3] = { "200", "100", "120" };
    static const char *nomesPrecos10[3] = { "200", "120", "100" };
    static const char *nomesPrecos12[3] = { "100", "120", "500" };
    static const char *nomesPrecos15[3] = { "200", "100", "120" };
    static const u16 colPrecos[3] = { 14, 18, 22 };
    u8 k;

    for (k = 0; k < 3; k++)
    {
        if (*lojaMascara() & (1 << k))
        {
            /* Preco vendido: limpa a celula. Desenhar espacos com
             * a fonte azul punha tiles azuis solidos de alta
             * prioridade no BG_B que cortavam o Alex pulando na
             * prateleira (meio do corpo sumia no azul). */
            static const u16 zeros[3] = { 0, 0, 0 };
            VDP_setTileMapDataRect(BG_B, zeros, colPrecos[k], 11, 3, 1, 3, DMA);
        }
        else
            lojaDesenharTextoSolido(lvl_atual == 15 ? nomesPrecos15[k] : lvl_atual == 12 ? nomesPrecos12[k] : lvl_atual == 10 ? nomesPrecos10[k] : lvl_atual == 8 ? nomesPrecos8[k] : lvl_atual == 6 ? nomesPrecos6[k] : nomesPrecos[k],
                                    colPrecos[k], 11, TILE_LOJA_FONTE_AZL);
    }
}

static void lojaDesenhar(void)
{
    const Image *img = lojaImagem();
    VDP_clearPlane(BG_A, TRUE);
    VDP_clearPlane(BG_B, TRUE);
    PAL_setPalette(PAL0, img->palette->data, DMA);
    /* Original: a loja carrega paleta propria (_DATA_1F42_,
     * handleInterrupt.asm) BG+sprites; a metade sprite vale
     * p/ o Alex na loja. Sair restaura (carregarTilesNivel). */
    {
        static const u16 palLojaSpr[16] = {
            0x0E00, 0x0EEE, 0x0044, 0x00AE, 0x000E, 0x000A, 0x0000, 0x0E00,
            0x0EE0, 0x00E0, 0x00EE, 0x00A0, 0x0EAA, 0x0E4A, 0x000E, 0x00AA
        };
        PAL_setPalette(PAL1, palLojaSpr, DMA);
    }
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

    if (linha1 && linha1[0])
    {
        /* m393: quadro maleavel conforme o texto, centrado */
        u16 len1 = (idiomaLatino) ? brComprimento(linha1) : 0;
        u16 len2 = (linha2 && linha2[0]) ? ((idiomaLatino) ? brComprimento(linha2) : 0) : 0;
        u8 maior, largura, xCaixa, nl;
        if (!(idiomaLatino)) { while (linha1[len1]) len1++; if (linha2) while (linha2[len2]) len2++; }
        maior = (u8)(len1 > len2 ? len1 : len2);
        largura = maior + 4;
        if (largura > 38) largura = 38;
        xCaixa = (40 - largura) >> 1;
        nl = (linha2 && linha2[0]) ? 2 : 1;
        VDP_fillTileMapRect(BG_B, TILE_ATTR_FULL(PAL3, TRUE, FALSE, FALSE, TILE_LOJA_PRETO), xCaixa, 4, largura, nl + 2);
        if (idiomaJapones)
        {
            jpCarregarFonte(1);
            jpDesenharTexto(linha1, xCaixa + 2, 5);
            if (linha2) jpDesenharTexto(linha2, xCaixa + 2, 6);
        }
        else if (idiomaLatino)
        {
            brCarregarFonte(1);
            lojaDesenharTextoSolido(linha1, xCaixa + 2, 5, TILE_LOJA_FONTE_PRT);
            if (linha2) lojaDesenharTextoSolido(linha2, xCaixa + 2, 6, TILE_LOJA_FONTE_PRT);
        }
        else
        {
            lojaDesenharTextoSolido(linha1, xCaixa + 2, 5, TILE_LOJA_FONTE_PRT);
            if (linha2) lojaDesenharTextoSolido(linha2, xCaixa + 2, 6, TILE_LOJA_FONTE_PRT);
        }
        somTextoIniciar((u16)(len1 + len2));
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
    /* Texto/precos da loja sao BG_B de alta prioridade (senao
     * ficam atras da imagem BG_A); sem prioridade alta o Alex
     * pulando na prateleira era cortado pelo azul dos precos. */
    SPR_setPriority(sprAlex, TRUE);
    SPR_setPosition(sprAlex, 32 + lojaX - 8, 16 + lojaY - 4);
    SPR_setVisibility(sprAlex, VISIBLE);
    if (sprBarreira)
    {
        if (jog.timer_capsula_b > 0)
        {
            SPR_setPosition(sprBarreira, 32 + lojaX - 6, 16 + lojaY - 7);
            SPR_setVisibility(sprBarreira, VISIBLE);
        }
        else
            SPR_setVisibility(sprBarreira, HIDDEN);
    }
}

static void enterShop(void)
{
    inimigosSetVisible(HIDDEN);
    VDP_setHorizontalScroll(BG_A, 0);
    VDP_setVerticalScroll(BG_A, 0);
    VDP_setHorizontalScroll(BG_B, 0);
    VDP_setVerticalScroll(BG_B, 0);
    lojaX = 40;
    lojaY = 136;
    lojaVelX = 0;
    lojaVelY = 0;
    lojaNoChao = 1;
    lojaEsquerda = 0;
    lojaCooldown = 0;
    estado = ESTADO_LOJA;
    lojaDesenhar();
    /* m446: loja esgotada -- original (_LABEL_1D04_ em
     * shop/handleInterrupt.asm): mensagem comeca $16
     * (SOLD OUT./JP_LOJA_ESGOTADO) e so vira boas-vindas se
     * algum dos 3 itens nao estiver vendido. Comprar o 3o na
     * mesma visita mostra obrigado; esgotado so ao reentrar. */
    if (*lojaMascara() == 7)
    {
        if (idiomaJapones) lojaMensagem(JP_LOJA_ESGOTADO, NULL);
        else if (idiomaBrasileiro) lojaMensagem(BR_LOJA_ESGOTADO, NULL);
        else if (idiomaEspanol) lojaMensagem(ES_LOJA_ESGOTADO, NULL);
        else if (idiomaFrances) lojaMensagem(FR_LOJA_ESGOTADO, NULL);
        else if (idiomaItaliano) lojaMensagem(IT_LOJA_ESGOTADO, NULL);
        else if (idiomaDeutsch) lojaMensagem(DE_LOJA_ESGOTADO, NULL);
        else lojaMensagem("SOLD OUT.", NULL);
    }
    else if (idiomaJapones) lojaMensagem(JP_LOJA_BEMVINDO, NULL);
    else if (idiomaBrasileiro) lojaMensagem(BR_LOJA_BEMVINDO1, BR_LOJA_BEMVINDO2);
    else if (idiomaEspanol) lojaMensagem(ES_LOJA_BEMVINDO1, ES_LOJA_BEMVINDO2);
    else if (idiomaFrances) lojaMensagem(FR_LOJA_BEMVINDO1, FR_LOJA_BEMVINDO2);
    else if (idiomaItaliano) lojaMensagem(IT_LOJA_BEMVINDO1, IT_LOJA_BEMVINDO2);
    else if (idiomaDeutsch) lojaMensagem(DE_LOJA_BEMVINDO1, DE_LOJA_BEMVINDO2);    else lojaMensagem("WELCOME! PLEASE TAKE WHATEVER", "YOU LIKE.");
    lojaSpriteUpdate();
}

static void exitShop(void)
{
    s16 ctx, cty;
    /* Volta a prioridade normal: a mascara da porta (BG_A alta)
     * precisa cobrir o Alex saindo, e no jogo a grama tambem. */
    if (sprAlex) SPR_setPriority(sprAlex, FALSE);
    jog.x = ((pos_t)((lvl_atual == 15) ? 336 : (lvl_atual == 12) ? 336 : (lvl_atual == 10) ? 112 : (lvl_atual == 8) ? 48 : (lvl_atual == 6) ? 144 : 96)) << 8;
    /* Fase 12: plataforma da loja no topo da linha 10 (y=80);
     * pes = jog.y + 24, entao 56 (52 flutuava 4px, Henrique
     * 24/12). Porta original $C9D0 ty7-10 sobre a plataforma. */
    jog.y = ((pos_t)((lvl_atual == 12) ? 56 : 136)) << 8;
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

    if ((lvl_atual == 6 || lvl_atual == 10) && jog.tem_peticopter)
    {
        /* Original: comprar veiculo (item 7 moto/9 Peticopter)
         * poe v_alexActionState=7/9 e ao sair da loja o
         * updateAlexSpawning ja spawna montado/voando -- equipa
         * automatico sim, igual a moto. spawnFlyingPeticopter
         * sobe o Alex $10 px; aqui a base de 32px fica exata
         * no chao da loja (y=128, base y=160), sem flutuar
         * 8px nem enterrar. */
        jog.voando = 1;
        jog.y = ((pos_t)128) << 8;
        jog.no_chao = 0;
        tocarMusica(8); /* SOUND_PETICOPTER_SONG do spawn */
        alexSpriteUpdate();
        estado = ESTADO_JOGANDO;
    }
    else if (jog.montado)
    {
        estado = ESTADO_JOGANDO;
    }
    else
    {
        jog.x = ((pos_t)((lvl_atual == 15) ? 320 : (lvl_atual == 12) ? 320 : (lvl_atual == 10) ? 96 : (lvl_atual == 8) ? 32 : (lvl_atual == 6) ? 128 : 80)) << 8;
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
            s16 portaX = (lvl_atual == 15) ? 336 : (lvl_atual == 12) ? 336 : (lvl_atual == 10) ? 112 : (lvl_atual == 8) ? 48 : (lvl_atual == 6) ? 144 : 96;
            if (ax < portaX) { jog.x += 0x80; jog.olhando_esquerda = 0; jog.vel_x = 0x80; }
            else if (ax > portaX) { jog.x -= 0x80; jog.olhando_esquerda = 1; jog.vel_x = -0x80; }
            else { portaFase = 1; portaTimer = 33; jog.olhando_esquerda = 1; portaDefinirMascaraTenda(TRUE); }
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
    static const u16 precos6[3] = { 200, 100, 500 };
    static const u16 precos8[3] = { 200, 100, 120 };
    static const u16 precos10[3] = { 200, 120, 100 };
    static const u16 precos12[3] = { 100, 120, 500 };
    static const u16 precos15[3] = { 200, 100, 120 };
    const u16 *precosLoja = (lvl_atual == 15) ? precos15 : (lvl_atual == 12) ? precos12 : (lvl_atual == 10) ? precos10 : (lvl_atual == 8) ? precos8 : (lvl_atual == 6) ? precos6 : precos;
    if (jog.dinheiro < precosLoja[item])
    {
        if (idiomaJapones) lojaMensagem(JP_LOJA_SEM_DINHEIRO, NULL);
        else if (idiomaBrasileiro) lojaMensagem(BR_LOJA_SEM_DINHEIRO1, BR_LOJA_SEM_DINHEIRO2);
        else if (idiomaEspanol) lojaMensagem(ES_LOJA_SEM_DINHEIRO1, ES_LOJA_SEM_DINHEIRO2);
        else if (idiomaFrances) lojaMensagem(FR_LOJA_SEM_DINHEIRO1, FR_LOJA_SEM_DINHEIRO2);
        else if (idiomaItaliano) lojaMensagem(IT_LOJA_SEM_DINHEIRO1, IT_LOJA_SEM_DINHEIRO2);
        else if (idiomaDeutsch) lojaMensagem(DE_LOJA_SEM_DINHEIRO1, DE_LOJA_SEM_DINHEIRO2);        else lojaMensagem("IT SEEMS YOU DON'T HAVE ENOUGH", "MONEY.");
        lojaCooldown = 90;
        return;
    }
    jog.dinheiro -= precosLoja[item];
    *lojaMascara() |= (u8)(1 << item);
    if (lvl_atual == 15)
    {
        /* _DATA_1BE81_/_DATA_1BF9C_ (ids 7/6/1): Sukopako $200,
         * Bracelete $100, Bastao de Voo $120 -- nao e o Po. */
        if (item == 0) jog.tem_moto = 1;
        else if (item == 1) jog.tem_bracelete = 1;
        else jog.tem_bastao = 1;
    }
    else if (lvl_atual == 12)
    {
        /* _DATA_1BE75_: Capsula A $100, Capsula B $120, vida $500 */
        if (item == 0) jog.tem_capsula = 1;
        else if (item == 1) jog.tem_capsula_b = 1;
        else if (jog.vidas < 9) jog.vidas++;
    }
    else if (lvl_atual == 10)
    {
        /* _DATA_1BE69_: Peticopter $200, Capsula B $120, Po $100
         * (tiles $92-$94 = Teleport Powder, nao a Bola de Telepatia) */
        if (item == 0) jog.tem_peticopter = 1;
        else if (item == 1) jog.tem_capsula_b = 1;
        else jog.tem_po = 1;
    }
    else if (lvl_atual == 8)
    {
        /* _DATA_1BE5D_/_DATA_1BF6F_: Sukopako $200, Capsula A
         * $100, Bastao de Voo $120 */
        if (item == 0) jog.tem_moto = 1;
        else if (item == 1) jog.tem_capsula = 1;
        else jog.tem_bastao = 1;
    }
    else if (lvl_atual == 6)
    {
        /* _DATA_1BE51_: Peticopter $200, Capsula A $100, vida $500 */
        if (item == 0) jog.tem_peticopter = 1;
        else if (item == 1) jog.tem_capsula = 1;
        else if (jog.vidas < 9) jog.vidas++;
    }
    else if (item == 0) jog.tem_moto = 1;
    else if (item == 1) jog.tem_bracelete = 1;
    else jog.tem_po = 1;
    /* m445: sem som na compra (powerup era inventado; a loja
     * do original nao pede som ao vender). */
    lojaDesenhar();
    if (idiomaJapones) lojaMensagem(JP_LOJA_OBRIGADO, NULL);
    else if (idiomaBrasileiro) lojaMensagem(BR_LOJA_OBRIGADO, NULL);
    else if (idiomaEspanol) lojaMensagem(ES_LOJA_OBRIGADO, NULL);
    else if (idiomaFrances) lojaMensagem(FR_LOJA_OBRIGADO, NULL);
    else if (idiomaItaliano) lojaMensagem(IT_LOJA_OBRIGADO, NULL);
    else if (idiomaDeutsch) lojaMensagem(DE_LOJA_OBRIGADO, NULL);    else lojaMensagem("THANK YOU VERY MUCH!", NULL);
    lojaCooldown = 90;
}

void lojaUpdate(u16 botoes, u16 botoes_novos)
{
    static const s16 itemX[3] = { 80, 112, 144 };
    u8 k;

    if (lojaCooldown > 0) lojaCooldown--;

    if ((botoes & BUTTON_UP) && lojaX >= 32 && lojaX <= 56 && lojaNoChao)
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
    if (lojaY >= 136) { if (!lojaNoChao) XGM2_stopPCM(SOUND_PCM_CH1); lojaY = 136; lojaVelY = 0; lojaNoChao = 1; } /* $B1 pouso */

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
if (*lojaMascara() & (1 << k)) continue;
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
