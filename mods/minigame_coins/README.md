# Monedas de minijuegos (`mp3_minigame_coins`)

Multiplica lo que se gana en los minijuegos de 4 jugadores, 1 contra 3 y 2 contra 2: x1 (original), x1.5, x2 (por
defecto), x3 o x5. Cuenta tanto las monedas recogidas como el premio por ganar, y el resultado también suma para la
Mini-Game Star. Los minijuegos de batalla, duelo, objeto y Game Guy no cambian.

## Cómo funciona

- Esos minijuegos terminan en la pantalla de resultados de `mgresultboard`. Allí cada jugador cobra
  `gameCoin + bonusCoin`: `gameCoin` son las monedas recogidas y `bonusCoin`, el premio por ganar (10).
- Al abrirse la pantalla, `func_801059A0_mgresultboard` suma ese total a `gamePrize` (Mini-Game Star). Después lo
  muestra y lo suma a las monedas del jugador, con tope de 999.
- El mod engancha la entrada de `func_801059A0_mgresultboard` y multiplica el total antes de que el juego lo use.
  `bonusCoin` no se toca, porque el juego marca como ganadores a los que tienen `bonusCoin >= 10`; la diferencia se
  suma a `gameCoin`. Un total de 0 o negativo no cambia.
