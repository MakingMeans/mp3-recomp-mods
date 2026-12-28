# Notas de investigación

Direcciones y nombres de la versión USA de Mario Party 3 y de los símbolos del port (0.2.143, iguales desde la 0.2.18). Todo lo que sigue se
comprobó en la ROM o en la decompilación salvo lo marcado [sin verificar].

## Estado de la decompilación (2026-12-28)

Regla: revisar esta sección antes de trabajar. Si la decompilación o el port cambiaron, actualizarla y revisar contra
el código nuevo lo que usan los mods.

- La rama `main` de mariopartyrd/marioparty3 sigue en `00e1059` (23-oct), la que usa el port.
- Hay pull requests abiertos con mucho avance (el #44, "decomp-week2", del 15-dic): `boardresult` entero en C, casi
  todo `ovl_81_name` (ventanas de diálogo), `eeprom.c`, `mgresultboard` y gran parte de los tableros 1 a 5. Todo lo
  que usan los mods de este repo se revisó contra ese PR.
- Última comprobación (2026-12-16, noche): `main` sigue en `00e1059`; el #44 está en `69f9bae` (16-dic, el merge que
  trajo `boardresult` en C) y coinciden con él los prototipos, los offsets de `GW_PLAYER`/`GW_SYSTEM` y las copias
  exactas de `MBCoinChangeCreate`/`MBCoinTakeCreate`. El port 0.2.99 (`2e0f587`) mantiene `syms/`, `lib/marioparty3`
  y N64Recomp (`81213c1`), y ni su `us.toml` ni sus parches (ni los de `lib/mario-party-engine`) tocan las funciones
  que enganchan o reemplazan los mods. La 0.2.61 usa el mismo N64Recomp, así que los `.nrm` también le sirven.
- Comprobación del 2026-12-21: `main` avanzó a `6c8b406` (20-dic, merge del #41). Ese cambio renombra
  `func_800D8F0C_name_81` → `MBDModelDispOff` y `func_800D8F3C_name_81` → `MBDModelKill` (las usa `bonus_stars`) y
  declara `func_800EBF2C_name_81` como `Process *(Vec *, Vec *, Vec *, s32)`, igual que el uso del mod. El #44 sigue
  en `69f9bae`. El port 0.2.119 (`4e937bd`, 21-dic) sigue con `lib/marioparty3` en `00e1059`, los mismos `syms/` y
  N64Recomp `81213c1`; sus parches nuevos (`netplay.c`, `window_text.c`) no tocan funciones de los mods. Cuando el
  port actualice `lib/marioparty3`, hay que cambiar esos dos nombres en `bonus_stars` (si no, no compila).
- Comprobación del 2026-12-22 (auditoría): `main` sigue en `6c8b406` y el #44 en `69f9bae`. El port 0.2.121
  (`5426f99`) solo trae arreglos de panorámica y de dibujo (Spotlight Swim, Silly Screws, Log Jam, casillas del
  tablero): mismos `syms/`, `lib/marioparty3` en `00e1059`; sus parches nuevos (`silly_screws.c`, las `m255_*`) y el
  hook de `func_800579E4_main` no tocan ninguna de las 39 funciones que enganchan o reemplazan los mods. Solo
  `omOvlGotoEx` lleva también hook del port, y los dos conviven.
- Comprobación del 2026-12-28:
  - Decompilación: `main` sigue en `6c8b406`. El #44 y los #42 a #47 se cerraron sin unir (22-dic); los sustituyen PR
    pequeños, uno por minijuego (#50 a #65). El C de Water Whirled (#65), Ice Rink Risk (#56), Picture Imperfect (#59)
    y Toadstool Titan (#55) se comparó con los lectores de `minigame_coins`: el de Water Whirled estaba al revés
    (arreglado en la 0.2.1) y los otros tres son correctos. Del #51 (Aces High) solo hay la pantalla del ganador.
  - Si se unen y el port actualiza sus `syms/`, cambian estos nombres que usa `minigame_coins`:
    `func_80106198_ice_rink_risk` → `iceRinkRisk_Main`, `D_801085FC_ice_rink_risk` → `iceRinkRisk_PlayerAlive`,
    `D_8010F616_toadstool_titan` → `toadstoolTitan_PlayerStateTbl` y `D_8010A190_water_whirled` →
    `waterWhirled_MaxSpeed`.
  - Port 0.2.143 (`c917698`): mismos `syms/`, `lib/marioparty3` en `00e1059`. Sus parches nuevos son `DataInfoRead`,
    `func_80036448_main` y `DecodeData` (`patches/character_mods.c`, desde la 0.2.141). `shop_prices` engancha
    `DecodeData`: los hooks sobre una función parcheada por el port funcionan (`regenerate_with_hooks` del runtime y
    `docs/mods.md` del motor); lo que no carga es un `RECOMP_PATCH`. Los hooks nuevos de `us.toml` no tocan ninguna
    función de los mods (41 después de la auditoría de ese día: 37 con hook y 4 reemplazadas).
  - Rebobinar y guardar estado (0.2.138): la memoria de los mods está en la RDRAM y vuelve atrás con el juego.
  - `main` del port en `69867b7` (prepara la 0.2.144): solo cambian los personajes añadidos y el renderizador; nada en
    `patches/`, `us.toml`, `syms/` ni `lib/marioparty3`.
  - Partidas en línea (ocultas, `MPNET_ONLINE=1`): `identity_of` (`lib/mario-party-engine/src/netplay/engine_native.cpp`)
    compara el programa, la ROM, los mods activos en orden (id, versión y SHA-256 del archivo) y 4 ajustes generales del
    juego. Las opciones de los mods no están: con opciones distintas la sala deja entrar y las partidas se separan
    [separación sin verificar en juego].
- Los mods pueden llamar a sus propias funciones por puntero (la tabla de lectores de `minigame_coins`): el runtime
  registra cada función del mod en la tabla de búsqueda al cargarlo (`add_loaded_function`, `librecomp/src/mods.cpp`
  ~línea 2437, N64ModernRuntime `cdf5abb`) y reubica los punteros de sus datos (R_MIPS_32, ~línea 2269).

## Estrellas bonus (overlay boardresult, 0x4F)

- `func_8010BA98_boardresult` es el proceso del overlay: llama a `func_80105BD8_boardresult` (telón y cañón) y
  después a `func_80109754_boardresult` (la ceremonia entre nubes). El port engancha esa última para la pantalla
  ancha; las demás están libres.
- Dentro de la ceremonia, `GWBoardFlagCheck(0xF)` decide:
  - activo: llama a `func_80108378_boardresult(arg)`, que entrega las 3 estrellas bonus una tras otra;
  - apagado: muestra el mensaje 0x1412 ("resultados finales") y sigue.
- Después, en los dos casos, la ceremonia calcula el puesto de cada jugador con `estrellas * 1000 + monedas`, leyendo
  `GwPlayer[i].star` y `GwPlayer[i].coin`. Las estrellas que se sumen antes cuentan para el ganador.
- El flag 0xF lo pone `MBSaveInit` a partir del flag global 0x1B (opción BONUS del menú de reglas [sin verificar]).
  El mismo flag activa los bloques ocultos de monedas durante el tablero.

### Cómo entrega cada estrella `func_80108378_boardresult`

Para cada categoría (Minigame con `gamePrize`, Coin con `coinPrize`, Happening con `hatenaPrize`):

1. Mensaje de presentación con `func_800EB164_name_81(-1, mensaje)`.
2. Busca el máximo entre los 4 jugadores (empieza en -100000) y marca a todos los que lo tienen.
3. Mensaje del ganador según cuántos empataron (tabla de 4 mensajes) con `func_800EB4DC_name_81`, que inserta los
   nombres de los jugadores.
4. Si empataron los 4, no da estrella. Si no, `func_80107F84_boardresult(u8 ganadores[4])` mueve la estrella hasta
   cada ganador y suma 1 a `GwPlayer[i].star` (tope 99).

`func_800EBF2C_name_81(Vec *pos, Vec *destino, Vec *pos, s32 cuadros)` mueve un objeto: el tercer argumento es otra
vez la posición.

Consecuencia: un premio con el mismo valor para todos se anuncia como empate de 4 y no entrega nada. Para dar solo 2
estrellas, o estrellas nuevas, lo limpio es un `RECOMP_PATCH` de `func_80108378_boardresult` que reutilice
`func_800EB164_name_81`, `func_800EB4DC_name_81` y `func_80107F84_boardresult`. El port no engancha ninguna de las
tres.

### Mensajes (banco 0x14)

| Número | Uso |
| --- | --- |
| 0x1402 | Presentación de las estrellas bonus |
| 0x1403, 0x1408, 0x140D | Presentación de Minigame, Coin y Happening |
| 0x1404-0x1407 | Ganadores de Minigame: 1, 2, 3 o 4 empatados |
| 0x1409-0x140C | Ganadores de Coin |
| 0x140E-0x1411 | Ganadores de Happening |
| 0x1412 | Paso a los resultados finales |

Formato del texto: `0x0B` abre, `0x0A` salto de línea, `0x11`-`0x14` insertan nombres, `0x82` coma, `0x85` punto,
`0xC2` exclamación, `0xC3` interrogación, `0xFF` espera al botón. `0x02`, `0x05`, `0x07` y `0x0F`-`0x16` son colores
y estilo. Las letras son ASCII; el apóstrofo se escribe `\` y el guion `=`.

Ancho de línea: las de la ceremonia original llegan a 29 caracteres y otros diálogos del tablero, a 44 (por ejemplo,
el banco 0x0C). Los nombres de personaje miden hasta 7 (WALUIGI; mensajes 0x1C00-0x1C07).

Las ventanas aceptan un puntero a texto propio en lugar de un número de mensaje (`MAKE_MESSID_PTR` en
`include/game/window.h` de la decompilación); costume_swap ya lo usa.

## Guardado de la partida a medio tablero

- `func_80050974_main` restaura cada jugador con `func_8004F95C_main`, que pone el jugador a cero y copia campos
  según la tabla `D_800A1DF8_main` (entradas de 3 bytes: bits, cantidad, offset).
- Campos de `GW_PLAYER` que se guardan: 0x01-0x04, 0x0A (`coin`, 10 bits), 0x0E (`star`, 7 bits), 0x0F-0x1D, y
  **todos los contadores de premios**: 0x28 `gamePrize` y 0x2A `coinPrize` (16 bits), 0x2C-0x35 (8 bits cada uno).
- `unk_36[2]` (0x36-0x37) **no** se guarda.
- `duelNo` (0x35) se guarda y el modo fiesta no lo usa ni lo pone a cero (`MBSaveInit` no lo toca): es el hueco
  libre para un contador nuevo de 8 bits. Los duelos lo ponen a -1 al empezar (`opduel`, `opdueltutorial`) y no leen
  lo que deje el modo fiesta. Caso raro sin tratar: una partida de fiesta empezada sin `bonus_stars` justo después de un
  duelo, y retomada con el mod, puede traer 255.

## Casilla de objeto (overlay shared_board, decompilado)

- `MBMain` (`10C230.c`): `MBRand(5)` elige Toad (0), Baby Bowser (1) o el minijuego de objeto (resto).
- `func_800F7FE8_shared_board` (`10AD50.c`): Toad o Baby Bowser; `MBRand(10)` y la caja elegida deciden el premio, y
  se llama a la función de `D_80101AE0_shared_board` (Toad) o `D_80101AF8_shared_board` (Baby Bowser).
- Premio raro de Toad: `func_800F7D98` → `func_800F7578`, que elige de `D_80101A40_shared_board`.
- En el último turno, `MBMain` enseña un mensaje y no mira el inventario ni tira.
- El minijuego de objeto deja el objeto ganado en `GwPlayer.bonusCoin`; `MBMain` lo copia al inventario.
- Los bloques ocultos (monedas, estrella y objeto) solo se colocan en casillas azules: `MBMasuKakusiBlockGet` pide
  `MBMasuBlockGet(1 << SPACE_BLUE, …)` y la tabla `D_80101468_shared_board` (máscara por tipo de casilla, en la ROM)
  solo da el bit 1 << 1 al tipo azul. Nunca coinciden con una casilla de objeto.

## Minijuegos

- `D_800A6D44_main`: una entrada de 0x14 bytes por minijuego; el byte 0 es el tipo. Según la tabla de la ROM: 0 4P,
  1 1vs3, 2 2vs2, 3 batalla (Locked Out, Merry-Go-Chomp), 4 duelo, 5 objeto (Hey, Batter, Batter!), 6 Game Guy. El
  enum `MINIGAME_TYPE` de la decompilación llama `MINIGAME_ITEM` al 3 y `MINIGAME_BATTLE` al 4: a partir del 3 está
  mal. El minijuego actual es `GwSystem.minigame_index` (0x10), contando desde 1.
- Pantalla de resultados según el tipo (`func_801061EC_inst`, `inst/4DEB60.c`): 0-2 → `mgresultboard` (overlay
  0x71), 3 → `mgresultbattle` (0x74), 4 → `mgresultduel` (0x73) solo en el modo duelo, 6 → `mgresultdealer` (0x72).
  El 5 (objeto) no tiene pantalla de resultados.
- `func_801059A0_mgresultboard` suma `gameCoin + bonusCoin` a `gamePrize`; después muestra ese total y lo paga a cada
  jugador si es mayor que 0 (tope 999).
- El premio de ganar (10 monedas) va en `bonusCoin` (`bonusCoin = 10` o `+= 10` en los minijuegos decompilados) y
  las monedas recogidas durante el juego en `gameCoin`. En la mayoría de los 4P, 1vs3 y 2vs2 los ganadores acaban
  con `gameCoin = 0` y `bonusCoin = 10`. La pantalla de resultados marca como ganadores a los que tienen
  `bonusCoin >= 10` (`4E6DC0.c`, ~línea 330).
- `mgresultbattle` reparte el bote en `gameCoin` (`func_801060A4_mgresultbattle`), lo suma directamente a `coin` y
  llama a `MBPlayerCoinAdd(jugador, 0)`. En batalla, `bonusCoin` guarda el puesto. Si los 4 tienen `bonusCoin == 3`,
  `func_801059A0_mgresultbattle` sale antes de repartir.
- El duelo (en el modo fiesta) y Game Guy cobran en el tablero con `MBCoinTakeCreateSound` (`MBKettouResultExec` y
  `10C230.c` ~línea 2087), que siempre acaba en `MBPlayerCoinAdd`.

### Puesto en los minijuegos de 4 jugadores (`minigame_coins`, `readers.c`)

El juego solo marca a los ganadores (`bonusCoin = 10` o `+= 10`); el puesto de los demás no se guarda en ningún
sitio común. Cada minijuego lleva su propia cuenta en la memoria de su overlay, que ya no está cuando abre
`mgresultboard`. Lo que sigue sale de la decompilación (PR #44) y del asm de cada overlay; los minijuegos salen todos
con `omOvlReturnEx(1)` y todos los cambios de overlay pasan por `omOvlGotoEx`, a cuya entrada `omovl` (0x800CE200)
sigue siendo el minijuego. Los objetos son `omObjData` (`include/obj.h`): posición en +0x18, `work[0]` en +0x4C y
datos propios en +0x5C. `D_800EC598_minigame` son los objetos de los jugadores del minijuego. Las "funciones de
cada fotograma" son la función (`obj->func`, +0x14) del objeto que dirige el minijuego, salvo donde se dice.

| Minijuego (overlay) | Ganador | Orden de los demás | Confianza |
| --- | --- | --- | --- |
| Treadmill Grill (0x15) | el único que queda (`D_8010B054`) | `D_8010AF84[jugador]` = 1 al caer; orden apuntado en `func_801062DC` | confirmado (causa de la caída inferida) |
| Toadstool Titan (0x16) | el que aplasta a los otros 3 | `D_8010F616[grupo]` pasa de 0 a contar al ser aplastado; jugador en el byte 1 de `D_8010F528[grupo]` (0x10); orden en `func_801060AC` | confirmado |
| Aces High (0x17) | el único con más vida | `*D_8010DE68` (4 aviones): datos +0 estado (4-6 derribado), +2 jugador, +0x26 vida; orden de derribo en `func_80105E84` | confirmado |
| Bounce 'n' Trounce (0x18) | el único que queda (`D_8010AEBE`) | `*D_8010AEDC`: datos +0 jugador, +2 estado (2 cayendo, 3 fuera); orden en `func_80105CBC` | confirmado |
| Ice Rink Risk (0x19) | todos los que siguen | `D_801085FC[jugador]` = 1 en juego, 0 al chocar; orden en `func_80106198` | confirmado |
| Chip Shot Challenge (0x1B) | el más cerca del hoyo (por la parte entera; si dos coinciden, nadie) | `D_8010A8F0[jugador]` = distancia (f32), 10000 si se salió | confirmado |
| Parasol Plummet (0x1C) | ninguno: paga las monedas recogidas (`gameCoin`, `func_80106E14`); el mod lo deja como el original (decisión del usuario, 2026-12-21) | `gameCoin` | confirmado |
| Messy Memory (0x1D) | el que más acierta, con 4 o más | `D_80115D76[jugador]` = aciertos; `D_80111630` el orden del juego | confirmado |
| Picture Imperfect (0x1E) | el que más puntos tiene | objeto i de `D_800EC598`: datos +0x59 jugador, +0x158 puntero al marcador, puntos en +4 (s8) | confirmado |
| Mario's Puzzle Party (0x1F) | más puntos al llegar al objetivo, o el último con tablero | `D_80116128[jugador]` puntos, `D_80116168[jugador]` = 1 tablero lleno; los tableros son procesos (`omAddPrcObj`), orden en la entrada de `func_80105E88` | confirmado (objetivo inferido) |
| The Beat Goes On (0x20) | el último que no falla | `D_800EC598`: `work[0]` 5 al fallar, 10 fuera; jugador en datos +0x59; orden en `func_80106358` | confirmado |
| M.P.I.Q. (0x21) | el primero en acertar 3 | `D_8010C9C8[jugador]` = aciertos | confirmado |
| Curtain Call (0x22) | todos los que no fallan en 3 rondas | `D_8010B534` (bloques de 0x84): +0 objeto (`work[0]` = jugador), +4 fuera; `func_8010982C` los cuenta al acabar cada ronda (`D_8010CEFE`, 0-2) | confirmado |
| Water Whirled (0x23) | el primero en dar 5 vueltas | `D_8010A190[jugador]`: velocidad máxima según el puesto, que calcula `func_80106A58` cada fotograma; ayuda a los de atrás, así que más baja = mejor (`D_8010A2E0`: 45 el último, 42.5, 41 y 40 el primero) | confirmado (ROM y PR #65) |
| Fridged Bridges (0x24) | el que llega a la meta del centro (al azar si llegan varios) | caer al agua no elimina: `func_8010A360` lo recoge y sigue. `*D_8010DA64` (4 objetos): datos +2 jugador, +6 llegó, +0x24 puentes construidos (0-3), +0x28 lleva un bloque, +0x5C y +0x64 dónde está de pie o reaparece; `D_8010DA00[jugador]` (x, z) sus bloques. Llegar, puentes, bloque, cercanía al siguiente objetivo | confirmado (meta en el centro inferida) |
| Awful Tower (0x25) | el que llega arriba (`D_8010D3FC`, lado) | `D_8010CBFC[lado]` plataforma (−1 en el aire), `D_8010D3A8[lado]` objeto, `D_8010D3CC[jugador]` lado; última plataforma apuntada en `func_80108E8C` (por jugador) | confirmado (cada plataforma suma 1; la 15 es la cima) |
| Cheep Cheep Chase (0x26) | uno de los que cruzan la meta | `*D_8010E364` (bloques de 0x28): byte +1 = 4 al ser atrapado; `func_8010C440` (cada fotograma, los 4) | confirmado (corren hacia -z: el pez los atrapa a 300 por detrás, en +z) |
| Pipe Cleaners (0x27) | el de más puntos | `D_8010AB30` (bloques de 0x38): +4 objeto (`work[0]` = jugador), +8 puntos | confirmado |
| Snowball Summit (0x28) | el único que queda | `D_8010F9B8` (bloques de 0x9C): +0 estado (90 caído), +0x78 objeto; orden en `func_8010D86C` (llamada desde el objeto que dirige) | confirmado |
| Rockin' Raceway (0x2C) | el primero en la meta | `D_80111AF0[puesto]` = coche (`func_8010803C`, cada fotograma); el coche i es del jugador i (tabla de la ROM en `0x80111560`, que nadie escribe) | confirmado |

- Sin ganador (empate arriba o se acaba el tiempo) el juego no paga a nadie: Chip Shot si dos empatan, Messy Memory
  con menos de 4 aciertos, M.P.I.Q. sin un único mejor, Aces High con la vida empatada, Treadmill Grill, Bounce,
  Snowball Summit o Toadstool Titan con 2 o más en pie al acabar, Picture Imperfect con todos a 0, Water Whirled,
  Fridged Bridges, Awful Tower y Rockin' Raceway por tiempo, Cheep Cheep Chase si atrapa a los 4, Puzzle Party si
  se llenan todos.
- Ninguno de los 20 resta monedas. Recogen monedas (`gameCoin`) Parasol Plummet y Awful Tower (`func_80106C44`).

## Casillas azul y roja

- `MBMain` (`10C230.c`, ~línea 2930): azul = 3 monedas, roja = -3, el doble si el flag de tablero 2 (últimos 5
  turnos) está activo. Llama a `MBCoinChangeCreate(jugador, n)` y luego a `MBCoinTakeCreate(jugador, n)`.
- La llegada a la casilla dispara `MBMasuEventCall(casilla, 3)` antes del cobro; cada tirada de dado,
  `MBMasuEventCall(casilla, 9)`.
- Ningún tablero registra eventos de llegada de tipo 3 o 4, y el único que mueve al jugador de sitio (el lago de Chilly
  Waters, `MB1Ev_Lake`) es de tipo 5, después del cobro: la casilla que se cobra es siempre la de la llegada.

## Tienda

- Precios en `D_80100F94_shared_board[20]` (por número de objeto, `0xFF` = no se vende). La leen la función de
  tienda de cada tablero (para cobrar y ver si alcanza) y la de la computadora que decide qué comprar.
- El menú de la tienda no lee la tabla: el precio está escrito en el texto (bancos 0x3B y 0x3D, líneas
  `0x0F nombre 0x16 … ')' 'x' NN 0x0D`, con el número en 2 caracteres).
- Función de tienda por tablero: `MB1Ev_ShopMasu`, `func_8010B1C8_w02`, `func_8010B734_w03`, `func_8010B1FC_w04`,
  `func_8010AC0C_w05`, `func_8010C9EC_w06`. Cobran con `MBCoinTakeCreate(jugador, -precio)`.
- Las 6 echan a quien tiene menos de 5 monedas (número fijo en el código) y dentro no comprueban si alcanza para los
  objetos 0 a 5, que en la tabla cuestan 5. Entre `MBItemFindEmpty` y el primer diálogo no ceden el proceso.
- Una vez dentro (pasado el hueco libre), las 6 llegan siempre a un diálogo antes de terminar. `shop_prices` cuenta con
  eso para devolver las monedas que cambia al entrar.
- En la ROM hay 68 líneas de precio, con 2 a 7 bytes de relleno entre el nombre y el número. Otras 4 líneas `)x NN` no
  son de la tienda (peaje, estrella y Boo). El texto se decodifica cada vez que se usa (`func_800364DC_main`).
- `func_800E1934_shared_board` (el número sobre el jugador) pinta "-0" con 0 monedas, y no hace nada si
  `D_80102C20_shared_board[jugador]` no es -1 (ya tiene un número en pantalla).

## Objetos usados

- `GwSystem.cur_player_used_item`, bit 0: `MBItemSelExec` lo pone al elegir un objeto y lo quita si se cancela; `MBMain`
  lo apaga al empezar cada turno.
- Los objetos que cambian de overlay dejan el proceso en `HuPrcSleep(-1)` y `MBItemSelExec` no vuelve: un hook de salida
  no corre. Lo mismo vale para cualquier función del juego que acabe así.
- El tablero 3 puede tirar el dado dos veces en un turno (vuelve a la tirada desde su casilla ?).

## Personajes y skins en el port (desde la 0.2.141)

- **Party Extras** (pestaña General, apagado de serie; cuenta desde el siguiente arranque) añade a la selección de
  personaje a Toad, Baby Bowser y Game Guy, hechos con la ROM del jugador. No valen en partidas en línea.
- Con Party Extras encendido, el port carga también las carpetas de `character_mods\`, al lado de `saves` (no de
  `mods`): cada una es una skin de uno de los 8 personajes, y se cambia en la selección (L y R en la 0.2.143; Z en la
  siguiente). Su `docs/character_mods.md` explica cómo instalar un personaje hecho para una ROM parcheada con
  `tools/mods/character_pack.py`.
- Formato (`src/game/character_mods.cpp`): `character.json` (`name`, `plays_as` de 0 Mario a 7 Daisy, `description`) y
  `files/DIR/FILE`, archivos del sistema de archivos del juego sin comprimir (modelos, animaciones, imágenes). Una skin
  con solo el modelo recoloreado debería bastar, sin volcar texturas desde el juego [sin verificar].
- Los archivos de una skin salen de la ROM: no van al repo.

## Mario Party 2

- `SpaceData` (0x24 bytes) es igual en los dos juegos y los contadores de premios están en los mismos offsets.
- Archivos de casillas: el mismo formato en los dos juegos. Cabecera de 8 bytes (u16 casillas, u16 caminos, u16
  offset de las casillas = 8, u16 offset de los caminos), 16 bytes por casilla (u16, u16 tipo, x, y, z en float) y
  después los caminos. El cargador de MP2 (`func_8005485C_5545C`) hace lo mismo que `MBMasuCreate` de MP3.
- Dónde están (sistema de archivos de datos: MP3 en ROM 0x557E20, MP2 en ROM 0x41DD30):

| Juego | Carpeta:archivo | Contenido |
| --- | --- | --- |
| MP3 | 13:23A a 13:23F | Los 6 tableros de fiesta (138 a 154 casillas) |
| MP3 | 13:240 a 13:247 | Tableros de duelo y otros pequeños |
| MP2 | 0A:040 a 0A:045 | Los 6 tableros (113 a 182 casillas), cargados por los overlays 0x3E, 0x41, 0x43, 0x45, 0x47 y 0x49 |
| MP2 | 0A:046 a 0A:050 | Mapas pequeños |

- Western Land es el overlay 0x3E y Space Land el 0x45 (us.toml del port de MP2); el orden de los demás es
  probablemente Pirate, Horror, Mystery y Bowser Land [sin verificar].
- Los tipos de casilla no coinciden en uso: los tableros de MP2 usan los tipos 10 y 11, que el enum de MP3 define
  (SPACE_UNK2 y SPACE_UNK3) pero ningún tablero de MP3 usa; MP3 usa el 15 (Game Guy). Los dos usan muchas casillas
  tipo 3 (nodos invisibles del camino).
- El código de cada tablero de MP3 usa casillas por número (por ejemplo `MBMasuGet(0x6C)` en Waluigi's Island), así
  que cambiar solo el archivo de casillas rompe los eventos. Un tablero de MP2 jugable en MP3 necesita también su
  escenario y su lógica (estrellas, eventos), y el código de los tableros de MP2 sigue sin decompilar.
