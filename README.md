# Mods de Mario Party 3 (familia)

Mods para [Mario Party 3: Recompiled](https://github.com/n64hub/mario-party-3-recomp), el port nativo para PC.
Hechos por diversión, para jugar en familia y sin fines de lucro. Cada mod vive en su propia carpeta dentro de
`mods/` y se configura desde el menú **Mods** del juego.

> Este repositorio no contiene la ROM ni nada extraído de ella. Necesitas tu propia copia del juego.

## Mods

| Mod | Archivo | Qué hace | Estado |
| --- | --- | --- | --- |
| [Estrellas bonus modernas](mods/bonus_stars) | `mp3_bonus_stars.nrm` | 2 o 3 estrellas bonus de un pool de 12, al azar o elegidas | 0.4, sin probar en juego |
| [Objetos raros más probables](mods/rare_items) | `mp3_rare_items.nrm` | Toad da objetos raros con la probabilidad que elijas | 0.1, sin probar en juego |
| [Casilla de objeto configurable](mods/item_space) | `mp3_item_space.nrm` | Pesos de Toad, Baby Bowser y minijuego en la casilla de objeto | 0.2, sin probar en juego |
| [Precios de la tienda](mods/shop_prices) | `mp3_shop_prices.nrm` | Objetos gratis, más baratos o más caros (también en el menú) | 0.2, sin probar en juego |
| [Monedas de casillas azul y roja](mods/space_coins) | `mp3_space_coins.nrm` | Cuántas monedas da la azul y quita la roja | 0.2, sin probar en juego |
| [Monedas de minijuegos](mods/minigame_coins) | `mp3_minigame_coins.nrm` | Premio por puesto (10 / 3 / 2 / 0) y multiplicador de lo ganado en minijuegos | 0.2, sin probar en juego |
| [Partida corta (pruebas)](mods/short_game) | `mp3_short_game.nrm` | Partidas nuevas de 1 turno o los que elijas, para probar rápido | 0.2, sin probar en juego |

Todos se pueden activar a la vez.

## Instalar (Windows)

1. Descarga los `.nrm` de la última versión en [Releases](../../releases) (o compílalos, ver abajo).
2. Cópialos en `%LOCALAPPDATA%\MarioParty3Recompiled\mods\`.
3. Abre el juego, entra en **Mods**, activa los que quieras y ajusta sus opciones en el mismo menú.

Compilados contra Mario Party 3: Recompiled 0.2.143 (los nombres de funciones del juego no han cambiado desde la
0.2.18). Todavía no se han probado en el juego: si algo falla, abre un issue.

En las partidas en línea del port (aún ocultas), todos necesitan los mismos mods, en el mismo orden y **con las mismas
opciones**. El juego comprueba los mods, pero no sus opciones: si no coinciden, la partida puede desincronizarse.

## Compilar

Hace falta:

- clang con soporte MIPS y `ld.lld` (LLVM).
- `RecompModTool`, compilado desde [N64Recomp](https://github.com/N64Recomp/N64Recomp) en el commit que usa el port
  (`81213c1`): `cmake -S . -B build -G Ninja` y `cmake --build build --target RecompModTool`.

Linux, macOS o WSL:

```
make                                  # todos los mods
make MOD=bonus_stars                  # uno solo
make RECOMP_MOD_TOOL=/ruta/a/RecompModTool
```

Windows (PowerShell, con LLVM en el PATH):

```
.\tools\build.ps1                     # todos los mods
.\tools\build.ps1 -Mod bonus_stars    # uno solo
.\tools\build.ps1 -RecompModTool C:\ruta\RecompModTool.exe
```

Los `.nrm` quedan en `mods/<nombre>/build/`. GitHub Actions compila todos los mods en cada cambio y, al publicar una
etiqueta `vX.Y.Z`, crea una Release con los `.nrm`.

## Probar

`tests/` tiene pruebas que compilan el código de cada mod para el PC, con gcc (o el compilador de `CC`), y lo
ejecutan contra una copia falsa de la memoria del juego. Las llamadas siguen el orden que tienen en el juego según la
decompilación. No hacen falta el juego, la ROM ni LLVM:

```
python tests/run.py                   # todos los mods
python tests/run.py bonus_stars       # uno solo
```

Comprueban la lógica de cada mod: cuánto se cobra o se paga, qué estrella gana quién, si la ceremonia sigue los pasos
de la original y si los textos propios caben. Varias repiten lo mismo con miles de casos al azar (textos de tienda,
turnos, clasificaciones, partidas enteras) contra un cálculo aparte. `juntos` revisa los 7 mods a la vez: que no
reemplacen la misma función, que sus opciones coincidan con la ficha y que las versiones cuadren. No ven lo que pasa en
pantalla ni el juego real: eso se prueba jugando.

## Estructura

```
mods/<nombre>/          un mod: mod.toml (manifiesto y opciones), src/ y README.md
include/                modding.h y mp3.h (tipos y utilidades compartidas)
mod.ld                  script de enlazado común a todos los mods
syms/                   símbolos del port (nombres de funciones y datos del juego)
tests/                  pruebas en el PC de la lógica de los mods (run.py las compila y ejecuta)
tools/                  build.ps1 y scripts de investigación que trabajan con tu propia ROM
docs/investigacion.md   lo que sabemos del juego: direcciones, funciones y formatos
docs/texturas.md        cómo hacer skins con texture packs (.rtz)
```

## Contribuir

Lee [CONTRIBUTING.md](CONTRIBUTING.md). Resumen: un mod por carpeta, nada de la ROM en git, y compila antes de abrir
el PR (la compilación ya valida que los nombres de funciones existan).

## Herramientas (`tools/`)

Funcionan con tu propia ROM, en tu PC, y no escriben nada dentro del repo:

- `anotar_asm.py`: pone nombres de funciones y datos a un desensamblado de `llvm-objdump`.
- `mp3_msg.py`: muestra los mensajes de un banco de texto, con los códigos de control entre llaves.
- `resumen_asm.py`: resume el asm que genera la decompilación (`make setup`).
- `texturas.py`: skins con texture packs de RT64. Convierte a PNG el volcado de texturas del juego, recolorea y
  empaqueta el `.rtz` (guía en [docs/texturas.md](docs/texturas.md)).

## Créditos y licencia

- [n64hub/mario-party-3-recomp](https://github.com/n64hub/mario-party-3-recomp): el port y los símbolos de `syms/`.
- [mariopartyrd/marioparty3](https://github.com/mariopartyrd/marioparty3): la decompilación.
- [N64Recomp](https://github.com/N64Recomp/N64Recomp): el sistema de mods.
- [Zelda64Recomp/MMRecompModTemplate](https://github.com/Zelda64Recomp/MMRecompModTemplate): `include/modding.h` y `mod.ld`.
- [drwienerful/mario-party-3-mods](https://github.com/drwienerful/mario-party-3-mods): ejemplos y técnicas.

Licencia GPL-3.0, igual que el port y la decompilación. Mario Party es una marca de Nintendo; este proyecto no está
afiliado ni respaldado por Nintendo ni por Hudson Soft.
