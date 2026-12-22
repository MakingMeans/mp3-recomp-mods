# Cambios

## Sin publicar

- `tools/texturas.py`: skins con texture packs de RT64 (`.rtz`). Activa el modo desarrollador, convierte el volcado
  del inspector a PNG con un índice, recolorea y empaqueta. Guía en `docs/texturas.md`.
- **Monedas de minijuegos** (0.2.0): nuevo premio por puesto en los minijuegos de 4 jugadores (1.º 10, 2.º 3,
  3.º 2, 4.º 0; activado de serie; Parasol Plummet, sin ganador, no cambia). El puesto sale de la cuenta de cada
  minijuego (puntos, distancia, carrera u orden de eliminación), que el mod lee antes de que se borre. Va antes del
  multiplicador.
- **Monedas de minijuegos** (0.1.1): ahora multiplica también el premio por ganar. Antes solo multiplicaba las
  monedas recogidas (`gameCoin`), y en la mayoría de minijuegos el ganador seguía cobrando 10 (el premio va en
  `bonusCoin`).
- **Estrellas bonus** (0.4.1): Champion cuenta como ganadores a los que el juego marca así (`bonusCoin >= 10`). Antes
  contaba a quien más monedas recogía, y en los minijuegos sin monedas que recoger no ganaba nadie. Rich cuenta
  también lo ganado en las batallas: su pantalla de resultados suma las monedas sin pasar por `MBPlayerCoinAdd`, y
  aunque la 0.4.0 decía contarlas, no lo hacía.
- Pruebas en el PC (`python tests/run.py`) de la lógica de los 7 mods.
- Corregidos los tipos de minijuego en el código y las notas: según la tabla de la ROM, 3 es batalla, 4 duelo y 5
  objeto (la decompilación los nombra mal). No cambia lo que hacen los mods.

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
