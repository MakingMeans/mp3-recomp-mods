// Contadores nuevos para las estrellas que el juego no cuenta.
//
// - Dados (Running y Slow): el juego guarda la tirada en mbWalkNum y justo después llama una vez a
//   MBMasuEventCall(casilla, 9) (MBMain, 10C230.c). El total vive aquí y, dividido entre 2, en duelNo
//   (GW_PLAYER+0x35): el modo fiesta no usa ese byte y la partida guardada sí lo conserva.
// - Objetos usados (Item): MBItemSel pone el bit 0 de GwSystem.cur_player_used_item cuando un objeto se usa de
//   verdad (si el jugador cancela, lo vuelve a quitar). Se compara antes y después de MBItemSelExec.
// - Compras (Shopping): cada tablero tiene su función de tienda (encontradas en la ROM porque leen la tabla de
//   precios D_80100F94) y cobra con MBCoinTakeCreate(jugador, -precio), que llama a MBCoinTakeCreateSound.
//   Mientras corre la tienda, el primer cobro negativo cuenta como compra.
// - Monedas ganadas (Rich): toda ganancia en el tablero pasa por MBPlayerCoinAdd (la animación suma de una en una).
//   Las de minijuegos las suma el juego directamente, así que se cuentan en la pantalla de resultados.
// - Minijuegos ganados (Champion): en la pantalla de resultados de cada minijuego gana quien más monedas sacó en él
//   (gameCoin), si sacó alguna.
//
// Los cuatro últimos solo viven en memoria: al retomar una partida guardada empiezan de cero.

#include "modding.h"
#include "game.h"
#include "bonus.h"

RECOMP_IMPORT("*", u32 recomp_get_config_u32(const char *key));

static s32 diceTotal[PLAYERS];
static s32 itemsUsed[PLAYERS];
static s32 shopSpent[PLAYERS];
static s32 coinsGained[PLAYERS];
static s32 mgWins[PLAYERS];
static s32 inShop;

static s32 cur_player(void) {
    return (s8)GwSystem[SYS_CUR_PLAYER];
}

static s32 valid(s32 p) {
    return p >= 0 && p < PLAYERS;
}

static u8 stored(s32 total) {
    s32 half = total / 2;
    return (u8)(half > 255 ? 255 : half);
}

static void clear_memory_counters(void) {
    s32 i;
    for (i = 0; i < PLAYERS; i++) {
        itemsUsed[i] = shopSpent[i] = coinsGained[i] = mgWins[i] = 0;
    }
}

s32 bonus_dice_total(s32 player) {
    // Si duelNo no coincide con lo que escribimos, es otra partida (retomada): se reconstruye desde duelNo.
    if (PLAYER(player)[PL_DUEL_NO] != stored(diceTotal[player])) {
        diceTotal[player] = PLAYER(player)[PL_DUEL_NO] * 2;
    }
    return diceTotal[player];
}

s32 bonus_items_used(s32 player) { return itemsUsed[player]; }
s32 bonus_shop_spent(s32 player) { return shopSpent[player]; }
s32 bonus_coins_gained(s32 player) { return coinsGained[player]; }
s32 bonus_minigame_wins(s32 player) { return mgWins[player]; }

// MBSaveInit corre una vez al abrir la partida (MBOvlCallInit en boardcall), no después de cada minijuego.
// Partida nueva (flag de tablero 1 apagado): se ponen a cero todos los contadores del mod, igual que el juego pone a
// cero los suyos. Partida retomada: los contadores de memoria empiezan de cero (no se guardan) y el total de dados se
// reconstruye desde duelNo la primera vez que se lee.
RECOMP_HOOK("MBSaveInit_0010C9A4") void bonus_on_board_init(void) {
    s32 i;
    if (GWBoardFlagCheck(1) == 0) {
        for (i = 0; i < PLAYERS; i++) {
            diceTotal[i] = 0;
            PLAYER(i)[PL_DUEL_NO] = 0;
        }
    }
    clear_memory_counters();
    inShop = 0;
}

// Opción "Forzar BONUS": MBSaveInit copia el flag de tablero 0xF de la opción BONUS de las reglas (flag global 0x1B)
// en una partida nueva; al volver de MBSaveInit (al abrir una partida, nueva o retomada) se enciende si la opción
// del mod lo pide. El mismo flag activa los bloques ocultos de monedas, igual que cuando BONUS está activo en las
// reglas.
RECOMP_HOOK_RETURN("MBSaveInit_0010C9A4") void bonus_after_board_init(void) {
    if (recomp_get_config_u32("force_bonus") == 1) {
        GWBoardFlagSet(0xF);
    }
}

RECOMP_HOOK("MBMasuEventCall") void bonus_on_space_event(s16 space, s16 type) {
    s32 p;
    if (type != 9) {
        return;
    }
    inShop = 0;
    p = cur_player();
    if (!valid(p) || mbWalkNum <= 0) {
        return;
    }
    diceTotal[p] = bonus_dice_total(p) + mbWalkNum;
    PLAYER(p)[PL_DUEL_NO] = stored(diceTotal[p]);
}

// ---- Objetos usados ----
static s32 usedBefore;

RECOMP_HOOK("MBItemSelExec") void bonus_item_sel_enter(s32 playerNo, s32 arg1) {
    usedBefore = *(u16 *)(GwSystem + SYS_USED_ITEM) & 1;
}

RECOMP_HOOK_RETURN("MBItemSelExec") void bonus_item_sel_exit(void) {
    s32 p = cur_player();
    if (valid(p) && !usedBefore && (*(u16 *)(GwSystem + SYS_USED_ITEM) & 1)) {
        itemsUsed[p]++;
    }
}

// ---- Tiendas ----
#define SHOP_HOOKS(func)                                                     \
    RECOMP_HOOK(#func) void bonus_shop_enter_##func(void) { inShop = 1; } \
    RECOMP_HOOK_RETURN(#func) void bonus_shop_exit_##func(void) { inShop = 0; }

SHOP_HOOKS(MB1Ev_ShopMasu)
SHOP_HOOKS(func_8010B1C8_w02)
SHOP_HOOKS(func_8010B734_w03)
SHOP_HOOKS(func_8010B1FC_w04)
SHOP_HOOKS(func_8010AC0C_w05)
SHOP_HOOKS(func_8010C9EC_w06)

// Se engancha MBCoinTakeCreateSound (a la que llama MBCoinTakeCreate) y no MBCoinTakeCreate, porque el mod
// space_coins reemplaza MBCoinTakeCreate.
RECOMP_HOOK("MBCoinTakeCreateSound") void bonus_on_coin_take(s32 playerNo, s32 amount, s32 arg2) {
    if (inShop && amount < 0 && valid(playerNo)) {
        shopSpent[playerNo] += -amount;
        inShop = 0;  // una compra por visita
    }
}

// ---- Monedas ganadas ----
RECOMP_HOOK("MBPlayerCoinAdd") void bonus_on_coin_add(s32 playerNo, s32 amount) {
    s32 p = playerNo < 0 ? cur_player() : playerNo;
    if (amount > 0 && valid(p)) {
        coinsGained[p] += amount;
    }
}

// ---- Minijuegos: monedas ganadas (Rich) y victorias (Champion) ----
// Se cuentan al salir de func_801059A0_mgresultboard: ahí GwPlayer.gameCoin y bonusCoin ya tienen lo ganado en el
// minijuego (también si otro mod, como minigame_coins, lo multiplicó al entrar) y el juego aún no lo sumó a las
// monedas. Los minijuegos de objeto no cuentan: en ellos bonusCoin guarda el objeto ganado.
#define MG_TABLE_STRIDE 0x14  // MinigameTable: el tipo está en el byte 0
#define MINIGAME_ITEM 3
extern u8 D_800A6D44_main[];

RECOMP_HOOK_RETURN("func_801059A0_mgresultboard") void bonus_on_minigame_results(void) {
    s32 i;
    s32 best = 0;
    s32 index = (s8)GwSystem[SYS_MINIGAME_INDEX];

    if (index <= 0 || D_800A6D44_main[(index - 1) * MG_TABLE_STRIDE] == MINIGAME_ITEM) {
        return;
    }
    for (i = 0; i < PLAYERS; i++) {
        s32 won = *(s16 *)(PLAYER(i) + PL_GAME_COIN) + *(s16 *)(PLAYER(i) + PL_BONUS_COIN);
        if (won > 0) {
            coinsGained[i] += won;
        }
        if (*(s16 *)(PLAYER(i) + PL_GAME_COIN) > best) {
            best = *(s16 *)(PLAYER(i) + PL_GAME_COIN);
        }
    }
    if (best <= 0) {
        return;
    }
    for (i = 0; i < PLAYERS; i++) {
        if (*(s16 *)(PLAYER(i) + PL_GAME_COIN) == best) {
            mgWins[i]++;
        }
    }
}
