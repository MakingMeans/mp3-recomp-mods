# Cambios

## 0.4.0 (2026-12-16)

- Nuevo: **Monedas de minijuegos** (`minigame_coins`), multiplicador de las monedas ganadas en minijuegos.
- **Precios de la tienda**: arreglado que los precios volvían a los originales después del primer minijuego. Ahora la
  tabla se aplica justo antes de que la lean la tienda y la computadora.
- **Casilla de objeto**: solo cambia la tirada si el jugador tiene hueco en el inventario (si no, el juego no tira y
  el cambio podía aplicarse a otra tirada más tarde).
- **Monedas de casillas azul y roja**: nueva opción para no duplicar en los últimos 5 turnos.
- **Estrellas bonus**: los contadores de memoria se reinician siempre al retomar una partida (antes podían quedar
  datos de otra partida). El cobro de tiendas se engancha en `MBCoinTakeCreateSound` para convivir con
  `space_coins`.
- **Partida corta**: no cambia el modo historia.
- **Estrellas bonus**: arreglados los movimientos de la ceremonia (la función que mueve a los personajes recibe 4
  argumentos y se le pasaban 3). Rich ahora cuenta también lo ganado en minijuegos de batalla y de duelo, y Rich y
  Champion ignoran los minijuegos de objeto. Revisado contra la ceremonia decompilada (PR #44 de la decompilación).
- **Precios de la tienda**: el menú de la tienda muestra el precio nuevo (antes mostraba el original, que está
  escrito en el texto del mensaje).
- **Monedas de minijuegos**: no toca los minijuegos de objeto.
- Símbolos de Mario Party 3: Recompiled 0.2.98 (sin cambios respecto a 0.2.18).

## 0.3.0 (2026-12-14)

- Nuevos: **Casilla de objeto configurable**, **Precios de la tienda** y **Monedas de casillas azul y roja**.
- **Estrellas bonus**: opción "Forzar BONUS".

## 0.2.0 (2026-12-13)

- **Estrellas bonus**: pool de 12 (Item, Shopping, Rich, Champion y Lucky).
- Nuevo: **Partida corta (pruebas)**.

## 0.1.0 (2026-12-13)

- Primeras versiones de **Objetos raros más probables** y **Estrellas bonus modernas**.
