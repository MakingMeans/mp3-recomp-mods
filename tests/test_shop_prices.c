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

void shop_prices_on_find_empty(int player);
void shop_prices_on_sound(void);
void shop_prices_on_dialog_exec(void);
void shop_prices_on_dialog_create(void);
void shop_prices_on_number(int player, int coins);
void shop_prices_after_number(void);

unsigned char GwPlayer[0x38 * 5];
signed char GwSystem[0x100];
short D_80102C20_shared_board[4] = { -1, -1, -1, -1 };

static const int kPercent[8] = { 0, 25, 50, 75, 100, 150, 200, 300 };

static void load_overlay(void) {
    int i;
    for (i = 0; i < 20; i++) {
        kTable[i] = 0xFF;
    }
    for (i = 0; i < 6; i++) {
        kTable[i] = 5;  // como en la ROM: los objetos 0 a 5 cuestan lo mismo
    }
    kTable[6] = 10;
    kTable[11] = 15;
    kTable[14] = 20;
    kTable[19] = 30;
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
    CHECK(D_80100F94_shared_board[6] == 20, "tras recargar: %d (debe ser 10 x 200 %% = 20)", D_80100F94_shared_board[6]);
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

// El port 0.2.141 o posterior da los textos de un personaje añadido en una dirección pasado el final de la ROM.
static void port_text(void) {
    unsigned char bank[64];
    int len;
    cfg_reset();
    cfg_set("price", 6);  // 200 %
    len = make_line(bank, 10);
    shop_prices_decode_enter(0x10000000, bank, len, 0);
    shop_prices_decode_exit();
    CHECK(read_price(bank) == 20, "texto dado por el port: el menú dice %d (debe ser 20)", read_price(bank));
    len = make_line(bank, 10);
    shop_prices_decode_enter(0x01FFFFF0, bank, len, 0);  // sigue siendo la ROM y no es texto
    shop_prices_decode_exit();
    CHECK(read_price(bank) == 10, "el final de la ROM no es texto: %d (debe seguir en 10)", read_price(bank));
}

// ---- La puerta de la tienda ----
static short *coins_of(int p) { return (short *)(GwPlayer + p * 0x38 + 0x0A); }

// Lo que hace el juego en cualquiera de las 6 tiendas (igual en todas según la ROM) hasta abrir el menú o despedir al
// jugador. Devuelve 1 si entra. onSpace: casilla de tienda (el dueño saluda); si no, tienda por teléfono.
static int visit_shop(int p, int onSpace) {
    short before = *coins_of(p);
    GwSystem[0x0F] = (signed char)p;
    shop_prices_on_MB1Ev_ShopMasu();
    if (onSpace) {
        shop_prices_on_sound();  // sonido al aparecer
        if (*coins_of(p) >= 5) {
            shop_prices_on_find_empty(p);
        }
        shop_prices_on_sound();  // saludo o despedida; después pasan cuadros
        CHECK(*coins_of(p) == before, "el saludo dejó %d monedas en vez de %d", *coins_of(p), before);
    }
    shop_prices_on_find_empty(p);
    if (*coins_of(p) < 5) {
        shop_prices_on_dialog_exec();
        CHECK(*coins_of(p) == before, "al despedir quedan %d monedas en vez de %d", *coins_of(p), before);
        return 0;
    }
    shop_prices_on_dialog_create();
    CHECK(*coins_of(p) == before, "al abrir el menú quedan %d monedas en vez de %d", *coins_of(p), before);
    return 1;
}

static void shop_door(void) {
    int option, coins, onSpace;
    for (option = 0; option < 8; option++) {
        int price = expected(5, option), ok = 1;
        cfg_reset();
        cfg_set("price", (unsigned)option);
        for (onSpace = 0; onSpace < 2; onSpace++) {
            for (coins = 0; coins <= 40; coins++) {
                int in;
                load_overlay();
                *coins_of(2) = (short)coins;
                in = visit_shop(2, onSpace);
                if (in != (coins >= price)) {
                    ok = 0;
                    printf("      %d %%, %d monedas, objeto barato a %d: %s\n", kPercent[option], coins, price,
                           in ? "entra" : "no entra");
                }
                // Compra: el juego vuelve a llamar a MBItemFindEmpty cuando ya cobró. No debe tocar las monedas.
                *coins_of(2) = 1;
                shop_prices_on_find_empty(2);
                if (*coins_of(2) != 1) {
                    ok = 0;
                    printf("      después de comprar, MBItemFindEmpty dejó %d monedas\n", *coins_of(2));
                }
            }
        }
        CHECK(ok, "entra quien puede pagar el objeto más barato (opción %d)", option);
    }
}

static void outside_the_shop(void) {
    load_overlay();
    cfg_reset();
    cfg_set("price", 0);
    *coins_of(1) = 2;
    shop_prices_on_find_empty(1);  // casilla de objeto, menú de objetos...
    CHECK(*coins_of(1) == 2, "fuera de la tienda no cambia las monedas: %d", *coins_of(1));
}

static void free_purchase_shows_nothing(void) {
    cfg_reset();
    cfg_set("price", 0);
    shop_prices_on_number(3, 0);
    CHECK(D_80102C20_shared_board[3] != -1, "con precio 0 el juego debe saltarse el número");
    shop_prices_after_number();
    CHECK(D_80102C20_shared_board[3] == -1, "al volver, el jugador queda sin número: %d", D_80102C20_shared_board[3]);
    shop_prices_on_number(3, -5);
    CHECK(D_80102C20_shared_board[3] == -1, "un cobro de verdad se enseña");
    cfg_set("price", 2);
    shop_prices_on_number(3, 0);
    CHECK(D_80102C20_shared_board[3] == -1, "sin Gratis no se toca");
    D_80102C20_shared_board[3] = 7;  // ya hay un número en pantalla
    cfg_set("price", 0);
    shop_prices_on_number(3, 0);
    shop_prices_after_number();
    CHECK(D_80102C20_shared_board[3] == 7, "un número que ya estaba en pantalla sigue: %d", D_80102C20_shared_board[3]);
    D_80102C20_shared_board[3] = -1;
}

// ---- Datos al azar (secuencia fija), comparados con otra forma de calcular lo mismo ----
static unsigned seed = 12345;
static int rnd(int n) {
    seed = seed * 1103515245u + 12345u;
    return (int)((seed >> 16) % (unsigned)n);
}

// Texto al azar hecho con los códigos de las líneas de precio: solo pueden cambiar los dos caracteres del número de
// una línea completa, y nunca nada fuera del banco.
static void random_text(void) {
    static const unsigned char kCodes[] = { 0x16, 0x16, 0x0E, 0x19, ')', ')', 'x', 'x', ' ', '0', '1', '5', '9', 0x0D, 'A' };
    unsigned char mem[96], want[96];
    int round, i, bad = 0, lines = 0;
    for (round = 0; round < 20000; round++) {
        int len = rnd(64), option = rnd(8), p;
        cfg_reset();
        cfg_set("price", (unsigned)option);
        for (i = 0; i < (int)sizeof mem; i++) {
            mem[i] = kCodes[rnd(sizeof kCodes)];
        }
        if (len > 24 && rnd(2)) {  // una línea completa con 0 a 14 de relleno; puede cortarla el final del banco
            unsigned char *b = mem + 16 + rnd(len - 6);
            int fill = rnd(15);
            *b++ = 0x16;
            while (fill--) {
                *b++ = rnd(2) ? 0x0E : 0x19;
            }
            memcpy(b, rnd(2) ? ")x 5\x0D" : ")x15\x0D", 5);
        }
        memcpy(want, mem, sizeof mem);
        // Referencia: desde cada final de línea hacia atrás.
        for (p = 16 + 5; p < 16 + len; p++) {
            unsigned char *d = want + p - 2;
            int k = p - 5, fill = 0, v;
            if (want[p] != 0x0D || want[p - 4] != ')' || want[p - 3] != 'x' || d[1] < '0' || d[1] > '9' ||
                !(d[0] == ' ' || (d[0] >= '0' && d[0] <= '9'))) {
                continue;
            }
            while (k >= 16 && (mem[k] == 0x0E || mem[k] == 0x19)) {
                k--;
                fill++;
            }
            if (k < 16 || mem[k] != 0x16 || fill > 11 || option == 4) {
                continue;
            }
            v = expected((d[0] == ' ' ? 0 : (d[0] - '0') * 10) + d[1] - '0', option);
            v = v > 99 ? 99 : v;
            d[0] = v < 10 ? ' ' : (unsigned char)('0' + v / 10);
            d[1] = (unsigned char)('0' + v % 10);
            lines++;
        }
        shop_prices_decode_enter(0x0121CAA0, mem + 16, len, 1);
        shop_prices_decode_exit();
        bad += memcmp(mem, want, sizeof mem) != 0;
    }
    CHECK(bad == 0, "%d de 20000 textos al azar cambiaron mal", bad);
    CHECK(lines > 1000, "solo hubo %d líneas de precio en los textos al azar", lines);
}

// Entradas en la tienda, recargas del tablero y cambios de la opción en cualquier orden.
static void random_visits(void) {
    int round, i, option = 4, bad = 0;
    load_overlay();
    for (round = 0; round < 5000; round++) {
        if (rnd(4) == 0) {
            option = rnd(8);
        }
        if (rnd(4) == 0) {
            load_overlay();
        }
        cfg_reset();
        cfg_set("price", (unsigned)option);
        shop_prices_on_MB1Ev_ShopMasu();
        for (i = 0; i < 20; i++) {
            bad += D_80100F94_shared_board[i] != (kTable[i] == 0xFF ? 0xFF : expected(kTable[i], option));
        }
        shop_prices_on_dialog_exec();
    }
    CHECK(bad == 0, "%d precios mal tras visitas, recargas y cambios de opción", bad);
}

// La puerta, con monedas y precios al azar: entra quien puede pagar el objeto más barato y las monedas no cambian.
static void random_door(void) {
    int round, bad = 0, lost = 0;
    for (round = 0; round < 5000; round++) {
        int player = rnd(4), coins = rnd(40), option = rnd(8), enters;
        short *coin = (short *)(GwPlayer + player * 0x38 + 0x0A);
        load_overlay();
        cfg_reset();
        cfg_set("price", (unsigned)option);
        GwSystem[0x0F] = (signed char)player;
        *coin = (short)coins;
        shop_prices_on_MB1Ev_ShopMasu();
        if (*coin >= 5) {  // saludo: el juego solo mira el hueco si hay 5 monedas
            shop_prices_on_find_empty(player);
            shop_prices_on_sound();
        }
        shop_prices_on_find_empty(rnd(2) ? player : -1);
        enters = *coin >= 5;
        if (enters) {
            shop_prices_on_dialog_create();
        } else {
            shop_prices_on_dialog_exec();
        }
        bad += enters != (coins >= expected(5, option));
        lost += *coin != coins;
    }
    CHECK(bad == 0, "la puerta falló %d veces de 5000", bad);
    CHECK(lost == 0, "las monedas cambiaron %d veces de 5000", lost);
}

int main(void) {
    cfg_load_toml("mods/shop_prices/mod.toml");
    RUN(table_prices);
    RUN(overlay_reload);
    RUN(menu_text);
    RUN(other_data_untouched);
    RUN(port_text);
    RUN(shop_door);
    RUN(outside_the_shop);
    RUN(free_purchase_shows_nothing);
    RUN(random_text);
    RUN(random_visits);
    RUN(random_door);
    return harness_done("shop_prices");
}
