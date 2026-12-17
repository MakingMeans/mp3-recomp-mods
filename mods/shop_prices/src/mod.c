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
    // Solo bancos de mensajes. Una descompresión anidada de otra cosa no borra el banco pendiente.
    if (src >= MSG_ROM_START && src < MSG_ROM_END) {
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

// Tienda de cada tablero (cobra y comprueba si alcanza) y elección de compra de la computadora.
#define APPLY_ON_ENTER(func) \
    RECOMP_HOOK(#func) void shop_prices_on_##func(void) { apply_prices(); }

APPLY_ON_ENTER(MB1Ev_ShopMasu)
APPLY_ON_ENTER(func_8010B1C8_w02)
APPLY_ON_ENTER(func_8010B734_w03)
APPLY_ON_ENTER(func_8010B1FC_w04)
APPLY_ON_ENTER(func_8010AC0C_w05)
APPLY_ON_ENTER(func_8010C9EC_w06)
APPLY_ON_ENTER(func_8011CE94_ChillyWaters)
APPLY_ON_ENTER(func_8011C274_w02)
APPLY_ON_ENTER(func_8011BD24_w03)
APPLY_ON_ENTER(func_8011B350_w04)
APPLY_ON_ENTER(func_8011CC50_w05)
APPLY_ON_ENTER(func_8011B188_w06)
