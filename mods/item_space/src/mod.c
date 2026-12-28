// Casilla de objeto configurable: cuánto sale Toad, Baby Bowser o el minijuego de objeto.
//
// Al caer en una casilla de objeto, MBMain (10C230.c de la decompilación) mira si el jugador tiene un hueco libre
// (MBItemFindEmpty) y, si lo tiene, tira MBRand(5.0f): 0 es Toad, 1 es Baby Bowser y 2-4 el minijuego (20 %, 20 %,
// 60 %). Si no tiene hueco, no tira.
//
// El mod:
// 1. Ve la llegada a una casilla de objeto con el evento de llegada (MBMasuEventCall con tipo 3). Los demás eventos
//    (fin de turno, dado, paso por otra casilla) la olvidan: en el último turno el juego no mira el inventario, y la
//    llegada quedaría pendiente para el jugador siguiente.
// 2. En la siguiente llamada a MBItemFindEmpty comprueba él mismo si hay hueco; solo entonces se prepara.
// 3. En la siguiente llamada a MBRand, si es MBRand(5.0f), reparte el resultado según los pesos del menú Mods.
// Cualquier otra llamada a MBRand cancela la preparación.
// MBRand se reemplaza por una copia exacta de la del juego que solo cambia esa tirada; usa los mismos dos números
// aleatorios, así que no consume más.

#include "mp3.h"

#define PLAYER_SIZE 0x38
#define PL_ITEMS 0x18  // s8 itemNo[3], -1 = vacío
#define ITEM_SLOTS 3

extern s8 GwPlayer[];
extern s8 GwSystem[];
#define SYS_CUR_PLAYER 0x0F

u8 rand8(void);
u8 *MBMasuGet(s16 id);

static s32 landedOnItem;  // cayó en una casilla de objeto y aún no se miró el inventario
static s32 armed;         // la próxima MBRand(5.0f) es la de la casilla

RECOMP_HOOK("MBMasuEventCall") void item_space_on_event(s16 space, s16 type) {
    if (type == 4) {  // segunda parte de la llegada, antes de lo que hace la casilla
        return;
    }
    landedOnItem = type == 3 && space >= 0 && SPACE_TYPE(MBMasuGet(space)) == SPACE_ITEM;
    armed = 0;
}

RECOMP_HOOK("MBItemFindEmpty") void item_space_on_find_empty(s32 player) {
    s32 i;
    if (!landedOnItem) {
        return;
    }
    landedOnItem = 0;
    if (player < 0) {
        player = GwSystem[SYS_CUR_PLAYER];
    }
    if (player < 0 || player >= 4) {
        return;
    }
    for (i = 0; i < ITEM_SLOTS; i++) {
        if (GwPlayer[player * PLAYER_SIZE + PL_ITEMS + i] == -1) {
            armed = 1;  // hay hueco: el juego va a tirar MBRand(5.0f)
            return;
        }
    }
}

// Resultado según los pesos: 0 Toad, 1 Baby Bowser, 2 minijuego; -1 si los tres pesos son 0.
static s32 weighted(u32 r16) {
    u32 toad = recomp_get_config_u32("toad");
    u32 bowser = recomp_get_config_u32("baby_bowser");
    u32 game = recomp_get_config_u32("minigame");
    u32 total = toad + bowser + game;
    u32 pick;
    if (total == 0) {
        return -1;
    }
    pick = (r16 * total) >> 16;
    if (pick < toad) {
        return 0;
    }
    if (pick < toad + bowser) {
        return 1;
    }
    return 2;
}

// Copia de MBRand (101840.c): dos bytes aleatorios forman un número de 16 bits que se escala a [0, arg0).
RECOMP_PATCH s32 MBRand(f32 arg0) {
    u8 randomByte1 = rand8();
    u8 randomByte2 = rand8();
    s32 shiftedByte1 = randomByte1 << 8;
    s32 scaledRandom = ((randomByte2 | shiftedByte1) / 65536.0f) * arg0;
    s32 wasArmed = armed;

    armed = 0;
    if (wasArmed && arg0 == 5.0f) {
        s32 w = weighted((u32)(randomByte2 | shiftedByte1));
        if (w >= 0) {
            return w;
        }
    }
    return scaledRandom;
}
