# Objetos raros más probables (`mp3_rare_items`)

En la casilla de objeto, cuando aparece Toad con sus cajas, da un objeto raro (Koopa Kard, Barter Box, Lucky Charm
o Wacky Watch) con la probabilidad que elijas en el menú Mods: Original, 25 %, 50 % (por defecto), 75 % o Siempre.
Baby Bowser y el minijuego de objeto no cambian.

## Cómo funciona

- Al caer en la casilla de objeto, el juego elige al azar: Toad (20 %), Baby Bowser (20 %) o el minijuego (60 %).
- Toad elige uno de 6 premios con `MBRand(10)` dentro de `func_800F7FE8_shared_board` y llama a la función de la
  tabla `D_80101AE0_shared_board`. El premio 3 da el objeto raro. Sin el mod, sale el 0 %, 20 % o 30 % de las
  veces según la caja.
- El mod engancha `func_800F7FE8_shared_board_0010BC08` (`RECOMP_HOOK`). Con la probabilidad elegida apunta las 6
  entradas de la tabla al premio raro; si no, deja la tabla como la cargó el juego.
- Con "Original" no toca nada ni consume números aleatorios.

## Probar rápido

Pon la opción en "Siempre" y cae en casillas de objeto hasta que salga Toad.
