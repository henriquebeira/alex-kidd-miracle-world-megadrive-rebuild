/* AKMW Mega Drive — rebuild do zero.
 * ESQUELETO, NÃO TESTADO: nenhum build deste projeto foi feito ainda
 * (aguardando confirmação do Henrique para processar o conteúdo original).
 * Convenções: posição em 16 bits com 8 bits fracionários (pixels x256),
 * igual ao original SMS. Um dono por paleta (ver README.md).
 */
#include <genesis.h>

typedef enum {
    ESTADO_TITULO,
    ESTADO_JOGANDO,
    ESTADO_SHOP,
    ESTADO_FIM
} EstadoJogo;

static EstadoJogo estado = ESTADO_TITULO;

int main(void)
{
    VDP_setScreenWidth320();
    VDP_setScreenHeight224();
    SPR_init();

    VDP_drawText("ALEX KIDD IN MIRACLE WORLD", 2, 2);
    VDP_drawText("REBUILD - PRE-ALPHA", 2, 4);

    while (TRUE)
    {
        SYS_doVBlankProcess();
        /* TODO marco 1: título -> Parte 1 jogável */
    }

    return 0;
}
