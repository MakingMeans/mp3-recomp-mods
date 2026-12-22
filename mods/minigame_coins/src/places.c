// Premio por puesto en los minijuegos de 4 jugadores: 1.º 10, 2.º 3, 3.º 2 y 4.º 0 monedas.
//
// El juego solo marca a los ganadores (bonusCoin = 10) y no guarda el puesto de los demás. Cada minijuego lleva su
// propia cuenta (puntos, orden de caída, distancia...), que readers.c lee al terminar. Esa cuenta vive en la memoria
// del overlay del minijuego, que se borra antes de la pantalla de resultados (mgresultboard), así que se lee al salir:
// todos los cambios de overlay pasan por omOvlGotoEx (también omOvlCallEx y omOvlReturnEx, objmain.c), y a su
// entrada omovl sigue siendo el minijuego. Al entrar en un minijuego se borra lo apuntado del anterior (y de la
// práctica, que es el mismo overlay).
//
// Reglas del reparto:
// - Los ganadores son los que marcó el juego (bonusCoin >= 10) y quedan 1.º; cobran lo que el juego les dio.
// - Los demás se ordenan por la nota del lector. Los empatados comparten el mejor puesto que ocupan: 1 ganador y 3
//   empatados cobran 10 / 3 / 3 / 3. Si el minijuego no da el orden, todos los que no ganaron empatan.
// - Si nadie ganó (empate arriba o se acaba el tiempo), nadie es 1.º: el mejor de los demás queda 2.º.
// - Parasol Plummet no tiene ganador y paga solo lo recogido: se deja como el original.
// - El premio se suma a bonusCoin (las monedas recogidas en gameCoin no cambian). bonusCoin sigue por debajo de 10,
//   así que la pantalla de resultados y las estrellas de bonus_stars no los cuentan como ganadores.

#include "places.h"

static const s16 kPlacePrize[PLAYERS] = { WIN_PRIZE, 3, 2, 0 };

static s32 gIndex;              // minijuego (GwSystem) de lo apuntado; 0 = nada
static s32 gHaveOrder;          // el lector dio un orden
static s32 gScore[PLAYERS];

static const PlaceGame *find_game(s32 overlay) {
    s32 i;
    for (i = 0; i < kPlaceGameCount; i++) {
        if (kPlaceGames[i].overlay == overlay) {
            return &kPlaceGames[i];
        }
    }
    return 0;
}

// El minijuego elegido ahora, si es de 4 jugadores y su overlay es `overlay`; si no, 0.
static s32 current_4p_index(s32 overlay) {
    s32 index = GwSystem[SYS_MINIGAME_INDEX];
    if (index <= 0 || MG_TYPE(index) != MG_TYPE_4P || MG_OVERLAY(index) != overlay) {
        return 0;
    }
    return index;
}

RECOMP_HOOK("omOvlGotoEx") void minigame_coins_on_overlay_change(s32 next, s16 event, u16 stat) {
    s32 index = current_4p_index(omovl);
    const PlaceGame *game;
    s32 i;

    if (index != 0) {
        // Sale del minijuego: se apunta el orden.
        gIndex = index;
        gHaveOrder = 0;
        game = find_game(omovl);
        for (i = 0; i < PLAYERS; i++) {
            gScore[i] = 0;
        }
        if (game != 0 && game->read != 0) {
            gHaveOrder = game->read(gScore) != 0;
        }
    }
    if (next != omovl && current_4p_index(next) != 0) {
        // Entra en un minijuego: se olvida lo anterior.
        gIndex = 0;
        game = find_game(next);
        if (game != 0 && game->reset != 0) {
            game->reset();
        }
    }
}

void places_apply(void) {
    s32 index = GwSystem[SYS_MINIGAME_INDEX];
    s32 winners = 0;
    s32 i, j;
    s32 tied = gIndex != index || !gHaveOrder;
    const PlaceGame *game;

    if (index <= 0 || MG_TYPE(index) != MG_TYPE_4P) {
        return;
    }
    game = find_game(MG_OVERLAY(index));
    if (game != 0 && game->original) {
        gIndex = 0;
        return;
    }
    for (i = 0; i < PLAYERS; i++) {
        if (BONUS_COIN(i) >= WIN_PRIZE) {
            winners++;
        }
    }
    for (i = 0; i < PLAYERS; i++) {
        s32 place;
        if (BONUS_COIN(i) >= WIN_PRIZE) {
            continue;
        }
        place = winners > 0 ? winners : 1;  // puesto desde 0: detrás de los ganadores
        for (j = 0; j < PLAYERS && !tied; j++) {
            if (j != i && BONUS_COIN(j) < WIN_PRIZE && gScore[j] > gScore[i]) {
                place++;
            }
        }
        if (place < PLAYERS) {
            BONUS_COIN(i) += kPlacePrize[place];
        }
    }
    gIndex = 0;
}
