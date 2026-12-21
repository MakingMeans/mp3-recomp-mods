// Pruebas de shop_prices: la tabla de precios D_80100F94 (se reescribe al entrar en cada tienda) y el número del
// precio en el texto del menú (se reescribe al descomprimir un banco de mensajes con DecodeData). Los textos de
// aquí son inventados con el mismo formato que las líneas de precio del juego.
#include "harness.h"

unsigned char D_80100F94_shared_board[20];
static unsigned char kTable[20];

void shop_prices_on_MB1Ev_ShopMasu(void);
void shop_prices_on_func_8011CE94_ChillyWaters(void);
void shop_prices_decode_enter(unsigned int src, void *dest, int len, int type);
void shop_prices_decode_exit(void);

static const int kPercent[8] = { 0, 25, 50, 75, 100, 150, 200, 300 };

static void load_overlay(void) {
    int i;
    for (i = 0; i < 20; i++) {
        kTable[i] = 0xFF;
    }
    kTable[1] = 5;
    kTable[2] = 10;
    kTable[3] = 15;
    kTable[4] = 20;
    kTable[5] = 30;
    memcpy(D_80100F94_shared_board, kTable, sizeof kTable);
}

static int expected(int price, int option) {
    int v = (price * kPercent[option] + 50) / 100;
    if (kPercent[option] > 0 && v < 1) {
        v = 1;
    }
    return v;
}

static void table_prices(void) {
    int option, i, ok;
    for (option = 0; option < 8; option++) {
        load_overlay();
        cfg_reset();
        cfg_set("price", (unsigned)option);
        shop_prices_on_MB1Ev_ShopMasu();
        shop_prices_on_func_8011CE94_ChillyWaters();  // dos entradas seguidas no aplican el porcentaje dos veces
        ok = 1;
        for (i = 0; i < 20; i++) {
            int want = kTable[i] == 0xFF ? 0xFF : expected(kTable[i], option);
            if (D_80100F94_shared_board[i] != want) {
                ok = 0;
                printf("      objeto %d: %d en vez de %d\n", i, D_80100F94_shared_board[i], want);
            }
        }
        CHECK(ok, "tabla con la opción %d (%d %%)", option, kPercent[option]);
    }
}

static void overlay_reload(void) {
    load_overlay();
    cfg_reset();
    cfg_set("price", 6);  // 200 %
    shop_prices_on_MB1Ev_ShopMasu();
    load_overlay();  // vuelta de un minijuego: tabla original otra vez
    shop_prices_on_MB1Ev_ShopMasu();
    CHECK(D_80100F94_shared_board[2] == 20, "tras recargar: %d (debe ser 10 x 200 %% = 20)", D_80100F94_shared_board[2]);
}

// Línea de precio inventada: 0x0F nombre 0x16, relleno 0x0E y color 0x19, ')' 'x', 2 caracteres y 0x0D.
static int make_line(unsigned char *b, int price) {
    int n = 0;
    b[n++] = 0x0F;
    memcpy(b + n, "ItemA", 5);
    n += 5;
    b[n++] = 0x16;
    b[n++] = 0x0E;
    b[n++] = 0x0E;
    b[n++] = 0x19;
    b[n++] = ')';
    b[n++] = 'x';
    b[n++] = price >= 10 ? (unsigned char)('0' + price / 10) : ' ';
    b[n++] = (unsigned char)('0' + price % 10);
    b[n++] = 0x0D;
    return n;
}

static int read_price(const unsigned char *line) {
    const unsigned char *d = line + 12;
    return (d[0] == ' ' ? 0 : (d[0] - '0') * 10) + (d[1] - '0');
}

static void menu_text(void) {
    unsigned char bank[64];
    int option, price, len, ok;
    for (option = 0; option < 8; option++) {
        cfg_reset();
        cfg_set("price", (unsigned)option);
        ok = 1;
        for (price = 1; price <= 30; price++) {
            int want = expected(price, option);
            memset(bank, 0, sizeof bank);
            len = make_line(bank + 1, price) + 1;
            bank[0] = 0x0B;
            shop_prices_decode_enter(0x0121CAA0 + 0x100, bank, len, 1);
            shop_prices_decode_exit();
            if (read_price(bank + 1) != want) {
                ok = 0;
                printf("      precio %d con %d %%: el menú dice %d, la tabla cobra %d\n", price, kPercent[option],
                       read_price(bank + 1), want);
            }
        }
        CHECK(ok, "el menú muestra lo mismo que cobra la tabla (opción %d)", option);
    }
}

static void other_data_untouched(void) {
    unsigned char bank[64], copy[64];
    int len;
    cfg_reset();
    cfg_set("price", 7);
    len = make_line(bank, 10);
    memcpy(copy, bank, sizeof bank);
    shop_prices_decode_enter(0x00500000, bank, len, 1);  // fuera de los bancos de mensajes
    shop_prices_decode_exit();
    CHECK(memcmp(bank, copy, (size_t)len) == 0, "datos que no son mensajes no deben cambiar");
    bank[len - 1] = 'z';  // sin 0x0D al final no es una línea de precio
    memcpy(copy, bank, sizeof bank);
    shop_prices_decode_enter(0x0121CAA0, bank, len, 1);
    shop_prices_decode_exit();
    CHECK(memcmp(bank, copy, (size_t)len) == 0, "un texto parecido sin 0x0D no debe cambiar");
}

int main(void) {
    cfg_load_toml("mods/shop_prices/mod.toml");
    RUN(table_prices);
    RUN(overlay_reload);
    RUN(menu_text);
    RUN(other_data_untouched);
    return harness_done("shop_prices");
}
