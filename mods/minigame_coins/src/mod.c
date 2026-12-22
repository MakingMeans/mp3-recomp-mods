// Monedas de los minijuegos: premio por puesto (places.c) y multiplicador.
//
// Los minijuegos de 4 jugadores, 1 contra 3 y 2 contra 2 terminan en la pantalla de resultados del overlay
// mgresultboard (decompilado; los de batalla, duelo, objeto y Game Guy tienen otra pantalla o ninguna). Esa pantalla
// paga a cada jugador gameCoin + bonusCoin: en gameCoin están las monedas recogidas durante el minijuego y en
// bonusCoin el premio por ganar (10). Al abrirse (func_801059A0_mgresultboard) suma ese total a la Minigame Star;
// después lo muestra y lo suma a las monedas, con tope de 999. Marca como ganadores a los que tienen bonusCoin >= 10.
//
// Justo al abrirse esa pantalla, antes de que el juego use nada:
// 1. En los de 4 jugadores, si la opción está puesta, se suma a bonusCoin el premio de cada puesto (places.c).
// 2. Se multiplica el total. bonusCoin no se toca (la marca de ganador queda igual) y la diferencia se suma a
//    gameCoin. Un total de 0 o negativo no cambia.

#include "places.h"

// Opción "multiplier": índice -> multiplicador en décimos.
static const s32 kTenths[] = { 10, 15, 20, 30, 50 };

RECOMP_HOOK("func_801059A0_mgresultboard") void minigame_coins_on_results(void) {
    u32 option = recomp_get_config_u32("multiplier");
    s32 tenths = option < sizeof(kTenths) / sizeof(kTenths[0]) ? kTenths[option] : 10;
    s32 i;
    s32 index = GwSystem[SYS_MINIGAME_INDEX];

    if (index <= 0 || MG_TYPE(index) > MG_TYPE_2V2) {
        return;
    }
    if (recomp_get_config_u32("places") == 1) {
        places_apply();
    }
    if (tenths == 10) {
        return;
    }
    for (i = 0; i < PLAYERS; i++) {
        s16 *game = &GAME_COIN(i);
        s16 *bonus = &BONUS_COIN(i);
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
