# Precios de la tienda (`mp3_shop_prices`)

Cambia el precio de todos los objetos de las tiendas a un porcentaje del original: Gratis, 25 %, 50 % (por
defecto), 75 %, Original, 150 %, 200 % o 300 %. Afecta a las 6 tiendas, a la tienda por teléfono (Cellular Shopper)
y a cómo decide la computadora qué comprar.

## Cómo funciona

- Los precios están en `D_80100F94_shared_board`: un byte por número de objeto, `0xFF` si no se vende.
- Esa tabla vive en los datos del overlay del tablero y se recarga cada vez que se vuelve de un minijuego. Por eso el
  mod la reescribe al entrar en cada una de las 12 funciones que la leen: la tienda de cada tablero
  (`MB1Ev_ShopMasu`, `func_8010B1C8_w02`, `func_8010B734_w03`, `func_8010B1FC_w04`, `func_8010AC0C_w05`,
  `func_8010C9EC_w06`) y la elección de compra de la computadora (`func_8011CE94_ChillyWaters`, `func_8011C274_w02`,
  `func_8011BD24_w03`, `func_8011B350_w04`, `func_8011CC50_w05`, `func_8011B188_w06`).
- Guarda la tabla tal como la cargó el juego para no aplicar el porcentaje dos veces. Con "Gratis" el precio es 0;
  ninguna de esas funciones divide entre el precio.

## Quién puede entrar

El juego no deja entrar en la tienda con menos de 5 monedas y, una vez dentro, no comprueba si alcanza para los objetos
más baratos, porque en la tabla original todos cuestan 5. Con otros precios eso falla: con "Gratis" echaría a quien
tiene 0 monedas, y con 300 % dejaría llevarse por 5 monedas un objeto de 15. El mod hace que solo entre quien puede
pagar el objeto más barato: al empezar la comprobación (`MBItemFindEmpty`, dentro de la función de tienda) cambia por
un instante las monedas del jugador a 5 o a 4, y las devuelve antes del primer sonido o diálogo (`HuAudFXPlay`,
`MBDlgWinExec`, `MBDlgWinCreate`). En ese tiempo no pasa ningún fotograma.

Con "Gratis" no sale ningún número al comprar (el juego enseñaría "-0"): hook a `func_800E1934_shared_board`.

## Precio que se ve en el menú

El menú de la tienda no lee la tabla: el precio está escrito en el texto del mensaje (por ejemplo "Mushroom … x 5",
bancos 0x3B y 0x3D). El mod engancha `DecodeData`, que descomprime cada banco de mensajes entero, y al terminar busca
esas líneas (nombre resaltado, `)x`, 2 caracteres de número) y reescribe el número con el mismo porcentaje y redondeo
que la tabla. Con 300 % el precio más alto es 90, así que siempre cabe en los 2 caracteres.
