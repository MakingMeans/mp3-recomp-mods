// Premio por puesto en los minijuegos de 4 jugadores (places.c y readers.c).
#ifndef MINIGAME_COINS_PLACES_H
#define MINIGAME_COINS_PLACES_H

#include "mp3.h"

#define PLAYERS 4
#define PLAYER_SIZE 0x38
#define PL_GAME_COIN 0x06   // s16
#define PL_BONUS_COIN 0x08  // s16
#define WIN_PRIZE 10        // lo que el juego deja en bonusCoin al ganador de un 4P

extern u8 GwPlayer[];
extern s8 GwSystem[];
extern u8 D_800A6D40_main[];  // tabla de minijuegos, 0x14 bytes por minijuego: overlay (s32) en +0, tipo (u8) en +4
extern s32 omovl;             // overlay que se está ejecutando (objmain.c)

#define SYS_MINIGAME_INDEX 0x10  // GwSystem: minijuego elegido, desde 1
#define MG_TABLE_STRIDE 0x14
#define MG_TYPE_4P 0  // tipos en la ROM: 0 4P, 1 1vs3, 2 2vs2, 3 batalla, 4 duelo, 5 objeto, 6 Game Guy
#define MG_TYPE_2V2 2
#define MG_ENTRY(index) (D_800A6D40_main + ((index) - 1) * MG_TABLE_STRIDE)
#define MG_OVERLAY(index) (*(const s32 *)MG_ENTRY(index))
#define MG_TYPE(index) (MG_ENTRY(index)[4])

#define PLAYER(i) (GwPlayer + (i) * PLAYER_SIZE)
#define BONUS_COIN(i) (*(s16 *)(PLAYER(i) + PL_BONUS_COIN))
#define GAME_COIN(i) (*(s16 *)(PLAYER(i) + PL_GAME_COIN))

// Lector de un minijuego: deja en score[i] una nota por jugador (índice de GwPlayer, más alta = mejor puesto) leída
// del estado del minijuego cuando este termina. Devuelve 0 si no puede dar el orden; los que no ganaron empatan.
typedef s32 (*PlaceReader)(s32 score[PLAYERS]);

typedef struct {
    s32 overlay;
    PlaceReader read;
    void (*reset)(void);  // al entrar en el minijuego, para los que apuntan sucesos durante la partida; puede ser NULL
    s32 original;         // sin premio por puesto: el minijuego no tiene ganador y paga solo lo recogido
} PlaceGame;

extern const PlaceGame kPlaceGames[];
extern const s32 kPlaceGameCount;

// Llamada desde la pantalla de resultados (mod.c) antes del multiplicador.
void places_apply(void);

#endif
