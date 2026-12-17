# Cómo contribuir

## Reglas

1. **Nada de la ROM en git.** Ni la ROM, ni texturas o modelos volcados, ni textos del juego, ni el asm generado por
   la decompilación o por `llvm-objdump`. Las direcciones, nombres de funciones y explicaciones con palabras propias
   sí pueden ir (por ejemplo en `docs/investigacion.md`).
2. **Un mod por carpeta** en `mods/<nombre>/`, con nombre en minúsculas, números y `_`.
3. **Compila antes de abrir el PR.** RecompModTool falla si un nombre de función o dato no existe en `syms/`.
4. **Marca lo que no está comprobado** con `[sin verificar]` en comentarios y README.
5. Comentarios y documentación en español.
6. **Mantenerse al día con la decompilación.** Antes de escribir o revisar un mod, comprueba si cambió el código
   fuente de la decompilación (https://github.com/mariopartyrd/marioparty3: la rama `main` y los pull requests
   abiertos) y si el port actualizó su submódulo `lib/marioparty3` o sus `syms/`. Si cambió, revisa contra el código
   nuevo las funciones, estructuras y offsets que usa el mod, y actualiza `syms/` y `docs/investigacion.md`.

## Crear un mod

1. Copia una carpeta parecida (por ejemplo `mods/minigame_coins`).
2. En `mod.toml` cambia `id` (`mp3_<nombre>`), `version`, `display_name`, `description`, `short_description` y
   `mod_filename`, y define las opciones en `[[manifest.config_options]]` (tipos `Enum` y `Number`).
3. Escribe el código en `src/`. `#include "mp3.h"` trae los tipos básicos y `recomp_get_config_u32` para leer las
   opciones.
4. Explica en `README.md` qué hace, qué opciones tiene y **qué funciones del juego toca y por qué**.
5. Agrega una fila a la tabla del `README.md` principal y una línea a `CHANGELOG.md`.

## Engancharse al juego

- `RECOMP_HOOK("funcion")` corre al entrar en una función del juego; `RECOMP_HOOK_RETURN("funcion")`, al salir. No
  pueden cambiar los argumentos ni el valor de retorno.
- `RECOMP_PATCH` reemplaza la función entera. Úsalo solo si hace falta, copiando primero el original de la
  decompilación, y avisa en el README: dos mods no pueden reemplazar la misma función.
- Funciones que ya reemplazan los mods de este repo: `func_80108378_boardresult` (bonus_stars), `MBRand`
  (item_space), `MBCoinChangeCreate` y `MBCoinTakeCreate` (space_coins). Si necesitas reaccionar a esas, engancha
  otra función, como hace bonus_stars con `MBCoinTakeCreateSound`.
- Las funciones `static` de la decompilación llevan el offset de la ROM como sufijo en `syms/`, por ejemplo
  `MBSaveInit_0010C9A4`.
- Los datos de un overlay (tablas en `D_..._shared_board`, etc.) se recargan cada vez que el overlay vuelve a
  cargarse, por ejemplo después de cada minijuego. Escríbelos justo antes de que el juego los use.

## Publicar una versión

1. Sube `version` en el `mod.toml` de cada mod que cambió y anota los cambios en `CHANGELOG.md`.
2. Crea una etiqueta: `git tag v0.4.0 && git push origin v0.4.0`. GitHub Actions compila y crea la Release con los
   `.nrm`.
