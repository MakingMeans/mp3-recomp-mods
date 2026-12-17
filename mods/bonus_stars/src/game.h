// Declaraciones del juego que usa el mod (nombres de syms/, firmas leídas del asm de la versión USA).
#ifndef BONUS_STARS_GAME_H
#define BONUS_STARS_GAME_H

typedef signed char s8;
typedef unsigned char u8;
typedef short s16;
typedef unsigned short u16;
typedef int s32;
typedef unsigned int u32;
typedef float f32;

#define PLAYERS 4
#define PLAYER_SIZE 0x38

// GW_PLAYER (include/game/gamework_data.h de la decompilación)
#define PL_CHR 0x03
#define PL_GAME_COIN 0x06  // s16, monedas ganadas en el último minijuego
#define PL_BONUS_COIN 0x08  // s16, monedas extra del minijuego (en los de objeto: el objeto ganado)
#define PL_STAR 0x0E
#define PL_GAME_PRIZE 0x28   // s16, monedas en minijuegos (Minigame Star)
#define PL_COIN_PRIZE 0x2A   // s16, máximo de monedas (Coin Star)
#define PL_HATENA 0x2C       // s8, casillas ? (Happening Star)
#define PL_RED 0x2D          // casillas rojas
#define PL_KUPA 0x30         // casillas de Bowser
#define PL_DUEL_NO 0x35      // libre en el modo fiesta y se guarda: total de dados / 2
// GW_SYSTEM
#define SYS_TOTAL_TURNS 0x02
#define SYS_CUR_PLAYER 0x0F
#define SYS_MINIGAME_INDEX 0x10  // s8, minijuego actual (1 en adelante)
#define SYS_USED_ITEM 0x50  // u16, bit 0: el jugador del turno ya usó un objeto

extern u8 GwPlayer[];
extern u8 GwSystem[];
extern s32 mbWalkNum;

s32 GWBoardFlagCheck(s32 flag);
void GWBoardFlagSet(s32 flag);
u8 rand8(void);

// Procesos
void HuPrcVSleep(void);
void *HuPrcCurrentGet(void);
void HuPrcChildLink(void *parent, void *child);
void HuPrcChildWait(void);

// Efectos y modelos usados por la entrega original
s32 func_800D8010_name_81(s32 model, s32 arg1);
void func_800D8F0C_name_81(s32 obj);
void func_800D8F3C_name_81(s32 obj);
s32 func_8000CED8_main(s32 file, s32 arg1);
void func_8000CD00_main(s16 handle, f32 a, f32 b, f32 c);
void func_800138EC_main(s16 handle, s32 a, s32 b);
void func_8000D044_main(s16 handle);

// Ventanas de diálogo del overlay name_81 (cargado junto a boardresult)
void func_800EB164_name_81(s16 portrait, s32 msg);
void func_800EB4DC_name_81(s16 portrait, s32 msg, s32 ins1, s32 ins2, s32 ins3, s32 ins4, s32 ins5);
void func_800EB278_name_81(void);
void func_800EB29C_name_81(void);
// Mueve pos hacia target en "frames" cuadros. El tercer argumento es otra vez pos (así lo llama el juego).
void *func_800EBF2C_name_81(void *pos, void *target, void *pos2, s32 frames);
extern u32 D_801011FC_name_81[];  // [1 + chr]: nombre de cada personaje para insertar en un mensaje

// Ceremonia (boardresult)
void func_80106968_boardresult(s16 a, s16 b);
void func_80107F84_boardresult(u8 *winners);  // vuela la estrella a cada ganador y le suma 1 (tope 99)
extern s32 D_8010EBA0_boardresult[PLAYERS];
extern s16 D_8010EBB0_boardresult[PLAYERS];
extern u8 *D_8010EB70_boardresult;
extern s16 D_8010EB78_boardresult;
extern s16 D_8010EB7C_boardresult;
extern s16 D_8010EB7E_boardresult;
extern u8 D_8010E408_boardresult[];
extern u8 D_8010E414_boardresult[];
extern u8 D_8010E534_boardresult[];
extern u8 *D_8010E8F8_boardresult[PLAYERS];
extern u8 *D_8010EB38_boardresult[PLAYERS];
extern u8 *D_8010EB60_boardresult[PLAYERS];

#define PLAYER(i) (&GwPlayer[(i) * PLAYER_SIZE])

#endif
