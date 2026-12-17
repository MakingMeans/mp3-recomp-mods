// Entrega de estrellas bonus con estrellas elegidas al azar o de antemano (pool de 12).
//
// En la ceremonia (func_80109754_boardresult), si la opción BONUS está activa (flag de tablero 0xF), el juego llama a
// func_80108378_boardresult, que entrega Minigame, Coin y Happening una tras otra. Este mod la reemplaza
// (RECOMP_PATCH) por una versión que entrega 2 o 3 estrellas de un pool de 12. Cada entrega repite paso a paso lo que
// hace el juego (mismos mensajes de presentación, movimientos y animación de la estrella), así que solo cambian qué
// estrellas salen y sus textos. Después, la ceremonia calcula el ganador con estrellas x 1000 + monedas, así que las
// estrellas del mod cuentan.

#include "modding.h"
#include "game.h"
#include "bonus.h"

RECOMP_IMPORT("*", u32 recomp_get_config_u32(const char *key));

// ---- Texto del juego ----
// Letras ASCII; 0x0B abre el mensaje, 0x0A es salto de línea, 0x11-0x13 insertan los nombres de los ganadores,
// 0x0F...0x16 0x19 encierran una palabra resaltada con el color que va antes (0x02 azul, 0x03 rojo, 0x05 verde,
// 0x07 amarillo), 0x19 0xFF espera al botón. Coma, punto, exclamación e interrogación tienen códigos propios, el
// apóstrofo se escribe \ y el guion =. Se usan cadenas separadas para que un código no se pegue a la letra siguiente.
#define T_START "\x0B"
#define T_NL "\x0A"
#define T_COMMA "\x82"
#define T_DOT "\x85"
#define T_EXCL "\xC2"
#define T_QUESTION "\xC3"
#define T_APOS "\\"
#define T_INS1 "\x11"
#define T_INS2 "\x12"
#define T_INS3 "\x13"
#define T_HL_START "\x0F"
#define T_HL_END "\x16\x19"
#define T_END "\x19\xFF"
#define C_BLUE "\x02"
#define C_RED "\x03"
#define C_GREEN "\x05"
#define C_YELLOW "\x07"

typedef struct {
    const char *name;   // "Bowser Star"
    const char *color;  // código de color
    const char *rule;   // descripción, 3 líneas como máximo
    s32 introFirst;     // mensaje original del juego si la estrella sale primera (0 = ninguno)
    s32 introNext;      // mensaje original si sale después
    s32 winMsgs;        // primer mensaje original de ganadores (1, 2, 3 y 4 empatados); 0 = texto propio
} StarInfo;

static const StarInfo gStars[STAR_COUNT] = {
    [STAR_MINIGAME] = { "Mini=Game Star", C_BLUE,
                        "It goes to the player who" T_NL "won the most coins" T_NL "in Mini=Games" T_DOT,
                        0x1403, 0, 0x1404 },
    [STAR_COIN] = { "Coin Star", C_YELLOW,
                    "It goes to the player who" T_NL "had the most coins" T_NL "at any one time" T_DOT,
                    0, 0x1408, 0x1409 },
    [STAR_HAPPENING] = { "Happening Star", C_GREEN,
                         "It goes to the player who" T_NL "landed on the most" T_NL
                         C_GREEN T_HL_START T_QUESTION " Spaces" T_HL_END T_DOT,
                         0, 0x140D, 0x140E },
    [STAR_BOWSER] = { "Bowser Star", C_RED,
                      "It goes to the player who" T_NL "landed on the most" T_NL
                      C_RED T_HL_START "Bowser Spaces" T_HL_END T_DOT,
                      0, 0, 0 },
    [STAR_RED] = { "Unlucky Star", C_RED,
                   "It goes to the player who" T_NL "landed on the most" T_NL
                   C_RED T_HL_START "Red Spaces" T_HL_END T_DOT,
                   0, 0, 0 },
    [STAR_RUNNING] = { "Running Star", C_YELLOW,
                       "It goes to the player who" T_NL "moved the most spaces" T_NL "with the Dice Block" T_DOT,
                       0, 0, 0 },
    [STAR_SLOW] = { "Slow Star", C_BLUE,
                    "It goes to the player who" T_NL "moved the fewest spaces" T_NL "with the Dice Block" T_DOT,
                    0, 0, 0 },
    [STAR_ITEM] = { "Item Star", C_YELLOW,
                    "It goes to the player who" T_NL "used the most items" T_DOT,
                    0, 0, 0 },
    [STAR_SHOPPING] = { "Shopping Star", C_YELLOW,
                        "It goes to the player who" T_NL "spent the most coins" T_NL "in shops" T_DOT,
                        0, 0, 0 },
    [STAR_RICH] = { "Rich Star", C_YELLOW,
                    "It goes to the player who" T_NL "collected the most coins" T_NL "in the whole game" T_DOT,
                    0, 0, 0 },
    [STAR_CHAMPION] = { "Champion Star", C_BLUE,
                        "It goes to the player who" T_NL "won the most Mini=Games" T_DOT,
                        0, 0, 0 },
    [STAR_LUCKY] = { "Lucky Star", C_GREEN,
                     "It goes to one player" T_NL "chosen completely" T_NL "at random" T_EXCL,
                     0, 0, 0 },
};

#define TEXT_SIZE 200
static char gIntro[TEXT_SIZE];
static char gWin[PLAYERS][TEXT_SIZE];

typedef struct {
    char *buf;
    s32 len;
} Text;

static void put(Text *t, const char *s) {
    while (*s && t->len < TEXT_SIZE - 1) {
        t->buf[t->len++] = *s++;
    }
    t->buf[t->len] = 0;
}

static void put_name(Text *t, const StarInfo *star) {
    put(t, star->color);
    put(t, T_HL_START);
    put(t, star->name);
    put(t, T_HL_END);
}

static void build_intro(const StarInfo *star, s32 first) {
    Text t = { gIntro, 0 };
    put(&t, T_START);
    put(&t, first ? "Let" T_APOS "s begin with the" T_NL : "Next is the" T_NL);
    put_name(&t, star);
    put(&t, T_DOT T_NL);
    put(&t, star->rule);
    put(&t, T_END);
}

static void build_winners(const StarInfo *star) {
    Text t;

    t.buf = gWin[0], t.len = 0;
    put(&t, T_START "The ");
    put_name(&t, star);
    put(&t, " goes to" T_DOT T_DOT T_DOT T_INS1 T_EXCL T_END);

    t.buf = gWin[1], t.len = 0;
    put(&t, T_START "It" T_APOS "s a tie" T_EXCL " The" T_NL);
    put_name(&t, star);
    put(&t, " goes to both" T_NL T_INS1 " and " T_INS2 T_EXCL T_END);

    t.buf = gWin[2], t.len = 0;
    put(&t, T_START "It" T_APOS "s a three=way tie" T_EXCL T_NL "The ");
    put_name(&t, star);
    put(&t, " goes to" T_NL T_INS1 T_COMMA " " T_INS2 " and " T_INS3 T_EXCL T_END);

    t.buf = gWin[3], t.len = 0;
    put(&t, T_START "It" T_APOS "s a four=way tie" T_EXCL T_NL "Nobody gets the" T_NL);
    put_name(&t, star);
    put(&t, T_DOT T_END);
}

// Un texto propio se pasa a las ventanas como puntero: el juego trata los valores > 0x80000000 como texto.
#define MSG_PTR(p) ((s32)(u32)(p))

static s32 star_value(s32 star, s32 i) {
    u8 *p = PLAYER(i);
    switch (star) {
        case STAR_MINIGAME: return *(s16 *)(p + PL_GAME_PRIZE);
        case STAR_COIN: return *(s16 *)(p + PL_COIN_PRIZE);
        case STAR_HAPPENING: return (s8)p[PL_HATENA];
        case STAR_BOWSER: return p[PL_KUPA];
        case STAR_RED: return p[PL_RED];
        case STAR_RUNNING: return bonus_dice_total(i);
        case STAR_SLOW: return -bonus_dice_total(i);
        case STAR_ITEM: return bonus_items_used(i);
        case STAR_SHOPPING: return bonus_shop_spent(i);
        case STAR_RICH: return bonus_coins_gained(i);
        case STAR_CHAMPION: return bonus_minigame_wins(i);
        default: return 0;
    }
}

// ---- Selección ----

static u32 config(const char *key) {
    return recomp_get_config_u32(key);
}

// Devuelve cuántas estrellas se entregan y las deja en out[].
static s32 choose_stars(s32 *out) {
    s32 mode = config("mode");  // 0 Aleatorio, 1 Elegidas, 2 Clásicas
    s32 howMany = config("count");  // 0 Según turnos, 1 Siempre 2, 2 Siempre 3
    s32 n, i, j, k;
    s32 pool[STAR_COUNT];

    if (mode == 2) {
        out[0] = STAR_MINIGAME;
        out[1] = STAR_COIN;
        out[2] = STAR_HAPPENING;
        return 3;
    }

    if (howMany == 1) {
        n = 2;
    } else if (howMany == 2) {
        n = 3;
    } else {
        n = (s8)GwSystem[SYS_TOTAL_TURNS] >= (s32)config("turns") ? 3 : 2;
    }

    if (mode == 1) {
        static const char *keys[3] = { "star1", "star2", "star3" };
        k = 0;
        for (i = 0; i < n; i++) {
            s32 s = config(keys[i]);
            for (j = 0; j < k && out[j] != s; j++) {
            }
            if (s >= 0 && s < STAR_COUNT && j == k) {
                out[k++] = s;  // una estrella repetida se entrega una sola vez
            }
        }
        return k;
    }

    // Aleatorio: barajado parcial con el RNG del juego. La opción "pool" puede dejar fuera las estrellas cuyos
    // contadores solo viven en memoria (se reinician al guardar y retomar).
    k = 0;
    for (i = 0; i < STAR_COUNT; i++) {
        if (config("pool") == 1 && (i == STAR_ITEM || i == STAR_SHOPPING || i == STAR_RICH || i == STAR_CHAMPION)) {
            continue;
        }
        pool[k++] = i;
    }
    if (n > k) {
        n = k;
    }
    for (i = 0; i < n; i++) {
        s32 tmp;
        j = i + rand8() % (k - i);
        tmp = pool[i];
        pool[i] = pool[j];
        pool[j] = tmp;
        out[i] = pool[i];
    }
    return n;
}

// ---- Entrega de una estrella (igual que cada uno de los 3 bloques de la función original) ----

static s16 host_pos(void) {
    u8 *a = *(u8 **)(D_8010EB70_boardresult + 0x3C);
    s16 *b = *(s16 **)(a + 0x40);
    return b[0];
}

static void move_and_link(void *pos, void *target, s32 frames) {
    void *cur = HuPrcCurrentGet();
    HuPrcChildLink(cur, func_800EBF2C_name_81(pos, target, pos, frames));
}

static void award_star(s32 star, s32 position) {
    const StarInfo *info = &gStars[star];
    s32 values[PLAYERS];
    u8 winners[PLAYERS];
    s32 names[PLAYERS];
    s32 msgs[PLAYERS];
    s32 max = -100000;
    s32 count = 0;
    s32 i, k;
    u8 *path;

    // Presentación
    if (position == 0 && info->introFirst) {
        func_800EB164_name_81(-1, info->introFirst);
    } else if (position > 0 && info->introNext) {
        func_800EB164_name_81(-1, info->introNext);
    } else {
        build_intro(info, position == 0);
        func_800EB164_name_81(-1, MSG_PTR(gIntro));
    }

    // Ganadores: todos los que tienen el valor más alto. Lucky: un jugador al azar.
    k = star == STAR_LUCKY ? rand8() % PLAYERS : -1;
    for (i = 0; i < PLAYERS; i++) {
        values[i] = star == STAR_LUCKY ? (i == k) : star_value(star, i);
        if (max < values[i]) {
            max = values[i];
        }
    }
    for (i = 0; i < PLAYERS; i++) {
        winners[i] = values[i] == max;
        count += winners[i];
    }
    for (i = 0, k = 0; i < PLAYERS; i++) {
        if (winners[i]) {
            names[k++] = (s32)D_801011FC_name_81[1 + PLAYER(i)[PL_CHR]];
        }
    }
    for (; k < PLAYERS; k++) {
        names[k] = 0;
    }

    if (info->winMsgs) {
        for (i = 0; i < PLAYERS; i++) {
            msgs[i] = info->winMsgs + i;
        }
    } else {
        build_winners(info);
        for (i = 0; i < PLAYERS; i++) {
            msgs[i] = MSG_PTR(gWin[i]);
        }
    }

    func_80106968_boardresult(host_pos(), count == 4 ? D_8010EB7C_boardresult : D_8010EB7E_boardresult);
    func_800EB4DC_name_81(-1, msgs[count - 1], names[0], names[1], names[2], names[3], 0);
    func_800EB278_name_81();
    func_800EB29C_name_81();
    func_80106968_boardresult(host_pos(), D_8010EB78_boardresult);

    if (count == 3) {
        func_800EBF2C_name_81(D_8010EB70_boardresult + 0xC, D_8010E414_boardresult, D_8010EB70_boardresult + 0xC, 10);
    }
    if (count != 4) {
        path = D_8010E8F8_boardresult[count];
        for (i = 0, k = 0; i < PLAYERS; i++) {
            if (!winners[i]) {
                continue;
            }
            move_and_link(*(u8 **)(D_8010EB38_boardresult[i] + 0x24) + 0xC, path + k * 12, 20);
            move_and_link(D_8010EB60_boardresult[3 - i] + 0xC, path + k * 12, 20);
            k++;
        }
        HuPrcChildWait();
        func_80107F84_boardresult(winners);
        for (i = 0; i < PLAYERS; i++) {
            if (!winners[i]) {
                continue;
            }
            move_and_link(*(u8 **)(D_8010EB38_boardresult[i] + 0x24) + 0xC, D_8010E534_boardresult + i * 12, 10);
            move_and_link(D_8010EB60_boardresult[3 - i] + 0xC, D_8010E534_boardresult + i * 12, 10);
        }
        HuPrcChildWait();
    }
    if (count == 3) {
        move_and_link(D_8010EB70_boardresult + 0xC, D_8010E408_boardresult, 10);
    }
}

RECOMP_PATCH void func_80108378_boardresult(s32 arg0) {
    s32 stars[3];
    s32 n, i;

    // Igual que el original: crea los efectos de cada jugador.
    for (i = 0; i < PLAYERS; i++) {
        D_8010EBA0_boardresult[i] = func_800D8010_name_81(0x1D, 0);
        func_800D8F0C_name_81(D_8010EBA0_boardresult[i]);
        HuPrcVSleep();
        D_8010EBB0_boardresult[i] = (s16)func_8000CED8_main(0xB0004, 0x6A9);
        func_8000CD00_main(D_8010EBB0_boardresult[i], 10.0f, 20.0f, 8.0f);
        func_800138EC_main(D_8010EBB0_boardresult[i], 1, 0);
        HuPrcVSleep();
    }

    n = choose_stars(stars);
    func_800EB164_name_81(-1, 0x1402);  // "estos son los resultados de las estrellas bonus"
    for (i = 0; i < n; i++) {
        award_star(stars[i], i);
    }

    for (i = 0; i < PLAYERS; i++) {
        func_800D8F3C_name_81(D_8010EBA0_boardresult[i]);
        func_8000D044_main(D_8010EBB0_boardresult[i]);
    }
}
