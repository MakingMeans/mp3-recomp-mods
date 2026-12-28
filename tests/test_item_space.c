// Pruebas de item_space con la secuencia de MBMain (10C230.c) en una casilla de objeto: MBMasuEventCall(casilla, 3)
// al llegar, MBItemFindEmpty(jugador) y, si hay hueco, MBRand(5.0f): 0 Toad, 1 Baby Bowser, 2-4 minijuego.
#include "harness.h"

#define PLAYER_SIZE 0x38
signed char GwPlayer[PLAYER_SIZE * 5];
signed char GwSystem[0x100];
static unsigned char spaces[4][0x24];
enum { SP_ITEM = 0, SP_BLUE = 1 };

unsigned char *MBMasuGet(short id) { return spaces[id]; }

void item_space_on_event(short space, short type);
void item_space_on_find_empty(int player);
int MBRand(float arg0);

static void setup(int freeSlots) {
    int i;
    memset(GwPlayer, 0, sizeof GwPlayer);
    memset(spaces, 0, sizeof spaces);
    spaces[SP_ITEM][1] = 6;
    spaces[SP_BLUE][1] = 1;
    GwSystem[0x0F] = 1;
    for (i = 0; i < 3; i++) {
        GwPlayer[1 * PLAYER_SIZE + 0x18 + i] = i < 3 - freeSlots ? 5 : -1;
    }
    cfg_reset();
    item_space_on_event(SP_BLUE, 9);
}

// MBRand original (101840.c), para comparar.
static int original_rand(unsigned char b1, unsigned char b2, float arg0) {
    return (int)(((b2 | (b1 << 8)) / 65536.0f) * arg0);
}

// Una caída en la casilla de objeto como la hace el juego, con los dos bytes que dará rand8.
static int land_item(unsigned char b1, unsigned char b2) {
    unsigned char q[2];
    q[0] = b1;
    q[1] = b2;
    item_space_on_event(SP_ITEM, 9);
    item_space_on_event(SP_ITEM, 3);
    item_space_on_find_empty(1);
    rng_queue(q, 2);
    return MBRand(5.0f);
}

static void same_as_game_when_not_armed(void) {
    static const float args[] = { 5.0f, 10.0f, 100.0f, 3.0f };
    int a, v, ok = 1;
    setup(3);
    for (a = 0; a < 4; a++) {
        for (v = 0; v < 65536; v += 97) {
            unsigned char q[2];
            q[0] = (unsigned char)(v >> 8);
            q[1] = (unsigned char)v;
            rng_queue(q, 2);
            if (MBRand(args[a]) != original_rand(q[0], q[1], args[a])) {
                ok = 0;
            }
        }
    }
    CHECK(ok, "sin preparar, MBRand debe dar lo mismo que la del juego");
}

static void weights_follow_options(void) {
    int counts[3] = { 0, 0, 0 };
    int v, r;
    setup(1);  // opciones por defecto: Toad 2, Baby Bowser 1, minijuego 2
    for (v = 0; v < 65536; v++) {
        r = land_item((unsigned char)(v >> 8), (unsigned char)v);
        if (r >= 0 && r < 3) {
            counts[r]++;
        }
    }
    CHECK(counts[0] + counts[1] + counts[2] == 65536, "resultados fuera de 0-2");
    CHECK(abs(counts[0] - 65536 * 2 / 5) <= 1 && abs(counts[1] - 65536 / 5) <= 1,
          "reparto 2/1/2 esperado: Toad %d, Baby Bowser %d, minijuego %d", counts[0], counts[1], counts[2]);
    setup(1);
    cfg_set("toad", 0);
    cfg_set("baby_bowser", 0);
    cfg_set("minigame", 1);
    r = land_item(0, 0);
    CHECK(r == 2, "solo minijuego: %d", r);
    setup(1);
    cfg_set("toad", 0);
    cfg_set("baby_bowser", 0);
    cfg_set("minigame", 0);
    r = land_item(0x40, 0);
    CHECK(r == original_rand(0x40, 0, 5.0f), "pesos a 0: debe usar la tirada del juego (%d)", r);
}

static void full_inventory_not_armed(void) {
    int r;
    unsigned char q[2] = { 0xF0, 0 };
    setup(0);
    item_space_on_event(SP_ITEM, 9);
    item_space_on_event(SP_ITEM, 3);
    item_space_on_find_empty(1);
    // Con el inventario lleno el juego no tira; la siguiente MBRand(5.0f) es de otra cosa.
    rng_queue(q, 2);
    r = MBRand(5.0f);
    CHECK(r == original_rand(0xF0, 0, 5.0f), "inventario lleno: una MBRand(5.0f) posterior cambió (%d)", r);
}

static void only_first_rand_after_find(void) {
    int r;
    unsigned char q[4] = { 0xF0, 0, 0xF0, 0 };
    setup(2);
    cfg_set("toad", 1);
    cfg_set("baby_bowser", 0);
    cfg_set("minigame", 0);
    item_space_on_event(SP_ITEM, 9);
    item_space_on_event(SP_ITEM, 3);
    item_space_on_find_empty(1);
    rng_queue(q, 4);
    r = MBRand(100.0f);  // otra tirada antes: cancela
    r = MBRand(5.0f);
    CHECK(r == original_rand(0xF0, 0, 5.0f), "una MBRand anterior debe cancelar la preparación (%d)", r);

    setup(2);
    cfg_set("toad", 1);
    cfg_set("baby_bowser", 0);
    cfg_set("minigame", 0);
    item_space_on_event(SP_BLUE, 9);
    item_space_on_event(SP_BLUE, 3);  // casilla azul
    item_space_on_find_empty(1);
    rng_queue(q, 2);
    r = MBRand(5.0f);
    CHECK(r == original_rand(0xF0, 0, 5.0f), "en una casilla azul no debe cambiar nada (%d)", r);
}

// Último turno: el juego enseña un mensaje y no mira el inventario ni tira. Acaba el turno (evento 5) y el jugador
// siguiente abre su menú de objetos, que llama a MBItemFindEmpty(-1).
static void last_turn_does_not_leak(void) {
    unsigned char q[2] = { 0xF0, 0 };
    int r;
    setup(2);
    cfg_set("toad", 1);
    cfg_set("baby_bowser", 0);
    cfg_set("minigame", 0);
    item_space_on_event(SP_ITEM, 9);
    item_space_on_event(SP_ITEM, 3);
    item_space_on_event(SP_ITEM, 5);
    item_space_on_event(-4, 7);
    item_space_on_find_empty(-1);
    rng_queue(q, 2);
    r = MBRand(5.0f);
    CHECK(r == original_rand(0xF0, 0, 5.0f), "la llegada del último turno pasó al jugador siguiente (%d)", r);

    // El evento 4 (segunda parte de la llegada) no la olvida.
    item_space_on_event(SP_ITEM, 3);
    item_space_on_event(SP_ITEM, 4);
    item_space_on_find_empty(1);
    rng_queue(q, 2);
    r = MBRand(5.0f);
    CHECK(r == 0, "tras el evento 4 la casilla debe seguir contando (%d)", r);
}

static void uses_two_bytes(void) {
    int before;
    setup(1);
    before = rng_calls();
    land_item(1, 2);
    CHECK(rng_calls() - before == 2, "la tirada preparada debe usar 2 bytes de rand8, como la del juego (usó %d)",
          rng_calls() - before);
}

// Con los 65536 números posibles, cada resultado sale justo en la proporción de su peso (1 arriba o abajo por el
// redondeo), y un peso 0 no sale nunca.
static void exact_weights(void) {
    static const int kWeights[][3] = { { 2, 1, 2 }, { 0, 0, 1 }, { 0, 1, 0 }, { 1, 0, 0 }, { 10, 10, 10 },
                                       { 0, 3, 7 }, { 7, 0, 3 }, { 1, 10, 0 }, { 1, 1, 1 }, { 10, 1, 10 } };
    int c, k, r;
    setup(1);
    for (c = 0; c < (int)(sizeof kWeights / sizeof kWeights[0]); c++) {
        const int *w = kWeights[c];
        int count[5] = { 0 }, total = w[0] + w[1] + w[2];
        cfg_set("toad", (unsigned)w[0]);
        cfg_set("baby_bowser", (unsigned)w[1]);
        cfg_set("minigame", (unsigned)w[2]);
        for (r = 0; r < 65536; r++) {
            int v = land_item((unsigned char)(r >> 8), (unsigned char)r);
            count[v >= 0 && v < 5 ? v : 4]++;
        }
        for (k = 0; k < 3; k++) {
            double want = 65536.0 * w[k] / total;
            CHECK(count[k] >= want - 1 && count[k] <= want + 1 && (w[k] != 0 || count[k] == 0),
                  "pesos %d/%d/%d: el resultado %d sale %d veces (debe ser %.0f)", w[0], w[1], w[2], k, count[k], want);
        }
    }
}

int main(void) {
    cfg_load_toml("mods/item_space/mod.toml");
    RUN(same_as_game_when_not_armed);
    RUN(weights_follow_options);
    RUN(full_inventory_not_armed);
    RUN(only_first_rand_after_find);
    RUN(last_turn_does_not_leak);
    RUN(uses_two_bytes);
    RUN(exact_weights);
    return harness_done("item_space");
}
