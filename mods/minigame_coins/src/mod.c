// Multiplicador de las monedas ganadas en minijuegos.
//
// Al terminar un minijuego, cada jugador tiene en GwPlayer.gameCoin las monedas que ganó (o perdió, en los de
// batalla). La pantalla de resultados (overlay mgresultboard, decompilado) las suma a la Minigame Star al abrirse
// (func_801059A0_mgresultboard) y después a las monedas del jugador, con tope de 999. El mod multiplica las ganancias
// (solo los valores positivos) justo al abrirse esa pantalla, antes de que el juego las use. Las pérdidas no cambian
// y los minijuegos de objeto se dejan igual.

#include "mp3.h"

#define PLAYERS 4
#define PLAYER_SIZE 0x38
#define PL_GAME_COIN 0x06  // s16

extern u8 GwPlayer[];
extern s8 GwSystem[];
extern u8 D_800A6D44_main[];  // MinigameTable[], 0x14 bytes por minijuego; el tipo está en el byte 0
#define SYS_MINIGAME_INDEX 0x10
#define MG_TABLE_STRIDE 0x14
#define MINIGAME_ITEM 3

// Opción "multiplier": índice -> multiplicador en décimos.
static const s32 kTenths[] = { 10, 15, 20, 30, 50 };

RECOMP_HOOK("func_801059A0_mgresultboard") void minigame_coins_on_results(void) {
    u32 option = recomp_get_config_u32("multiplier");
    s32 tenths = option < sizeof(kTenths) / sizeof(kTenths[0]) ? kTenths[option] : 10;
    s32 i;
    s32 index = GwSystem[SYS_MINIGAME_INDEX];

    // Los minijuegos de objeto no dan monedas (en ellos bonusCoin guarda el objeto ganado).
    if (tenths == 10 || index <= 0 || D_800A6D44_main[(index - 1) * MG_TABLE_STRIDE] == MINIGAME_ITEM) {
        return;
    }
    for (i = 0; i < PLAYERS; i++) {
        s16 *coins = (s16 *)(GwPlayer + i * PLAYER_SIZE + PL_GAME_COIN);
        if (*coins > 0) {
            s32 v = (*coins * tenths + 5) / 10;
            *coins = (s16)(v > 999 ? 999 : v);
        }
    }
}
