#include <genesis.h>
#include "level.h"
#include "demo1_data.h"
#include "screens.h"

extern const u8 musica_titulo[];
extern const u8 musica_fase1[];
extern const u8 musica_agua[];
extern const u8 musica_moto[];
extern const u8 musica_inicio[];
extern const u8 musica_gameover[];
extern const u8 musica_janken[];

const u16 pal_text[16] = {
    0x0000, 0x0EEE, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
    0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0EEE,
};

EstadoJogo estado = ESTADO_TITULO;
Jogador jog;
Sprite *sprAlex = NULL;
Sprite *sprAlexSoco = NULL;
pos_t camX_fp = 0, camY_fp = 0;
s16 camX = 0, camY = 0;
u16 botoesAtual = 0;
u8 musicaAtual = 0;
u16 score = 0;
u8 goalVisible = 1;
u16 hudScore = 0xFFFF;
u8 hudLives = 0xFF;
u32 hudDinheiro = 0xFFFFFFFF;
u8 lojaVendidos = 0;
u16 timer_fim = 0;

void tocarMusica(u8 m)
{
    if (m == musicaAtual) return;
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
    XGM2_setPSGVolume(75);
    XGM2_setFMVolume(100);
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

    VDP_setScreenWidth320();
    VDP_setScreenHeight224();
    SPR_init();
    VDP_setTextPalette(PAL3);
    showTitle();

    while (TRUE)
    {
        botoes = JOY_readJoypad(JOY_1);
        botoes_novos = botoes & (u16)~botoes_ant;
        botoes_ant = botoes;
        botoesAtual = botoes;

        if (demoAtiva)
        {
            if (botoes_novos & (BUTTON_A | BUTTON_B | BUTTON_START)) showTitle();
            else
            {
                u16 ant = demoBotoes;
                if (demoDuracao > 0) demoDuracao--;
                if (demoDuracao == 0)
                {
                    if (demo1Input[demoIdx] == 0) showTitle();
                    else
                    {
                        u8 sms = demo1Input[demoIdx + 1];
                        demoDuracao = demo1Input[demoIdx]; demoIdx += 2; demoBotoes = 0;
                        if (sms & 0x01) demoBotoes |= BUTTON_UP;
                        if (sms & 0x02) demoBotoes |= BUTTON_DOWN;
                        if (sms & 0x04) demoBotoes |= BUTTON_LEFT;
                        if (sms & 0x08) demoBotoes |= BUTTON_RIGHT;
                        if (sms & 0x10) demoBotoes |= BUTTON_C;
                        if (sms & 0x20) demoBotoes |= BUTTON_B;
                    }
                }
                if (demoAtiva) { botoes = demoBotoes; botoes_novos = botoes & (u16)~ant; botoesAtual = botoes; }
            }
        }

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
                else if (lvl_atual == 1) showTransicao(2, 0);
                else showTitle();
                break;
        }

        SPR_update();
        SYS_doVBlankProcess();
    }
    return 0;
}
