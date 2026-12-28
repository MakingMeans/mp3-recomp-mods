# Casilla de objeto configurable (`mp3_item_space`)

Elige qué tan seguido sale Toad, Baby Bowser o el minijuego de objeto al caer en una casilla de objeto. Son pesos:

| Pesos (Toad, Baby Bowser, minijuego) | Resultado |
| --- | --- |
| 1, 1, 3 | El juego original: 20 %, 20 %, 60 % |
| 2, 1, 2 | Valores por defecto del mod: 40 %, 20 %, 40 % |
| 1, 0, 0 | Siempre Toad |
| 0, 0, 0 | Sin cambios |

Combínalo con `rare_items` para que Toad, además, dé objetos raros más a menudo.

## Cómo funciona

- Al caer en la casilla, `MBMain` comprueba si hay un hueco libre en el inventario (`MBItemFindEmpty`) y, si lo hay,
  tira `MBRand(5.0f)`: 0 Toad, 1 Baby Bowser, 2-4 minijuego.
- Un hook a `MBMasuEventCall` con tipo 3 (llegada a la casilla) detecta la casilla de objeto. En la siguiente llamada
  a `MBItemFindEmpty` el mod comprueba él mismo si hay hueco; solo entonces se prepara para la siguiente tirada.
- `MBRand` se reemplaza (`RECOMP_PATCH`) por una copia exacta de la del juego. Si está preparada y la tirada es de
  5, reparte el resultado según los pesos. Cualquier otra tirada o evento de casilla (fin de turno, dado) cancela la
  preparación: en el último turno el juego no tira. Usa los mismos dos números aleatorios, así que no consume más.
