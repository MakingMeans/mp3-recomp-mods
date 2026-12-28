#ifndef BONUS_STARS_BONUS_H
#define BONUS_STARS_BONUS_H

#include "game.h"

// Orden igual al de las opciones "star1".."star3" del mod.toml.
enum {
    STAR_MINIGAME,
    STAR_COIN,
    STAR_HAPPENING,
    STAR_BOWSER,
    STAR_RED,
    STAR_RUNNING,
    STAR_SLOW,
    STAR_ITEM,
    STAR_SHOPPING,
    STAR_RICH,
    STAR_CHAMPION,
    STAR_LUCKY,
    STAR_COUNT
};

// Contadores del mod (counters.c)
s32 bonus_dice_total(s32 player);   // se guarda con la partida (duelNo)
s32 bonus_items_used(s32 player);   // desde aquí, solo viven en memoria:
s32 bonus_shop_spent(s32 player);   // si se guarda y se retoma la partida, empiezan de cero
s32 bonus_coins_gained(s32 player); // todas las monedas conseguidas (tablero, minijuegos y batallas)
s32 bonus_minigame_wins(s32 player);

#endif
