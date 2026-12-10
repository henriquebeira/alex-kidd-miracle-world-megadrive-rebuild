/* Jogador — esqueleto. Física a implementar no marco 1 a partir dos
 * valores do original (a confirmar pela auditoria). */
#include "player.h"

void jogadorInit(Jogador *jog)
{
    jog->x = 0;
    jog->y = 0;
    jog->vel_x = 0;
    jog->vel_y = 0;
    jog->estado = ALEX_NORMAL;
    jog->dinheiro = 0;
    jog->tem_moto = 0;
    jog->no_chao = 0;
    jog->na_agua = 0;
    jog->olhando_esquerda = 0;
    jog->timer_invencivel = 0;
}

void jogadorUpdate(Jogador *jog, u16 botoes, u16 botoes_novos)
{
    (void) jog;
    (void) botoes;
    (void) botoes_novos;
    /* TODO marco 1 */
}
