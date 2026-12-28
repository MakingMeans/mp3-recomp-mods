# Monedas de minijuegos (`mp3_minigame_coins`)

Dos opciones para lo que se gana en los minijuegos:

- **Premio por puesto** (activado de serie): en los minijuegos de 4 jugadores, 2.º y 3.º también cobran. 1.º 10,
  2.º 3, 3.º 2 y 4.º 0 monedas. Parasol Plummet, que no tiene ganador, queda como el original.
- **Multiplicador**: x1 (original), x1.5, x2 (de serie), x3 o x5 de lo que se gana en los de 4 jugadores, 1 contra 3
  y 2 contra 2. Cuenta las monedas recogidas y los premios, y también suma para la Mini-Game Star. Va después del
  premio por puesto: con x2 se cobra 20 / 6 / 4 / 0. Con x1 queda 10 / 3 / 2 / 0.

Batalla, duelo, objeto y Game Guy no cambian. En 1 contra 3 y 2 contra 2 solo cobran los ganadores, como en el
original.

## Reglas del premio por puesto

- El 1.º es quien el juego da como ganador (puede haber varios, como en Curtain Call o Ice Rink Risk); cobra sus 10.
- Los demás se ordenan con la cuenta del propio minijuego: puntos, aciertos, distancia al hoyo, puesto en la carrera,
  puentes construidos, o cuándo cayó o lo eliminaron (el que aguanta más queda mejor).
- Los empatados comparten el mejor puesto que ocupan. Un ganador y tres empatados: 10 / 3 / 3 / 3. Dos ganadores: el
  siguiente es 3.º.
- Si el juego termina sin ganador (empate arriba o se acaba el tiempo), nadie es 1.º: el mejor de los demás queda
  2.º y cobra 3.
- Parasol Plummet no tiene ganador (cada uno cobra lo que recoge) y no cambia.
- Lo que se recoge durante el minijuego se sigue cobrando aparte.

## Cómo funciona

- Esos minijuegos terminan en la pantalla de resultados de `mgresultboard`. Allí cada jugador cobra
  `gameCoin + bonusCoin`: `gameCoin` son las monedas recogidas y `bonusCoin`, el premio por ganar (10). La pantalla
  marca como ganadores a los que tienen `bonusCoin >= 10`.
- El juego no guarda el puesto de los que no ganan. Cada minijuego lleva su propia cuenta en la memoria de su overlay,
  que se borra antes de los resultados. El mod la lee al salir del minijuego (hook en `omOvlGotoEx`). En los que solo
  guardan si cada uno sigue o no, apunta durante la partida cuándo cae cada uno, con un hook en la función del
  minijuego que corre cada fotograma. Lo que se lee de cada uno está en `src/readers.c` y en
  `docs/investigacion.md` ("Puesto en los minijuegos de 4 jugadores").
- Al abrirse la pantalla de resultados (`func_801059A0_mgresultboard`, antes de que el juego use nada), el mod suma a
  `bonusCoin` el premio de cada puesto (por debajo de 10, así que no cuentan como ganadores ni para la estrella
  Champion de bonus_stars) y después aplica el multiplicador. El multiplicador no toca `bonusCoin` y suma la
  diferencia a `gameCoin`. Un total de 0 o negativo no cambia.
- La práctica antes del minijuego usa el mismo overlay; lo que se apunta en ella se borra al empezar la partida.
