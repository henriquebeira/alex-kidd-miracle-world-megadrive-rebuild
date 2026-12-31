#include "jp_text.h"

u8 idiomaJapones = 0;
u8 idiomaBrasileiro = 0;
u8 idiomaEspanol = 0;
u8 idiomaFrances = 0;
u8 idiomaItaliano = 0;
u8 idiomaDeutsch = 0;

/* Fonte hiragana extraida da ROM japonesa (tiles cc-ff);
 * katakana/kanji redesenhados 8x8 no mesmo estilo. */
static const u8 jpGlifos[76][8] = {
    {0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00},
    {0x20,0x7C,0x28,0x7C,0xAA,0xAA,0xB2,0x64},
    {0x00,0x88,0x84,0x82,0x82,0x40,0x50,0x20},
    {0x18,0x00,0x3C,0x42,0x02,0x02,0x04,0x18},
    {0x38,0x00,0xFC,0x08,0x10,0x30,0x48,0x8E},
    {0x20,0x20,0xFA,0x22,0x7C,0xA2,0xA2,0x64},
    {0x20,0x24,0xF2,0x2A,0x4A,0x48,0x88,0x10},
    {0x08,0x7C,0x08,0xFE,0x04,0x84,0x80,0x78},
    {0x08,0x10,0x20,0x40,0x40,0x20,0x10,0x08},
    {0x04,0x84,0xBE,0x84,0x84,0x84,0x04,0x08},
    {0x00,0x7C,0x08,0x00,0x00,0x00,0x82,0x7C},
    {0x10,0x7E,0x08,0x08,0x04,0x44,0x40,0x3C},
    {0x00,0x40,0x40,0x40,0x40,0x40,0x42,0x3C},
    {0x04,0x7F,0x04,0x1C,0x14,0x1C,0x04,0x08},
    {0x24,0x24,0x7E,0x24,0x24,0x20,0x20,0x1E},
    {0x44,0x28,0xFE,0x0C,0x10,0x20,0x20,0x18},
    {0x20,0xF8,0x20,0x4E,0x42,0x80,0x90,0x8E},
    {0x20,0x7E,0x20,0x20,0x3C,0x02,0x02,0x3C},
    {0x00,0x7E,0x01,0x01,0x01,0x02,0x1C,0x00},
    {0x00,0x7F,0x06,0x08,0x10,0x10,0x10,0x0E},
    {0x40,0x44,0x28,0x30,0x20,0x40,0x40,0x3E},
    {0x44,0xF2,0x42,0x44,0x44,0x5E,0x14,0x1C},
    {0x80,0x9E,0x84,0x80,0x80,0x90,0x90,0x4E},
    {0x48,0x7C,0x4A,0xCA,0xB2,0x96,0xAA,0x44},
    {0x20,0xEC,0x32,0x22,0x62,0xA7,0x2A,0x26},
    {0x00,0x38,0x54,0x92,0x92,0xA2,0xA2,0x44},
    {0x84,0x84,0xBE,0x84,0x84,0x9E,0xA4,0x9C},
    {0x00,0xE4,0x26,0x45,0x44,0x44,0x48,0x30},
    {0x30,0x08,0x00,0x10,0x54,0x8A,0x8A,0x30},
    {0x00,0x00,0x20,0x50,0x88,0x04,0x02,0x00},
    {0x80,0xBE,0x84,0xBE,0x84,0x9E,0xA4,0x9C},
    {0x08,0x3C,0x08,0x7E,0x08,0x3C,0x4A,0x38},
    {0x00,0xE0,0x24,0x24,0x7E,0xA4,0xA4,0x48},
    {0x08,0x48,0x5C,0x6A,0xAA,0x92,0xA2,0x44},
    {0x20,0x20,0xF8,0x20,0xF8,0x22,0x22,0x1C},
    {0x08,0x8C,0x52,0x22,0x64,0x90,0x08,0x04},
    {0x10,0x90,0xBC,0xD2,0xB2,0x9C,0x10,0x20},
    {0x08,0x08,0x0E,0x08,0x08,0x3E,0x48,0x38},
    {0x18,0x44,0x40,0x5C,0x62,0x02,0x04,0x38},
    {0x7C,0x08,0x10,0x3C,0x42,0x3A,0x2A,0x3C},
    {0x20,0xF4,0x2A,0x32,0x62,0xA2,0x23,0x22},
    {0x00,0x7C,0x08,0x10,0x3C,0x42,0x02,0x3C},
    {0x20,0xF0,0x2E,0x31,0x61,0xA1,0x21,0x22},
    {0x20,0xFC,0x20,0x54,0x18,0x28,0x40,0x7E},
    {0x08,0x10,0x20,0x20,0x50,0x68,0x88,0x8E},
    {0x00,0x00,0x00,0x78,0x04,0x04,0x18,0x00},
    {0x00,0x00,0x08,0x0E,0x08,0x18,0x2C,0x10},
    {0x00,0x04,0x48,0x3C,0x72,0x14,0x10,0x08},
    {0xA0,0xA0,0x00,0x00,0x00,0x00,0x00,0x00},
    {0x40,0xA0,0x40,0x00,0x00,0x00,0x00,0x00},
    {0x42,0x42,0x42,0x62,0x42,0x02,0x04,0x18},
    {0x00,0x00,0x00,0x00,0x00,0x40,0xA0,0x40},
    {0x00,0xFE,0x02,0x12,0x1C,0x10,0x10,0x20}, /* アレク extraidos da ROM JP (m410) */
    {0x40,0x40,0x40,0x40,0x42,0x42,0x4C,0x70}, /* レ */
    {0x00,0x3F,0x21,0x41,0x02,0x02,0x04,0x18}, /* ク 1px direita (m417, pedido Henrique) */
    {0x7C,0x00,0xFE,0x02,0x02,0x02,0x04,0x38},
    {0x7E,0x04,0x7C,0x04,0x08,0x20,0x40,0x80},
    {0x00,0xE2,0x02,0xE2,0x04,0x04,0x08,0xF0},
    {0x00,0x02,0xE2,0x02,0x04,0x04,0x18,0xE0},
    {0x00,0x7C,0x00,0x00,0x00,0x00,0x00,0xFE},
    {0x24,0x24,0x24,0x42,0x42,0x42,0x81,0x81},
    {0x7E,0x10,0x10,0x7C,0x14,0x12,0x11,0x10},
    {0x00,0x00,0x00,0x00,0x7E,0x00,0x00,0x00},
    {0x7E,0x04,0x08,0x10,0x20,0x40,0x80,0x00},
    {0x00,0x00,0x40,0xFC,0x44,0x48,0x20,0x20},
    {0x7E,0x10,0x10,0x7C,0x10,0x10,0x10,0x00},
    {0x3C,0x22,0x22,0x3E,0x22,0x22,0x3C,0x00},
    {0x10,0x10,0x7E,0x2A,0x52,0x91,0x10,0x10},
    {0x02,0x04,0x08,0x38,0xC8,0x08,0x08,0x08},
    {0x48,0x48,0x48,0x48,0x48,0x8A,0x8A,0x8C},
    {0x7E,0x04,0x08,0x10,0x28,0x44,0x82,0x00},
    {0x10,0x28,0x44,0x7E,0x10,0x28,0x44,0x82},
    {0x7E,0x04,0x08,0x10,0x20,0x40,0x80,0x00},
    {0x44,0xFE,0x44,0x44,0x04,0x04,0x08,0x30},
    {0x77,0x55,0x77,0x52,0x77,0x54,0x74,0x00},
    {0x00,0x7E,0x42,0x42,0x42,0x42,0x42,0x7E}, /* ロ extraido da ROM JP (m441) */
};

void jpCarregarFonte(u8 corFundo)
{
    u16 t, r, s;
    for (t = 0; t < (u16)sizeof(jpGlifos) / 8; t++)
    {
        u32 buf[8];
        for (r = 0; r < 8; r++)
        {
            u32 row = 0;
            for (s = 0; s < 8; s++)
            {
                u32 pix = (jpGlifos[t][r] & (0x80 >> s)) ? 0xF : corFundo;
                row |= pix << ((7 - s) * 4);
            }
            buf[r] = row;
        }
        VDP_loadTileData(buf, JP_TILE_BASE + t, 1, CPU);
    }
}

void jpDesenharTexto(const char *str, u16 x, u16 y)
{
    u16 i = 0;
    while (str[i])
    {
        u8 c = (u8)str[i];
        if (c >= 1 && c <= (u8)(sizeof(jpGlifos) / 8))
            VDP_setTileMapXY(BG_B, TILE_ATTR_FULL(PAL3, TRUE, FALSE, FALSE, JP_TILE_BASE + c - 1), x + i, y);
        i++;
    }
}

/* Portugues brasileiro: textos traduzidos do japones original.
 * Acentos em UTF-8 no fonte; glifos gerados da font_default
 * (base + acento) nos mesmos tiles da fonte japonesa, pois so
 * um idioma fica ativo por vez. */
/* 24 glifos do BR + 6 do espanhol (m428) + 23 do FR/IT/DE
 * (m437): e/i/u/y com grave/circunflexo/trema, a/o com
 * trema, sz (beta alemao, tipo 7 desenhado a mao) e
 * maiusculas correspondentes. Invertidos vem com 0xC2. */
#define BR_ACENTOS 53
static const u8 brAcentoByte[BR_ACENTOS] = {
    0xA1,0xA0,0xA2,0xA3,0xA9,0xAA,0xAD,0xB3,0xB4,0xB5,0xBA,0xA7,
    0x81,0x80,0x82,0x83,0x89,0x8A,0x8D,0x93,0x94,0x95,0x9A,0x87,
    0xB1,0x91,0xBC,0x9C,0xA1,0xBF,
    0xA8,0xAB,0xAE,0xAF,0xB9,0xBB,0xBF,0xAC,0xB2,0xA4,0xB6,0x9F,
    0x84,0x96,0x88,0x8B,0x8E,0x8F,0x99,0x9B,0x8C,0x92,0xB8
};
static const u8 brAcentoLead[BR_ACENTOS] = {
    0xC3,0xC3,0xC3,0xC3,0xC3,0xC3,0xC3,0xC3,0xC3,0xC3,0xC3,0xC3,
    0xC3,0xC3,0xC3,0xC3,0xC3,0xC3,0xC3,0xC3,0xC3,0xC3,0xC3,0xC3,
    0xC3,0xC3,0xC3,0xC3,0xC2,0xC2,
    0xC3,0xC3,0xC3,0xC3,0xC3,0xC3,0xC3,0xC3,0xC3,0xC3,0xC3,0xC3,
    0xC3,0xC3,0xC3,0xC3,0xC3,0xC3,0xC3,0xC3,0xC3,0xC3,0xC5
};
static const char brAcentoBase[BR_ACENTOS + 1] =
    "aaaaeeioooucAAAAEEIOOOUCnNuU!?eeiiuuyioaoB"
    "AOEEIIUUIOY";
/* 0 agudo, 1 grave, 2 circunflexo, 3 til, 4 cedilha,
 * 5 trema, 6 invertido (espelho vertical), 7 sz manual */
static const u8 brAcentoTipo[BR_ACENTOS] = {
    0,1,2,3,0,2,0,0,2,3,0,4, 0,1,2,3,0,2,0,0,2,3,0,4,
    3,3,5,5,6,6,
    1,5,2,5,1,2,5,1,1,5,5,7, 5,5,1,5,2,5,1,2,1,1,5
};

s16 brAcentoIndice(const char *str)
{
    u8 i;
    if (!str[1]) return -1;
    for (i = 0; i < BR_ACENTOS; i++)
        if ((u8)str[0] == brAcentoLead[i] && (u8)str[1] == brAcentoByte[i]) return i;
    return -1;
}

u16 brComprimento(const char *str)
{
    u16 i = 0, n = 0;
    while (str[i])
    {
        if (((u8)str[i] & 0xC0) != 0x80) n++;
        i++;
    }
    return n;
}

static void brGerarGlifo(u16 t, u8 corFundo, const u32 *fontBuf)
{
        /* volatile: sem isso o GCC junta pix[0][5]=pix[0][6]=1 num
         * movew em endereco impar -> Address Error no 68000 (m375) */
        volatile u8 pix[8][8];
        u32 buf[8];
        u16 r, c;
        u16 base = (u16)(brAcentoBase[t] - 32);
        for (r = 0; r < 8; r++)
            for (c = 0; c < 8; c++) pix[r][c] = 0;
        if (brAcentoTipo[t] == 7)
        {
            /* sz alemao desenhado a mao no estilo da fonte */
            static const u8 sz[8] = {0x3C,0x66,0x66,0x7C,0x66,0x66,0x66,0x7C};
            for (r = 0; r < 8; r++)
                for (c = 0; c < 8; c++)
                    pix[r][c] = (sz[r] >> (7 - c)) & 1;
        }
        else if (brAcentoTipo[t] == 6)
        {
            /* invertido: espelho vertical do ! ou ? da fonte */
            for (r = 0; r < 8; r++)
                for (c = 0; c < 8; c++)
                    pix[r][c] = ((fontBuf[base * 8 + (7 - r)] >> ((7 - c) * 4)) & 0xF) != 0;
        }
        else if (brAcentoTipo[t] == 4 && t < 12)
        {
            for (r = 0; r < 5; r++)
                for (c = 0; c < 8; c++)
                    pix[1 + r][c] = ((fontBuf[base * 8 + 2 + r] >> ((7 - c) * 4)) & 0xF) != 0;
            pix[6][3] = pix[6][4] = 1;
            pix[7][2] = pix[7][3] = 1;
        }
        else if (brAcentoTipo[t] == 4)
        {
            static const u8 linhas[5] = {1,2,3,5,6};
            for (r = 0; r < 5; r++)
                for (c = 0; c < 8; c++)
                    pix[1 + r][c] = ((fontBuf[base * 8 + linhas[r]] >> ((7 - c) * 4)) & 0xF) != 0;
            pix[6][3] = pix[6][4] = 1;
            pix[7][2] = pix[7][3] = 1;
        }
        else
        {
            u16 desloc = (brAcentoBase[t] >= 'A' && brAcentoBase[t] <= 'Z') ? 1 : 0;
            for (r = 0; r + desloc < 8; r++)
                for (c = 0; c < 8; c++)
                    pix[r + desloc][c] = ((fontBuf[base * 8 + r] >> ((7 - c) * 4)) & 0xF) != 0;
            if (brAcentoBase[t] == 'i') /* i: tira o pingo */
                for (c = 0; c < 8; c++) pix[1][c] = 0;
            switch (brAcentoTipo[t])
            {
                case 0: pix[0][5] = pix[0][6] = pix[1][4] = pix[1][5] = 1; break;
                case 1: pix[0][2] = pix[0][3] = pix[1][3] = pix[1][4] = 1; break;
                case 2:
                    pix[0][2] = pix[0][3] = pix[0][4] = pix[0][5] = 1;
                    pix[1][1] = pix[1][2] = pix[1][5] = pix[1][6] = 1;
                    break;
                case 5: /* trema */
                    pix[0][2] = pix[0][3] = pix[0][5] = pix[0][6] = 1;
                    break;
                default: /* til */
                    pix[0][1] = pix[0][2] = pix[0][5] = pix[0][6] = 1;
                    pix[1][2] = pix[1][3] = pix[1][4] = pix[1][5] = 1;
                    break;
            }
        }
        for (r = 0; r < 8; r++)
        {
            u32 row = 0;
            for (c = 0; c < 8; c++)
                row |= (u32)(pix[r][c] ? 0xF : corFundo) << ((7 - c) * 4);
            buf[r] = row;
        }
        VDP_loadTileData(buf, JP_TILE_BASE + t, 1, CPU);
}

void brCarregarFonte(u8 corFundo)
{
    static u32 fontBuf[96 * 8];
    TileSet fonte = { COMPRESSION_NONE, 96, fontBuf };
    u16 t;
    unpackTileSet(&font_default, &fonte);
    for (t = 0; t < BR_ACENTOS; t++) brGerarGlifo(t, corFundo, fontBuf);
}

/* Um glifo so, p/ o menu de idiomas: carregar a fonte latina
 * inteira apagaria o hiragana de "nihongo" (mesmos tiles). */
void brCarregarUmGlifo(u16 t, u8 corFundo)
{
    static u32 fontBuf[96 * 8];
    TileSet fonte = { COMPRESSION_NONE, 96, fontBuf };
    unpackTileSet(&font_default, &fonte);
    brGerarGlifo(t, corFundo, fontBuf);
}

void brDesenharTexto(const char *str, u16 x, u16 y)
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
            u8 ch = (u8)str[i++];
            tile = TILE_FONT_INDEX + ((ch >= 32 && ch < 128) ? ch - 32 : 0);
        }
        VDP_setTileMapXY(BG_B, TILE_ATTR_FULL(PAL3, TRUE, FALSE, FALSE, tile), x + col, y);
        col++;
    }
}

void showIdiomaSelect(void)
{
    u16 botoes, ant = 0, novos;
    u8 sel = 0, desenhado = 0xFF;
    VDP_clearPlane(BG_A, TRUE);
    VDP_clearPlane(BG_B, TRUE);
    VDP_setHorizontalScroll(BG_A, 0);
    VDP_setVerticalScroll(BG_A, 0);
    VDP_setHorizontalScroll(BG_B, 0);
    VDP_setVerticalScroll(BG_B, 0);
    jpCarregarFonte(0);
    brCarregarUmGlifo(25, 0); /* N com til do ESPANOL (m428) */
    brCarregarUmGlifo(23, 0); /* C cedilha do FRANCAIS (m437) */
    while (TRUE)
    {
        if (sel != desenhado)
        {
            desenhado = sel;
            VDP_clearPlane(BG_B, TRUE);
            VDP_drawTextBG(BG_B, sel == 0 ? "> ENGLISH" : "  ENGLISH", 14, 11);
            VDP_drawTextBG(BG_B, sel == 1 ? ">" : " ", 14, 13);
            jpDesenharTexto(JP_IDIOMA, 16, 13);
            VDP_drawTextBG(BG_B, sel == 2 ? "> BRASILEIRO" : "  BRASILEIRO", 14, 15);
            VDP_drawTextBG(BG_B, sel == 3 ? "> ESPA" : "  ESPA", 14, 17);
            VDP_setTileMapXY(BG_B, TILE_ATTR_FULL(PAL3, TRUE, FALSE, FALSE, JP_TILE_BASE + 25), 20, 17);
            VDP_drawTextBG(BG_B, "OL", 21, 17);
            VDP_drawTextBG(BG_B, sel == 4 ? "> FRAN" : "  FRAN", 14, 19);
            VDP_setTileMapXY(BG_B, TILE_ATTR_FULL(PAL3, TRUE, FALSE, FALSE, JP_TILE_BASE + 23), 20, 19);
            VDP_drawTextBG(BG_B, "AIS", 21, 19);
            VDP_drawTextBG(BG_B, sel == 5 ? "> ITALIANO" : "  ITALIANO", 14, 21);
            VDP_drawTextBG(BG_B, sel == 6 ? "> DEUTSCH" : "  DEUTSCH", 14, 23);
        }
        botoes = JOY_readJoypad(JOY_1);
        novos = botoes & (u16)~ant;
        ant = botoes;
        if (novos & (BUTTON_DOWN | BUTTON_RIGHT))
        {
            sel++;
            if (sel > 6) sel = 0;
        }
        else if (novos & (BUTTON_UP | BUTTON_LEFT))
            sel = sel ? sel - 1 : 6;
        if (novos & (BUTTON_START | BUTTON_A | BUTTON_B | BUTTON_C))
            break;
        VDP_waitVBlank(TRUE);
        SYS_doVBlankProcessEx(ON_VBLANK);
    }
    idiomaJapones = (sel == 1);
    idiomaBrasileiro = (sel == 2);
    idiomaEspanol = (sel == 3);
    idiomaFrances = (sel == 4);
    idiomaItaliano = (sel == 5);
    idiomaDeutsch = (sel == 6);
    /* Espera soltar o botao p/ o START nao vazar p/ o titulo */
    while (JOY_readJoypad(JOY_1) & (BUTTON_START | BUTTON_A | BUTTON_B | BUTTON_C))
    {
        VDP_waitVBlank(TRUE);
        SYS_doVBlankProcessEx(ON_VBLANK);
    }
}

const char JP_LOJA_BEMVINDO[] = "\x03\x27\x2e\x0d\x30\x03\x20\x0f\x34\x06\x0e\x08\x16\x23\x1a\x2c\x01\x15\x31\x04\x10\x31\x34";
const char JP_LOJA_SEM_DINHEIRO[] = "\x06\x07\x19\x07\x31\x01\x11\x33\x16\x03\x26\x04\x14\x31\x0e\x19\x34";
const char JP_LOJA_OBRIGADO[] = "\x02\x33\x07\x31\x15\x04\x0b\x31\x0c\x31\x03\x20\x0d\x11\x34";
const char JP_LOJA_ESGOTADO[] = "\x04\x33\x08\x29\x20\x0d\x11\x34";
const char JP_BATALHA_GUIA1[] = "\x06\x2d\x07\x31\x09\x07\x31\x15\x20\x28\x20\x14\x31\x17\x01\x09\x31\x04\x01\x12\x2f\x08\x01\x1b\x32\x02\x1a\x04\x12\x01";
const char JP_BATALHA_GUIA2[] = "\x1c\x15\x13\x2c\x01\x05\x27\x2d\x14\x31\x01\x09\x11\x31\x0c\x03\x34";
const char JP_RODADA_EMPATE[] = "\x02\x03\x0b\x11\x31\x34";
const char JP_RODADA_SORTE[] = "\x04\x2d\x1a\x03\x03\x24\x13\x22\x34";
const char JP_RODADA_CHEFE_PERDE[] = "\x09\x10\x2e\x34\x06\x29\x0c\x20\x1a\x20\x0a\x11\x31\x34";
const char JP_RODADA_CHEFE_GANHA[] = "\x06\x29\x0c\x20\x1a\x01\x07\x12\x11\x31\x34\x06\x23\x03\x0d\x2e\x11\x07\x34";
const char JP_BATALHA_PERDIDA[] = "\x07\x09\x0b\x31\x0e\x28\x07\x31\x03\x03\x34";
const char JP_CHEFE_LUTA1[] = "\x0b\x04\x16\x2e\x11\x27\x01\x0d\x07\x11\x07\x31\x16\x03\x34\x0b\x29\x14\x31\x23\x09\x27\x05\x3f\x34";
const char JP_CHEFE_LUTA2[] = "";
const char JP_IDIOMA[] = "\x17\x1f\x2d\x0b\x31";
const char JP_OWARI[] = "\x06\x2b\x33\x34";
const char JP_ALEX[] = "\x35\x36\x37";
const char *JP_NURARI[10] = {
    "\x35\x36\x37\x26\x01\x26\x09\x08\x11\x34\x06\x20\x05\x1b\x01\x06\x0c\x16\x03\x15\x08\x01\x2b\x28\x23\x1a\x17\x01",
    "\x0c\x27\x2b\x29\x11\x01\x38\x39\x37\x3a\x35\x3b\x1a\x01\x06\x04\x0d\x31\x0d\x31\x30\x34\x21\x24\x0b\x1b\x01\x03\x20\x01",
    "\x0d\x31\x30\x2d\x0a\x2d\x11\x31\x03\x06\x04\x17\x01\x02\x27\x0c\x29\x14\x06\x28\x34\x01\x1b\x24\x09\x01\x08\x08\x2c\x01",
    "\x0e\x09\x04\x1a\x0d\x31\x30\x34\x01\x06\x20\x05\x17\x0b\x29\x2c\x01\x24\x2a\x04\x34",
    "",
    "",
    "",
    "",
    "",
    "",
};
const char *JP_ANCIAO[10] = {
    "\x06\x06\x01\x38\x39\x37\x3a\x35\x3b\x1a\x01\x06\x04\x0d\x31\x01\x35\x36\x37\x26\x34\x26\x09\x10\x31\x0b\x31\x1d\x31\x0d\x31\x14",
    "\x31\x34\x02\x16\x11\x1a\x01\x02\x17\x04\x05\x1b\x01\x38\x39\x37\x3a\x35\x3b\x1a\x06\x0d\x2a\x17\x01\x15\x27\x2b\x29\x14\x03\x28",
    "\x15\x08\x08\x20\x0e\x34\x02\x1a\x07\x11\x2c\x06\x0e\x09\x03\x14\x31\x08\x28\x1a\x1b\x01\x02\x16\x11\x11\x31\x0a\x14\x31\x0e\x34",
    "",
    "",
    "",
    "",
    "",
    "",
    "",
};
const char *JP_EGLE[10] = {
    "\x02\x33\x07\x31\x15\x04\x01\x35\x36\x37\x34\x01\x0a\x31\x2e\x0b\x04\x0f\x08\x1a\x01\x3c\x3d\x3e\x1b\x3c\x3d\x3f\x3e\x06\x04\x0b",
    "\x09\x17\x02\x28\x34\x01\x0d\x31\x30\x2d\x0a\x2d\x11\x31\x03\x06\x04\x1a\x20\x1a\x14\x07\x31\x1a\x1c\x31\x16\x03\x04\x12\x17\x01",
    "\x1b\x24\x09\x01\x03\x2e\x14\x09\x29\x34\x01\x0d\x2d\x0d\x2f\x1b\x01\x0b\x1a\x0d\x2a\x1a\x16\x07\x17\x02\x28\x07\x27\x01",
    "\x23\x2e\x14\x03\x09\x07\x31\x03\x03\x34\x10\x0d\x14\x01\x21\x2d\x16\x2c\x01\x0e\x09\x2e\x14\x09\x29\x34",
    "",
    "",
    "",
    "",
    "",
    "",
};
const char *JP_REI[10] = {
    "\x06\x06\x01\x35\x36\x37\x26\x01\x0e\x20\x18\x34\x01\x0a\x31\x2e\x0b\x04\x0f\x08\x1a\x01\x3c\x3d\x3e\x2c\x01",
    "\x18\x0e\x20\x29\x14\x0d\x20\x2e\x11\x34\x01\x06\x04\x07\x2d\x1b\x01\x40\x41\x3f\x42\x0b\x01\x17\x02\x28\x34\x01",
    "\x0b\x1a\x03\x0d\x2c\x01\x23\x2e\x14\x03\x09\x07\x31\x26\x03\x34",
    "",
    "",
    "",
    "",
    "",
    "",
    "",
};
const char *JP_REI_SEM_CARTA[10] = {
    "\x06\x20\x05\x17\x01\x26\x04\x1b\x16\x03\x34\x11\x12\x0c\x28\x07\x31\x26\x03\x34",
    "",
    "",
    "",
    "",
    "",
    "",
    "",
    "",
    "",
};
const char *JP_LORA[10] = {
    "\x02\x33\x07\x31\x15\x04\x01\x35\x36\x37\x34\x01\x06\x07\x02\x0c\x20\x23\x01\x1d\x31\x0d\x31\x14\x31\x03\x27\x2e\x0d\x30\x03\x20",
    "\x0e\x34\x01\x15\x31\x04\x07\x01\x06\x04\x07\x2d\x1a\x12\x07\x27\x14\x31\x38\x39\x37\x3a\x35\x3b\x1a\x01",
    "\x1c\x15\x1c\x31\x15\x2c\x01\x0e\x09\x2e\x14\x02\x0a\x31\x14\x09\x11\x31\x0c\x03\x34",
    "",
    "",
    "",
    "",
    "",
    "",
    "",
};
const char *JP_GOSEKA[10] = {
    "\x06\x29\x0c\x20\x1b\x01\x11\x31\x03\x06\x04\x0c\x20\x1a\x01\x11\x31\x03\x03\x12\x1a\x01\x0b\x1d\x31\x2d\x1b\x32\x02",
    "\x1d\x32\x33\x2d\x01\x11\x31\x34\x01\x0d\x31\x30\x2d\x0a\x2d\x01\x0c\x2d\x1f\x31\x2d\x01\x0d\x2f\x04\x1d\x31\x17\x01",
    "\x07\x2e\x11\x27\x01\x0b\x0b\x2c\x01\x15\x06\x0d\x14\x24\x2a\x04\x34",
    "",
    "",
    "",
    "",
    "",
    "",
    "",
};
const char *JP_CHOKKINNA[10] = {
    "\x06\x29\x0c\x20\x1b\x01\x11\x31\x03\x06\x04\x0c\x20\x1a\x01\x11\x31\x03\x17\x01\x1a\x01\x0b\x1d\x31\x2d\x12\x2f\x2e\x08\x2d\x16",
    "\x11\x31\x34\x01\x0d\x31\x30\x2d\x0a\x2d\x01\x0c\x2d\x1f\x31\x2d\x01\x0d\x2f\x04\x1d\x31\x17\x01\x07\x2e\x11\x27\x01",
    "\x0b\x0b\x2c\x01\x15\x06\x0d\x14\x24\x2a\x04\x34",
    "",
    "",
    "",
    "",
    "",
    "",
    "",
};
const char *JP_PARPLIN[10] = {
    "\x06\x29\x0c\x20\x1b\x01\x11\x31\x03\x06\x04\x0c\x20\x1a\x01\x11\x31\x03\x0c\x2d\x1a\x01\x0b\x1d\x31\x2d\x09\x31\x04\x0e\x07\x01",
    "\x11\x31\x34\x01\x0d\x31\x30\x2d\x0a\x2d\x01\x0c\x2d\x1f\x31\x2d\x01\x0d\x2f\x04\x1d\x31\x17\x01\x07\x2e\x11\x27\x01",
    "\x0b\x0b\x2c\x01\x15\x06\x0d\x14\x24\x2a\x04\x34",
    "",
    "",
    "",
    "",
    "",
    "",
    "",
};
const char *JP_JANKEN[10] = {
    "\x26\x09\x10\x31\x0b\x0b\x20\x14\x31\x08\x11\x16\x34\x01\x0d\x07\x0d\x01\x0b\x29\x20\x14\x31\x11\x31\x34\x06\x29\x15\x01",
    "\x0d\x31\x30\x2d\x0a\x2d\x01\x0c\x2d\x1f\x31\x2d\x0d\x2f\x04\x1d\x31\x2c\x01\x24\x2e\x14\x23\x0d\x01\x20\x0a\x11\x27\x01",
    "\x06\x20\x05\x2c\x01\x03\x0d\x17\x0d\x14\x24\x28\x34",
    "",
    "",
    "",
    "",
    "",
    "",
    "",
};
const char *JP_FINAL[19] = {
    "\x35\x36\x37\x1a\x01\x07\x13\x24\x09\x14\x31",
    "\x0d\x31\x30\x2d\x0a\x2d\x11\x31\x03\x06\x04\x1b\x01\x11\x06\x29",
    "\x38\x39\x37\x3a\x35\x3b\x17\x01\x1e\x03\x2b\x07\x31",
    "\x23\x15\x31\x2e\x11\x34",
    "\x11\x03\x07\x2d\x0d\x08\x1b\x01\x1d\x31\x0d\x31",
    "\x06\x0b\x16\x2b\x29\x01\x45\x37\x31\x46\x1b",
    "\x38\x39\x37\x3a\x35\x3b\x1a\x01\x06\x04\x15\x01\x16\x2e\x11\x34",
    "\x03\x0d\x17\x0c\x29\x11\x01\x1c\x15\x1c\x31\x15\x1b",
    "\x06\x04\x07\x2d\x1a\x01\x12\x07\x27\x14\x31",
    "\x23\x15\x1a\x01\x0e\x07\x31\x11\x17\x01\x23\x15\x31\x2e\x11\x34",
    "\x35\x36\x37\x1b\x01\x49\x31\x4c\x2e\x0a\x2d\x07\x31",
    "\x21\x2d\x16\x1a\x01\x24\x09\x17\x01\x11\x2e\x11\x0b\x15\x2c",
    "\x15\x14\x23\x01\x04\x29\x0d\x09\x01\x06\x23\x2e\x11\x34",
    "\x0d\x07\x0d\x01\x2b\x28\x23\x1a\x1b\x01\x0b\x29\x14\x31",
    "\x1f\x2a\x2d\x11\x31\x1a\x11\x31\x2a\x04\x07\x34",
    "\x35\x36\x37\x1b\x01\x12\x12\x01\x4a\x3b\x39\x3f\x06\x04\x1a",
    "\x25\x09\x05\x07\x31\x01\x0d\x29\x16\x03\x0b\x15\x17",
    "\x1d\x02\x2d\x2c\x01\x06\x1f\x31\x05\x0e\x31\x17\x1b",
    "\x03\x27\x29\x16\x07\x2e\x11\x34",
};
const char *JP_STAGE[17] = {
    "\x0e\x14\x3f\x0d\x31\x01\x0f\x29\x09\x15\x01\x05\x11\x3f\x16\x28",
    "\x0e\x14\x3f\x0d\x31\x01\x0f\x29\x09\x15\x01\x05\x11\x3f\x16\x28",
    "\x0e\x14\x3f\x0d\x31\x01\x0f\x29\x09\x15\x01\x1d\x02\x10\x48",
    "\x0e\x14\x3f\x0d\x31\x01\x0f\x29\x09\x15\x01\x16\x48\x03",
    "\x0e\x14\x3f\x0d\x31\x01\x0f\x29\x09\x15\x01\x1d\x02\x10\x48",
    "\x0e\x14\x3f\x0d\x31\x01\x0f\x29\x09\x15\x01\x16\x48\x03",
    "\x0e\x14\x3f\x0d\x31\x01\x0f\x29\x09\x15\x01\x20\x04\x2d\x15\x01\x0a\x3f\x1d\x31",
    "\x0e\x14\x3f\x0d\x31\x01\x0f\x29\x09\x15\x01\x1d\x31\x27\x2e\x09\x04\x2e\x0e\x31",
    "\x0e\x14\x3f\x0d\x31\x01\x0f\x29\x09\x15\x01\x33\x1b\x31\x3f",
    "\x0e\x14\x3f\x0d\x31\x01\x0f\x29\x09\x15\x01\x1c\x31\x2d\x0b\x31\x3f",
    "\x0e\x14\x3f\x0d\x31\x01\x0f\x29\x09\x15\x01\x27\x11\x31\x09\x0d\x02\x2d",
    "\x0e\x14\x3f\x0d\x31\x01\x0f\x29\x09\x15\x01\x27\x11\x31\x09\x0d\x02\x2d",
    "\x0e\x14\x3f\x0d\x31\x01\x0f\x29\x09\x15\x01\x0e\x2b\x2d\x1d\x32",
    "\x0e\x14\x3f\x0d\x31\x01\x0f\x29\x09\x15\x01\x17\x1b\x31\x3f\x16",
    "\x0e\x14\x3f\x0d\x31\x01\x0f\x29\x09\x15\x01\x17\x1b\x31\x3f\x16",
    "\x0e\x14\x3f\x0d\x31\x01\x0f\x29\x09\x15\x01\x0d\x31\x30\x2d\x0a\x2d",
    "\x0e\x14\x3f\x0d\x31\x01\x0f\x29\x09\x15\x01\x09\x27\x2e\x09\x31\x01\x29\x03\x09",
};

const char BR_LOJA_BEMVINDO1[] = "Bem-vindo! Pegue o que quiser.";
const char BR_LOJA_BEMVINDO2[] = "";
const char BR_LOJA_SEM_DINHEIRO1[] = "Parece que você não tem dinheiro";
const char BR_LOJA_SEM_DINHEIRO2[] = "suficiente.";
const char BR_LOJA_OBRIGADO[] = "Muito obrigado!";
const char BR_LOJA_ESGOTADO[] = "Esgotou.";
const char BR_BATALHA_GUIA1[] = "Escolha um entre pedra, tesoura";
const char BR_BATALHA_GUIA2[] = "e papel antes que a música pare.";
const char BR_BATALHA_GUIA3[] = "";
const char BR_RODADA_EMPATE[] = "Empate.";
const char BR_RODADA_SORTE[] = "Seu sortudo!";
const char BR_RODADA_CHEFE_PERDE[] = "Merda! Eu, o maioral, perdi.";
const char BR_RODADA_CHEFE_GANHA1[] = "Eu, o maioral, venci.";
const char BR_RODADA_CHEFE_GANHA2[] = "Aprendeu a lição?";
const char BR_BATALHA_PERDIDA[] = "Prepare-se para o pior!";
const char BR_CHEFE_LUTA1[] = "Se chegou a isso, não tem jeito.";
const char BR_CHEFE_LUTA2[] = "Toma essa!";
const char *BR_NURARI[10] = {
    "Alex, você veio. Quando criança,",
    "você foi sequestrado pelos",
    "malvados. Você é o príncipe de",
    "Radaxian. A capital está sendo",
    "devastada pelo Grande Rei",
    "Janken. Salve-nos logo desta",
    "crise. Leve isto com você.",
    "",
    "",
    ""
};
const char *BR_ANCIAO[10] = {
    "Oh, Alex, príncipe de Radaxian!",
    "Que bom que está bem. Ouvi dizer",
    "que seu irmão mais velho está",
    "preso no castelo de Radaxian. Só",
    "você pode salvá-lo.",
    "",
    "",
    "",
    "",
    ""
};
const char *BR_EGLE[10] = {
    "Obrigado, Alex. A Pedra do Luar,",
    "Nibana, está no Reino de Nibana.",
    "Vá logo, antes que a mão maligna",
    "do Grande Rei Janken se estenda",
    "até lá. A carta real está dentro",
    "deste castelo, então leve-a com",
    "você. E salve todo mundo.",
    "",
    "",
    ""
};
const char *BR_REI[10] = {
    "Oh, Alex, perdoe-me. Roubaram a",
    "Pedra do Luar, Nibana. A coroa",
    "está no Lago Deep. Leve esta",
    "pedra com você.",
    "",
    "",
    "",
    "",
    "",
    ""
};
const char *BR_REI_SEM_CARTA[10] = {
    "Não tenho nada para tratar com",
    "você. Vá embora.",
    "",
    "",
    "",
    "",
    "",
    "",
    "",
    ""
};
const char *BR_LORA[4] = {
    "Obrigada, Alex. Mamãe também",
    "está bem. Por favor, com o poder",
    "da coroa, salve o povo de",
    "Radaxian."
};
const char *BR_PAPURIN[4] = {
    "Eu sou Papurin, o primeiro",
    "capanga do Grande Rei. Se vencer",
    "uma melhor de três no janken,",
    "deixo você passar."
};
const char *BR_CHOKKINNA[4] = {
    "Eu sou Chokkinna, o segundo",
    "capanga do Grande Rei. Se vencer",
    "uma melhor de três no janken,",
    "deixo você passar."
};
const char *BR_GUUSUKA[4] = {
    "Eu sou Guusuka, o terceiro",
    "capanga do Grande Rei. Se vencer",
    "uma melhor de três no janken,",
    "deixo você passar."
};
const char *BR_JANKEN[5] = {
    "Você conseguiu chegar até aqui.",
    "Mas é o seu fim. Dispute uma",
    "melhor de três no janken",
    "comigo; se perder, transformo",
    "você em pedra."
};
const char *BR_FINAL[] = {
    "Graças aos feitos de Alex,",
    "o Grande Rei Janken foi",
    "derrotado e a paz voltou",
    "a Radaxian.",
    "A cerimônia de coroação foi",
    "realizada sem problemas, e",
    "Egle se tornou o rei de",
    "Radaxian.",
    "As pessoas transformadas em",
    "pedra, pelo poder da coroa,",
    "voltaram à sua forma",
    "original.",
    "Alex ficou muito feliz porque",
    "seu Punho Quebra-Blocos",
    "foi útil para todo mundo.",
    "Mas será que, com isso, os",
    "malvados foram destruídos?",
    "Alex não conseguia deixar",
    "de se sentir inquieto por",
    "não saber o paradeiro de",
    "seu pai, Rei Thunder."
};
const char *BR_STAGE[17] = {
    "SELEÇÃO DE FASE: ETERNAL 1",
    "SELEÇÃO DE FASE: ETERNAL 2",
    "SELEÇÃO DE FASE: FATHOM 1",
    "SELEÇÃO DE FASE: NAMUI 1",
    "SELEÇÃO DE FASE: FATHOM 2",
    "SELEÇÃO DE FASE: NAMUI 2",
    "SELEÇÃO DE FASE: MT KAVE",
    "SELEÇÃO DE FASE: BLAKWOODS",
    "SELEÇÃO DE FASE: RIVER",
    "SELEÇÃO DE FASE: BINGOO",
    "SELEÇÃO DE FASE: RADAXIAN 1",
    "SELEÇÃO DE FASE: RADAXIAN 2",
    "SELEÇÃO DE FASE: SWAMP",
    "SELEÇÃO DE FASE: NIBANA 1",
    "SELEÇÃO DE FASE: NIBANA 2",
    "SELEÇÃO DE FASE: JANKEN",
    "SELEÇÃO DE FASE: CRAGG LAKE"
};

/* Espanol (m428): traduzido do japones original, proposta
 * aprovada pelo Henrique em 25/12; BR/EN so referencia. */
const char ES_LOJA_BEMVINDO1[] = "¡Bienvenido! Toma lo que";
const char ES_LOJA_BEMVINDO2[] = "quieras.";
const char ES_LOJA_SEM_DINHEIRO1[] = "Parece que no tienes suficiente";
const char ES_LOJA_SEM_DINHEIRO2[] = "dinero.";
const char ES_LOJA_OBRIGADO[] = "¡Muchas gracias!";
const char ES_LOJA_ESGOTADO[] = "Se agotó.";
const char ES_BATALHA_GUIA1[] = "Elige piedra, tijera o papel";
const char ES_BATALHA_GUIA2[] = "antes de que pare la música.";
const char ES_RODADA_EMPATE[] = "Empate.";
const char ES_RODADA_SORTE[] = "¡Maldito suertudo!";
const char ES_RODADA_CHEFE_PERDE[] = "¡Mierda! Yo, el más grande, perdí.";
const char ES_RODADA_CHEFE_GANHA1[] = "Yo, el más grande, gané.";
const char ES_RODADA_CHEFE_GANHA2[] = "¿Aprendiste la lección?";
const char ES_BATALHA_PERDIDA[] = "¡Prepárate para lo peor!";
const char ES_CHEFE_LUTA1[] = "Si hemos llegado a esto, no hay";
const char ES_CHEFE_LUTA2[] = "remedio. ¡Toma esto!";
const char *ES_NURARI[10] = {
    "Alex, has venido. De niño",
    "fuiste secuestrado por los",
    "malvados. Eres el príncipe de",
    "Radaxian. La capital está",
    "siendo devastada por el Gran",
    "Rey Janken. Sálvanos pronto de",
    "esta crisis. Lleva esto",
    "contigo.",
    "",
    ""
};
const char *ES_ANCIAO[10] = {
    "¡Oh, Alex, príncipe de",
    "Radaxian! Qué bueno que estás",
    "bien. He oído que tu hermano",
    "mayor está preso en el castillo",
    "de Radaxian. Solo tú puedes",
    "salvarlo.",
    "",
    "",
    "",
    ""
};
const char *ES_EGLE[10] = {
    "Gracias, Alex. La Piedra de la",
    "Luna, Nibana, está en el Reino",
    "de Nibana. Ve pronto, antes de",
    "que la mano maligna del Gran",
    "Rey Janken llegue hasta allí.",
    "La carta real está dentro de",
    "este castelo, así que llévala",
    "contigo. Y salva a todos.",
    "",
    ""
};
const char *ES_REI[10] = {
    "Oh, Alex, perdóname. Robaron la",
    "Piedra de la Luna, Nibana. La",
    "corona está en el Lago Deep.",
    "Lleva esta piedra contigo.",
    "",
    "",
    "",
    "",
    "",
    ""
};
const char *ES_REI_SEM_CARTA[10] = {
    "No tengo nada que tratar",
    "contigo. Vete.",
    "",
    "",
    "",
    "",
    "",
    "",
    "",
    ""
};
const char *ES_LORA[4] = {
    "Gracias, Alex. Mamá también",
    "está bien. Por favor, con el",
    "poder de la corona, salva al",
    "pueblo de Radaxian."
};
const char *ES_PAPURIN[4] = {
    "Soy Papurin, el primer secuaz",
    "del Gran Rey. Si me ganas en un",
    "janken al mejor de tres, te",
    "dejaré pasar."
};
const char *ES_CHOKKINNA[4] = {
    "Soy Chokkinna, el segundo",
    "secuaz del Gran Rey. Si me",
    "ganas en un janken al mejor de",
    "tres, te dejaré pasar."
};
const char *ES_GUUSUKA[4] = {
    "Soy Guusuka, el tercer secuaz",
    "del Gran Rey. Si me ganas en un",
    "janken al mejor de tres, te",
    "dejaré pasar."
};
const char *ES_JANKEN[5] = {
    "Has logrado llegar hasta aquí.",
    "Pero este es tu fin. Juega",
    "conmigo un janken al mejor de",
    "tres; si pierdes, te",
    "convertiré en piedra."
};
const char *ES_FINAL[] = {
    "Gracias a las hazañas de Alex,",
    "el Gran Rey Janken fue",
    "derrotado y la paz volvió",
    "a Radaxian.",
    "La ceremonia de coronación se",
    "realizó sin problemas, y",
    "Egle se convirtió en el rey",
    "de Radaxian.",
    "Las personas convertidas en",
    "piedra, por el poder de la",
    "corona, volvieron a su forma",
    "original.",
    "Alex se alegró mucho de que",
    "su Puño Rompebloques hubiera",
    "sido útil para todos.",
    "Pero ¿será que, con esto, los",
    "malvados fueron destruidos?",
    "Alex no podía dejar de",
    "sentirse inquieto por no",
    "saber el paradero de su",
    "padre, el Rey Thunder."
};
const char *ES_STAGE[17] = {
    "SELECCIÓN DE FASE: ETERNAL 1",
    "SELECCIÓN DE FASE: ETERNAL 2",
    "SELECCIÓN DE FASE: FATHOM 1",
    "SELECCIÓN DE FASE: NAMUI 1",
    "SELECCIÓN DE FASE: FATHOM 2",
    "SELECCIÓN DE FASE: NAMUI 2",
    "SELECCIÓN DE FASE: MT KAVE",
    "SELECCIÓN DE FASE: BLAKWOODS",
    "SELECCIÓN DE FASE: RIVER",
    "SELECCIÓN DE FASE: BINGOO",
    "SELECCIÓN DE FASE: RADAXIAN 1",
    "SELECCIÓN DE FASE: RADAXIAN 2",
    "SELECCIÓN DE FASE: SWAMP",
    "SELECCIÓN DE FASE: NIBANA 1",
    "SELECCIÓN DE FASE: NIBANA 2",
    "SELECCIÓN DE FASE: JANKEN",
    "SELECCIÓN DE FASE: CRAGG LAKE"
};

/* Francais (m437): traduzido do japones original, proposta
 * aprovada pelo Henrique em 27/12; BR/EN/ES so referencia. */
const char FR_LOJA_BEMVINDO1[] = "Bienvenue ! Prends ce que tu";
const char FR_LOJA_BEMVINDO2[] = "veux.";
const char FR_LOJA_SEM_DINHEIRO1[] = "Il semble que tu n'aies pas";
const char FR_LOJA_SEM_DINHEIRO2[] = "assez d'argent.";
const char FR_LOJA_OBRIGADO[] = "Merci beaucoup !";
const char FR_LOJA_ESGOTADO[] = "Épuisé.";
const char FR_BATALHA_GUIA1[] = "Choisis pierre, ciseaux ou papier";
const char FR_BATALHA_GUIA2[] = "avant que la musique s'arrête.";
const char FR_RODADA_EMPATE[] = "Égalité.";
const char FR_RODADA_SORTE[] = "Espèce de veinard !";
const char FR_RODADA_CHEFE_PERDE1[] = "Merde ! Moi, le plus grand,";
const char FR_RODADA_CHEFE_PERDE2[] = "j'ai perdu.";
const char FR_RODADA_CHEFE_GANHA1[] = "Moi, le plus grand, j'ai gagné.";
const char FR_RODADA_CHEFE_GANHA2[] = "Tu as retenu la leçon ?";
const char FR_BATALHA_PERDIDA[] = "Prépare-toi au pire !";
const char FR_CHEFE_LUTA1[] = "Puisqu'on en est là, pas le";
const char FR_CHEFE_LUTA2[] = "choix. Prends ça !";
const char *FR_NURARI[10] = {
    "Alex, tu es venu. Enfant, tu",
    "as été enlevé par les",
    "méchants. Tu es le prince de",
    "Radaxian. La capitale est en",
    "train d'être ravagée par le",
    "Grand Roi Janken. Sauve-nous",
    "vite de cette crise. Emporte",
    "ceci avec toi.",
    "",
    ""
};
const char *FR_ANCIAO[10] = {
    "Oh, Alex, prince de Radaxian !",
    "Heureusement que tu vas bien.",
    "J'ai entendu dire que ton",
    "frère aîné est prisonnier dans",
    "le château de Radaxian. Toi",
    "seul peux le sauver.",
    "",
    "",
    "",
    ""
};
const char *FR_EGLE[10] = {
    "Merci, Alex. La Pierre de",
    "Lune, Nibana, se trouve dans",
    "le Royaume de Nibana. Va vite,",
    "avant que la main maléfique",
    "du Grand Roi Janken ne",
    "s'étende jusque-là. La lettre",
    "royale est dans ce château,",
    "alors emporte-la avec toi. Et",
    "sauve tout le monde.",
    ""
};
const char *FR_REI[10] = {
    "Oh, Alex, pardonne-moi. On a",
    "volé la Pierre de Lune,",
    "Nibana. La couronne se trouve",
    "au lac Deep. Emporte cette",
    "pierre avec toi.",
    "",
    "",
    "",
    "",
    ""
};
const char *FR_REI_SEM_CARTA[10] = {
    "Je n'ai rien à traiter avec",
    "toi. Va-t'en.",
    "",
    "",
    "",
    "",
    "",
    "",
    "",
    ""
};
const char *FR_LORA[4] = {
    "Merci, Alex. Maman va bien",
    "aussi. S'il te plaît, avec le",
    "pouvoir de la couronne, sauve",
    "le peuple de Radaxian."
};
const char *FR_PAPURIN[5] = {
    "Je suis Papurin, le premier",
    "sbire du Grand Roi. Si tu me",
    "bats au janken, au meilleur",
    "des trois manches, je te",
    "laisserai passer."
};
const char *FR_CHOKKINNA[5] = {
    "Je suis Chokkinna, le deuxième",
    "sbire du Grand Roi. Si tu me",
    "bats au janken, au meilleur",
    "des trois manches, je te",
    "laisserai passer."
};
const char *FR_GUUSUKA[5] = {
    "Je suis Guusuka, le troisième",
    "sbire du Grand Roi. Si tu me",
    "bats au janken, au meilleur",
    "des trois manches, je te",
    "laisserai passer."
};
const char *FR_JANKEN[5] = {
    "Tu as réussi à arriver jusqu'ici.",
    "Mais c'est ta fin. Joue avec",
    "moi au janken, au meilleur des",
    "trois manches ; si tu perds,",
    "je te transformerai en pierre."
};
const char *FR_FINAL[] = {
    "Grâce aux exploits d'Alex,",
    "le Grand Roi Janken fut",
    "vaincu et la paix revint",
    "à Radaxian.",
    "La cérémonie de couronnement",
    "se déroula sans problème, et",
    "Egle devint le roi de",
    "Radaxian.",
    "Les personnes changées en",
    "pierre, par le pouvoir de la",
    "couronne, reprirent leur",
    "forme d'origine.",
    "Alex fut très heureux que son",
    "Poing Brise-Blocs ait été",
    "utile à tout le monde.",
    "Mais les méchants ont-ils",
    "vraiment été détruits ainsi ?",
    "Alex ne pouvait s'empêcher",
    "d'être inquiet de ne pas",
    "savoir où se trouvait son",
    "père, le Roi Thunder."
};
const char *FR_STAGE[17] = {
    "SÉLECTION DE NIVEAU : ETERNAL 1",
    "SÉLECTION DE NIVEAU : ETERNAL 2",
    "SÉLECTION DE NIVEAU : FATHOM 1",
    "SÉLECTION DE NIVEAU : NAMUI 1",
    "SÉLECTION DE NIVEAU : FATHOM 2",
    "SÉLECTION DE NIVEAU : NAMUI 2",
    "SÉLECTION DE NIVEAU : MT KAVE",
    "SÉLECTION DE NIVEAU : BLAKWOODS",
    "SÉLECTION DE NIVEAU : RIVER",
    "SÉLECTION DE NIVEAU : BINGOO",
    "SÉLECTION DE NIVEAU : RADAXIAN 1",
    "SÉLECTION DE NIVEAU : RADAXIAN 2",
    "SÉLECTION DE NIVEAU : SWAMP",
    "SÉLECTION DE NIVEAU : NIBANA 1",
    "SÉLECTION DE NIVEAU : NIBANA 2",
    "SÉLECTION DE NIVEAU : JANKEN",
    "SÉLECTION DE NIVEAU : CRAGG LAKE"
};

/* Italiano (m437): idem, proposta aprovada em 27/12. */
const char IT_LOJA_BEMVINDO1[] = "Benvenuto! Prendi quello che";
const char IT_LOJA_BEMVINDO2[] = "vuoi.";
const char IT_LOJA_SEM_DINHEIRO1[] = "Sembra che tu non abbia";
const char IT_LOJA_SEM_DINHEIRO2[] = "abbastanza denaro.";
const char IT_LOJA_OBRIGADO[] = "Grazie mille!";
const char IT_LOJA_ESGOTADO[] = "Esaurito.";
const char IT_BATALHA_GUIA1[] = "Scegli sasso, forbici o carta";
const char IT_BATALHA_GUIA2[] = "prima che la musica si fermi.";
const char IT_RODADA_EMPATE[] = "Pareggio.";
const char IT_RODADA_SORTE[] = "Maledetto fortunato!";
const char IT_RODADA_CHEFE_PERDE1[] = "Merda! Io, il più grande,";
const char IT_RODADA_CHEFE_PERDE2[] = "ho perso.";
const char IT_RODADA_CHEFE_GANHA1[] = "Io, il più grande, ho vinto.";
const char IT_RODADA_CHEFE_GANHA2[] = "Hai imparato la lezione?";
const char IT_BATALHA_PERDIDA[] = "Preparati al peggio!";
const char IT_CHEFE_LUTA1[] = "Se siamo arrivati a questo,";
const char IT_CHEFE_LUTA2[] = "non c'è scelta. Prendi questo!";
const char *IT_NURARI[10] = {
    "Alex, sei venuto. Da bambino",
    "sei stato rapito dai malvagi.",
    "Sei il principe di Radaxian.",
    "La capitale sta venendo",
    "devastata dal Gran Re Janken.",
    "Salvaci presto da questa",
    "crisi. Porta questo con te.",
    "",
    "",
    ""
};
const char *IT_ANCIAO[10] = {
    "Oh, Alex, principe di",
    "Radaxian! Che bello che tu",
    "stia bene. Ho sentito che tuo",
    "fratello maggiore è prigioniero",
    "nel castello di Radaxian. Solo",
    "tu puoi salvarlo.",
    "",
    "",
    "",
    ""
};
const char *IT_EGLE[10] = {
    "Grazie, Alex. La Pietra di",
    "Luna, Nibana, si trova nel",
    "Regno di Nibana. Vai presto,",
    "prima che la mano malvagia del",
    "Gran Re Janken arrivi fin là.",
    "La lettera reale è dentro",
    "questo castello, quindi",
    "portala con te. E salva tutti.",
    "",
    ""
};
const char *IT_REI[10] = {
    "Oh, Alex, perdonami. Hanno",
    "rubato la Pietra di Luna,",
    "Nibana. La corona si trova nel",
    "Lago Deep. Porta questa pietra",
    "con te.",
    "",
    "",
    "",
    "",
    ""
};
const char *IT_REI_SEM_CARTA[10] = {
    "Non ho niente da trattare con",
    "te. Vattene.",
    "",
    "",
    "",
    "",
    "",
    "",
    "",
    ""
};
const char *IT_LORA[4] = {
    "Grazie, Alex. Anche mamma sta",
    "bene. Per favore, con il",
    "potere della corona, salva il",
    "popolo di Radaxian."
};
const char *IT_PAPURIN[5] = {
    "Sono Papurin, il primo",
    "scagnozzo del Gran Re. Se mi",
    "batti a janken, al meglio",
    "delle tre partite, ti",
    "lascerò passare."
};
const char *IT_CHOKKINNA[5] = {
    "Sono Chokkinna, il secondo",
    "scagnozzo del Gran Re. Se mi",
    "batti a janken, al meglio",
    "delle tre partite, ti",
    "lascerò passare."
};
const char *IT_GUUSUKA[5] = {
    "Sono Guusuka, il terzo",
    "scagnozzo del Gran Re. Se mi",
    "batti a janken, al meglio",
    "delle tre partite, ti",
    "lascerò passare."
};
const char *IT_JANKEN[5] = {
    "Sei riuscito ad arrivare fin",
    "qui. Ma è la tua fine. Gioca",
    "con me a janken, al meglio",
    "delle tre partite; se perdi,",
    "ti trasformerò in pietra."
};
const char *IT_FINAL[] = {
    "Grazie alle imprese di Alex,",
    "il Gran Re Janken fu",
    "sconfitto e la pace tornò",
    "a Radaxian.",
    "La cerimonia di incoronazione",
    "si svolse senza problemi, ed",
    "Egle divenne il re di",
    "Radaxian.",
    "Le persone trasformate in",
    "pietra, grazie al potere della",
    "corona, tornarono alla loro",
    "forma originale.",
    "Alex fu molto felice che il",
    "suo Pugno Spacca-Blocchi",
    "fosse stato utile a tutti.",
    "Ma i malvagi sono stati",
    "davvero distrutti così?",
    "Alex non poteva fare a meno",
    "di essere inquieto per non",
    "sapere dove si trovasse suo",
    "padre, Re Thunder."
};
const char *IT_STAGE[17] = {
    "SELEZIONE LIVELLO: ETERNAL 1",
    "SELEZIONE LIVELLO: ETERNAL 2",
    "SELEZIONE LIVELLO: FATHOM 1",
    "SELEZIONE LIVELLO: NAMUI 1",
    "SELEZIONE LIVELLO: FATHOM 2",
    "SELEZIONE LIVELLO: NAMUI 2",
    "SELEZIONE LIVELLO: MT KAVE",
    "SELEZIONE LIVELLO: BLAKWOODS",
    "SELEZIONE LIVELLO: RIVER",
    "SELEZIONE LIVELLO: BINGOO",
    "SELEZIONE LIVELLO: RADAXIAN 1",
    "SELEZIONE LIVELLO: RADAXIAN 2",
    "SELEZIONE LIVELLO: SWAMP",
    "SELEZIONE LIVELLO: NIBANA 1",
    "SELEZIONE LIVELLO: NIBANA 2",
    "SELEZIONE LIVELLO: JANKEN",
    "SELEZIONE LIVELLO: CRAGG LAKE"
};

/* Deutsch (m437): idem, proposta aprovada em 27/12. */
const char DE_LOJA_BEMVINDO1[] = "Willkommen! Nimm, was du";
const char DE_LOJA_BEMVINDO2[] = "willst.";
const char DE_LOJA_SEM_DINHEIRO1[] = "Du hast wohl nicht genug";
const char DE_LOJA_SEM_DINHEIRO2[] = "Geld.";
const char DE_LOJA_OBRIGADO[] = "Vielen Dank!";
const char DE_LOJA_ESGOTADO[] = "Ausverkauft.";
const char DE_BATALHA_GUIA1[] = "Wähle Stein, Schere oder Papier,";
const char DE_BATALHA_GUIA2[] = "bevor die Musik aufhört.";
const char DE_RODADA_EMPATE[] = "Unentschieden.";
const char DE_RODADA_SORTE[] = "Du verdammter Glückspilz!";
const char DE_RODADA_CHEFE_PERDE1[] = "Scheiße! Ich, der Größte,";
const char DE_RODADA_CHEFE_PERDE2[] = "habe verloren.";
const char DE_RODADA_CHEFE_GANHA1[] = "Ich, der Größte, habe gewonnen.";
const char DE_RODADA_CHEFE_GANHA2[] = "Hast du deine Lektion gelernt?";
const char DE_BATALHA_PERDIDA1[] = "Mach dich auf das Schlimmste";
const char DE_BATALHA_PERDIDA2[] = "gefasst!";
const char DE_CHEFE_LUTA1[] = "Wenn es so weit gekommen ist,";
const char DE_CHEFE_LUTA2[] = "gibt es keine Wahl. Nimm das!";
const char *DE_NURARI[10] = {
    "Alex, du bist gekommen. Als",
    "Kind wurdest du von den Bösen",
    "entführt. Du bist der Prinz",
    "von Radaxian. Die Hauptstadt",
    "wird gerade vom Großen König",
    "Janken verwüstet. Rette uns",
    "schnell aus dieser Krise.",
    "Nimm das mit dir.",
    "",
    ""
};
const char *DE_ANCIAO[10] = {
    "Oh, Alex, Prinz von Radaxian!",
    "Gut, dass es dir gut geht. Ich",
    "habe gehört, dass dein älterer",
    "Bruder im Schloss von Radaxian",
    "gefangen ist. Nur du kannst",
    "ihn retten.",
    "",
    "",
    "",
    ""
};
const char *DE_EGLE[10] = {
    "Danke, Alex. Der Mondlichtstein,",
    "Nibana, befindet sich im",
    "Königreich Nibana. Geh schnell,",
    "bevor die böse Hand des Großen",
    "Königs Janken bis dorthin",
    "reicht. Der königliche Brief",
    "ist in diesem Schloss, also",
    "nimm ihn mit dir. Und rette",
    "alle.",
    ""
};
const char *DE_REI[10] = {
    "Oh, Alex, vergib mir. Der",
    "Mondlichtstein, Nibana, wurde",
    "gestohlen. Die Krone befindet",
    "sich im Deep-See. Nimm diesen",
    "Stein mit dir.",
    "",
    "",
    "",
    "",
    ""
};
const char *DE_REI_SEM_CARTA[10] = {
    "Ich habe nichts mit dir zu",
    "besprechen. Geh weg.",
    "",
    "",
    "",
    "",
    "",
    "",
    "",
    ""
};
const char *DE_LORA[4] = {
    "Danke, Alex. Mutter geht es",
    "auch gut. Bitte rette mit der",
    "Kraft der Krone das Volk von",
    "Radaxian."
};
const char *DE_PAPURIN[5] = {
    "Ich bin Papurin, der erste",
    "Handlanger des Großen Königs.",
    "Wenn du mich im Janken",
    "schlägst, Best-of-three,",
    "lasse ich dich durch."
};
const char *DE_CHOKKINNA[5] = {
    "Ich bin Chokkinna, der zweite",
    "Handlanger des Großen Königs.",
    "Wenn du mich im Janken",
    "schlägst, Best-of-three,",
    "lasse ich dich durch."
};
const char *DE_GUUSUKA[5] = {
    "Ich bin Guusuka, der dritte",
    "Handlanger des Großen Königs.",
    "Wenn du mich im Janken",
    "schlägst, Best-of-three,",
    "lasse ich dich durch."
};
const char *DE_JANKEN[5] = {
    "Du hast es bis hierher geschafft.",
    "Aber das ist dein Ende. Spiele",
    "mit mir Janken, Best-of-three;",
    "wenn du verlierst, verwandle",
    "ich dich in Stein."
};
const char *DE_FINAL[] = {
    "Dank Alex' Taten wurde der",
    "Große König Janken besiegt",
    "und der Frieden kehrte nach",
    "Radaxian zurück.",
    "Die Krönungszeremonie verlief",
    "ohne Probleme, und Egle wurde",
    "König von Radaxian.",
    "Die in Stein verwandelten",
    "Menschen kehrten durch die",
    "Kraft der Krone in ihre",
    "ursprüngliche Gestalt zurück.",
    "Alex freute sich sehr, dass",
    "seine Blockbrecher-Faust",
    "allen nützlich gewesen war.",
    "Aber wurden die Bösen damit",
    "wirklich vernichtet?",
    "Alex konnte nicht anders, als",
    "unruhig zu sein, weil er",
    "nicht wusste, wo sein Vater",
    "König Thunder war."
};
const char *DE_STAGE[17] = {
    "LEVELAUSWAHL: ETERNAL 1",
    "LEVELAUSWAHL: ETERNAL 2",
    "LEVELAUSWAHL: FATHOM 1",
    "LEVELAUSWAHL: NAMUI 1",
    "LEVELAUSWAHL: FATHOM 2",
    "LEVELAUSWAHL: NAMUI 2",
    "LEVELAUSWAHL: MT KAVE",
    "LEVELAUSWAHL: BLAKWOODS",
    "LEVELAUSWAHL: RIVER",
    "LEVELAUSWAHL: BINGOO",
    "LEVELAUSWAHL: RADAXIAN 1",
    "LEVELAUSWAHL: RADAXIAN 2",
    "LEVELAUSWAHL: SWAMP",
    "LEVELAUSWAHL: NIBANA 1",
    "LEVELAUSWAHL: NIBANA 2",
    "LEVELAUSWAHL: JANKEN",
    "LEVELAUSWAHL: CRAGG LAKE"
};
