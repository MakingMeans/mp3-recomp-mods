// Objetos raros más probables (Mario Party 3: Recompiled).
//
// En la casilla de objeto, Toad ofrece cajas. El juego elige uno de 6 premios con MBRand(10) y llama a la función
// de la tabla D_80101AE0_shared_board (10AD50.c en la decompilación). El premio 3 (func_800F7D98) da un objeto raro
// de D_80101A40_shared_board: Koopa Kard, Barter Box, Lucky Charm o Wacky Watch.
//
// Cada vez que Toad va a repartir (func_800F7FE8_shared_board), el mod tira un número con el RNG del juego. Con la
// probabilidad elegida en el menú Mods, apunta las 6 entradas de la tabla al premio raro; si no, deja la tabla como
// el juego la cargó. Baby Bowser y el minijuego de objeto no cambian.

#include "modding.h"

typedef unsigned char u8;
typedef int s32;
typedef unsigned int u32;

#define PRIZE_COUNT 6
#define PRIZE_RARE 3

RECOMP_IMPORT("*", u32 recomp_get_config_u32(const char *key));

extern u32 D_80101AE0_shared_board[PRIZE_COUNT];  // punteros a las funciones de premio de Toad
u8 rand8(void);

static u32 gameTable[PRIZE_COUNT];  // la tabla como la cargó el juego
static u32 lastWritten[PRIZE_COUNT];
static s32 haveTable;

// Opción "rare_chance" del mod.toml: índice de la lista -> probabilidad sobre 256.
static u32 chance_256(void) {
    switch (recomp_get_config_u32("rare_chance")) {
        case 0: return 0;    // Original
        case 1: return 64;   // 25 %
        case 2: return 128;  // 50 %
        case 3: return 192;  // 75 %
        default: return 256; // Siempre
    }
}

RECOMP_HOOK("func_800F7FE8_shared_board_0010BC08") void rare_items_on_toad(void) {
    s32 i;
    u32 chance;
    s32 rare;

    // El overlay del tablero se recarga en cada partida y trae la tabla original: si la tabla no es la que escribimos
    // la última vez, es una tabla recién cargada y se guarda como la del juego.
    for (i = 0; i < PRIZE_COUNT; i++) {
        if (!haveTable || D_80101AE0_shared_board[i] != lastWritten[i]) {
            break;
        }
    }
    if (i < PRIZE_COUNT) {
        for (i = 0; i < PRIZE_COUNT; i++) {
            gameTable[i] = D_80101AE0_shared_board[i];
        }
        haveTable = 1;
    }

    chance = chance_256();
    rare = chance >= 256 || (chance > 0 && (u32)rand8() < chance);

    for (i = 0; i < PRIZE_COUNT; i++) {
        D_80101AE0_shared_board[i] = rare ? gameTable[PRIZE_RARE] : gameTable[i];
        lastWritten[i] = D_80101AE0_shared_board[i];
    }
}
