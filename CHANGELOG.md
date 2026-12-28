# Cambios

## Sin publicar

- **Estrellas bonus** (0.4.2): la estrella Item no contaba los objetos que cambian de pantalla (guante de duelo,
  lámparas, amuleto de la suerte...). Ahora se cuentan en la tirada de dado de ese turno.
- **Monedas de minijuegos** (0.2.2): el multiplicador viene en x1 (antes, x2), para que el premio por puesto sea
  10 / 3 / 2 / 0 sin tocar nada.
- **Monedas de minijuegos** (0.2.1), premio por puesto:
  - Water Whirled daba el 2.º, el 3.º y el último al revés. El valor que se leía es la velocidad máxima de cada barco,
    y el juego se la sube a los de atrás.
  - Fridged Bridges daba por eliminado a quien caía al agua, pero el juego lo recoge y sigue. Ahora cuentan los puentes
    construidos, si lleva un bloque de hielo y lo cerca que está de su siguiente objetivo.
- **Precios de la tienda** (0.2.1):
  - Entra en la tienda quien puede pagar el objeto más barato al precio nuevo. Antes, con precios rebajados el juego
    echaba a quien tenía menos de 5 monedas aunque le alcanzara, y con precios subidos dejaba entrar a quien no llegaba
    y llevarse el objeto por lo que tuviera.
  - Con "Gratis" ya no sale "-0" al comprar.
  - El menú muestra el precio nuevo también cuando los mensajes los da un personaje añadido al juego (carpeta
    `character_mods`, Mario Party 3: Recompiled 0.2.141 o posterior).
- **Monedas de casillas azul y roja** (0.2.1): con 0 monedas ya no sale "-0", y el cobro de la casilla ya no puede
  cambiar otro pago del mismo turno cuando la cantidad elegida es la misma que la del juego.
- **Casilla de objeto** (0.2.1): caer en una casilla de objeto en el último turno ya no puede cambiar una tirada del
  jugador siguiente.
- `tools/texturas.py`: `--rango 0-360` son todos los tonos (antes, ninguno), un volcado a medias ya no para la conversión
  y `paquete .` pone bien el nombre del `.rtz`. `tools/anotar_asm.py` ya no pone nombres de datos con registros que la
  instrucción anterior o una llamada cambiaron.
- `python tests/run.py nombre` da error si no hay pruebas con ese nombre (antes decía que todo pasaba). `make` vuelve a
  compilar cuando cambia cualquier `.h`.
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
- Pruebas en el PC (`python tests/run.py`) de la lógica de los 7 mods, también con miles de casos al azar, y una
  prueba de los 7 mods como conjunto (`tests/test_juntos.py`).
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
