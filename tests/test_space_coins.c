// Pruebas de space_coins con la secuencia de MBMain (10C230.c) al caer en una casilla azul o roja:
// MBMasuEventCall(casilla, 3) al llegar, después MBCoinChangeCreate(jugador, ±3 o ±6) y MBCoinTakeCreate(igual).
// MBMasuEventCall(casilla, 9) marca cada tirada de dado.
#include "harness.h"

signed char GwSystem[0x100];
unsigned char D_80102C48_shared_board;
static unsigned char spaces[8][0x24];
enum { SP_BLUE = 0, SP_RED = 1, SP_OTHER = 2 };

unsigned char *MBMasuGet(short id) { return spaces[id]; }

static int shown, taken;
void func_800E1934_shared_board_000F5554(int player, int coins) { shown = coins; log_add("show %d %d", player, coins); }
void MBCoinTakeCreateSound(int player, int coins, int arg2) { taken = coins; log_add("take %d %d %d", player, coins, arg2); }

void space_coins_on_event(short space, short type);
void MBCoinChangeCreate(int player, int coins);
void MBCoinTakeCreate(int player, int coins);

static void setup(void) {
    memset(spaces, 0, sizeof spaces);
    spaces[SP_BLUE][1] = 1;
    spaces[SP_RED][1] = 2;
    spaces[SP_OTHER][1] = 4;
    GwSystem[0x0F] = 2;
    cfg_reset();
    log_reset();
    space_coins_on_event(0, 9);
}

// Una caída en la casilla como la hace el juego; devuelve lo cobrado.
static int land(int space, int player, int coins) {
    space_coins_on_event((short)space, 9);
    space_coins_on_event((short)space, 3);
    MBCoinChangeCreate(player, coins);
    MBCoinTakeCreate(player, coins);
    if (taken != 0) {
        CHECK(shown == taken, "el número que se muestra (%d) no es el que se cobra (%d)", shown, taken);
    }
    return taken;
}

static void defaults(void) {
    int c;
    setup();
    c = land(SP_BLUE, 2, 3);
    CHECK(c == 5, "azul: %d (por defecto 5)", c);
    c = land(SP_RED, 2, -3);
    CHECK(c == -5, "roja: %d (por defecto -5)", c);
    c = land(SP_BLUE, 2, 6);
    CHECK(c == 10, "azul en los últimos 5 turnos: %d (doble)", c);
    c = land(SP_RED, 2, -6);
    CHECK(c == -10, "roja en los últimos 5 turnos: %d (doble)", c);
    CHECK(D_80102C48_shared_board == 1, "MBCoinChangeCreate debe poner D_80102C48 a 1, como el original");
    CHECK(log_find("take 2 -10 1", 0) >= 0, "MBCoinTakeCreate debe llamar a MBCoinTakeCreateSound(jugador, c, 1)");
}

static void options(void) {
    int c;
    setup();
    cfg_set("blue", 1);
    cfg_set("red", 0);
    cfg_set("double_last5", 1);  // No
    c = land(SP_BLUE, 2, 6);
    CHECK(c == 1, "azul con 1 y sin doble: %d", c);
    log_reset();
    c = land(SP_RED, 2, -3);
    CHECK(c == 0, "roja con 0: %d", c);
    CHECK(log_find("show", 0) < 0, "con 0 monedas no debe salir ningún número (el juego pondría \"-0\")");
}

static void other_payments_untouched(void) {
    int c;
    setup();
    land(SP_BLUE, 2, 3);
    MBCoinChangeCreate(2, 3);  // otro cobro de 3 después de la casilla (ya consumida)
    MBCoinTakeCreate(2, 3);
    CHECK(taken == 3, "un segundo cobro de 3 en el mismo turno cambió a %d", taken);

    // Con 6 y sin doble, el cobro de los últimos 5 turnos no cambia, pero también se gasta.
    cfg_set("blue", 6);
    cfg_set("double_last5", 1);
    c = land(SP_BLUE, 2, 6);
    MBCoinTakeCreate(2, 3);
    CHECK(c == 6 && taken == 3, "cobro igual al del juego: %d, y el siguiente de 3: %d", c, taken);
    cfg_reset();

    space_coins_on_event(SP_OTHER, 9);
    space_coins_on_event(SP_OTHER, 3);
    MBCoinTakeCreate(2, 3);
    CHECK(taken == 3, "casilla que no es azul ni roja: %d", taken);

    space_coins_on_event(SP_BLUE, 9);
    space_coins_on_event(SP_BLUE, 3);
    MBCoinTakeCreate(1, 3);  // otro jugador
    CHECK(taken == 3, "cobro de otro jugador: %d", taken);
    c = land(SP_BLUE, 2, 20);
    CHECK(c == 20, "cantidad que no es ±3/±6: %d", c);
}

// Turnos al azar: tirada, paso por la tienda, duelo, casilla y objetos del turno siguiente. Solo cambia el cobro de la
// casilla azul o roja.
static void random_turns(void) {
    unsigned seed = 777;
    int round, bad = 0, other = 0;
#define RND(n) ((int)((seed = seed * 1103515245u + 12345u) >> 16) % (n))
    setup();
    for (round = 0; round < 20000; round++) {
        int player = RND(4), blue = RND(21), red = RND(21), noDouble = RND(2), last5 = RND(2), space = RND(3), want;
        cfg_set("blue", (unsigned)blue);
        cfg_set("red", (unsigned)red);
        cfg_set("double_last5", (unsigned)noDouble);
        GwSystem[0x0F] = (signed char)player;
        MBCoinTakeCreate(player, 3);  // objeto usado antes de la tirada
        other += taken != 3;
        space_coins_on_event(5, 9);
        MBCoinTakeCreate(player, -3);  // tienda o banco de paso
        other += taken != -3;
        space_coins_on_event((short)space, 3);
        MBCoinTakeCreateSound(player, -6, 0);  // duelo
        MBCoinTakeCreate((player + 1) % 4, 6);
        other += taken != 6;
        if (space == SP_OTHER) {
            MBCoinTakeCreate(player, 3);
            other += taken != 3;
            continue;
        }
        want = (space == SP_BLUE ? blue : -red) * (last5 && !noDouble ? 2 : 1);
        shown = 0;  // con 0 monedas no se llama a la función que enseña el número
        MBCoinChangeCreate(player, (space == SP_BLUE ? 3 : -3) * (last5 ? 2 : 1));
        MBCoinTakeCreate(player, (space == SP_BLUE ? 3 : -3) * (last5 ? 2 : 1));
        bad += taken != want || shown != want;
    }
#undef RND
    CHECK(bad == 0, "%d cobros de casilla mal", bad);
    CHECK(other == 0, "%d cobros que no son de la casilla cambiaron", other);
}

int main(void) {
    cfg_load_toml("mods/space_coins/mod.toml");
    RUN(defaults);
    RUN(options);
    RUN(other_payments_untouched);
    RUN(random_turns);
    return harness_done("space_coins");
}
