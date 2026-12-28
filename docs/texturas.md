# Skins con texture packs

El juego carga texture packs de RT64 (`.rtz`): un zip con un `rt64.json` (qué texturas cambia, por su hash) y las
imágenes nuevas. Se instala como un mod: en la carpeta `mods` o con Install Mods, y se activa en la lista de mods.
Viene de serie desde la 0.2.61 por lo menos (el ejecutable de la 0.2.61 ya registra `.rtz` y `developer_mode`).

`tools/texturas.py` hace todo el proceso sin las herramientas de RT64. Necesita Python 3 con Pillow.

**Nada de lo que sale de aquí va al repo ni a una Release**: el volcado, los PNG y el pack vienen del juego. Trabaja
fuera del repo, por ejemplo en `D:\mp3_texturas`.

## Pasos

1. Modo desarrollador, con el juego cerrado (en la terminal: escribir en `%LOCALAPPDATA%` desde otras apps puede
   quedar virtualizado):

   ```powershell
   python tools\texturas.py desarrollo si
   ```

2. Volcado. En el juego, F1 abre el inspector. En la pestaña **Textures**, pulsa **Start dumping textures** (el último
   botón; ensancha el inspector si no se ve) y elige una carpeta vacía (`D:\mp3_texturas\volcado`). Juega por donde
   salga lo que quieres cambiar (selección de personaje, tablero, un minijuego) y pulsa **Stop dumping textures**.
   RT64 no escribe imágenes: por cada textura deja `<hash>.v5.tmem` (la memoria de textura) y `<hash>.v5.tile.json`.

3. Pasarlo a PNG y buscar las texturas:

   ```powershell
   python tools\texturas.py png D:\mp3_texturas\volcado D:\mp3_texturas\png
   ```

   Cada textura queda como `<hash>.v5.png` (la `.v5` es la versión del hash del volcado; no la quites del nombre).
   `D:\mp3_texturas\png\indice.html` las enseña todas, en el orden en que se volcaron, con su hash.

4. Recolorear las elegidas (o editarlas a mano con cualquier editor, guardándolas con el mismo nombre en la carpeta
   del pack). Por ejemplo, el rojo a azul:

   ```powershell
   python tools\texturas.py color D:\mp3_texturas\mario_azul D:\mp3_texturas\png\<hash>.v5.png --rango 330-20 --tono 220
   ```

   `--rango` son los tonos que cambian (en grados: 330-20 rojos, 40-70 amarillos, 90-150 verdes, 200-250 azules, 0-360 todos) y
   `--tono`, el nuevo. `--min-saturacion` deja fuera blancos, negros y grises.

5. Empaquetar e instalar:

   ```powershell
   python tools\texturas.py paquete D:\mp3_texturas\mario_azul
   ```

   Deja `D:\mp3_texturas\mario_azul.rtz`. Cópialo a `%LOCALAPPDATA%\MarioParty3Recompiled\mods` y actívalo en la
   lista de mods. Con el inspector activo, F4 quita y pone los packs para comparar.

6. Al terminar, `python tools\texturas.py desarrollo no`.

## Cosas a saber

- Un texture pack solo cambia **texturas**. Si un color del personaje sale de los vértices o del material del modelo,
  no está en el volcado y un pack no puede cambiarlo (eso necesitaría un mod `.nrm` que toque el modelo).
- El hash de RT64 se calcula sobre la textura tal como está en la memoria de texturas, paleta incluida: si el juego
  dibuja la misma imagen con otra paleta, es otra textura.
- La versión del hash va en el nombre de los archivos volcados y de los PNG (`.v5`), y `paquete` la pone en el
  `rt64.json`. Si no coincide con la del juego, RT64 carga el pack pero no cambia nada. Un pack no puede mezclar
  versiones: `paquete` se niega. Las PNG sin la versión en el nombre van con `--version-hash` (si no, 5).
- `paquete` avisa de las PNG que no mete (nombre que no es un hash, o repetidas) y dentro del `.rtz` guarda cada una
  con el nombre en minúsculas, porque RT64 la busca así.
- Los PNG se pueden agrandar (`color --escala 4`): RT64 acepta cualquier tamaño con la misma proporción.
- Lo que el volcado no vio no se cambia: si una textura sale en una pantalla por la que no pasaste, vuelve a volcar
  allí (el volcado se puede repetir en la misma carpeta).

## Cómo decodifica

Copia el decodificador de RT64 (`src/shaders/TextureDecoder.hlsli` y `Formats.hlsli`, commit `5473732` del
submódulo del port): la TMEM está en el orden de bytes de la N64, en las filas impares se cambian las palabras de
32 bits, RGBA32 tiene RG en la mitad baja y BA en la alta, y la paleta está en la mitad alta con una entrada cada 8
bytes. `tests/test_texturas.py` lo prueba con TMEM sintéticas; con un volcado real falta verlo [sin verificar].
