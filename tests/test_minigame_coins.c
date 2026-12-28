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
unsigned char D_800A6D40_main[0x14 * 120];  // overlay (s32) en +0 y tipo en +4 de cada entrada
int omovl;

// Datos de los minijuegos que leen los lectores (readers.c).
unsigned int D_800EC598_minigame[4];
float D_8010A8F0_chip_shot_challenge[4];
unsigned char D_80115D76_messy_memory[4];
unsigned char D_8010AB30_pipe_cleaners[4 * 0x38];
int D_80111AF0_rockin_raceway[4];
signed char D_8010CBFC_awful_tower[4];
unsigned int D_8010D3A8_awful_tower[4];
unsigned char D_8010D3CC_awful_tower[4];
unsigned int D_8010E364_cheep_cheep_chase;
unsigned char D_8010F9B8_snowball_summit[4 * 0x9C];
int D_8010C9C8_mpiq[4];
float D_8010A190_water_whirled[4];
unsigned char D_8010B534_curtain_call[4 * 0x84];
signed char D_8010CEFE_curtain_call;
unsigned int D_8010DA64_fridged_bridges;
float D_8010DA00_fridged_bridges[4][2];
unsigned char D_8010AF84_treadmill_grill[4];
unsigned char D_8010F616_toadstool_titan[4];
unsigned char D_8010F528_toadstool_titan[4 * 0x10];
unsigned int D_8010DE68_aces_high;
unsigned int D_8010AEDC_bounce_n_trounce;
int D_801085FC_ice_rink_risk[4];
int D_80116128_marios_puzzle_party[4];
int D_80116168_marios_puzzle_party[4];
void minigame_coins_treadmill_grill_frame(void);
void minigame_coins_toadstool_titan_frame(void);
void minigame_coins_aces_high_frame(void);
void minigame_coins_bounce_n_trounce_frame(void);
void minigame_coins_ice_rink_risk_frame(void);
void minigame_coins_marios_puzzle_party_step(void);
void minigame_coins_beat_goes_on_frame(void);
void minigame_coins_curtain_call_round(void);
void minigame_coins_awful_tower_frame(void);
void minigame_coins_cheep_cheep_chase_frame(void);
void minigame_coins_snowball_summit_frame(void);

void minigame_coins_on_results(void);
void minigame_coins_on_overlay_change(int next, short event, unsigned short stat);

enum { MG_4P, MG_1V3, MG_2V2, MG_BATTLE, MG_DUEL, MG_ITEM, MG_GAME_GUY };
#define MG_INDEX 5  // GwSystem.minigame_index empieza en 1

static short *game_coin(int p) { return (short *)(GwPlayer + p * PLAYER_SIZE + 0x06); }
static short *bonus_coin(int p) { return (short *)(GwPlayer + p * PLAYER_SIZE + 0x08); }

static void setup(int type) {
    memset(GwPlayer, 0, sizeof GwPlayer);
    memset(GwSystem, 0, sizeof GwSystem);
    GwSystem[0x10] = MG_INDEX;
    D_800A6D40_main[(MG_INDEX - 1) * 0x14 + 4] = (unsigned char)type;
    cfg_reset();
    cfg_set("places", 0);  // las pruebas del multiplicador, sin el premio por puesto
    cfg_set("multiplier", 2);  // y con x2 (de serie es x1)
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
    setup(MG_4P);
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

// ---- Premio por puesto (places.c) ----

#define OVL_INST 0x70    // instrucciones del minijuego, de donde se entra y adonde se vuelve
#define OVL_RESULTS 0x71 // mgresultboard
#define OVL_UNKNOWN 0x45 // un overlay sin lector

// Prepara un 4P cuyo overlay es `overlay`, con el premio por puesto y x1.
static void setup_places(int overlay) {
    setup(MG_4P);
    *(int *)(D_800A6D40_main + (MG_INDEX - 1) * 0x14) = overlay;
    cfg_set("places", 1);
    cfg_set("multiplier", 0);
}

// Entra en el minijuego desde las instrucciones.
static void enter_minigame(int overlay) {
    omovl = OVL_INST;
    minigame_coins_on_overlay_change(overlay, 0, 0);
    omovl = overlay;
}

// Sale del minijuego (a las instrucciones) y abre la pantalla de resultados.
static void leave_and_pay(int overlay) {
    omovl = overlay;
    minigame_coins_on_overlay_change(OVL_INST, 0, 0);
    omovl = OVL_INST;
    minigame_coins_on_overlay_change(OVL_RESULTS, 0, 0);
    omovl = OVL_RESULTS;
    minigame_coins_on_results();
}

static void expect_bonus(const int *want, const char *what) {
    int p;
    for (p = 0; p < 4; p++) {
        CHECK(*bonus_coin(p) == want[p], "%s: jugador %d con bonusCoin %d, se esperaba %d", what, p, *bonus_coin(p),
              want[p]);
    }
}

// Sin lector (el minijuego no da el orden), los que no ganan empatan y comparten el mejor puesto.
static void places_unknown_order(void) {
    static const int one[] = { 3, 10, 3, 3 }, two[] = { 10, 2, 10, 2 }, none[] = { 3, 3, 3, 3 },
                     all[] = { 10, 10, 10, 10 }, three[] = { 10, 10, 0, 10 };
    setup_places(OVL_UNKNOWN);
    enter_minigame(OVL_UNKNOWN);
    *bonus_coin(1) = 10;
    leave_and_pay(OVL_UNKNOWN);
    expect_bonus(one, "1 ganador y 3 empatados");

    setup_places(OVL_UNKNOWN);
    enter_minigame(OVL_UNKNOWN);
    *bonus_coin(0) = *bonus_coin(2) = 10;
    leave_and_pay(OVL_UNKNOWN);
    expect_bonus(two, "2 ganadores y 2 empatados (3.º)");

    setup_places(OVL_UNKNOWN);
    enter_minigame(OVL_UNKNOWN);
    leave_and_pay(OVL_UNKNOWN);
    expect_bonus(none, "nadie gana: todos 2.º");

    setup_places(OVL_UNKNOWN);
    enter_minigame(OVL_UNKNOWN);
    *bonus_coin(0) = *bonus_coin(1) = *bonus_coin(2) = *bonus_coin(3) = 10;
    leave_and_pay(OVL_UNKNOWN);
    expect_bonus(all, "ganan los 4");

    setup_places(OVL_UNKNOWN);
    enter_minigame(OVL_UNKNOWN);
    *bonus_coin(0) = *bonus_coin(1) = *bonus_coin(3) = 10;
    leave_and_pay(OVL_UNKNOWN);
    expect_bonus(three, "3 ganadores: el otro es 4.º");
}

static void places_keeps_collected_coins_and_multiplies(void) {
    setup_places(OVL_UNKNOWN);
    cfg_set("multiplier", 2);  // x2
    enter_minigame(OVL_UNKNOWN);
    *bonus_coin(0) = 10;
    *game_coin(1) = 4;
    leave_and_pay(OVL_UNKNOWN);
    CHECK(paid(0) == 20, "ganador con x2: %d", paid(0));
    CHECK(paid(1) == 14, "2.º con 4 recogidas y x2: (4 + 3) x 2 = 14, paga %d", paid(1));
    CHECK(*bonus_coin(1) == 3, "bonusCoin del 2.º: %d", *bonus_coin(1));
    CHECK(paid(2) == 6 && paid(3) == 6, "empatados con x2: %d y %d", paid(2), paid(3));
}

// Recién instalado, sin tocar las opciones: 10 / 3 / 2 / 0 en un 4P y el premio original en los de equipos.
static void out_of_the_box(void) {
    static const int want[] = { 2, 10, 0, 3 };
    int p;
    setup_places(0x21);  // M.P.I.Q.: respuestas acertadas
    cfg_reset();
    enter_minigame(0x21);
    D_8010C9C8_mpiq[0] = 1;
    D_8010C9C8_mpiq[1] = 3;
    D_8010C9C8_mpiq[2] = 0;
    D_8010C9C8_mpiq[3] = 2;
    *bonus_coin(1) = 10;
    leave_and_pay(0x21);
    for (p = 0; p < 4; p++) {
        CHECK(paid(p) == want[p], "opciones de serie, jugador %d: paga %d, se esperaba %d", p, paid(p), want[p]);
    }
    setup(MG_2V2);
    cfg_reset();
    *bonus_coin(0) = *bonus_coin(3) = 10;
    minigame_coins_on_results();
    CHECK(paid(0) == 10 && paid(1) == 0 && paid(2) == 0 && paid(3) == 10, "opciones de serie en 2 contra 2: %d %d %d %d",
          paid(0), paid(1), paid(2), paid(3));
}

static void places_off_and_other_types(void) {
    static const int original[] = { 10, 0, 0, 0 };
    setup_places(OVL_UNKNOWN);
    cfg_set("places", 0);
    enter_minigame(OVL_UNKNOWN);
    *bonus_coin(0) = 10;
    leave_and_pay(OVL_UNKNOWN);
    expect_bonus(original, "opción en No");

    setup_places(OVL_UNKNOWN);
    D_800A6D40_main[(MG_INDEX - 1) * 0x14 + 4] = MG_1V3;
    enter_minigame(OVL_UNKNOWN);
    *bonus_coin(0) = 10;
    leave_and_pay(OVL_UNKNOWN);
    expect_bonus(original, "1 contra 3 sin premio por puesto");
}

// ---- Lectores de cada minijuego, con memoria del minijuego de mentira ----

// Objetos (omObjData, 0x60 bytes), sus datos y otros bloques; los punteros del juego son de 32 bits.
static unsigned char objs[4][0x60], datas[4][0x160], works[4][0x20], racers[4 * 0x28];
#define P32(x) ((unsigned int)(unsigned long long)(x))
#define AT(base, off, type) (*(type *)((unsigned char *)(base) + (off)))

static void clear_minigame_memory(void) {
    memset(objs, 0, sizeof objs);
    memset(datas, 0, sizeof datas);
    memset(works, 0, sizeof works);
    memset(racers, 0, sizeof racers);
    memset(D_800EC598_minigame, 0, sizeof D_800EC598_minigame);
    memset(D_8010AB30_pipe_cleaners, 0, sizeof D_8010AB30_pipe_cleaners);
    memset(D_8010F9B8_snowball_summit, 0, sizeof D_8010F9B8_snowball_summit);
}

// Juega un minijuego del lector: entra, `play` deja su estado, sale y paga. `winners` es la máscara de ganadores.
static void play_minigame(int overlay, int winners, void (*play)(void)) {
    int p;
    setup_places(overlay);
    enter_minigame(overlay);
    play();
    for (p = 0; p < 4; p++) {
        if (winners & (1 << p)) {
            *bonus_coin(p) = 10;
        }
    }
    leave_and_pay(overlay);
}

static void chip_shot_state(void) {
    static const float dist[] = { 12.7f, 3.2f, 10000.0f, 3.9f };  // 10000: bola fuera
    memcpy(D_8010A8F0_chip_shot_challenge, dist, sizeof dist);
}
static void chip_shot_tie_state(void) {
    static const float dist[] = { 3.2f, 0.0f, 9.0f, 3.9f };  // 3.2 y 3.9: misma parte entera, como mide el juego
    memcpy(D_8010A8F0_chip_shot_challenge, dist, sizeof dist);
}
static void reader_chip_shot(void) {
    static const int want[] = { 2, 10, 0, 3 }, tie[] = { 3, 10, 0, 3 };
    play_minigame(0x1B, 1 << 1, chip_shot_state);
    expect_bonus(want, "Chip Shot: más cerca, mejor; fuera, último");
    play_minigame(0x1B, 1 << 1, chip_shot_tie_state);
    expect_bonus(tie, "Chip Shot: 3.2 y 3.9 empatan");
}

static void messy_memory_state(void) {
    static const unsigned char hits[] = { 9, 5, 7, 5 };
    memcpy(D_80115D76_messy_memory, hits, sizeof hits);
}
static void reader_messy_memory(void) {
    static const int want[] = { 10, 2, 3, 2 }, none[] = { 3, 0, 2, 0 };
    play_minigame(0x1D, 1 << 0, messy_memory_state);
    expect_bonus(want, "Messy Memory por aciertos");
    // Sin ganador (en el juego, si nadie llega a 4 aciertos), el mejor queda 2.º.
    play_minigame(0x1D, 0, messy_memory_state);
    expect_bonus(none, "Messy Memory sin ganador");
}

// Picture Imperfect: el objeto i es del jugador 3 - i.
static void picture_state(void) {
    static const signed char points[] = { 31, 12, 25, 12 };  // por jugador
    int i;
    for (i = 0; i < 4; i++) {
        int p = 3 - i;
        D_800EC598_minigame[i] = P32(objs[i]);
        AT(objs[i], 0x5C, unsigned int) = P32(datas[i]);
        AT(datas[i], 0x59, signed char) = (signed char)p;
        AT(datas[i], 0x158, unsigned int) = P32(works[i]);
        AT(works[i], 4, signed char) = points[p];
    }
}
static void reader_picture_imperfect(void) {
    static const int want[] = { 10, 2, 3, 2 };
    play_minigame(0x1E, 1 << 0, picture_state);
    expect_bonus(want, "Picture Imperfect por puntos, con el jugador de cada objeto");
}

// Pipe Cleaners: el bloque i es del jugador (i + 1) % 4.
static void pipes_state(void) {
    static const int cleaned[] = { 4, 9, 6, 2 };  // por jugador
    int i;
    for (i = 0; i < 4; i++) {
        int p = (i + 1) % 4;
        AT(D_8010AB30_pipe_cleaners + i * 0x38, 4, unsigned int) = P32(objs[i]);
        AT(objs[i], 0x4C, unsigned int) = (unsigned)p;
        AT(D_8010AB30_pipe_cleaners + i * 0x38, 8, int) = cleaned[p];
    }
}
static void reader_pipe_cleaners(void) {
    static const int want[] = { 2, 10, 3, 0 };
    play_minigame(0x27, 1 << 1, pipes_state);
    expect_bonus(want, "Pipe Cleaners por marcador");
}

static void raceway_state(void) {
    static const int order[] = { 2, 0, 3, 1 };  // jugador en cada puesto
    memcpy(D_80111AF0_rockin_raceway, order, sizeof order);
}
static void reader_rockin_raceway(void) {
    static const int want[] = { 3, 0, 10, 2 }, timeout[] = { 2, 0, 3, 0 };
    play_minigame(0x2C, 1 << 2, raceway_state);
    expect_bonus(want, "Rockin' Raceway por el orden de la carrera");
    play_minigame(0x2C, 0, raceway_state);
    expect_bonus(timeout, "Rockin' Raceway sin ganador (tiempo)");
}

// Awful Tower: jugador p en el lado side[p]; el del lado 1 termina en el aire después de estar en la plataforma 9.
static void awful_state(void) {
    static const unsigned char side[] = { 2, 0, 3, 1 };
    static const signed char level[] = { 15, 9, 9, 4 };  // por lado
    static const float y[] = { 4500.0f, 2400.0f, 2300.0f, 1100.0f };
    int s;
    memcpy(D_8010D3CC_awful_tower, side, sizeof side);
    for (s = 0; s < 4; s++) {
        D_8010CBFC_awful_tower[s] = level[s];
        D_8010D3A8_awful_tower[s] = P32(objs[s]);
        AT(objs[s], 0x1C, float) = y[s];
    }
    minigame_coins_awful_tower_frame();
    D_8010CBFC_awful_tower[1] = -1;  // salta
    AT(objs[1], 0x1C, float) = 2500.0f;
    minigame_coins_awful_tower_frame();
}
static void reader_awful_tower(void) {
    // Lados: 0 cima (jugador 1, ganador), 1 aire desde la 9 a 2500 (jugador 3), 2 plataforma 9 a 2300 (jugador 0),
    // 3 plataforma 4 (jugador 2).
    static const int want[] = { 2, 10, 0, 3 };
    play_minigame(0x25, 1 << 1, awful_state);
    expect_bonus(want, "Awful Tower por plataforma y altura, también en el aire");
}

// Cheep Cheep Chase: atrapa al jugador 2 en el fotograma 3 y al 0 en el 6; 1 y 3 escapan (3 llega más lejos).
static void cheep_state(void) {
    int f, i;
    D_8010E364_cheep_cheep_chase = P32(racers);
    for (i = 0; i < 4; i++) {
        D_800EC598_minigame[i] = P32(objs[i]);
    }
    AT(objs[1], 0x20, float) = -6100.0f;
    AT(objs[3], 0x20, float) = -5900.0f;
    for (f = 1; f <= 8; f++) {
        if (f == 3) {
            racers[2 * 0x28 + 1] = 4;
        }
        if (f == 6) {
            racers[0 * 0x28 + 1] = 4;
        }
        minigame_coins_cheep_cheep_chase_frame();
    }
}
// Otra partida al revés: atrapa al 0 en el fotograma 2 y al 2 en el 5.
static void cheep_state_again(void) {
    int f;
    memset(racers, 0, sizeof racers);
    for (f = 1; f <= 8; f++) {
        if (f == 2) {
            racers[0 * 0x28 + 1] = 4;
        }
        if (f == 5) {
            racers[2 * 0x28 + 1] = 4;
        }
        minigame_coins_cheep_cheep_chase_frame();
    }
}
static void reader_cheep_cheep_chase(void) {
    static const int want[] = { 2, 10, 0, 3 }, again[] = { 0, 3, 0, 2 };
    play_minigame(0x26, 1 << 1, cheep_state);
    expect_bonus(want, "Cheep Cheep Chase: escapados por distancia, atrapados por orden");
    // Lo apuntado en la partida anterior no cuenta (al entrar se borra). Sin ganador: el que más lejos llega, 2.º.
    play_minigame(0x26, 0, cheep_state_again);
    expect_bonus(again, "Cheep Cheep Chase, otra partida sin ganador");
}

// Snowball Summit: el bloque i es del jugador 3 - i. Cae el jugador 0 en el fotograma 2 y los jugadores 1 y 3 a la
// vez en el 5; gana el 2.
static void snow_state(void) {
    int f, i;
    for (i = 0; i < 4; i++) {
        AT(D_8010F9B8_snowball_summit + i * 0x9C, 0x78, unsigned int) = P32(objs[i]);
        AT(objs[i], 0x4C, unsigned int) = 3u - i;
    }
    for (f = 1; f <= 7; f++) {
        if (f == 2) {
            AT(D_8010F9B8_snowball_summit + 3 * 0x9C, 0, unsigned int) = 90;  // jugador 0
        }
        if (f == 5) {
            AT(D_8010F9B8_snowball_summit + 2 * 0x9C, 0, unsigned int) = 90;  // jugador 1
            AT(D_8010F9B8_snowball_summit + 0 * 0x9C, 0, unsigned int) = 90;  // jugador 3
        }
        minigame_coins_snowball_summit_frame();
    }
}
static void reader_snowball_summit(void) {
    static const int want[] = { 0, 3, 10, 3 };
    play_minigame(0x28, 1 << 2, snow_state);
    expect_bonus(want, "Snowball Summit por orden de caída, con empate en el mismo fotograma");
}

// The Beat Goes On: el objeto i es del jugador (i + 2) % 4. Falla el jugador 3 en el fotograma 2 (estado 5, después
// 10) y los jugadores 0 y 1 a la vez en el 6; gana el 2.
static void beat_state(void) {
    int f, i;
    for (i = 0; i < 4; i++) {
        D_800EC598_minigame[i] = P32(objs[i]);
        AT(objs[i], 0x5C, unsigned int) = P32(datas[i]);
        AT(datas[i], 0x59, signed char) = (signed char)((i + 2) % 4);
        AT(objs[i], 0x4C, unsigned int) = 2;  // jugando
    }
    for (f = 1; f <= 9; f++) {
        if (f == 2) {
            AT(objs[1], 0x4C, unsigned int) = 5;  // jugador 3
        }
        if (f == 3) {
            AT(objs[1], 0x4C, unsigned int) = 10;
        }
        if (f == 6) {
            AT(objs[2], 0x4C, unsigned int) = 5;  // jugador 0
            AT(objs[3], 0x4C, unsigned int) = 5;  // jugador 1
        }
        minigame_coins_beat_goes_on_frame();
    }
}
static void reader_beat_goes_on(void) {
    static const int want[] = { 3, 3, 10, 0 };
    play_minigame(0x20, 1 << 2, beat_state);
    expect_bonus(want, "The Beat Goes On por orden de fallo, con empate en el mismo fotograma");
}

static void mpiq_state(void) {
    static const int right[] = { 1, 3, 2, 1 };
    memcpy(D_8010C9C8_mpiq, right, sizeof right);
}
static void reader_mpiq(void) {
    static const int want[] = { 2, 10, 3, 2 };
    play_minigame(0x21, 1 << 1, mpiq_state);
    expect_bonus(want, "M.P.I.Q. por aciertos");
}

// Curtain Call: el bloque i es del jugador 3 - i. Cae el jugador 2 en la ronda 0 y el 0 en la 1; ganan 1 y 3.
static void curtain_state(void) {
    int i;
    for (i = 0; i < 4; i++) {
        AT(D_8010B534_curtain_call + i * 0x84, 0, unsigned int) = P32(objs[i]);
        AT(objs[i], 0x4C, unsigned int) = 3u - i;
    }
    D_8010CEFE_curtain_call = 0;
    AT(D_8010B534_curtain_call + 1 * 0x84, 4, short) = 1;  // jugador 2
    minigame_coins_curtain_call_round();
    D_8010CEFE_curtain_call = 1;
    AT(D_8010B534_curtain_call + 3 * 0x84, 4, short) = 1;  // jugador 0
    minigame_coins_curtain_call_round();
    D_8010CEFE_curtain_call = 2;
    minigame_coins_curtain_call_round();
}
static void reader_curtain_call(void) {
    static const int want[] = { 2, 10, 0, 10 };
    play_minigame(0x22, (1 << 1) | (1 << 3), curtain_state);
    expect_bonus(want, "Curtain Call: 2 ganadores, después por la ronda en que cayeron");
}

static void water_state(void) {
    // Velocidad máxima que da el juego por puesto (ROM, D_8010A2E0): 40 el 1.º, 41, 42.5 y 45 el último.
    static const float place[] = { 42.5f, 40.0f, 45.0f, 41.0f };
    memcpy(D_8010A190_water_whirled, place, sizeof place);
}
static void reader_water_whirled(void) {
    static const int want[] = { 2, 10, 0, 3 };
    play_minigame(0x23, 1 << 1, water_state);
    expect_bonus(want, "Water Whirled por el puesto de la carrera");
}

// Fridged Bridges: el objeto i es del jugador i. Cada jugador construye 3 puentes con bloques de hielo y va al centro.
static unsigned int bridge_list[4];
static void bridge_player(int i, int state, int bridges, int block, float x, float z) {
    AT(objs[i], 0x5C, unsigned int) = P32(datas[i]);
    bridge_list[i] = P32(objs[i]);
    // La posición del objeto es otra mientras cae o lo llevan de vuelta: no debe contar.
    AT(objs[i], 0x18, float) = 5000.0f;
    AT(datas[i], 0, unsigned short) = (unsigned short)state;
    AT(datas[i], 2, short) = (short)i;
    AT(datas[i], 6, short) = 0;
    AT(datas[i], 0x24, unsigned short) = (unsigned short)bridges;
    AT(datas[i], 0x28, unsigned short) = (unsigned short)block;
    AT(datas[i], 0x5C, float) = x;
    AT(datas[i], 0x64, float) = z;
}
static void bridges_common(void) {
    int i;
    D_8010DA64_fridged_bridges = P32(bridge_list);
    for (i = 0; i < 4; i++) {
        D_8010DA00_fridged_bridges[i][0] = i & 1 ? 1300.0f : -1300.0f;
        D_8010DA00_fridged_bridges[i][1] = i & 2 ? 900.0f : -900.0f;
    }
}
// Llega el 2. El 1 está en el agua (estado 3) pero lleva 2 puentes; el 0 lleva 1 y el 3, en pie, ninguno.
static void bridges_progress(void) {
    bridges_common();
    bridge_player(0, 1, 1, 1, -300.0f, -200.0f);
    bridge_player(1, 3, 2, 0, 900.0f, -600.0f);
    bridge_player(2, 1, 3, 0, 0.0f, 0.0f);
    AT(datas[2], 6, short) = 1;
    bridge_player(3, 1, 0, 0, 300.0f, 200.0f);
}
// Sin ganador y todos con 1 puente. El 3 lleva el bloque y está más cerca del centro que el 0, que también lo lleva;
// el 1 y el 2 van a por él y el 2 está más cerca de los suyos.
static void bridges_same_count(void) {
    bridges_common();
    bridge_player(0, 1, 1, 1, -900.0f, -600.0f);
    bridge_player(1, 1, 1, 0, 300.0f, -200.0f);
    bridge_player(2, 2, 1, 0, -1200.0f, 800.0f);
    bridge_player(3, 1, 1, 1, 500.0f, 400.0f);
}
// Nadie lleva bloque: cuenta lo cerca que está cada uno de los suyos, no del centro. Orden: 2, 0, 3, 1.
static void bridges_fetching(void) {
    bridges_common();
    bridge_player(0, 1, 1, 0, -900.0f, -600.0f);
    bridge_player(1, 1, 1, 0, 100.0f, -100.0f);
    bridge_player(2, 1, 1, 0, -1200.0f, 800.0f);
    bridge_player(3, 1, 1, 0, 500.0f, 400.0f);
}
// Llegan el 0 y el 3 y el juego sortea el premio para el 3: el 0 es 2.º aunque el 1, sin llegar, esté más centrado.
static void bridges_two_arrive(void) {
    bridges_common();
    bridge_player(0, 1, 3, 0, 90.0f, 80.0f);
    AT(datas[0], 6, short) = 1;
    bridge_player(1, 1, 3, 0, 60.0f, 50.0f);
    bridge_player(2, 1, 2, 1, 200.0f, 200.0f);
    bridge_player(3, 1, 3, 0, 0.0f, 0.0f);
    AT(datas[3], 6, short) = 1;
}
static void reader_fridged_bridges(void) {
    static const int progress[] = { 2, 3, 10, 0 }, same[] = { 2, 0, 0, 3 }, fetching[] = { 2, 0, 3, 0 },
                     two[] = { 3, 2, 0, 10 };
    play_minigame(0x24, 1 << 2, bridges_progress);
    expect_bonus(progress, "Fridged Bridges por puentes; caer al agua no elimina");
    play_minigame(0x24, 0, bridges_same_count);
    expect_bonus(same, "Fridged Bridges con los mismos puentes: bloque y cercanía");
    play_minigame(0x24, 0, bridges_fetching);
    expect_bonus(fetching, "Fridged Bridges a por el bloque: cercanía a los suyos");
    play_minigame(0x24, 1 << 3, bridges_two_arrive);
    expect_bonus(two, "Fridged Bridges con dos en la meta");
}

// Treadmill Grill: cae el 3 en el fotograma 2 y el 1 en el 5; gana el 0, el 2 sigue (2.º).
static void treadmill_state(void) {
    int f;
    memset(D_8010AF84_treadmill_grill, 0, 4);
    for (f = 1; f <= 6; f++) {
        if (f == 2) {
            D_8010AF84_treadmill_grill[3] = 1;
        }
        if (f == 5) {
            D_8010AF84_treadmill_grill[1] = 1;
        }
        minigame_coins_treadmill_grill_frame();
    }
}
static void reader_treadmill_grill(void) {
    static const int want[] = { 10, 2, 3, 0 }, timeout[] = { 3, 0, 3, 0 };  // 2 empatados en 2.º: el siguiente, 4.º
    play_minigame(0x15, 1 << 0, treadmill_state);
    expect_bonus(want, "Treadmill Grill por orden de caída");
    play_minigame(0x15, 0, treadmill_state);  // se acaba el tiempo con 2 en pie: el juego no da ganador
    expect_bonus(timeout, "Treadmill Grill sin ganador");
}

// Toadstool Titan: el grupo g es del jugador (g + 1) % 4. Aplasta al grupo 0 (jugador 1) en el fotograma 2 y a los
// grupos 2 y 3 (jugadores 3 y 0) en el 4; gana el 2.
static void toadstool_state(void) {
    int f, g;
    memset(D_8010F616_toadstool_titan, 0, 4);
    for (g = 0; g < 4; g++) {
        D_8010F528_toadstool_titan[g * 0x10 + 1] = (unsigned char)((g + 1) % 4);
    }
    for (f = 1; f <= 6; f++) {
        for (g = 0; g < 4; g++) {
            if (D_8010F616_toadstool_titan[g] != 0 && D_8010F616_toadstool_titan[g] < 60) {
                D_8010F616_toadstool_titan[g]++;  // el juego lo cuenta hasta 60
            }
        }
        if (f == 2) {
            D_8010F616_toadstool_titan[0] = 1;
        }
        if (f == 4) {
            D_8010F616_toadstool_titan[2] = D_8010F616_toadstool_titan[3] = 1;
        }
        minigame_coins_toadstool_titan_frame();
    }
}
static void reader_toadstool_titan(void) {
    static const int want[] = { 3, 0, 10, 3 };
    play_minigame(0x16, 1 << 2, toadstool_state);
    expect_bonus(want, "Toadstool Titan por orden de aplastamiento");
}

// Aces High: avión i del jugador 3 - i. El jugador 0 cae en el fotograma 3; acaban 1 (vida 2), 2 (vida 1) y 3 (vida 1).
static unsigned int plane_list[4];
static void aces_state(void) {
    int f, i;
    D_8010DE68_aces_high = P32(plane_list);
    for (i = 0; i < 4; i++) {
        plane_list[i] = P32(objs[i]);
        AT(objs[i], 0x5C, unsigned int) = P32(datas[i]);
        AT(datas[i], 0, unsigned short) = 1;
        AT(datas[i], 2, unsigned short) = (unsigned short)(3 - i);
        AT(datas[i], 0x26, short) = 2;
    }
    AT(datas[1], 0x26, short) = 1;  // jugador 2
    AT(datas[0], 0x26, short) = 1;  // jugador 3
    for (f = 1; f <= 5; f++) {
        if (f == 3) {
            AT(datas[3], 0, unsigned short) = 4;  // jugador 0 derribado
            AT(datas[3], 0x26, short) = 0;
        }
        minigame_coins_aces_high_frame();
    }
}
static void reader_aces_high(void) {
    static const int want[] = { 0, 10, 3, 3 };
    play_minigame(0x17, 1 << 1, aces_state);
    expect_bonus(want, "Aces High: en vuelo por vida, después derribados");
}

// Bounce 'n' Trounce: objeto i del jugador i. Caen el 2 (fotograma 2) y el 0 (fotograma 4, estado 2 y después 3).
static unsigned int bounce_list[4];
static void bounce_state(void) {
    int f, i;
    D_8010AEDC_bounce_n_trounce = P32(bounce_list);
    for (i = 0; i < 4; i++) {
        bounce_list[i] = P32(objs[i]);
        AT(objs[i], 0x5C, unsigned int) = P32(datas[i]);
        AT(datas[i], 0, short) = (short)i;
        AT(datas[i], 2, unsigned short) = 1;
    }
    for (f = 1; f <= 6; f++) {
        if (f == 2) {
            AT(datas[2], 2, unsigned short) = 3;
        }
        if (f == 4) {
            AT(datas[0], 2, unsigned short) = 2;
        }
        if (f == 5) {
            AT(datas[0], 2, unsigned short) = 3;
        }
        minigame_coins_bounce_n_trounce_frame();
    }
}
static void reader_bounce_n_trounce(void) {
    static const int want[] = { 2, 3, 0, 10 };
    play_minigame(0x18, 1 << 3, bounce_state);
    expect_bonus(want, "Bounce 'n' Trounce por orden de caída");
}

// Ice Rink Risk: choca el 1 en el fotograma 3; siguen 0, 2 y 3, que ganan los tres.
static void ice_state(void) {
    int f, i;
    for (i = 0; i < 4; i++) {
        D_801085FC_ice_rink_risk[i] = 1;
    }
    for (f = 1; f <= 5; f++) {
        if (f == 3) {
            D_801085FC_ice_rink_risk[1] = 0;
        }
        minigame_coins_ice_rink_risk_frame();
    }
}
static void reader_ice_rink_risk(void) {
    static const int want[] = { 10, 0, 10, 10 };
    play_minigame(0x19, (1 << 0) | (1 << 2) | (1 << 3), ice_state);
    expect_bonus(want, "Ice Rink Risk: 3 ganadores y el otro 4.º");
}

// Mario's Puzzle Party: se llena el tablero del 3 y luego, a la vez, los del 0 (40 puntos) y 2 (55); el 1 gana.
static void puzzle_state(void) {
    static const int points[] = { 40, 120, 55, 90 };
    memcpy(D_80116128_marios_puzzle_party, points, sizeof points);
    memset(D_80116168_marios_puzzle_party, 0, sizeof D_80116168_marios_puzzle_party);
    minigame_coins_marios_puzzle_party_step();
    D_80116168_marios_puzzle_party[3] = 1;
    minigame_coins_marios_puzzle_party_step();
    minigame_coins_marios_puzzle_party_step();
    D_80116168_marios_puzzle_party[0] = D_80116168_marios_puzzle_party[2] = 1;
    minigame_coins_marios_puzzle_party_step();
}
static void reader_marios_puzzle_party(void) {
    static const int want[] = { 2, 10, 3, 0 };  // el primero en llenarse (3), último
    play_minigame(0x1F, 1 << 1, puzzle_state);
    expect_bonus(want, "Puzzle Party: llenos por orden y, a la vez, por puntos");
}

// Parasol Plummet: sin ganador en el juego; cada uno cobra lo que recoge, como en el original.
static void parasol_state(void) {
    *game_coin(0) = 6;
    *game_coin(1) = 11;
    *game_coin(2) = 6;
    *game_coin(3) = 0;
}
static void reader_parasol_plummet(void) {
    static const int none[] = { 0, 0, 0, 0 };
    play_minigame(0x1C, 0, parasol_state);
    expect_bonus(none, "Parasol Plummet sin premio por puesto");
    CHECK(paid(0) == 6 && paid(1) == 11 && paid(2) == 6 && paid(3) == 0,
          "Parasol Plummet: cada uno cobra lo recogido: %d %d %d %d", paid(0), paid(1), paid(2), paid(3));
}

// La práctica es el mismo overlay: lo que se apuntó en ella no debe contar si la partida no da orden.
static void practice_does_not_leak(void) {
    static const int tied[] = { 10, 3, 3, 3 };
    setup_places(0x2C);
    enter_minigame(0x2C);
    raceway_state();
    omovl = 0x2C;
    minigame_coins_on_overlay_change(OVL_INST, 0, 0);  // sale de la práctica
    enter_minigame(0x2C);
    memset(D_80111AF0_rockin_raceway, 0xFF, sizeof D_80111AF0_rockin_raceway);  // orden no válido
    *bonus_coin(0) = 10;
    leave_and_pay(0x2C);
    expect_bonus(tied, "orden de la práctica olvidado");
}

// Notas y ganadores al azar (Rockin' Raceway guarda una nota por jugador), comparados con un reparto hecho de otra
// forma: se ordena a los que no ganaron y los empatados comparten el mejor puesto.
static void random_places(void) {
    static const int kPrize[4] = { 10, 3, 2, 0 };
    unsigned seed = 4242;
    int round, bad = 0;
#define RND(n) ((int)((seed = seed * 1103515245u + 12345u) >> 16) % (n))
    for (round = 0; round < 5000; round++) {
        int score[4], win[4], want[4], p, q, winners = 0, collected[4];
        clear_minigame_memory();
        setup_places(OVL_UNKNOWN);
        for (p = 0; p < 4; p++) {
            score[p] = RND(4);
            win[p] = RND(3) == 0;
            winners += win[p];
            collected[p] = RND(8);
        }
        setup_places(0x21);  // M.P.I.Q.: respuestas acertadas
        enter_minigame(0x21);
        for (p = 0; p < 4; p++) {
            D_8010C9C8_mpiq[p] = score[p];
            *game_coin(p) = (short)collected[p];
            *bonus_coin(p) = win[p] ? 10 : 0;
        }
        for (p = 0; p < 4; p++) {
            int ahead = winners ? winners : 1;
            for (q = 0; q < 4; q++) {
                ahead += !win[q] && score[q] > score[p];
            }
            want[p] = win[p] ? 10 : ahead < 4 ? kPrize[ahead] : 0;
        }
        leave_and_pay(0x21);
        for (p = 0; p < 4; p++) {
            bad += *bonus_coin(p) != want[p] || *game_coin(p) != collected[p];
        }
    }
#undef RND
    CHECK(bad == 0, "%d premios mal en 5000 repartos al azar", bad);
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
    RUN(places_unknown_order);
    RUN(places_keeps_collected_coins_and_multiplies);
    RUN(out_of_the_box);
    RUN(places_off_and_other_types);
    clear_minigame_memory();
    RUN(reader_chip_shot);
    RUN(reader_messy_memory);
    RUN(reader_picture_imperfect);
    RUN(reader_pipe_cleaners);
    RUN(reader_rockin_raceway);
    clear_minigame_memory();
    RUN(reader_awful_tower);
    clear_minigame_memory();
    RUN(reader_cheep_cheep_chase);
    clear_minigame_memory();
    RUN(reader_snowball_summit);
    clear_minigame_memory();
    RUN(reader_beat_goes_on);
    RUN(reader_mpiq);
    clear_minigame_memory();
    RUN(reader_curtain_call);
    RUN(reader_water_whirled);
    clear_minigame_memory();
    RUN(reader_fridged_bridges);
    clear_minigame_memory();
    RUN(reader_treadmill_grill);
    RUN(reader_toadstool_titan);
    clear_minigame_memory();
    RUN(reader_aces_high);
    clear_minigame_memory();
    RUN(reader_bounce_n_trounce);
    RUN(reader_ice_rink_risk);
    RUN(reader_marios_puzzle_party);
    RUN(reader_parasol_plummet);
    RUN(practice_does_not_leak);
    RUN(random_places);
    return harness_done("minigame_coins");
}
