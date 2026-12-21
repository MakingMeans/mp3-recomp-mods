// Pruebas de minigame_coins contra lo que hace la pantalla de resultados (mgresultboard, 4E6DC0.c):
// - al abrirse (func_801059A0) suma gameCoin + bonusCoin a la Minigame Star en los minijuegos 4P, 1v3 y 2v2;
// - después paga a cada jugador gameCoin + bonusCoin si es mayor que 0 (tope 999 en las monedas);
// - marca como ganadores a los que tienen bonusCoin >= 10.
// Los minijuegos dejan el premio de ganar (10 monedas) en bonusCoin y las monedas recogidas en gameCoin.
// Esa pantalla solo sale en los tipos 0-2 (inst, 4DEB60.c); los tipos son los de la tabla de la ROM.
#include "harness.h"

#define PLAYER_SIZE 0x38
unsigned char GwPlayer[PLAYER_SIZE * 5];
signed char GwSystem[0x100];
unsigned char D_800A6D44_main[0x14 * 120];

void minigame_coins_on_results(void);

enum { MG_4P, MG_1V3, MG_2V2, MG_BATTLE, MG_DUEL, MG_ITEM, MG_GAME_GUY };
#define MG_INDEX 5  // GwSystem.minigame_index empieza en 1

static short *game_coin(int p) { return (short *)(GwPlayer + p * PLAYER_SIZE + 0x06); }
static short *bonus_coin(int p) { return (short *)(GwPlayer + p * PLAYER_SIZE + 0x08); }

static void setup(int type) {
    memset(GwPlayer, 0, sizeof GwPlayer);
    memset(GwSystem, 0, sizeof GwSystem);
    GwSystem[0x10] = MG_INDEX;
    D_800A6D44_main[(MG_INDEX - 1) * 0x14] = (unsigned char)type;
    cfg_reset();
}

// Lo que el juego le paga al jugador después del hook.
static int paid(int p) {
    int total = *game_coin(p) + *bonus_coin(p);
    return total > 0 ? total : 0;
}

// Pago esperado con el multiplicador en décimos (se admite 1 de diferencia por el redondeo).
static void expect_pay(int p, int original, int tenths, const char *what) {
    int want = (original * tenths + 5) / 10;
    int got = paid(p);
    if (original <= 0) {
        want = 0;
    }
    if (want > 999) {
        want = 999;
    }
    CHECK(got >= want - 1 && got <= want + 1, "%s: el juego paga %d, se esperaba %d (%d x %d.%d)", what, got, want,
          original, tenths / 10, tenths % 10);
}

static void win_prize_is_multiplied(void) {
    setup(MG_4P);  // opción por defecto: x2
    *bonus_coin(0) = 10;
    minigame_coins_on_results();
    expect_pay(0, 10, 20, "ganador de un 4P (premio en bonusCoin)");
    expect_pay(1, 0, 20, "perdedor");
}

static void collected_coins_are_multiplied(void) {
    setup(MG_4P);
    *game_coin(1) = 7;
    minigame_coins_on_results();
    expect_pay(1, 7, 20, "monedas recogidas (gameCoin)");
}

static void collected_plus_prize(void) {
    setup(MG_4P);
    *game_coin(2) = 7;
    *bonus_coin(2) = 10;
    minigame_coins_on_results();
    expect_pay(2, 17, 20, "monedas recogidas y premio de ganar");
}

static void team_minigames(void) {
    int p;
    setup(MG_1V3);
    for (p = 1; p < 4; p++) {
        *bonus_coin(p) = 10;  // gana el equipo de 3
    }
    minigame_coins_on_results();
    for (p = 1; p < 4; p++) {
        expect_pay(p, 10, 20, "1v3, equipo ganador");
    }
    setup(MG_2V2);
    *bonus_coin(0) = *bonus_coin(3) = 10;
    minigame_coins_on_results();
    expect_pay(0, 10, 20, "2v2, pareja ganadora");
    expect_pay(3, 10, 20, "2v2, pareja ganadora");
}

static void winners_keep_their_mark(void) {
    setup(MG_4P);
    *bonus_coin(0) = 10;
    *game_coin(1) = 3;
    minigame_coins_on_results();
    CHECK(*bonus_coin(0) == 10, "bonusCoin del ganador debe quedar como lo dejó el juego (marca de ganador): %d",
          *bonus_coin(0));
    CHECK(*bonus_coin(1) < 10, "un perdedor no debe quedar marcado como ganador: bonusCoin %d", *bonus_coin(1));
}

// Otros tipos no pasan por esta pantalla; si llegaran, no se tocan (en batalla bonusCoin es el puesto y en los de
// objeto, el objeto ganado).
static void other_types_untouched(void) {
    int type;
    for (type = MG_BATTLE; type <= MG_GAME_GUY; type++) {
        setup(type);
        *bonus_coin(0) = 4;
        *game_coin(0) = 1;
        minigame_coins_on_results();
        CHECK(*bonus_coin(0) == 4 && *game_coin(0) == 1, "tipo %d modificado: gameCoin %d, bonusCoin %d", type,
              *game_coin(0), *bonus_coin(0));
    }
}

static void option_x1_and_x15(void) {
    setup(MG_4P);
    cfg_set("multiplier", 0);
    *game_coin(0) = 7;
    *bonus_coin(1) = 10;
    minigame_coins_on_results();
    CHECK(paid(0) == 7 && paid(1) == 10, "x1 debe dejar todo igual: %d, %d", paid(0), paid(1));
    setup(MG_4P);
    cfg_set("multiplier", 1);
    *game_coin(0) = 7;
    *bonus_coin(1) = 10;
    minigame_coins_on_results();
    expect_pay(0, 7, 15, "x1.5 con 7 recogidas");
    expect_pay(1, 10, 15, "x1.5 con el premio de ganar");
}

static void losses_and_cap(void) {
    setup(MG_4P);
    cfg_set("multiplier", 4);  // x5
    *game_coin(0) = -5;
    *game_coin(1) = 400;
    minigame_coins_on_results();
    CHECK(*game_coin(0) == -5, "una pérdida no debe cambiar: %d", *game_coin(0));
    CHECK(paid(1) <= 999, "tope de 999: el juego paga %d", paid(1));
}

int main(void) {
    cfg_load_toml("mods/minigame_coins/mod.toml");
    RUN(win_prize_is_multiplied);
    RUN(collected_coins_are_multiplied);
    RUN(collected_plus_prize);
    RUN(team_minigames);
    RUN(winners_keep_their_mark);
    RUN(other_types_untouched);
    RUN(option_x1_and_x15);
    RUN(losses_and_cap);
    return harness_done("minigame_coins");
}
