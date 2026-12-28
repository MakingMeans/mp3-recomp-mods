// Precios de la tienda configurables.
//
// Las tiendas de los 6 tableros y la computadora (al decidir qué comprar) leen el precio de cada objeto de la tabla
// D_80100F94_shared_board: un byte por número de objeto, 0xFF si no se vende. La tabla está en los datos del
// overlay del tablero, que se recargan cada vez que se vuelve de un minijuego, así que el mod la reescribe al entrar
// en cada una de las 12 funciones que la leen (encontradas en la ROM). Guarda la tabla tal como la cargó el juego
// para no aplicar el porcentaje dos veces.
//
// El menú de la tienda no lee la tabla: los precios están escritos en el texto del mensaje (por ejemplo
// "Mushroom ... x 5", bancos 0x3B y 0x3D). Cada banco de mensajes se descomprime entero con DecodeData; al terminar,
// el mod busca esas líneas y reescribe el número con el mismo porcentaje. El hueco del número mide siempre 2
// caracteres y con 300 % el precio más alto es 90, así que siempre cabe.
//
// Desde el port 0.2.141, los textos que cambia un personaje añadido (carpeta character_mods) no se leen de la ROM: el
// port los da en una dirección pasado su final. Ahí también puede haber archivos que no son texto, pero la línea de
// precio es tan concreta que no coincide con otra cosa.

#include "mp3.h"

#define PRICE_COUNT 20
#define NOT_SOLD 0xFF

extern u8 D_80100F94_shared_board[PRICE_COUNT];

static u8 gameTable[PRICE_COUNT];
static u8 lastWritten[PRICE_COUNT];
static s32 haveTable;

// Opción "price": índice -> porcentaje del precio original.
static const u32 kPercent[] = { 0, 25, 50, 75, 100, 150, 200, 300 };

static void apply_prices(void) {
    u32 option = recomp_get_config_u32("price");
    u32 percent = option < sizeof(kPercent) / sizeof(kPercent[0]) ? kPercent[option] : 100;
    s32 i;

    // Si la tabla no es la que escribimos la última vez, es una tabla recién cargada: es la del juego.
    for (i = 0; i < PRICE_COUNT; i++) {
        if (!haveTable || D_80100F94_shared_board[i] != lastWritten[i]) {
            break;
        }
    }
    if (i < PRICE_COUNT) {
        for (i = 0; i < PRICE_COUNT; i++) {
            gameTable[i] = D_80100F94_shared_board[i];
        }
        haveTable = 1;
    }

    for (i = 0; i < PRICE_COUNT; i++) {
        u32 price = gameTable[i];
        if (price != NOT_SOLD) {
            price = (price * percent + 50) / 100;  // redondeo
            if (percent > 0 && price < 1) {
                price = 1;
            }
            if (price > 254) {
                price = 254;
            }
        }
        D_80100F94_shared_board[i] = (u8)price;
        lastWritten[i] = (u8)price;
    }
}

// ---- Texto del menú ----
#define MSG_ROM_START 0x0121CAA0  // texto de todos los idiomas en la ROM (mismo rango que usa costume_swap)
#define MSG_ROM_END 0x01290000
#define GAME_ROM_END 0x02000000  // 32 MiB: de aquí en adelante, datos que da el port (patches/character_mods.c)

static u8 *pendingBuf;
static s32 pendingLen;

static u32 scale_price(u32 price) {
    u32 option = recomp_get_config_u32("price");
    u32 percent = option < sizeof(kPercent) / sizeof(kPercent[0]) ? kPercent[option] : 100;
    price = (price * percent + 50) / 100;
    if (percent > 0 && price < 1) {
        price = 1;
    }
    return price > 99 ? 99 : price;
}

// Línea de precio: 0x0F nombre 0x16, unos bytes de relleno (0x0E) y color (0x19), ')' (moneda) 'x', 2 caracteres
// con el número y 0x0D.
static void rewrite_menu_prices(u8 *b, s32 len) {
    s32 i, j, end;
    for (i = 0; i + 1 < len; i++) {
        if (b[i] != 0x16) {
            continue;
        }
        for (j = i + 1; j < len && j < i + 12 && (b[j] == 0x0E || b[j] == 0x19); j++) {
        }
        if (j + 4 >= len || b[j] != ')' || b[j + 1] != 'x' || b[j + 4] != 0x0D) {
            continue;
        }
        end = j + 2;
        if ((b[end] == ' ' || (b[end] >= '0' && b[end] <= '9')) && b[end + 1] >= '0' && b[end + 1] <= '9') {
            u32 old = (b[end] == ' ' ? 0 : (u32)(b[end] - '0') * 10) + (u32)(b[end + 1] - '0');
            u32 now = scale_price(old);
            b[end] = now >= 10 ? (u8)('0' + now / 10) : ' ';
            b[end + 1] = (u8)('0' + now % 10);
        }
    }
}

RECOMP_HOOK("DecodeData") void shop_prices_decode_enter(u32 src, void *dest, s32 len, s32 type) {
    // Solo bancos de mensajes (o lo que da el port en su lugar). Una descompresión anidada de otra cosa no borra el
    // banco pendiente.
    if ((src >= MSG_ROM_START && src < MSG_ROM_END) || src >= GAME_ROM_END) {
        pendingBuf = (u8 *)dest;
        pendingLen = len;
    }
}

RECOMP_HOOK_RETURN("DecodeData") void shop_prices_decode_exit(void) {
    u8 *b = pendingBuf;
    if (b == 0) {
        return;
    }
    pendingBuf = 0;
    if (recomp_get_config_u32("price") != 4) {  // 4 = Original
        rewrite_menu_prices(b, pendingLen);
    }
}

// ---- Quién puede entrar en la tienda ----
// El juego echa de la tienda a quien tiene menos de 5 monedas, y dentro no comprueba si alcanza para los objetos 0 a 5:
// da por hecho que cuestan 5 (y así es en la tabla). Con otros precios eso falla en los dos sentidos: con "Gratis" o
// 25 % no deja entrar a quien sí puede pagar, y con 300 % deja llevarse por 5 monedas un objeto de 15. Los objetos 0 a
// 5 valen lo mismo y todas las tiendas tienen alguno, así que basta con que solo entre quien pueda pagar ese precio.
//
// Las 6 funciones de tienda hacen lo mismo: MBItemFindEmpty(jugador), leen las monedas, las comparan con 5 y abren un
// diálogo (MBDlgWinExec para despedir, MBDlgWinCreate para el menú). Entre MBItemFindEmpty y el diálogo no pasa ni un
// cuadro, así que el mod cambia las monedas al entrar en la primera (5 si alcanza, 4 si no) y las devuelve al entrar en
// el diálogo; el marcador no llega a verlo. En el saludo del dueño también se llama a MBItemFindEmpty, y ahí lo
// siguiente es HuAudFXPlay.
#define DOOR_COINS 5
#define PLAYER_SIZE 0x38
#define PL_COIN 0x0A  // s16
#define SYS_CUR_PLAYER 0x0F

extern u8 GwPlayer[];
extern s8 GwSystem[];

static s32 atDoor;    // dentro de una función de tienda, antes del primer diálogo
static s16 *swapped;  // monedas cambiadas por un momento, o 0
static s16 realCoins;

static void restore_coins(void) {
    if (swapped) {
        *swapped = realCoins;
        swapped = 0;
    }
}

RECOMP_HOOK("MBItemFindEmpty") void shop_prices_on_find_empty(s32 player) {
    s16 *coin;
    s32 canPay;
    if (!atDoor || swapped) {
        return;
    }
    if (player < 0) {
        player = GwSystem[SYS_CUR_PLAYER];
    }
    if (player < 0 || player >= 4) {
        return;
    }
    coin = (s16 *)(GwPlayer + player * PLAYER_SIZE + PL_COIN);
    canPay = *coin >= D_80100F94_shared_board[0];
    if (canPay != (*coin >= DOOR_COINS)) {
        realCoins = *coin;
        swapped = coin;
        *coin = canPay ? DOOR_COINS : DOOR_COINS - 1;
    }
}

RECOMP_HOOK("HuAudFXPlay") void shop_prices_on_sound(void) { restore_coins(); }

RECOMP_HOOK("MBDlgWinExec") void shop_prices_on_dialog_exec(void) {
    restore_coins();
    atDoor = 0;
}

RECOMP_HOOK("MBDlgWinCreate") void shop_prices_on_dialog_create(void) {
    restore_coins();
    atDoor = 0;
}

// Con "Gratis", el juego enseñaría "-0" sobre el jugador al comprar. func_800E1934 no hace nada si el jugador ya tiene
// un número en pantalla (D_80102C20 distinto de -1), así que se le dice que sí mientras corre.
#define NO_NUMBER (-1)
#define SKIP_NUMBER (-2)
extern s16 D_80102C20_shared_board[4];

RECOMP_HOOK("func_800E1934_shared_board_000F5554") void shop_prices_on_number(s32 player, s32 coins) {
    if (coins == 0 && player >= 0 && player < 4 && D_80102C20_shared_board[player] == NO_NUMBER &&
        recomp_get_config_u32("price") == 0) {
        D_80102C20_shared_board[player] = SKIP_NUMBER;
    }
}

RECOMP_HOOK_RETURN("func_800E1934_shared_board_000F5554") void shop_prices_after_number(void) {
    s32 i;
    for (i = 0; i < 4; i++) {
        if (D_80102C20_shared_board[i] == SKIP_NUMBER) {
            D_80102C20_shared_board[i] = NO_NUMBER;
        }
    }
}

// ---- Funciones que leen la tabla ----
// Tienda de cada tablero (cobra y comprueba si alcanza; la tienda por teléfono usa la misma función).
#define SHOP(func)                                       \
    RECOMP_HOOK(#func) void shop_prices_on_##func(void) { \
        apply_prices();                                  \
        atDoor = 1;                                      \
    }

SHOP(MB1Ev_ShopMasu)
SHOP(func_8010B1C8_w02)
SHOP(func_8010B734_w03)
SHOP(func_8010B1FC_w04)
SHOP(func_8010AC0C_w05)
SHOP(func_8010C9EC_w06)

// Elección de compra de la computadora.
#define APPLY_ON_ENTER(func) \
    RECOMP_HOOK(#func) void shop_prices_on_##func(void) { apply_prices(); }

APPLY_ON_ENTER(func_8011CE94_ChillyWaters)
APPLY_ON_ENTER(func_8011C274_w02)
APPLY_ON_ENTER(func_8011BD24_w03)
APPLY_ON_ENTER(func_8011B350_w04)
APPLY_ON_ENTER(func_8011CC50_w05)
APPLY_ON_ENTER(func_8011B188_w06)
