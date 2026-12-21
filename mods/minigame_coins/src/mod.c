// Multiplicador de las monedas ganadas en minijuegos.
//
// Los minijuegos de 4 jugadores, 1 contra 3 y 2 contra 2 terminan en la pantalla de resultados del overlay
// mgresultboard (decompilado; los de batalla, duelo, objeto y Game Guy tienen otra pantalla o ninguna). Esa pantalla
// paga a cada jugador gameCoin + bonusCoin: en gameCoin están las monedas recogidas durante el minijuego y en
// bonusCoin el premio por ganar (10). Al abrirse (func_801059A0_mgresultboard) suma ese total a la Minigame Star;
// después lo muestra y lo suma a las monedas, con tope de 999. Marca como ganadores a los que tienen bonusCoin >= 10.
//
// El mod multiplica el total justo al abrirse esa pantalla, antes de que el juego lo use. bonusCoin no se toca (la
// marca de ganador queda igual) y la diferencia se suma a gameCoin. Un total de 0 o negativo no cambia.

#include "mp3.h"

#define PLAYERS 4
#define PLAYER_SIZE 0x38
#define PL_GAME_COIN 0x06   // s16
#define PL_BONUS_COIN 0x08  // s16

extern u8 GwPlayer[];
extern s8 GwSystem[];
extern u8 D_800A6D44_main[];  // MinigameTable[], 0x14 bytes por minijuego; el tipo está en el byte 0
#define SYS_MINIGAME_INDEX 0x10
#define MG_TABLE_STRIDE 0x14
#define MG_TYPE_2V2 2  // tipos en la ROM: 0 4P, 1 1vs3, 2 2vs2, 3 batalla, 4 duelo, 5 objeto, 6 Game Guy

// Opción "multiplier": índice -> multiplicador en décimos.
static const s32 kTenths[] = { 10, 15, 20, 30, 50 };

RECOMP_HOOK("func_801059A0_mgresultboard") void minigame_coins_on_results(void) {
    u32 option = recomp_get_config_u32("multiplier");
    s32 tenths = option < sizeof(kTenths) / sizeof(kTenths[0]) ? kTenths[option] : 10;
    s32 i;
    s32 index = GwSystem[SYS_MINIGAME_INDEX];

    if (tenths == 10 || index <= 0 || D_800A6D44_main[(index - 1) * MG_TABLE_STRIDE] > MG_TYPE_2V2) {
        return;
    }
    for (i = 0; i < PLAYERS; i++) {
        s16 *game = (s16 *)(GwPlayer + i * PLAYER_SIZE + PL_GAME_COIN);
        s16 *bonus = (s16 *)(GwPlayer + i * PLAYER_SIZE + PL_BONUS_COIN);
        s32 total = *game + *bonus;
        if (total > 0) {
            s32 v = (total * tenths + 5) / 10;
            if (v > 999) {
                v = 999;
            }
            *game = (s16)(v - *bonus);
        }
    }
}
