# Monedas de casillas azul y roja (`mp3_space_coins`)

Elige cuántas monedas da una casilla azul y cuántas quita una roja (0 a 20; por defecto 5 y 5; el juego usa 3). En
los últimos 5 turnos se duplican, como en el juego, salvo que pongas "Doble en los últimos 5 turnos" en No.

## Cómo funciona

- `MBMain` calcula 3 (o 6) y llama a `MBCoinChangeCreate` (el número sobre el jugador) y a `MBCoinTakeCreate` (el
  cobro con su animación).
- Un hook a `MBMasuEventCall` con tipo 3 dice en qué casilla cayó el jugador.
- Las dos funciones se reemplazan (`RECOMP_PATCH`) por copias exactas que, solo para ese cobro, cambian la cantidad. Con 0 monedas
  no sale ningún número (el juego enseñaría "-0").

Nota: como este mod reemplaza `MBCoinTakeCreate`, otros mods deberían enganchar `MBCoinTakeCreateSound` en su
lugar (así lo hace `bonus_stars`).
