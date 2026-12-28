# Estrellas bonus modernas (`mp3_bonus_stars`)

Al final de la partida se entregan 2 o 3 estrellas bonus de un pool de 12, como en los Mario Party modernos.

| Estrella | Se la lleva quien… | De dónde sale el dato |
| --- | --- | --- |
| Mini-Game | más monedas ganó en minijuegos | `gamePrize`, del juego |
| Coin | más monedas tuvo a la vez | `coinPrize`, del juego |
| Happening | más casillas ? pisó | `hatenaPrize`, del juego |
| Bowser | más casillas de Bowser pisó | `kupaPrize`, del juego |
| Unlucky | más casillas rojas pisó | `redPrize`, del juego |
| Running | más casillas avanzó con el dado | contador del mod |
| Slow | menos casillas avanzó con el dado | contador del mod |
| Item | más objetos usó | contador del mod (*) |
| Shopping | más monedas gastó en tiendas | contador del mod (*) |
| Rich | más monedas consiguió en toda la partida | contador del mod (*) |
| Champion | más minijuegos ganó | contador del mod (*) |
| Lucky | sale un jugador al azar | sorteo |

(*) Estos contadores viven solo en memoria: si retomas una partida guardada, empiezan de cero. La opción
"Estrellas del sorteo" puede dejarlos fuera del modo Aleatorio.

Las estrellas modernas que dependen de cosas que Mario Party 3 no tiene (orbes, caramelos, aliados, globos, casillas
Spin o Friend, etc.) no están. Far Star es lo mismo que Running en este juego.

La opción **Forzar BONUS** (activa por defecto) hace que haya estrellas bonus aunque la opción BONUS de las reglas
esté apagada. Con el flag que eso enciende también aparecen los bloques ocultos de monedas, igual que con BONUS.

## Opciones (menú Mods)

| Opción | Valores | Por defecto |
| --- | --- | --- |
| Forzar BONUS | No, Sí | Sí |
| Modo | Aleatorio, Elegidas, Clásicas (las 3 del juego, igual que sin el mod) | Aleatorio |
| Cantidad | Según turnos, Siempre 2, Siempre 3 | Según turnos |
| Turnos para 3 estrellas | 10 a 50 | 30 (20 turnos: 2 estrellas; 35 o 50: 3) |
| Estrellas del sorteo | Todas, Sin las de memoria | Todas |
| Estrella 1, 2 y 3 | las 12 del pool; solo en modo Elegidas | Mini-Game, Coin, Happening |

Una estrella repetida en el modo Elegidas se entrega una sola vez.

## Cómo funciona

- `func_80108378_boardresult` es la función del juego que entrega las 3 estrellas bonus dentro de la ceremonia. El mod
  la reemplaza (`RECOMP_PATCH`) por una que repite paso a paso lo mismo para cada estrella elegida: presentación,
  búsqueda del valor más alto, anuncio con los nombres insertados y `func_80107F84_boardresult`, que lleva la estrella
  volando hasta cada ganador y suma 1. Si empatan los 4, nadie la recibe, como en el juego.
- Las estrellas del juego usan sus mensajes originales; las nuevas usan textos propios en el formato del juego
  (inglés, como el resto del juego).
- El ganador de la partida se calcula después con estrellas x 1000 + monedas, así que las estrellas bonus cuentan.
- Running y Slow: un hook a `MBMasuEventCall` con tipo 9 (se llama una vez por tirada, justo después de guardar la
  tirada en `mbWalkNum`) suma la tirada al jugador del turno. El total se guarda dividido entre 2 en `duelNo`
  (`GW_PLAYER+0x35`), que el modo fiesta no usa y la partida guardada sí conserva. Se pone a cero en partida nueva
  (hook a `MBSaveInit_0010C9A4`, que corre una vez al abrir la partida).
- Item: en la tirada de dado mira el bit 0 de `GwSystem.cur_player_used_item`, que el juego apaga al empezar el turno
  y solo deja puesto si el objeto se usó. Cuenta uno por turno. No sirve mirarlo al salir de `MBItemSelExec`: con los
  objetos que cambian de pantalla (guante de duelo, lámparas, amuleto de la suerte...) esa función no vuelve.
- Shopping: hooks a la función de tienda de cada tablero (`MB1Ev_ShopMasu`, `func_8010B1C8_w02`,
  `func_8010B734_w03`, `func_8010B1FC_w04`, `func_8010AC0C_w05`, `func_8010C9EC_w06`, encontradas porque leen la
  tabla de precios) y al cobro que hacen dentro (`MBCoinTakeCreate(jugador, -precio)`, enganchado en `MBCoinTakeCreateSound`).
- Rich: suma lo positivo de `MBPlayerCoinAdd` (tablero, también duelos y Game Guy, que se cobran ahí), lo ganado en
  los minijuegos 4P, 1vs3 y 2vs2 (`gameCoin + bonusCoin`, al salir de `func_801059A0_mgresultboard`) y lo ganado en
  las batallas (`gameCoin` al salir de `func_801060A4_mgresultbattle`, que reparte el bote).
- Champion: en esa misma pantalla, cada jugador con `bonusCoin >= 10` (el premio por ganar, con el que el juego marca
  a los ganadores) suma una victoria. Batalla, duelo, objeto y Game Guy tienen otra pantalla o ninguna y no cuentan.

## Probar

1. Activa también el mod "Partida corta (pruebas)" con 1 turno, y este con Modo en Elegidas, Cantidad en Siempre 3
   y las estrellas Bowser, Unlucky y Lucky.
2. Empieza una partida; tras un turno y un minijuego llega la ceremonia.
3. En la ceremonia deberían salir esas tres estrellas con sus textos.

Pendiente de comprobar en el juego: que las ventanas con texto propio se vean bien y que el contador de dados
sobreviva a guardar y retomar.
