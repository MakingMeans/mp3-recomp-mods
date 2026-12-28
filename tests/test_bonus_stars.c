// Pruebas de bonus_stars: los contadores nuevos (counters.c) y la ceremonia que reemplaza a func_80108378_boardresult
// (ceremony.c). Las funciones del juego que usa la ceremonia apuntan lo que se les pide (mensajes, ganadores,
// movimientos) para comparar con lo que hace la función original (3B9670.c de la decompilación).
#include "harness.h"

#define PLAYER_SIZE 0x38
unsigned char GwPlayer[PLAYER_SIZE * 5];
unsigned char GwSystem[0x100];
int mbWalkNum;
unsigned char D_800A6D44_main[0x14 * 120];

static int boardFlags[32];
int GWBoardFlagCheck(int flag) { return boardFlags[flag & 31]; }
void GWBoardFlagSet(int flag) { boardFlags[flag & 31] = 1; }

// ---- Contadores (counters.c) ----
void bonus_on_board_init(void);
void bonus_after_board_init(void);
void bonus_on_space_event(short space, short type);
void bonus_shop_enter_MB1Ev_ShopMasu(void);
void bonus_shop_exit_MB1Ev_ShopMasu(void);
void bonus_shop_enter_func_8010C9EC_w06(void);
void bonus_on_coin_take(int playerNo, int amount, int arg2);
void bonus_on_coin_add(int playerNo, int amount);
void bonus_on_minigame_results(void);
void bonus_on_battle_split(void);
int bonus_dice_total(int player);
int bonus_items_used(int player);
int bonus_shop_spent(int player);
int bonus_coins_gained(int player);
int bonus_minigame_wins(int player);

// ---- Lo que usa la ceremonia (ceremony.c) ----
void func_80108378_boardresult(int arg0);

static int nextHandle = 100;
int func_800D8010_name_81(int model, int arg1) { log_add("fx_create %d", nextHandle); return nextHandle++; }
void func_800D8F0C_name_81(int obj) { log_add("fx_hide %d", obj); }
void func_800D8F3C_name_81(int obj) { log_add("fx_kill %d", obj); }
void HuPrcVSleep(void) {}
static int processes;
void *HuPrcCurrentGet(void) { return &processes; }
void HuPrcChildLink(void *parent, void *child) {}
void HuPrcChildWait(void) { log_add("wait"); }
int func_8000CED8_main(int file, int arg1) { return 7; }
void func_8000CD00_main(short handle, float a, float b, float c) {}
void func_800138EC_main(short handle, int a, int b) {}
void func_8000D044_main(short handle) { log_add("snd_kill %d", handle); }

static void log_msg(const char *kind, int msg) {
    const char *t = msg_text(msg);
    if (t) {
        char esc[400];
        text_escape(t, esc, sizeof esc);
        log_add("%s text %s", kind, esc);
    } else {
        log_add("%s 0x%04X", kind, msg);
    }
}

// Copia de cada texto propio en el momento de la llamada (el mod reutiliza los mismos búferes).
#define MAX_TEXTS 64
static char texts[MAX_TEXTS][220];
static int textInserts[MAX_TEXTS];
static int ntexts;

static void keep_text(int msg, int inserts) {
    const char *t = msg_text(msg);
    if (t && ntexts < MAX_TEXTS) {
        snprintf(texts[ntexts], sizeof texts[0], "%s", t);
        textInserts[ntexts++] = inserts;
    }
}

void func_800EB164_name_81(short portrait, int msg) {
    log_msg("say", msg);
    keep_text(msg, -1);
}

void func_800EB4DC_name_81(short portrait, int msg, int ins1, int ins2, int ins3, int ins4, int ins5) {
    int n = (ins1 != 0) + (ins2 != 0) + (ins3 != 0) + (ins4 != 0);
    log_msg("win", msg);
    log_add("names %X %X %X %X", ins1, ins2, ins3, ins4);
    keep_text(msg, n);
}

void func_800EB278_name_81(void) {}
void func_800EB29C_name_81(void) {}

static unsigned char moveDummy[16];
void *func_800EBF2C_name_81(void *pos, void *target, void *pos2, int frames) {
    log_add("move %p %p %d", pos, target, frames);
    return moveDummy;
}

// Nombre de cada personaje: el mensaje 0x1C00 + chr (tabla leída de la ROM US).
unsigned int D_801011FC_name_81[9] = { 1, 0x1C00, 0x1C01, 0x1C02, 0x1C03, 0x1C04, 0x1C05, 0x1C06, 0x1C07 };
static const int kNameLen[8] = { 5, 5, 5, 5, 5, 2, 7, 5 };  // MARIO LUIGI PEACH YOSHI WARIO DK WALUIGI DAISY

void func_80106968_boardresult(short a, short b) { log_add("host %d %d", a, b); }
void func_80107F84_boardresult(unsigned char *winners) {
    log_add("award %d%d%d%d", winners[0], winners[1], winners[2], winners[3]);
}

int D_8010EBA0_boardresult[4];
short D_8010EBB0_boardresult[4];
unsigned char *D_8010EB70_boardresult;
short D_8010EB78_boardresult = 1, D_8010EB7C_boardresult = 2, D_8010EB7E_boardresult = 3;
unsigned char D_8010E408_boardresult[16], D_8010E414_boardresult[16], D_8010E534_boardresult[4 * 12];
unsigned char *D_8010E8F8_boardresult[4];
unsigned char *D_8010EB38_boardresult[4];
unsigned char *D_8010EB60_boardresult[4];

// Objetos falsos con la forma que lee el mod: anfitrión (Object +0x3C -> omObjData, +0x40 -> modelo) y jugadores
// (+0x24 -> objeto con la posición en +0x0C).
static unsigned char hostObj[0x60], hostData[0x60], playerObj[4][0x40], playerModel[4][0x20], starObj[4][0x20];
static unsigned char paths[4][4 * 12];
static short hostModel[1] = { 42 };

static void put_ptr(unsigned char *at, void *p) { memcpy(at, &p, sizeof p); }

static void setup_objects(void) {
    int i;
    D_8010EB70_boardresult = hostObj;
    put_ptr(hostObj + 0x3C, hostData);
    put_ptr(hostData + 0x40, hostModel);
    for (i = 0; i < 4; i++) {
        D_8010EB38_boardresult[i] = playerObj[i];
        put_ptr(playerObj[i] + 0x24, playerModel[i]);
        D_8010EB60_boardresult[i] = starObj[i];
        D_8010E8F8_boardresult[i] = paths[i];
    }
}

// ---- Datos de los jugadores ----
static unsigned char *pl(int p) { return GwPlayer + p * PLAYER_SIZE; }
static short *s16_at(int p, int off) { return (short *)(pl(p) + off); }

static void new_game(void) {
    int i;
    memset(GwPlayer, 0, sizeof GwPlayer);
    memset(GwSystem, 0, sizeof GwSystem);
    memset(boardFlags, 0, sizeof boardFlags);
    GwSystem[0x02] = 20;  // turnos
    for (i = 0; i < 4; i++) {
        pl(i)[0x03] = (unsigned char)i;  // Mario, Luigi, Peach, Yoshi
    }
    cfg_reset();
    bonus_on_board_init();
    bonus_after_board_init();
    log_reset();
    ntexts = 0;
}

static void minigame(int type, const short *gameCoin, const short *bonusCoin) {
    int i;
    GwSystem[0x10] = 7;
    D_800A6D44_main[6 * 0x14] = (unsigned char)type;
    for (i = 0; i < 4; i++) {
        *s16_at(i, 0x06) = gameCoin[i];
        *s16_at(i, 0x08) = bonusCoin[i];
    }
    bonus_on_minigame_results();
    for (i = 0; i < 4; i++) {
        *s16_at(i, 0x06) = *s16_at(i, 0x08) = 0;
    }
}

static void roll(int player, int spaces) {
    GwSystem[0x0F] = (unsigned char)player;
    mbWalkNum = spaces;
    bonus_on_space_event(0, 9);
}

// ================= Contadores =================

static void dice_totals(void) {
    new_game();
    roll(0, 6);
    roll(1, 10);
    roll(0, 3);
    roll(2, 0);  // sin tirada (mbWalkNum 0): no cuenta
    CHECK(bonus_dice_total(0) == 9 && bonus_dice_total(1) == 10, "totales %d y %d", bonus_dice_total(0),
          bonus_dice_total(1));
    CHECK(pl(0)[0x35] == 4 && pl(1)[0x35] == 5, "duelNo guarda la mitad: %d y %d", pl(0)[0x35], pl(1)[0x35]);
    // Partida retomada: el flag 1 está encendido y duelNo viene de la partida guardada.
    boardFlags[1] = 1;
    pl(0)[0x35] = 20;
    bonus_on_board_init();
    CHECK(bonus_dice_total(0) == 40, "partida retomada: total %d (se reconstruye desde duelNo = 20)", bonus_dice_total(0));
}

// Empieza un turno como MBMain: apaga el bit de objeto usado y llama al evento -4.
static void turn_start(int player) {
    GwSystem[0x0F] = (unsigned char)player;
    *(unsigned short *)(GwSystem + 0x50) &= (unsigned short)~1;
    bonus_on_space_event(-4, 7);
}

static void use_item(void) { *(unsigned short *)(GwSystem + 0x50) |= 1; }

static void items_used(void) {
    new_game();
    turn_start(2);
    use_item();
    CHECK(bonus_items_used(2) == 0, "se cuenta en la tirada, no antes: %d", bonus_items_used(2));
    roll(2, 5);
    bonus_on_space_event(12, 1);
    bonus_on_space_event(12, 3);
    CHECK(bonus_items_used(2) == 1, "un objeto y una tirada: %d (debe ser 1)", bonus_items_used(2));
    roll(2, 4);  // segunda tirada en el mismo turno (evento ? de Woody Woods): el objeto es el mismo
    CHECK(bonus_items_used(2) == 1, "dos tiradas con un solo objeto: %d (debe ser 1)", bonus_items_used(2));

    turn_start(3);  // sin objeto, o menú cancelado: el juego deja el bit apagado
    roll(3, 6);
    CHECK(bonus_items_used(3) == 0, "turno sin objeto: %d (debe ser 0)", bonus_items_used(3));

    turn_start(2);
    use_item();
    roll(2, 3);
    CHECK(bonus_items_used(2) == 2, "otro objeto en otro turno: %d (debe ser 2)", bonus_items_used(2));
    turn_start(1);  // dos jugadores seguidos que usan objeto
    use_item();
    roll(1, 3);
    CHECK(bonus_items_used(1) == 1 && bonus_items_used(2) == 2, "jugador siguiente: %d y %d (deben ser 1 y 2)",
          bonus_items_used(1), bonus_items_used(2));
}

static void shop_spending(void) {
    new_game();
    bonus_shop_enter_MB1Ev_ShopMasu();
    bonus_on_coin_take(1, -10, 1);
    bonus_on_coin_take(1, -5, 1);  // segundo cobro en la misma visita
    bonus_shop_exit_MB1Ev_ShopMasu();
    bonus_on_coin_take(1, -3, 1);  // fuera de la tienda (casilla roja)
    bonus_shop_enter_func_8010C9EC_w06();
    bonus_on_coin_take(1, 7, 1);  // no es un pago
    CHECK(bonus_shop_spent(1) == 10, "gastado en tiendas: %d (debe ser 10)", bonus_shop_spent(1));
}

static void coins_gained(void) {
    static const short g[4] = { 5, 0, 0, 0 }, b[4] = { 10, 0, 0, 0 }, item[4] = { 3, 0, 0, 0 };
    new_game();
    GwSystem[0x0F] = 3;
    bonus_on_coin_add(-1, 3);  // -1: jugador del turno
    bonus_on_coin_add(3, -2);
    minigame(0, g, b);
    minigame(5, g, item);  // minijuego de objeto (tipo 5 en la ROM): no cuenta
    minigame(3, g, item);  // batalla: tiene su propia pantalla
    CHECK(bonus_coins_gained(3) == 3, "jugador 3: %d (debe ser 3)", bonus_coins_gained(3));
    CHECK(bonus_coins_gained(0) == 15, "jugador 0: %d (debe ser 5 + 10 del minijuego)", bonus_coins_gained(0));
}

// Batalla: func_801060A4_mgresultbattle deja en gameCoin la parte del bote de cada uno (y en bonusCoin, el puesto);
// después la pantalla la suma directamente a las monedas y llama a MBPlayerCoinAdd(jugador, 0).
static void battle_winnings(void) {
    static const short share[4] = { 12, 6, 0, 0 }, place[4] = { 0, 1, 2, 2 };
    int i;
    new_game();
    for (i = 0; i < 4; i++) {
        *s16_at(i, 0x06) = share[i];
        *s16_at(i, 0x08) = place[i];
    }
    bonus_on_battle_split();
    for (i = 0; i < 4; i++) {
        bonus_on_coin_add(i, 0);
    }
    CHECK(bonus_coins_gained(0) == 12 && bonus_coins_gained(1) == 6 && bonus_coins_gained(2) == 0,
          "lo ganado en una batalla: %d, %d, %d (deben ser 12, 6 y 0)", bonus_coins_gained(0), bonus_coins_gained(1),
          bonus_coins_gained(2));
    CHECK(bonus_minigame_wins(0) == 0, "una batalla no cuenta para Champion: %d", bonus_minigame_wins(0));
}

static void minigame_wins(void) {
    static const short none[4] = { 0, 0, 0, 0 };
    static const short win1[4] = { 0, 10, 0, 0 };    // 4P sin monedas que recoger: gana el jugador 1
    static const short win03[4] = { 10, 0, 0, 10 };  // 2v2: gana la pareja 0 y 3
    static const short coins[4] = { 12, 3, 0, 0 };
    static const short win0[4] = { 10, 0, 0, 0 };  // 4P de recoger monedas: gana el 0
    new_game();
    minigame(0, none, win1);
    minigame(2, none, win03);
    minigame(0, coins, win0);
    CHECK(bonus_minigame_wins(1) == 1, "el ganador de un 4P sin monedas recogidas: %d victorias (debe ser 1)",
          bonus_minigame_wins(1));
    CHECK(bonus_minigame_wins(0) == 2 && bonus_minigame_wins(3) == 1, "2v2 y 4P de monedas: %d y %d (deben ser 2 y 1)",
          bonus_minigame_wins(0), bonus_minigame_wins(3));
    CHECK(bonus_minigame_wins(2) == 0, "el que no ganó ninguno: %d", bonus_minigame_wins(2));
}

static void force_bonus_option(void) {
    new_game();  // opción por defecto: Sí
    CHECK(boardFlags[0xF] == 1, "Forzar BONUS = Sí debe encender el flag de tablero 0xF");
    memset(boardFlags, 0, sizeof boardFlags);
    cfg_set("force_bonus", 0);
    bonus_after_board_init();
    CHECK(boardFlags[0xF] == 0, "Forzar BONUS = No no debe tocar el flag");
}

// ================= Ceremonia =================

static void run_ceremony(void) {
    setup_objects();
    log_reset();
    ntexts = 0;
    func_80108378_boardresult(0);
}

// Secuencia de mensajes ("say"/"win"/"award") tal como quedó en el registro.
static int seq_matches(const char **want, int n) {
    int i, k = 0, ok = 1;
    for (i = 0; i < log_count() && k < n; i++) {
        const char *e = log_get(i);
        if (strncmp(e, "say ", 4) && strncmp(e, "win ", 4) && strncmp(e, "award ", 6) && strncmp(e, "names ", 6)) {
            continue;
        }
        if (strcmp(e, want[k]) != 0) {
            printf("      paso %d: \"%s\", se esperaba \"%s\"\n", k, e, want[k]);
            ok = 0;
        }
        k++;
    }
    if (k != n) {
        printf("      solo hubo %d de %d pasos\n", k, n);
        ok = 0;
    }
    return ok;
}

static void classic_like_original(void) {
    // Mini-Game: gana 0. Coin: empate de 1 y 2. Happening: empate de los 4 (nadie).
    static const char *want[] = {
        "say 0x1402",
        "say 0x1403", "win 0x1404", "names 1C00 0 0 0", "award 1000",
        "say 0x1408", "win 0x140A", "names 1C01 1C02 0 0", "award 0110",
        "say 0x140D", "win 0x1411", "names 1C00 1C01 1C02 1C03",
    };
    new_game();
    cfg_set("mode", 2);
    *s16_at(0, 0x28) = 40;
    *s16_at(1, 0x28) = 20;
    *s16_at(1, 0x2A) = *s16_at(2, 0x2A) = 60;
    run_ceremony();
    CHECK(seq_matches(want, (int)(sizeof want / sizeof want[0])), "modo Clásicas distinto de la ceremonia original");
    CHECK(log_find("award", log_find("say 0x140D", 0)) < 0, "con empate de 4 no se entrega estrella");
}

static void effects_created_and_removed(void) {
    int i, created = 0, killed = 0, sounds = 0;
    new_game();
    cfg_set("mode", 2);
    run_ceremony();
    for (i = 0; i < log_count(); i++) {
        created += strncmp(log_get(i), "fx_create", 9) == 0;
        killed += strncmp(log_get(i), "fx_kill", 7) == 0;
        sounds += strncmp(log_get(i), "snd_kill", 8) == 0;
    }
    CHECK(created == 4 && killed == 4 && sounds == 4, "efectos: %d creados, %d quitados, %d sonidos quitados", created,
          killed, sounds);
}

// Estrella entregada en cada "win": se reconoce por el mensaje del juego o por el nombre en el texto propio.
static const char *kStarNames[12] = { "Mini=Game Star", "Coin Star", "Happening Star", "Bowser Star", "Unlucky Star",
                                      "Running Star", "Slow Star", "Item Star", "Shopping Star", "Rich Star",
                                      "Champion Star", "Lucky Star" };

static int star_of_win(const char *e) {
    int s;
    unsigned id;
    if (sscanf(e, "win 0x%X", &id) == 1) {
        return id < 0x1408 ? 0 : id < 0x140D ? 1 : 2;
    }
    for (s = 11; s >= 0; s--) {
        if (strstr(e, kStarNames[s])) {
            return s;
        }
    }
    return -1;
}

static int stars_given(int *out) {
    int i, n = 0;
    for (i = 0; i < log_count() && n < 4; i++) {
        if (strncmp(log_get(i), "win ", 4) == 0) {
            out[n++] = star_of_win(log_get(i));
        }
    }
    return n;
}

static void random_mode(void) {
    int seed, turns, poolOpt, n, i, j, ok = 1, seen[12] = { 0 };
    int stars[4];
    for (poolOpt = 0; poolOpt < 2; poolOpt++) {
        for (turns = 20; turns <= 35; turns += 15) {
            for (seed = 0; seed < 300; seed++) {
                new_game();
                GwSystem[0x02] = (unsigned char)turns;
                cfg_set("pool", (unsigned)poolOpt);
                rng_seed((unsigned)seed * 7919u + 1u);
                run_ceremony();
                n = stars_given(stars);
                if (n != (turns >= 30 ? 3 : 2)) {
                    ok = 0;
                    printf("      %d turnos: %d estrellas\n", turns, n);
                }
                for (i = 0; i < n; i++) {
                    if (stars[i] < 0) {
                        ok = 0;
                        printf("      estrella desconocida\n");
                        continue;
                    }
                    seen[stars[i]] = 1;
                    for (j = 0; j < i; j++) {
                        if (stars[j] == stars[i]) {
                            ok = 0;
                            printf("      estrella repetida: %s\n", kStarNames[stars[i]]);
                        }
                    }
                    if (poolOpt == 1 && (stars[i] == 7 || stars[i] == 8 || stars[i] == 9 || stars[i] == 10)) {
                        ok = 0;
                        printf("      \"Sin las de memoria\" entregó %s\n", kStarNames[stars[i]]);
                    }
                }
            }
        }
    }
    CHECK(ok, "modo Aleatorio");
    for (i = 0; i < 12; i++) {
        CHECK(seen[i], "en 1200 ceremonias nunca salió %s", kStarNames[i]);
    }
}

static void chosen_mode(void) {
    int stars[4], n;
    new_game();
    cfg_set("mode", 1);
    cfg_set("count", 2);  // Siempre 3
    cfg_set("star1", 3);  // Bowser
    cfg_set("star2", 3);  // repetida
    cfg_set("star3", 11);  // Lucky
    run_ceremony();
    n = stars_given(stars);
    CHECK(n == 2 && stars[0] == 3 && stars[1] == 11, "Elegidas Bowser, Bowser, Lucky: %d estrellas (%d, %d)", n, stars[0],
          n > 1 ? stars[1] : -1);
}

// Ganador de una sola estrella: modo Elegidas con star1 = star2 y "Siempre 2". "nadie" si hubo empate de 4.
static const char *winner_of(int star) {
    int i;
    cfg_set("mode", 1);
    cfg_set("count", 1);
    cfg_set("star1", (unsigned)star);
    cfg_set("star2", (unsigned)star);
    run_ceremony();
    i = log_find("award", 0);
    return i >= 0 ? log_get(i) : "nadie";
}

static void each_star_picks_the_right_player(void) {
    static const short none[4] = { 0, 0, 0, 0 }, win2[4] = { 0, 0, 10, 0 };
    unsigned char lucky = 6;  // 6 % 4 = 2
    new_game();
    pl(1)[0x30] = 3;  // Bowser
    pl(3)[0x2D] = 5;  // rojas
    turn_start(0);
    roll(0, 30);
    turn_start(1);
    roll(1, 10);
    turn_start(2);
    use_item();
    roll(2, 12);
    turn_start(3);
    roll(3, 20);
    bonus_shop_enter_MB1Ev_ShopMasu();
    bonus_on_coin_take(3, -15, 1);
    bonus_on_coin_add(1, 40);
    minigame(0, none, win2);
    CHECK(strcmp(winner_of(3), "award 0100") == 0, "Bowser: %s", winner_of(3));
    CHECK(strcmp(winner_of(4), "award 0001") == 0, "Unlucky: %s", winner_of(4));
    CHECK(strcmp(winner_of(5), "award 1000") == 0, "Running: %s", winner_of(5));
    CHECK(strcmp(winner_of(6), "award 0100") == 0, "Slow: %s", winner_of(6));
    CHECK(strcmp(winner_of(7), "award 0010") == 0, "Item: %s", winner_of(7));
    CHECK(strcmp(winner_of(8), "award 0001") == 0, "Shopping: %s", winner_of(8));
    CHECK(strcmp(winner_of(9), "award 0100") == 0, "Rich: %s", winner_of(9));
    CHECK(strcmp(winner_of(10), "award 0010") == 0, "Champion (ganó el único minijuego el jugador 2): %s",
          winner_of(10));
    rng_queue(&lucky, 1);
    CHECK(strcmp(winner_of(11), "award 0010") == 0, "Lucky con rand8 = 6: %s", winner_of(11));
}

static void moves_match_original(void) {
    char a[64], b[64];
    int first, second;
    new_game();
    // Un ganador: se mueven su personaje y su estrella al punto 0 del camino de 1 ganador, y después a su sitio.
    pl(2)[0x30] = 1;
    winner_of(3);
    snprintf(a, sizeof a, "move %p %p 20", (void *)(playerModel[2] + 0xC), (void *)paths[1]);
    snprintf(b, sizeof b, "move %p %p 20", (void *)(starObj[1] + 0xC), (void *)paths[1]);
    first = log_find(a, 0);
    second = log_find(b, 0);
    CHECK(first >= 0 && second == first + 1, "movimientos hacia el camino de 1 ganador");
    snprintf(a, sizeof a, "move %p %p 10", (void *)(playerModel[2] + 0xC), (void *)(D_8010E534_boardresult + 2 * 12));
    CHECK(log_find(a, second) > second, "vuelta del ganador a su sitio");
    // Tres ganadores: el anfitrión se aparta (D_8010E414) y vuelve (D_8010E408).
    pl(0)[0x30] = pl(1)[0x30] = 1;
    winner_of(3);
    snprintf(a, sizeof a, "move %p %p 10", (void *)(hostObj + 0xC), (void *)D_8010E414_boardresult);
    snprintf(b, sizeof b, "move %p %p 10", (void *)(hostObj + 0xC), (void *)D_8010E408_boardresult);
    CHECK(log_find(a, 0) >= 0 && log_find(b, 0) > log_find(a, 0), "con 3 ganadores el anfitrión se aparta y vuelve");
}

// ---- Textos propios ----
// Las líneas de los diálogos del propio juego en el tablero llegan a 44 caracteres (banco 0x0C); las de la
// ceremonia original, a 29. Se mide con el nombre más largo (WALUIGI) en cada inserción.
#define MAX_LINE 44
#define MAX_LINES 5

static void check_text(const char *t, int inserts) {
    int lines = 1, width = 0, widest = 0, hl = 0, ins = 0, maxIns = 0;
    size_t n = strlen(t);
    const unsigned char *p;
    char esc[400];
    text_escape(t, esc, sizeof esc);
    CHECK(t[0] == 0x0B, "no empieza con 0x0B: %s", esc);
    CHECK(n >= 2 && (unsigned char)t[n - 2] == 0x19 && (unsigned char)t[n - 1] == 0xFF,
          "no termina con 0x19 0xFF (¿texto cortado?): %s", esc);
    CHECK(n < 199, "llena el búfer de 200 (se cortaría): %s", esc);
    for (p = (const unsigned char *)t; *p; p++) {
        if (*p == 0x0A) {
            lines++;
            width = 0;
        } else if (*p >= 0x11 && *p <= 0x14) {
            width += kNameLen[6];
            ins++;
            if (*p - 0x10 > maxIns) {
                maxIns = *p - 0x10;
            }
        } else if (*p == 0x0F) {
            CHECK(!hl, "resaltado abierto dos veces: %s", esc);
            hl = 1;
        } else if (*p == 0x16) {
            CHECK(hl && p[1] == 0x19, "cierre de resaltado sin abrir o sin 0x19: %s", esc);
            hl = 0;
        } else if ((*p >= 0x20 && *p < 0x7F) || *p == 0x82 || *p == 0x85 || *p == 0xC2 || *p == 0xC3) {
            width++;
        }
        if (width > widest) {
            widest = width;
        }
    }
    CHECK(!hl, "resaltado sin cerrar: %s", esc);
    CHECK(lines <= MAX_LINES, "%d líneas: %s", lines, esc);
    CHECK(widest <= MAX_LINE, "línea de %d caracteres con WALUIGI: %s", widest, esc);
    if (inserts >= 0) {
        CHECK(maxIns == inserts && ins == inserts, "usa %d nombres y se le pasan %d: %s", ins, inserts, esc);
    }
}

static void custom_texts(void) {
    int star, tie, i, k, checked = 0;
    for (star = 0; star < 12; star++) {
        for (tie = 1; tie <= 4; tie++) {
            new_game();
            for (i = 0; i < 4; i++) {
                pl(i)[0x03] = (unsigned char)(i == 0 ? 6 : i);  // Waluigi entre ellos
            }
            for (i = 0; i < tie; i++) {
                pl(i)[0x30] = pl(i)[0x2D] = pl(i)[0x2C] = 1;
                *s16_at(i, 0x28) = *s16_at(i, 0x2A) = 10;
                roll(i, 5);
                bonus_on_coin_add(i, 5);
            }
            cfg_set("mode", 1);
            cfg_set("count", 2);
            cfg_set("star1", (unsigned)star);
            cfg_set("star2", (unsigned)(star == 0 ? 1 : 0));  // también sale en segundo lugar
            cfg_set("star3", (unsigned)star);
            run_ceremony();
            for (k = 0; k < ntexts; k++) {
                check_text(texts[k], textInserts[k] < 0 ? -1 : (textInserts[k] == 4 ? 0 : textInserts[k]));
                checked++;
            }
        }
    }
    CHECK(checked > 40, "solo se revisaron %d textos", checked);
}

// Partidas al azar de 20 a 50 turnos, comparadas con una cuenta aparte. A mitad de algunas se guarda y se retoma: los
// dados siguen (se guardan de dos en dos) y los contadores de memoria vuelven a cero.
static void random_games(void) {
    unsigned seed = 31;
    int game, bad[5] = { 0 }, i, p;
#define RND(n) ((int)((seed = seed * 1103515245u + 12345u) >> 16) % (n))
    for (game = 0; game < 200; game++) {
        int dice[4] = { 0 }, items[4] = { 0 }, spent[4] = { 0 }, rich[4] = { 0 }, wins[4] = { 0 };
        int turns = 20 + RND(31), turn, resumeAt = RND(2) ? RND(turns) : -1, slack = 0;
        new_game();
        for (turn = 0; turn < turns; turn++) {
            short g[4], b[4];
            int type = RND(5);
            for (p = 0; p < 4; p++) {
                int rolls = 1 + (RND(20) == 0), used = RND(3) == 0, k;
                turn_start(p);
                if (used) {
                    use_item();
                    items[p]++;
                }
                for (k = 0; k < rolls; k++) {
                    int n = 1 + RND(10);
                    roll(p, n);
                    dice[p] += n;
                    bonus_on_space_event(3, 8);
                    if (RND(4) == 0) {  // tienda de paso: una compra, o entrar y salir
                        int price = RND(2) ? 5 + RND(26) : 0;
                        bonus_shop_enter_MB1Ev_ShopMasu();
                        if (price) {
                            bonus_on_coin_take(p, -price, 1);
                            bonus_on_coin_add(p, -price);
                            spent[p] += price;
                        }
                        bonus_shop_exit_MB1Ev_ShopMasu();
                    }
                    bonus_on_space_event(3, 1);
                }
                bonus_on_space_event(3, 3);
                k = RND(2) ? 3 : -3;
                bonus_on_coin_take(p, k, 1);
                bonus_on_coin_add(RND(2) ? -1 : p, k);
                rich[p] += k > 0 ? k : 0;
                bonus_on_space_event(3, 5);
            }
            bonus_on_space_event(-3, 7);
            for (p = 0; p < 4; p++) {
                g[p] = (short)RND(12);
                b[p] = (short)(RND(3) == 0 ? 10 : RND(4));
                if (type <= 2) {
                    rich[p] += g[p] + b[p];
                    wins[p] += b[p] == 10;
                }
            }
            minigame(type, g, b);
            if (turn == resumeAt) {
                static unsigned char saved[sizeof GwPlayer];
                memcpy(saved, GwPlayer, sizeof saved);
                if (RND(2)) {
                    new_game();  // se jugó otra partida entre medias
                    roll(0, 7);
                }
                memcpy(GwPlayer, saved, sizeof saved);
                boardFlags[1] = 1;
                bonus_on_board_init();
                bonus_after_board_init();
                memset(items, 0, sizeof items);
                memset(spent, 0, sizeof spent);
                memset(rich, 0, sizeof rich);
                memset(wins, 0, sizeof wins);
                slack = 1;
            }
        }
        for (p = 0; p < 4; p++) {
            int d = dice[p] - bonus_dice_total(p);
            bad[0] += d < 0 || d > slack;
            bad[1] += items[p] != bonus_items_used(p);
            bad[2] += spent[p] != bonus_shop_spent(p);
            bad[3] += rich[p] != bonus_coins_gained(p);
            bad[4] += wins[p] != bonus_minigame_wins(p);
        }
    }
#undef RND
    for (i = 0; i < 5; i++) {
        static const char *const kWhat[5] = { "dados", "objetos", "compras", "monedas", "victorias" };
        CHECK(bad[i] == 0, "%s: %d cuentas mal en 200 partidas al azar", kWhat[i], bad[i]);
    }
}

int main(void) {
    cfg_load_toml("mods/bonus_stars/mod.toml");
    RUN(dice_totals);
    RUN(items_used);
    RUN(shop_spending);
    RUN(coins_gained);
    RUN(battle_winnings);
    RUN(minigame_wins);
    RUN(force_bonus_option);
    RUN(classic_like_original);
    RUN(effects_created_and_removed);
    RUN(random_mode);
    RUN(chosen_mode);
    RUN(each_star_picks_the_right_player);
    RUN(moves_match_original);
    RUN(custom_texts);
    RUN(random_games);
    return harness_done("bonus_stars");
}
