// Partida corta (ayuda para probar mods): cambia el total de turnos de una partida nueva al número elegido en el
// menú Mods, desde 1. Así se llega a la ceremonia del final en pocos minutos.
//
// El juego termina la partida cuando, tras el minijuego, el turno actual llega al total (MBMain, 10C230.c), y el
// evento de los últimos 5 turnos solo salta cuando turno actual == total - 5, así que con menos de 6 turnos no
// aparece. El total se cambia al cargar el tablero de una partida nueva (hook a MBSaveInit con el flag de tablero 1
// apagado), después de que el menú de reglas lo fijó. MBSaveInit corre una vez al abrir la partida. Una partida
// retomada y el modo historia no se tocan.

#include "modding.h"

typedef signed char s8;
typedef int s32;
typedef unsigned int u32;

#define SYS_PLAY_MODE 0x00  // bit 2 (0x04): modo historia
#define SYS_TOTAL_TURNS 0x02

RECOMP_IMPORT("*", u32 recomp_get_config_u32(const char *key));

extern s8 GwSystem[];
s32 GWBoardFlagCheck(s32 flag);

RECOMP_HOOK("MBSaveInit_0010C9A4") void short_game_on_board_init(void) {
    s32 turns;
    if (GWBoardFlagCheck(1) != 0 || (GwSystem[SYS_PLAY_MODE] & 4)) {
        return;  // partida retomada o modo historia
    }
    turns = (s32)recomp_get_config_u32("turns");
    if (turns < 1) {
        turns = 1;
    }
    if (turns > 50) {
        turns = 50;
    }
    GwSystem[SYS_TOTAL_TURNS] = (s8)turns;
}
