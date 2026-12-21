// Pruebas de short_game: el hook de MBSaveInit cambia el total de turnos solo en una partida nueva del modo fiesta.
// En el juego, MBSaveInit (10C230.c) no toca total_turns, así que el valor que deja el hook es el que se juega.
#include "harness.h"

signed char GwSystem[0x100];
static int boardFlag1;
int GWBoardFlagCheck(int flag) { return flag == 1 ? boardFlag1 : 0; }

void short_game_on_board_init(void);

static void setup(int resumed, int story, int turnsInRules) {
    memset(GwSystem, 0, sizeof GwSystem);
    boardFlag1 = resumed;
    GwSystem[0x00] = story ? 4 : 0;
    GwSystem[0x02] = (signed char)turnsInRules;
    cfg_reset();
}

static void new_game_uses_option(void) {
    setup(0, 0, 20);
    short_game_on_board_init();
    CHECK(GwSystem[0x02] == 1, "partida nueva con la opción por defecto (1): total = %d", GwSystem[0x02]);
    setup(0, 0, 20);
    cfg_set("turns", 6);
    short_game_on_board_init();
    CHECK(GwSystem[0x02] == 6, "con 6 turnos: total = %d", GwSystem[0x02]);
}

static void clamps_range(void) {
    setup(0, 0, 20);
    cfg_set("turns", 0);
    short_game_on_board_init();
    CHECK(GwSystem[0x02] == 1, "0 se sube a 1: total = %d", GwSystem[0x02]);
    setup(0, 0, 20);
    cfg_set("turns", 99);
    short_game_on_board_init();
    CHECK(GwSystem[0x02] == 50, "99 se baja a 50: total = %d", GwSystem[0x02]);
}

static void resumed_and_story_untouched(void) {
    setup(1, 0, 20);
    short_game_on_board_init();
    CHECK(GwSystem[0x02] == 20, "partida retomada: total = %d (debe seguir en 20)", GwSystem[0x02]);
    setup(0, 1, 20);
    short_game_on_board_init();
    CHECK(GwSystem[0x02] == 20, "modo historia: total = %d (debe seguir en 20)", GwSystem[0x02]);
}

int main(void) {
    cfg_load_toml("mods/short_game/mod.toml");
    RUN(new_game_uses_option);
    RUN(clamps_range);
    RUN(resumed_and_story_untouched);
    return harness_done("short_game");
}
