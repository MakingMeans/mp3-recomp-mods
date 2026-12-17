# Monedas de minijuegos (`mp3_minigame_coins`)

Multiplica las monedas que se ganan en cada minijuego: x1 (original), x1.5, x2 (por defecto), x3 o x5. Las pérdidas
de los minijuegos de batalla no cambian, y el resultado también cuenta para la Mini-Game Star.

## Cómo funciona

- Al terminar un minijuego, `GwPlayer[i].gameCoin` guarda lo que ganó cada jugador.
- Al abrirse la pantalla de resultados, `func_801059A0_mgresultboard` lo suma a `gamePrize` (Mini-Game Star) y más
  adelante a las monedas del jugador, con tope de 999.
- El mod engancha la entrada de `func_801059A0_mgresultboard` y multiplica los valores positivos antes de que el juego
  los use.
