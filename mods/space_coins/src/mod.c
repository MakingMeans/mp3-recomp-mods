// Monedas de las casillas azul y roja configurables.
//
// Al caer en una casilla azul o roja, MBMain (10C230.c de la decompilación) calcula 3 monedas (6 en los últimos 5
// turnos), positivo en azul y negativo en roja, y llama a MBCoinChangeCreate (el número que aparece sobre el jugador)
// y después a MBCoinTakeCreate (el cobro o pago, con su animación). El mod sabe en qué casilla cayó el jugador por el
// evento de llegada (MBMasuEventCall con tipo 3) y reemplaza esas dos funciones por copias exactas que, solo en esa
// llamada, cambian la cantidad por la del menú Mods (el doble en los últimos 5 turnos, salvo que se desactive).

#include "mp3.h"

u8 *MBMasuGet(s16 id);
extern u8 D_80102C48_shared_board;
void func_800E1934_shared_board_000F5554(s32 player, s32 coins);  // muestra el número sobre el jugador
void MBCoinTakeCreateSound(s32 player, s32 coins, s32 arg2);
extern s8 GwSystem[];
#define SYS_CUR_PLAYER 0x0F

static s32 pendingType;  // SPACE_BLUE o SPACE_RED mientras se espera el cobro de esa casilla, si no 0

RECOMP_HOOK("MBMasuEventCall") void space_coins_on_event(s16 space, s16 type) {
    if (type == 9) {
        pendingType = 0;  // nueva tirada de dado
    } else if (type == 3 && space >= 0) {
        u8 t = SPACE_TYPE(MBMasuGet(space));
        pendingType = (t == SPACE_BLUE || t == SPACE_RED) ? t : 0;
    }
}

// Devuelve la cantidad a usar; la del juego si no es el cobro de la casilla.
static s32 adjust(s32 player, s32 coins, s32 *isSpace) {
    s32 double_it, amount;
    *isSpace = 0;
    if (player != GwSystem[SYS_CUR_PLAYER]) {
        return coins;
    }
    if (pendingType == SPACE_BLUE && (coins == 3 || coins == 6)) {
        amount = (s32)recomp_get_config_u32("blue");
    } else if (pendingType == SPACE_RED && (coins == -3 || coins == -6)) {
        amount = -(s32)recomp_get_config_u32("red");
    } else {
        return coins;
    }
    *isSpace = 1;
    double_it = recomp_get_config_u32("double_last5") == 0;  // 0 "Sí" (como el juego), 1 "No"
    return (coins == 6 || coins == -6) && double_it ? amount * 2 : amount;
}

// Copia de MBCoinChangeCreate (F5070.c). Con 0 monedas no enseña nada: el juego pondría "-0".
RECOMP_PATCH void MBCoinChangeCreate(s32 player, s32 coins) {
    s32 isSpace;
    s32 c = adjust(player, coins, &isSpace);
    if (isSpace && c == 0) {
        return;
    }
    D_80102C48_shared_board = 1;
    func_800E1934_shared_board_000F5554(player, c);
}

// Copia de MBCoinTakeCreate (106A50.c). El cobro de la casilla es lo último que se ajusta.
RECOMP_PATCH void MBCoinTakeCreate(s32 player, s32 coins) {
    s32 isSpace;
    s32 c = adjust(player, coins, &isSpace);
    if (isSpace) {
        pendingType = 0;
    }
    MBCoinTakeCreateSound(player, c, 1);
}
