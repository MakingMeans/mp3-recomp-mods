// Pruebas de rare_items: antes de cada reparto de Toad (func_800F7FE8) el mod apunta, o no, las 6 entradas de la
// tabla de premios D_80101AE0 al premio raro (entrada 3). El overlay del tablero se recarga en cada partida y trae
// la tabla original.
#include "harness.h"

unsigned int D_80101AE0_shared_board[6];
static const unsigned int kOriginal[6] = { 0x800F7A00, 0x800F7B00, 0x800F7C00, 0x800F7D98, 0x800F7E00, 0x800F7F00 };

void rare_items_on_toad(void);

static void load_overlay(void) { memcpy(D_80101AE0_shared_board, kOriginal, sizeof kOriginal); }

static int table_is(int rare) {
    int i;
    for (i = 0; i < 6; i++) {
        if (D_80101AE0_shared_board[i] != (rare ? kOriginal[3] : kOriginal[i])) {
            return 0;
        }
    }
    return 1;
}

static void toad(unsigned char roll) {
    rng_queue(&roll, 1);
    rare_items_on_toad();
}

static void options(void) {
    load_overlay();
    cfg_reset();
    cfg_set("rare_chance", 0);
    toad(0);
    CHECK(table_is(0), "Original: la tabla no debe cambiar");
    cfg_set("rare_chance", 4);
    toad(255);
    CHECK(table_is(1), "Siempre: las 6 entradas deben ser el premio raro");
    cfg_set("rare_chance", 2);  // 50 %
    toad(127);
    CHECK(table_is(1), "50 %% con 127: raro");
    toad(128);
    CHECK(table_is(0), "50 %% con 128: tabla original otra vez");
}

static void exact_chance(void) {
    static const int want[5] = { 0, 64, 128, 192, 256 };
    int option, v, rare;
    load_overlay();
    for (option = 0; option < 5; option++) {
        cfg_reset();
        cfg_set("rare_chance", (unsigned)option);
        rare = 0;
        for (v = 0; v < 256; v++) {
            toad((unsigned char)v);
            rare += table_is(1);
        }
        CHECK(rare == want[option], "opción %d: %d de 256 repartos raros (se esperaban %d)", option, rare, want[option]);
    }
}

static void overlay_reload(void) {
    int i;
    load_overlay();
    cfg_reset();
    cfg_set("rare_chance", 4);
    toad(0);
    load_overlay();  // partida nueva: la tabla vuelve a venir de la ROM
    toad(0);
    CHECK(table_is(1), "tras recargar, Siempre debe seguir dando el raro");
    cfg_set("rare_chance", 0);
    toad(0);
    CHECK(table_is(0), "y Original debe devolver la tabla del juego, no la escrita por el mod");
    for (i = 0; i < 6; i++) {
        CHECK(D_80101AE0_shared_board[i] == kOriginal[i], "entrada %d: 0x%X", i, D_80101AE0_shared_board[i]);
    }
}

static void original_uses_no_rng(void) {
    int before;
    load_overlay();
    cfg_reset();
    cfg_set("rare_chance", 0);
    before = rng_calls();
    rare_items_on_toad();
    cfg_set("rare_chance", 4);
    rare_items_on_toad();
    CHECK(rng_calls() == before, "Original y Siempre no deben gastar números aleatorios (gastaron %d)", rng_calls() - before);
}

int main(void) {
    cfg_load_toml("mods/rare_items/mod.toml");
    RUN(options);
    RUN(exact_chance);
    RUN(overlay_reload);
    RUN(original_uses_no_rng);
    return harness_done("rare_items");
}
