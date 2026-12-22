// Lectores del puesto de cada minijuego de 4 jugadores (ver places.c).
//
// Cada lector lee la cuenta del propio minijuego cuando este termina y la deja como una nota por jugador (índice de
// GwPlayer; más alta = mejor). Los que necesitan saber el orden en que pasó algo (quién cayó antes) lo apuntan
// durante la partida con un hook en una función del minijuego que corre cada fotograma. Direcciones y campos sacados
// de la decompilación y del asm del overlay de cada minijuego (docs/investigacion.md, "Puesto en los minijuegos").

#include "places.h"

#ifdef MP3_HOST_TEST
#define PTR_OK(v) ((v) != 0)
#else
#define PTR_OK(v) ((v) >= 0x80000000u && (v) < 0x80800000u)
#endif
#define AT(base, off, type) (*(type *)((u8 *)(base) + (off)))

// omObjData (include/obj.h): posición en +0x18 (x, y, z), work[0] en +0x4C, datos propios en +0x5C.
#define OBJ_Y 0x1C
#define OBJ_Z 0x20
#define OBJ_WORK0 0x4C
#define OBJ_DATA 0x5C

static u8 *ptr(u32 v) {
    return PTR_OK(v) ? (u8 *)v : 0;
}

static s32 clamp(s32 v, s32 lo, s32 hi) {
    return v < lo ? lo : v > hi ? hi : v;
}

extern u32 D_800EC598_minigame[];  // omObjData* de los jugadores del minijuego

// ---- Lectores de "quién queda fuera antes" con una función del minijuego que corre cada fotograma ----
// Para los que solo guardan si cada jugador sigue o no: se apunta el fotograma en que cae cada uno. Caer más tarde =
// mejor; los que siguen al final empatan arriba; caer en el mismo fotograma es empate.
typedef struct {
    s32 frame;
    s32 out[PLAYERS];  // fotograma en que quedó fuera; 0 = no
} OutOrder;

static void out_reset(OutOrder *o) {
    s32 i;
    o->frame = 0;
    for (i = 0; i < PLAYERS; i++) {
        o->out[i] = 0;
    }
}

static void out_mark(OutOrder *o, s32 player) {
    if (player >= 0 && player < PLAYERS && o->out[player] == 0) {
        o->out[player] = o->frame;
    }
}

static s32 out_score(const OutOrder *o, s32 player, s32 alive_score) {
    return o->out[player] != 0 ? o->out[player] : 100000000 + alive_score;
}

// Lista de 4 objetos (puntero guardado por el minijuego) -> datos del objeto i.
static u8 *list_obj_data(u32 list_ptr, s32 i) {
    u8 *list = ptr(list_ptr);
    u8 *obj = list ? ptr(AT(list, i * 4, u32)) : 0;
    return obj ? ptr(AT(obj, OBJ_DATA, u32)) : 0;
}

// ---- Treadmill Grill (0x15) ----
// D_8010AF84[jugador] = 1 al quedar fuera (func_80107238). func_801062DC, el objeto que dirige el minijuego, cuenta
// los que siguen cada fotograma.
extern u8 D_8010AF84_treadmill_grill[];
static OutOrder gTreadmill;

static void reset_treadmill_grill(void) {
    out_reset(&gTreadmill);
}

static void note_treadmill_grill(void) {
    s32 i;
    gTreadmill.frame++;
    for (i = 0; i < PLAYERS; i++) {
        if (D_8010AF84_treadmill_grill[i] != 0) {
            out_mark(&gTreadmill, i);
        }
    }
}

RECOMP_HOOK_RETURN("func_801062DC_treadmill_grill") void minigame_coins_treadmill_grill_frame(void) {
    note_treadmill_grill();
}

static s32 read_treadmill_grill(s32 score[PLAYERS]) {
    s32 i;
    note_treadmill_grill();
    for (i = 0; i < PLAYERS; i++) {
        score[i] = out_score(&gTreadmill, i, 0);
    }
    return 1;
}

// ---- Toadstool Titan (0x16) ----
// Por grupo g: D_8010F616[g] pasa de 0 a contar (1-60) cuando lo aplastan, y el jugador del grupo está en el byte 1
// de D_8010F528[g] (bloques de 0x10). Lo dirige func_801060AC cada fotograma.
extern u8 D_8010F616_toadstool_titan[];
extern u8 D_8010F528_toadstool_titan[];
static OutOrder gToadstool;

static void reset_toadstool_titan(void) {
    out_reset(&gToadstool);
}

static void note_toadstool_titan(void) {
    s32 g;
    gToadstool.frame++;
    for (g = 0; g < PLAYERS; g++) {
        if (D_8010F616_toadstool_titan[g] != 0) {
            out_mark(&gToadstool, D_8010F528_toadstool_titan[g * 0x10 + 1]);
        }
    }
}

RECOMP_HOOK_RETURN("func_801060AC_toadstool_titan") void minigame_coins_toadstool_titan_frame(void) {
    note_toadstool_titan();
}

static s32 read_toadstool_titan(s32 score[PLAYERS]) {
    s32 g, seen = 0;
    note_toadstool_titan();
    for (g = 0; g < PLAYERS; g++) {
        u32 p = D_8010F528_toadstool_titan[g * 0x10 + 1];
        if (p >= PLAYERS || (seen & (1 << p))) {
            return 0;
        }
        seen |= 1 << p;
        score[p] = out_score(&gToadstool, p, 0);
    }
    return 1;
}

// ---- Aces High (0x17): aviones ----
// *D_8010DE68 = los 4 aviones; datos: estado u16 en +0 (4, 5 y 6 = derribado), jugador u16 en +2 y vida s16 en
// +0x26 (empieza en 2). Gana el que más vida tiene al final si es el único. Los que siguen volando, por vida; los
// derribados, por cuándo cayeron (func_80105E84 dirige el minijuego cada fotograma).
extern u32 D_8010DE68_aces_high;
static OutOrder gAces;

static void reset_aces_high(void) {
    out_reset(&gAces);
}

static void note_aces_high(void) {
    s32 i;
    gAces.frame++;
    for (i = 0; i < PLAYERS; i++) {
        u8 *data = list_obj_data(D_8010DE68_aces_high, i);
        u16 state = data ? AT(data, 0, u16) : 0;
        if (state >= 4 && state <= 6) {
            out_mark(&gAces, AT(data, 2, u16));
        }
    }
}

RECOMP_HOOK_RETURN("func_80105E84_aces_high") void minigame_coins_aces_high_frame(void) {
    note_aces_high();
}

static s32 read_aces_high(s32 score[PLAYERS]) {
    s32 i, seen = 0;
    note_aces_high();
    for (i = 0; i < PLAYERS; i++) {
        u8 *data = list_obj_data(D_8010DE68_aces_high, i);
        u32 p = data ? AT(data, 2, u16) : PLAYERS;
        if (p >= PLAYERS || (seen & (1 << p))) {
            return 0;
        }
        seen |= 1 << p;
        score[p] = out_score(&gAces, p, clamp(AT(data, 0x26, s16), 0, 99));
    }
    return 1;
}

// ---- Bounce 'n' Trounce (0x18): último sobre la plataforma ----
// *D_8010AEDC = los 4 objetos; datos: jugador s16 en +0 y estado u16 en +2 (2 cayendo, 3 fuera). Lo dirige
// func_80105CBC cada fotograma.
extern u32 D_8010AEDC_bounce_n_trounce;
static OutOrder gBounce;

static void reset_bounce_n_trounce(void) {
    out_reset(&gBounce);
}

static void note_bounce_n_trounce(void) {
    s32 i;
    gBounce.frame++;
    for (i = 0; i < PLAYERS; i++) {
        u8 *data = list_obj_data(D_8010AEDC_bounce_n_trounce, i);
        u16 state = data ? AT(data, 2, u16) : 0;
        if (state == 2 || state == 3) {
            out_mark(&gBounce, AT(data, 0, s16));
        }
    }
}

RECOMP_HOOK_RETURN("func_80105CBC_bounce_n_trounce") void minigame_coins_bounce_n_trounce_frame(void) {
    note_bounce_n_trounce();
}

static s32 read_bounce_n_trounce(s32 score[PLAYERS]) {
    s32 i, seen = 0;
    note_bounce_n_trounce();
    for (i = 0; i < PLAYERS; i++) {
        u8 *data = list_obj_data(D_8010AEDC_bounce_n_trounce, i);
        s32 p = data ? AT(data, 0, s16) : -1;
        if (p < 0 || p >= PLAYERS || (seen & (1 << p))) {
            return 0;
        }
        seen |= 1 << p;
        score[p] = out_score(&gBounce, p, 0);
    }
    return 1;
}

// ---- Ice Rink Risk (0x19) ----
// D_801085FC[jugador] = 1 mientras sigue (s32); 0 al chocar (func_80106A60, func_80106E20). Ganan todos los que
// siguen al final. Lo dirige func_80106198 cada fotograma.
extern s32 D_801085FC_ice_rink_risk[];
static OutOrder gIceRink;

static void reset_ice_rink_risk(void) {
    out_reset(&gIceRink);
}

static void note_ice_rink_risk(void) {
    s32 i;
    gIceRink.frame++;
    for (i = 0; i < PLAYERS; i++) {
        if (D_801085FC_ice_rink_risk[i] == 0) {
            out_mark(&gIceRink, i);
        }
    }
}

RECOMP_HOOK_RETURN("func_80106198_ice_rink_risk") void minigame_coins_ice_rink_risk_frame(void) {
    note_ice_rink_risk();
}

static s32 read_ice_rink_risk(s32 score[PLAYERS]) {
    s32 i;
    note_ice_rink_risk();
    for (i = 0; i < PLAYERS; i++) {
        score[i] = out_score(&gIceRink, i, 0);
    }
    return 1;
}

// ---- Mario's Puzzle Party (0x1F) ----
// D_80116128[jugador] = puntos (s32) y D_80116168[jugador] = 1 cuando su tablero se llena (s32). Gana el que más
// puntos tiene al llegar al objetivo o el último con tablero. Los tableros los llevan procesos (no vuelven cada
// fotograma); func_80105E88 la llaman ellos varias veces por fotograma, y ahí se apunta el orden en que se llenan.
// Orden: los que siguen, por puntos; después los llenos, el último mejor, y por puntos si se llenan a la vez.
extern s32 D_80116128_marios_puzzle_party[];
extern s32 D_80116168_marios_puzzle_party[];
static s32 gPuzzleFull;           // tableros llenos ya apuntados
static s32 gPuzzleOrder[PLAYERS];  // 1 el primero en llenarse; 0 = no

static void reset_marios_puzzle_party(void) {
    s32 i;
    gPuzzleFull = 0;
    for (i = 0; i < PLAYERS; i++) {
        gPuzzleOrder[i] = 0;
    }
}

static void note_marios_puzzle_party(void) {
    s32 i, found = 0;
    for (i = 0; i < PLAYERS; i++) {
        if (gPuzzleOrder[i] == 0 && D_80116168_marios_puzzle_party[i] != 0) {
            gPuzzleOrder[i] = gPuzzleFull + 1;
            found++;
        }
    }
    gPuzzleFull += found;
}

RECOMP_HOOK("func_80105E88_marios_puzzle_party") void minigame_coins_marios_puzzle_party_step(void) {
    note_marios_puzzle_party();
}

static s32 read_marios_puzzle_party(s32 score[PLAYERS]) {
    s32 i;
    note_marios_puzzle_party();
    for (i = 0; i < PLAYERS; i++) {
        s32 points = clamp(D_80116128_marios_puzzle_party[i], 0, 99999);
        score[i] = gPuzzleOrder[i] != 0 ? gPuzzleOrder[i] * 100000 + points : 100000000 + points;
    }
    return 1;
}

// ---- Parasol Plummet (0x1C): recoger monedas cayendo ----
// No tiene ganador: paga las monedas recogidas (GwPlayer.gameCoin, func_80106E14) y bonusCoin queda en 0. Se deja
// como el original (PlaceGame.original).

// ---- Chip Shot Challenge (0x1B): gana el más cercano al hoyo ----
// D_8010A8F0[jugador] = distancia (f32) de su bola al hoyo; 10000 si se salió. Se escribe en func_80109B24 y
// func_801094D8 con el índice D_8010A928[turno], que es el jugador. El juego compara la parte entera (empate si
// coincide), así que aquí también.
extern f32 D_8010A8F0_chip_shot_challenge[];

static s32 read_chip_shot(s32 score[PLAYERS]) {
    s32 i;
    for (i = 0; i < PLAYERS; i++) {
        score[i] = -(s32)D_8010A8F0_chip_shot_challenge[i];
    }
    return 1;
}

// ---- Messy Memory (0x1D): más aciertos ----
// D_80115D76[jugador] = aciertos (0-10); func_8010FA38 suma uno, y el caso 13 de func_8010FDF0 ordena por ellos.
extern u8 D_80115D76_messy_memory[];

static s32 read_messy_memory(s32 score[PLAYERS]) {
    s32 i;
    for (i = 0; i < PLAYERS; i++) {
        score[i] = D_80115D76_messy_memory[i];
    }
    return 1;
}

// ---- Picture Imperfect (0x1E): más puntos ----
// D_800EC598[i] es el objeto de cada jugador; sus datos (+0x5C) tienen el jugador en +0x59 (s8) y en +0x158 un
// puntero al marcador, con los puntos en +4 (s8). func_80107820 compara esos puntos y paga a GwPlayer[+0x59].
static s32 read_picture_imperfect(s32 score[PLAYERS]) {
    s32 i, seen = 0;
    for (i = 0; i < PLAYERS; i++) {
        u8 *obj = ptr(D_800EC598_minigame[i]);
        u8 *data = obj ? ptr(AT(obj, OBJ_DATA, u32)) : 0;
        u8 *work = data ? ptr(AT(data, 0x158, u32)) : 0;
        s32 p;
        if (work == 0) {
            return 0;
        }
        p = AT(data, 0x59, s8);
        if (p < 0 || p >= PLAYERS || (seen & (1 << p))) {
            return 0;
        }
        seen |= 1 << p;
        score[p] = AT(work, 4, s8);
    }
    return 1;
}

// ---- Pipe Cleaners (0x27): más tuberías limpias ----
// D_8010AB30: 4 bloques de 0x38 bytes; +4 el objeto del jugador (work[0] = jugador, como al pagar en func_801093A4)
// y +8 el marcador (s32), que func_80107114 sube de uno en uno.
extern u8 D_8010AB30_pipe_cleaners[];

static s32 read_pipe_cleaners(s32 score[PLAYERS]) {
    s32 i, seen = 0;
    for (i = 0; i < PLAYERS; i++) {
        u8 *actor = D_8010AB30_pipe_cleaners + i * 0x38;
        u8 *obj = ptr(AT(actor, 4, u32));
        u32 p;
        if (obj == 0) {
            return 0;
        }
        p = AT(obj, OBJ_WORK0, u32);
        if (p >= PLAYERS || (seen & (1 << p))) {
            return 0;
        }
        seen |= 1 << p;
        score[p] = AT(actor, 8, s32);
    }
    return 1;
}

// ---- Rockin' Raceway (0x2C): carrera ----
// El juego ya lleva el orden: D_80111AF0[k] = jugador en el puesto k (func_8010803C, cada fotograma de la carrera;
// el ganador sale de ahí). Sin empates: el juego los deshace.
extern s32 D_80111AF0_rockin_raceway[];

static s32 read_rockin_raceway(s32 score[PLAYERS]) {
    s32 k, seen = 0;
    for (k = 0; k < PLAYERS; k++) {
        s32 p = D_80111AF0_rockin_raceway[k];
        if (p < 0 || p >= PLAYERS || (seen & (1 << p))) {
            return 0;
        }
        seen |= 1 << p;
        score[p] = PLAYERS - k;
    }
    return 1;
}

// ---- Awful Tower (0x25): subir más alto ----
// Por "lado" (D_8010D3CC[jugador], su grupo): D_8010CBFC[lado] = plataforma en la que está (s8, 0-15; 15 la cima;
// -1 en el aire) y D_8010D3A8[lado] su objeto. Se ordena por la última plataforma en la que estuvo (apuntada en cada
// fotograma por si termina en el aire) y, en la misma, por la altura.
extern s8 D_8010CBFC_awful_tower[];
extern u32 D_8010D3A8_awful_tower[];
extern u8 D_8010D3CC_awful_tower[];
static s8 gAwfulLevel[PLAYERS];

static void reset_awful_tower(void) {
    s32 i;
    for (i = 0; i < PLAYERS; i++) {
        gAwfulLevel[i] = -1;
    }
}

static void note_awful_tower(void) {
    s32 side;
    for (side = 0; side < PLAYERS; side++) {
        if (D_8010CBFC_awful_tower[side] >= 0) {
            gAwfulLevel[side] = D_8010CBFC_awful_tower[side];
        }
    }
}

RECOMP_HOOK_RETURN("func_80108E8C_awful_tower") void minigame_coins_awful_tower_frame(void) {
    note_awful_tower();
}

static s32 read_awful_tower(s32 score[PLAYERS]) {
    s32 p;
    note_awful_tower();
    for (p = 0; p < PLAYERS; p++) {
        u32 side = D_8010D3CC_awful_tower[p];
        u8 *obj;
        if (side >= PLAYERS || (obj = ptr(D_8010D3A8_awful_tower[side])) == 0) {
            return 0;
        }
        score[p] = (gAwfulLevel[side] + 2) * 1000000 + clamp((s32)AT(obj, OBJ_Y, f32), -499999, 499999);
    }
    return 1;
}

// ---- Cheep Cheep Chase (0x26): escapar del Cheep Cheep ----
// func_8010C440 corre una vez por fotograma para los 4: si el pez alcanza a uno, pone su modo (byte +1 de su bloque
// de 0x28 bytes en *D_8010E364) a 4. No se guarda el orden, así que se apunta aquí: atrapado más tarde = mejor.
// Los que no fueron atrapados quedan por delante, ordenados por lo lejos que llegaron (z más negativa).
extern u32 D_8010E364_cheep_cheep_chase;
static s32 gCheepFrame;
static s32 gCheepCaught[PLAYERS];  // fotograma en que lo atraparon; 0 = no

static void reset_cheep_cheep_chase(void) {
    s32 i;
    gCheepFrame = 0;
    for (i = 0; i < PLAYERS; i++) {
        gCheepCaught[i] = 0;
    }
}

static void note_cheep_cheep_chase(void) {
    u8 *racers = ptr(D_8010E364_cheep_cheep_chase);
    s32 i;
    gCheepFrame++;
    if (racers == 0) {
        return;
    }
    for (i = 0; i < PLAYERS; i++) {
        if (gCheepCaught[i] == 0 && racers[i * 0x28 + 1] == 4) {
            gCheepCaught[i] = gCheepFrame;
        }
    }
}

RECOMP_HOOK_RETURN("func_8010C440_cheep_cheep_chase") void minigame_coins_cheep_cheep_chase_frame(void) {
    note_cheep_cheep_chase();
}

static s32 read_cheep_cheep_chase(s32 score[PLAYERS]) {
    s32 i;
    note_cheep_cheep_chase();
    for (i = 0; i < PLAYERS; i++) {
        u8 *obj = ptr(D_800EC598_minigame[i]);
        if (gCheepCaught[i] != 0) {
            score[i] = gCheepCaught[i];
        } else if (obj != 0) {
            score[i] = 100000000 + clamp(-(s32)AT(obj, OBJ_Z, f32), -9999999, 9999999);
        } else {
            return 0;
        }
    }
    return 1;
}

// ---- Snowball Summit (0x28): el último en pie ----
// D_8010F9B8: 4 bloques de 0x9C bytes; +0 el estado (u32: 0 en pie, 90 caído) y +0x78 el objeto (work[0] =
// jugador, como al pagar en func_8010C3E4). No se guarda cuándo cae cada uno: func_8010D86C corre una vez por
// fotograma durante la partida y ahí se apunta. Caído más tarde = mejor; los que siguen en pie empatan arriba.
extern u8 D_8010F9B8_snowball_summit[];
#define SNOW_DOWN 90
static s32 gSnowFrame;
static s32 gSnowFell[PLAYERS];  // fotograma en que cayó; 0 = no

static void reset_snowball_summit(void) {
    s32 i;
    gSnowFrame = 0;
    for (i = 0; i < PLAYERS; i++) {
        gSnowFell[i] = 0;
    }
}

// Jugador del bloque i, o -1.
static s32 snow_player(s32 i) {
    u8 *obj = ptr(AT(D_8010F9B8_snowball_summit + i * 0x9C, 0x78, u32));
    u32 p = obj ? AT(obj, OBJ_WORK0, u32) : PLAYERS;
    return p < PLAYERS ? (s32)p : -1;
}

static void note_snowball_summit(void) {
    s32 i;
    gSnowFrame++;
    for (i = 0; i < PLAYERS; i++) {
        s32 p = snow_player(i);
        if (p >= 0 && gSnowFell[p] == 0 && AT(D_8010F9B8_snowball_summit + i * 0x9C, 0, u32) == SNOW_DOWN) {
            gSnowFell[p] = gSnowFrame;
        }
    }
}

RECOMP_HOOK_RETURN("func_8010D86C_snowball_summit") void minigame_coins_snowball_summit_frame(void) {
    note_snowball_summit();
}

static s32 read_snowball_summit(s32 score[PLAYERS]) {
    s32 i, seen = 0;
    note_snowball_summit();
    for (i = 0; i < PLAYERS; i++) {
        s32 p = snow_player(i);
        if (p < 0 || (seen & (1 << p))) {
            return 0;
        }
        seen |= 1 << p;
        score[p] = gSnowFell[p] != 0 ? gSnowFell[p] : 100000000;
    }
    return 1;
}

// ---- The Beat Goes On (0x20): el último que no falla ----
// D_800EC598[0..3] son los objetos de los jugadores (jugador en datos +0x59); su estado en work[0]: 5 al fallar y 10
// fuera. No se guarda el orden: func_80106358, el objeto que dirige el minijuego, corre una vez por fotograma y ahí
// se apunta cuándo falla cada uno. Fallar más tarde = mejor; los que siguen dentro empatan arriba.
static s32 gBeatFrame;
static s32 gBeatOut[PLAYERS];

static void reset_beat_goes_on(void) {
    s32 i;
    gBeatFrame = 0;
    for (i = 0; i < PLAYERS; i++) {
        gBeatOut[i] = 0;
    }
}

// Jugador del objeto i de D_800EC598, o -1.
static s32 obj_player(s32 i) {
    u8 *obj = ptr(D_800EC598_minigame[i]);
    u8 *data = obj ? ptr(AT(obj, OBJ_DATA, u32)) : 0;
    s32 p = data ? AT(data, 0x59, s8) : -1;
    return p >= 0 && p < PLAYERS ? p : -1;
}

static void note_beat_goes_on(void) {
    s32 i;
    gBeatFrame++;
    for (i = 0; i < PLAYERS; i++) {
        s32 p = obj_player(i);
        u32 state;
        if (p < 0 || gBeatOut[p] != 0) {
            continue;
        }
        state = AT(ptr(D_800EC598_minigame[i]), OBJ_WORK0, u32);
        if (state == 5 || state == 10) {
            gBeatOut[p] = gBeatFrame;
        }
    }
}

RECOMP_HOOK_RETURN("func_80106358_the_beat_goes_on") void minigame_coins_beat_goes_on_frame(void) {
    note_beat_goes_on();
}

static s32 read_beat_goes_on(s32 score[PLAYERS]) {
    s32 i, seen = 0;
    note_beat_goes_on();
    for (i = 0; i < PLAYERS; i++) {
        s32 p = obj_player(i);
        if (p < 0 || (seen & (1 << p))) {
            return 0;
        }
        seen |= 1 << p;
        score[p] = gBeatOut[p] != 0 ? gBeatOut[p] : 100000000;
    }
    return 1;
}

// ---- M.P.I.Q. (0x21): concurso ----
// D_8010C9C8[jugador] = respuestas acertadas (s32; func_8010B0CC suma una). Gana el primero que llega a 3.
extern s32 D_8010C9C8_mpiq[];

static s32 read_mpiq(s32 score[PLAYERS]) {
    s32 i;
    for (i = 0; i < PLAYERS; i++) {
        score[i] = D_8010C9C8_mpiq[i];
    }
    return 1;
}

// ---- Curtain Call (0x22): 3 rondas; quien falla, fuera ----
// D_8010B534: 4 bloques de 0x84 bytes; +0 el objeto del jugador (work[0] = jugador) y +4 "fuera" (s16, 1 al fallar).
// Ganan todos los que quedan. func_8010982C cuenta los que están fuera al acabar cada ronda, con la ronda
// (D_8010CEFE, 0-2) aún sin avanzar: ahí se apunta en qué ronda cayó cada uno. Caer más tarde = mejor.
extern u8 D_8010B534_curtain_call[];
extern s8 D_8010CEFE_curtain_call;
static s8 gCurtainOut[PLAYERS];  // ronda + 1 en que quedó fuera; 0 = no

static void reset_curtain_call(void) {
    s32 i;
    for (i = 0; i < PLAYERS; i++) {
        gCurtainOut[i] = 0;
    }
}

static s32 curtain_player(s32 i) {
    u8 *obj = ptr(AT(D_8010B534_curtain_call + i * 0x84, 0, u32));
    u32 p = obj ? AT(obj, OBJ_WORK0, u32) : PLAYERS;
    return p < PLAYERS ? (s32)p : -1;
}

static void note_curtain_call(void) {
    s32 i;
    for (i = 0; i < PLAYERS; i++) {
        s32 p = curtain_player(i);
        if (p >= 0 && gCurtainOut[p] == 0 && AT(D_8010B534_curtain_call + i * 0x84, 4, s16) != 0) {
            gCurtainOut[p] = (s8)(D_8010CEFE_curtain_call + 1);
        }
    }
}

RECOMP_HOOK_RETURN("func_8010982C_curtain_call") void minigame_coins_curtain_call_round(void) {
    note_curtain_call();
}

static s32 read_curtain_call(s32 score[PLAYERS]) {
    s32 i, seen = 0;
    note_curtain_call();
    for (i = 0; i < PLAYERS; i++) {
        s32 p = curtain_player(i);
        if (p < 0 || (seen & (1 << p))) {
            return 0;
        }
        seen |= 1 << p;
        score[p] = gCurtainOut[p] != 0 ? gCurtainOut[p] : 100;
    }
    return 1;
}

// ---- Water Whirled (0x23): 5 vueltas al remolino ----
// func_80106A58 ordena cada fotograma por lo avanzado y deja en D_8010A190[jugador] (f32) un valor por puesto, más
// alto cuanto mejor (sin empates).
extern f32 D_8010A190_water_whirled[];

static s32 read_water_whirled(s32 score[PLAYERS]) {
    s32 i;
    for (i = 0; i < PLAYERS; i++) {
        score[i] = (s32)(D_8010A190_water_whirled[i] * 10.0f);
    }
    return 1;
}

// ---- Fridged Bridges (0x24): llegar a la meta del centro sin caer al agua ----
// *D_8010DA64 = los 4 objetos; sus datos (+0x5C): estado u16 en +0 (1 en juego, 2 cayendo, 3 en el agua), jugador
// s16 en +2 y "llegó a la meta" s16 en +6. Orden: los que llegaron; después los que siguen en pie, por lo cerca que
// están del centro; y los caídos, por cuándo cayeron (apuntado en func_80105F34, que dirige el minijuego cada
// fotograma): caer más tarde = mejor.
extern u32 D_8010DA64_fridged_bridges;
static s32 gBridgeFrame;
static s32 gBridgeFell[PLAYERS];

static void reset_fridged_bridges(void) {
    s32 i;
    gBridgeFrame = 0;
    for (i = 0; i < PLAYERS; i++) {
        gBridgeFell[i] = 0;
    }
}

// Datos del objeto i, o NULL; deja el jugador en *player.
static u8 *bridge_data(s32 i, s32 *player, u8 **obj_out) {
    u8 *list = ptr(D_8010DA64_fridged_bridges);
    u8 *obj = list ? ptr(AT(list, i * 4, u32)) : 0;
    u8 *data = obj ? ptr(AT(obj, OBJ_DATA, u32)) : 0;
    s32 p = data ? AT(data, 2, s16) : -1;
    if (p < 0 || p >= PLAYERS) {
        return 0;
    }
    *player = p;
    *obj_out = obj;
    return data;
}

static void note_fridged_bridges(void) {
    s32 i;
    gBridgeFrame++;
    for (i = 0; i < PLAYERS; i++) {
        s32 p;
        u8 *obj;
        u8 *data = bridge_data(i, &p, &obj);
        if (data != 0 && gBridgeFell[p] == 0 && AT(data, 0, u16) >= 2) {
            gBridgeFell[p] = gBridgeFrame;
        }
    }
}

RECOMP_HOOK_RETURN("func_80105F34_fridged_bridges") void minigame_coins_fridged_bridges_frame(void) {
    note_fridged_bridges();
}

static s32 read_fridged_bridges(s32 score[PLAYERS]) {
    s32 i, seen = 0;
    note_fridged_bridges();
    for (i = 0; i < PLAYERS; i++) {
        s32 p;
        u8 *obj;
        u8 *data = bridge_data(i, &p, &obj);
        if (data == 0 || (seen & (1 << p))) {
            return 0;
        }
        seen |= 1 << p;
        if (AT(data, 6, s16) != 0) {
            score[p] = 300000000;
        } else if (gBridgeFell[p] != 0) {
            score[p] = gBridgeFell[p];
        } else {
            f32 x = AT(obj, 0x18, f32), z = AT(obj, OBJ_Z, f32);
            score[p] = 200000000 - clamp((s32)(x * x + z * z), 0, 99999999);
        }
    }
    return 1;
}

const PlaceGame kPlaceGames[] = {
    { 0x15, read_treadmill_grill, reset_treadmill_grill, 0 },
    { 0x16, read_toadstool_titan, reset_toadstool_titan, 0 },
    { 0x17, read_aces_high, reset_aces_high, 0 },
    { 0x18, read_bounce_n_trounce, reset_bounce_n_trounce, 0 },
    { 0x19, read_ice_rink_risk, reset_ice_rink_risk, 0 },
    { 0x1B, read_chip_shot, 0, 0 },
    { 0x1C, 0, 0, 1 },
    { 0x1D, read_messy_memory, 0, 0 },
    { 0x1E, read_picture_imperfect, 0, 0 },
    { 0x1F, read_marios_puzzle_party, reset_marios_puzzle_party, 0 },
    { 0x20, read_beat_goes_on, reset_beat_goes_on, 0 },
    { 0x21, read_mpiq, 0, 0 },
    { 0x22, read_curtain_call, reset_curtain_call, 0 },
    { 0x23, read_water_whirled, 0, 0 },
    { 0x24, read_fridged_bridges, reset_fridged_bridges, 0 },
    { 0x25, read_awful_tower, reset_awful_tower, 0 },
    { 0x26, read_cheep_cheep_chase, reset_cheep_cheep_chase, 0 },
    { 0x27, read_pipe_cleaners, 0, 0 },
    { 0x28, read_snowball_summit, reset_snowball_summit, 0 },
    { 0x2C, read_rockin_raceway, 0, 0 },
};
const s32 kPlaceGameCount = sizeof(kPlaceGames) / sizeof(kPlaceGames[0]);
