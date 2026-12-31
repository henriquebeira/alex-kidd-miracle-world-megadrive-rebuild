#include <genesis.h>
#include "level.h"
#include "screens.h"
#include "jp_text.h"

extern void MEM_init(void); /* SGDK interno: heap limpo no soft reset (m372) */
extern const u8 musica_titulo[];
extern const u8 musica_fase1[];
extern const u8 musica_agua[];
extern const u8 musica_moto[];
extern const u8 musica_inicio[];
extern const u8 musica_gameover[];
extern const u8 musica_janken[];
extern const u8 musica_peticopter[];
extern const u8 musica_castelo[];
extern const u8 musica_final[];
extern const u8 sfx_texto[];

const u16 pal_text[16] = {
    0x0000, 0x0EEE, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
    0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0EEE,
};

EstadoJogo estado = ESTADO_TITULO;
Jogador jog;
Sprite *sprAlex = NULL;
Sprite *sprAlexSoco = NULL;
Sprite *sprPeti = NULL;
Sprite *sprBarreira = NULL;
Sprite *sprGoal = NULL;
pos_t camX_fp = 0, camY_fp = 0;
s16 camX = 0, camY = 0;
u16 botoesAtual = 0;
u8 musicaAtual = 0;
u16 score = 0;
u8 goalVisible = 1;
u8 bonusIlha = 0;
u8 secretaAtiva = 0;
u8 craggEtapa = 0;
u16 hudScore = 0xFFFF;
u8 hudLives = 0xFF;
u32 hudDinheiro = 0xFFFFFFFF;
u8 lojaVendidos = 0;
u8 lojaVendidos6 = 0; /* mascara da loja da fase 6 (Namui 2) */
u8 lojaVendidos8 = 0; /* mascara da loja da fase 8 (Blakwoods) */
u8 lojaVendidos10 = 0; /* mascara da loja da fase 10 (Bingoo) */
u8 lojaVendidos12 = 0; /* mascara da loja da fase 12 (City of Radactian) */
u8 lojaVendidos15 = 0; /* mascara da loja da fase 15 (Nibana 2) */
u16 timer_fim = 0;

static void sistemaLimparTudo(void)
{
    u16 i;

    SYS_disableInts();
    DMA_clearQueue();
    MEM_init();
    /* MEM_init reinicia o heap: sem reinicializar o DMA, a fila
     * e o buffer antigos (alocados no boot) apontavam p/ dentro
     * do heap novo e o DMA enfileirado escrevia por cima do
     * pool de sprites -- lista corrompida e "Unmapped read from
     * B60000" em SPR_defragVRAM no resultado do janken apos
     * reset (Henrique, 23/12, debugger 28830). Igual ao
     * internal_reset do SGDK: anular e DMA_init no heap novo. */
    dmaQueues = NULL;
    dmaDataBuffer = NULL;
    DMA_init();
    DMA_setMaxTransferSizeToDefault();

    XGM2_stop();
    Z80_loadDriver(Z80_DRIVER_XGM2, TRUE);
    YM2612_reset();
    PSG_reset();

    VDP_setEnable(FALSE);

    for (i = 0; i < 64; i++)
        PAL_setColor(i, 0x0000);

    DMA_doVRamFill(0, 0xFFFF, 0, 1);
    VDP_waitDMACompletion();

    VDP_setScreenWidth320();
    VDP_setScreenHeight224();
    VDP_setPlaneSize(64, 32, TRUE);
    VDP_setHorizontalScroll(BG_A, 0);
    VDP_setVerticalScroll(BG_A, 0);
    VDP_setHorizontalScroll(BG_B, 0);
    VDP_setVerticalScroll(BG_B, 0);
    VDP_clearPlane(BG_A, TRUE);
    VDP_clearPlane(BG_B, TRUE);

    /* Recarrega a fonte padrão do SGDK apagada pela limpeza da VRAM */
    VDP_loadFont(&font_default, DMA);
    PAL_setPalette(PAL3, pal_text, DMA);
    VDP_setTextPalette(PAL3);

    SPR_end();
    SPR_init();
    sprAlex = NULL;
    sprAlexSoco = NULL;
    sprPeti = NULL;
    sprBarreira = NULL;
    sprGoal = NULL;

    musicaAtual = 0;
    score = 0;
    goalVisible = 1;
    hudScore = 0xFFFF;
    hudLives = 0xFF;
    hudDinheiro = 0xFFFFFFFF;
    lojaVendidos = 0;
    lojaVendidos6 = 0;
    lojaVendidos8 = 0;
    lojaVendidos10 = 0;
    lojaVendidos12 = 0;
    lojaVendidos15 = 0;
    timer_fim = 0;
    camX_fp = 0;
    camY_fp = 0;
    camX = 0;
    camY = 0;
    botoesAtual = 0;
    estado = ESTADO_TITULO;

    VDP_setEnable(TRUE);

    SYS_enableInts();
}

void tocarMusica(u8 m)
{
    /* janken (7) toca uma vez e acaba: sem repetir, as rodadas
     * seguintes ficavam sem a musiquinha da escolha */
    if (m == musicaAtual && m != 7) return;
    musicaAtual = m;
    XGM2_stop();
    VDP_waitVBlank(TRUE);
    if (m == 1) XGM2_play(musica_titulo);
    else if (m == 2) XGM2_play(musica_fase1);
    else if (m == 3) XGM2_play(musica_agua);
    else if (m == 4) XGM2_play(musica_moto);
    else if (m == 5) XGM2_play(musica_inicio);
    else if (m == 6) XGM2_play(musica_gameover);
    else if (m == 7) XGM2_play(musica_janken);
    else if (m == 8) XGM2_play(musica_peticopter);
    else if (m == 9) XGM2_play(musica_castelo); /* SOUND_CASTLE_SONG $84 */
    else if (m == 10) XGM2_play(musica_final); /* SOUND_ENDING_SONG $B0 */
    XGM2_setPSGVolume(75);
    XGM2_setFMVolume(100);
}

/* SOUND_TEXTBOX $94 (m416): no original e um loop de blips
 * enquanto a caixa digita o texto, cortado no fim ($B1). O port
 * mostra o texto de uma vez; o loop toca por ~1 frame por
 * caractere e para sozinho. m425: o timer arredonda p/ multiplo
 * do ciclo da amostra (24 frames), p/ o stopPCM cair na
 * fronteira do loop, onde o fade da amostra ja esta em silencio
 * -- cortar em fase qualquer, em amplitude cheia, dava o
 * estalinho no fim da escrita (relato do Henrique, m424). */
static u16 somTextoTimer = 0;
void somTextoIniciar(u16 caracteres)
{
    /* Sem divisao: o __divsi3 do libgcc usa bsr.l (61FF), invalido
     * no 68000 -- Address Error ao entrar na loja (m426). */
    u16 resto = caracteres + 12;
    somTextoTimer = 0;
    while (resto >= 24) { resto -= 24; somTextoTimer += 24; }
    if (somTextoTimer < 24) somTextoTimer = 24;
    XGM2_playPCMEx(sfx_texto, sizeof(sfx_texto), SOUND_PCM_CH2,
                   0, FALSE, TRUE);
}
void somTextoAtualizar(void)
{
    if (somTextoTimer && --somTextoTimer == 0)
        XGM2_stopPCM(SOUND_PCM_CH2);
}

void num6(u32 v, char *out)
{
    static const u32 pw[6] = {100000, 10000, 1000, 100, 10, 1};
    for (s16 i = 0; i < 6; i++)
    {
        u32 d = 0;
        while (v >= pw[i]) { v -= pw[i]; d++; }
        out[i] = (char)('0' + d);
    }
    out[6] = 0;
}

void numPad(u32 v, u8 width, char *out)
{
    char tmp[8];
    u8 i, started = 0;
    num6(v, tmp);
    for (i = 0; i < width; i++)
    {
        char c = tmp[6 - width + i];
        if (c != '0' || i == width - 1) started = 1;
        out[i] = started ? c : ' ';
    }
    out[width] = 0;
}

int main(void)
{
    u16 botoes = 0, botoes_ant = 0, botoes_novos = 0;

    sistemaLimparTudo();
    showIdiomaSelect();
    showTitle();

    while (TRUE)
    {
        botoes = JOY_readJoypad(JOY_1);
        botoes_novos = botoes & (u16)~botoes_ant;
        botoes_ant = botoes;
        botoesAtual = botoes;

        demoInterceptarControles(&botoes, &botoes_novos, &botoesAtual);

        switch (estado)
        {
            case ESTADO_TITULO:    titleUpdate(botoes_novos); break;
            case ESTADO_JOGANDO:   atualizarJogando(botoes, botoes_novos); break;
            case ESTADO_LOJA:      lojaUpdate(botoes, botoes_novos); break;
            case ESTADO_PORTA:     portaUpdate(); break;
            case ESTADO_BATALHA:   batalhaUpdate(botoes, botoes_novos); break;
            case ESTADO_MAPA:      mapUpdate(botoes, botoes_novos); break;
            case ESTADO_TRANSICAO: transicaoUpdate(); break;
            case ESTADO_FIM_JOGO:  gameOverUpdate(botoes, botoes_novos); break;
            case ESTADO_FIM_FASE:
                if (timer_fim > 0) timer_fim--;
                else if (lvl_atual == 4 && bonusIlha)
                {
                    /* Onigiri do fim da area secreta/bonus: no
                     * original v_level continua Lake Fathom (2)
                     * durante o bonus, entao o level completed
                     * (++v_level) cai na Ilha de St. Nurari (3)
                     * normal, nao na fase seguinte. */
                    bonusIlha = 0;
                    showTransicao(4, 0);
                }
                else showTransicao(lvl_atual + 1, 0);
                break;
        }

        somTextoAtualizar();
        SPR_update();
        /* Scroll no INICIO do VBlank, antes do flush de DMA
         * (m353): o SYS_doVBlankProcess flush DMA primeiro e
         * so depois escreve o scroll enfileirado; com a fila
         * cheia (faixa nova + sprites + tiles animados) o
         * flush estourava o VBlank e o scroll entrava no meio
         * do frame = tearing no jogo todo, mesmo na velocidade
         * do Alex. Escrevendo aqui, o rewrite posterior do
         * SGDK e do mesmo valor (sem efeito visual).
         * FALSE, nao TRUE (m377): forceNext=TRUE esperava o
         * VBlank SEGUINTE quando a logica terminava ja dentro
         * do VBlank -- pulava um frame inteiro nessas voltas e
         * o jogo todo rodava a ~40fps (moto a ~5px/quadro a
         * 30fps contra 8 do Master, videos do Henrique 22/12).
         * Com FALSE, ja no VBlank escreve o scroll na hora e o
         * SYS_doVBlankProcessEx flush DMA no mesmo VBlank. */
        /* Fora do gameplay a logica e leve: com FALSE ela rodava
         * varias vezes no mesmo frame e fotos/piscada do titulo
         * (e timers de loja/batalha/mapa) aceleravam. TRUE trava
         * em 60fps igual ao original; gameplay mantem FALSE (m377).
         * O texto final/THE END/GAME OVER+SCORE (craggEtapa>=5)
         * tambem e logica leve dentro do ESTADO_JOGANDO: sem a
         * trava, rolagem e timers corriam varias vezes por frame
         * (m379, relato do Henrique). Com a trava voltam os tempos
         * combinados: texto ~25% mais lento que o original e
         * GAME OVER+SCORE por 5s. */
        VDP_waitVBlank(estado != ESTADO_JOGANDO || craggEtapa >= 5);
        if (estado == ESTADO_JOGANDO)
        {
            VDP_setHorizontalScroll(BG_A, -camX);
            VDP_setVerticalScroll(BG_A, camY);
            if (lvl_atual == 3)
            {
                VDP_setHorizontalScroll(BG_B, -camX);
                VDP_setVerticalScroll(BG_B, camY - WIN_OFF_Y);
            }
        }
        SYS_doVBlankProcessEx(ON_VBLANK);
    }
    return 0;
}
