#!/usr/bin/env python3
"""Texture packs de RT64 (.rtz) para Mario Party 3: Recompiled, sin las herramientas de RT64.

El inspector del juego (F1, con "developer_mode": true en graphics.json) vuelca cada textura que dibuja como
memoria de textura en bruto, no como imagen: <hash>.v<versión>.tmem (los 4 KB de TMEM) y <hash>.v<versión>.tile.json
(formato y tamaño). Este script:

  desarrollo  activa (o quita) "developer_mode" en graphics.json, para el inspector (F1) y su volcado.
  png      convierte un volcado a PNG (<hash>.v<versión>.png) y hace un índice.html para buscar las texturas a ojo.
  color    recolorea PNG: gira el tono de los píxeles de un rango de color (p. ej. el rojo de Mario a verde).
  paquete  escribe el rt64.json de una carpeta de PNG (<hash>.v<versión>.png) y la empaqueta como .rtz.

La versión del hash va en el nombre de cada PNG porque el pack tiene que declarar la misma que usó el volcado: si no
coinciden, RT64 carga el pack pero no cambia ninguna textura.

La decodificación copia la de RT64 (src/shaders/TextureDecoder.hlsli y Formats.hlsli): TMEM en el orden de bytes de
la N64, filas impares con las palabras de 32 bits cambiadas, RGBA32 repartido entre las dos mitades y paleta en la
mitad alta.

Todo lo que sale de aquí (volcado, PNG, pack) viene del juego: nunca va al repo ni a una Release.
"""

import argparse
import colorsys
import html
import json
import os
import re
import sys
import zipfile
from pathlib import Path

from PIL import Image

TMEM_BYTES = 0x1000
TMEM_PALETTE = 0x800
TMEM_MASK8 = 0xFFF
TMEM_MASK16 = 0x7FF

FMT_RGBA, FMT_YUV, FMT_CI, FMT_IA, FMT_I = 0, 1, 2, 3, 4
SIZ_4B, SIZ_8B, SIZ_16B, SIZ_32B = 0, 1, 2, 3
FMT_NAMES = {FMT_RGBA: "RGBA", FMT_YUV: "YUV", FMT_CI: "CI", FMT_IA: "IA", FMT_I: "I"}
SIZ_BITS = {SIZ_4B: 4, SIZ_8B: 8, SIZ_16B: 16, SIZ_32B: 32}

DUMP_NAME = re.compile(r"^([0-9a-f]{16})\.v(\d+)\.tile\.json$")
HASH_NAME = re.compile(r"^([0-9a-f]{16})(?:\.v(\d+))?\.png$", re.IGNORECASE)
# El volcado guarda el TLUT por su nombre; por si una versión de RT64 lo guardara como número.
TLUT_BY_NUMBER = {0: "None", 1: "RGBA16", 2: "IA16", 0x8000: "RGBA16", 0xC000: "IA16"}


def png_name(texture_hash, version):
    return f"{texture_hash}.v{version}.png" if version is not None else f"{texture_hash}.png"


def parse_png_name(name):
    """(hash en minúsculas, versión o None) de <hash>[.vN].png, o None."""
    m = HASH_NAME.match(name)
    if not m:
        return None
    return m.group(1).lower(), int(m.group(2)) if m.group(2) else None


# ---- Formatos (Formats.hlsli) ----

def rgba16(v):
    r, g, b = (v >> 11) & 0x1F, (v >> 6) & 0x1F, (v >> 1) & 0x1F
    return ((r << 3) | (r >> 2), (g << 3) | (g >> 2), (b << 3) | (b >> 2), 255 if v & 1 else 0)


def ia16(v):
    i = (v >> 8) & 0xFF
    return (i, i, i, v & 0xFF)


def ia8(v):
    i = ((v >> 4) & 0xF) * 0x11
    return (i, i, i, (v & 0xF) * 0x11)


def ia4(v):
    i = v & 0b1110
    i = ((i << 4) | (i << 1) | (i >> 2)) & 0xFF
    return (i, i, i, 255 if v & 1 else 0)


def i8(v):
    return (v, v, v, v)


def i4(v):
    return i8((v << 4) | v)


# ---- Decodificación (TextureDecoder.hlsli, sampleTMEM) ----

def decode(tmem, tile, width, height, tlut):
    """Devuelve la textura como lista de píxeles RGBA (fila a fila)."""
    fmt, siz = tile["fmt"], tile["siz"]
    address = tile["tmem"] << 3
    stride = tile["line"] << 3
    palette = tile["palette"]
    is_rgba32 = fmt == FMT_RGBA and siz == SIZ_32B
    uses_tlut = tlut in ("RGBA16", "IA16")
    shift = 2 if is_rgba32 else siz
    mask = TMEM_MASK16 if (is_rgba32 or uses_tlut) else TMEM_MASK8

    def load(rel, odd_row, or_address):
        if odd_row and stride > 0:
            row_start = (rel // stride) * stride
            word = (rel - row_start) // 4
            final = address + row_start + ((word ^ 1) * 4) + (rel & 3)
        else:
            final = address + rel
        return tmem[((final & mask) | or_address) & TMEM_MASK8]

    pixels = []
    for y in range(height):
        odd_row = bool(y & 1)
        for x in range(width):
            odd_col = bool(x & 1)
            pa = y * stride + ((x << shift) >> 1)
            v0 = load(pa, odd_row, 0)
            v1 = load(pa + 1, odd_row, 0)
            v4 = (v0 >> (0 if odd_col else 4)) & 0xF
            if uses_tlut:
                if siz == SIZ_4B:
                    pal = TMEM_PALETTE + (palette << 7) + (v4 << 3)
                else:
                    pal = TMEM_PALETTE + (v0 << 3)
                value = tmem[(pal + 1) & TMEM_MASK8] | (tmem[pal & TMEM_MASK8] << 8)
                pixels.append(rgba16(value) if tlut == "RGBA16" else ia16(value))
                continue
            pa2 = pa if is_rgba32 else pa + 2
            or_address = TMEM_BYTES >> 1 if is_rgba32 else 0
            v2 = load(pa2, odd_row, or_address)
            v3 = load(pa2 + 1, odd_row, or_address)
            if siz == SIZ_4B:
                if fmt == FMT_CI:
                    pixels.append(i8((palette << 4) | v4))
                elif fmt == FMT_IA:
                    pixels.append(ia4(v4))
                elif fmt in (FMT_I, FMT_RGBA):
                    pixels.append(i4(v4))
                else:
                    pixels.append((0, 0, 0, 255))
            elif siz == SIZ_8B:
                if fmt == FMT_IA:
                    pixels.append(ia8(v0))
                elif fmt in (FMT_I, FMT_RGBA, FMT_CI):
                    pixels.append(i8(v0))
                else:
                    pixels.append((0, 0, 0, 255))
            elif siz == SIZ_16B:
                v16 = v1 | (v0 << 8)
                if fmt == FMT_RGBA:
                    pixels.append(rgba16(v16))
                elif fmt == FMT_IA:
                    pixels.append(ia16(v16))
                elif fmt in (FMT_CI, FMT_I):
                    pixels.append((v0, v1, v0, v1))
                else:
                    pixels.append((0, 0, 0, 255))
            else:
                if fmt == FMT_RGBA:
                    pixels.append((v0, v1, v2, v3))
                elif fmt in (FMT_CI, FMT_IA, FMT_I):
                    pixels.append((v0, v1, v0, v1) if odd_col else (v2, v3, v2, v3))
                else:
                    pixels.append((0, 0, 0, 255))
    return pixels


def load_dump(tile_json):
    """Lee <hash>.vN.tile.json y su .tmem. Devuelve (hash, versión, info, imagen) o None si falta algo."""
    m = DUMP_NAME.match(tile_json.name)
    if not m:
        return None
    tmem_path = tile_json.with_name(f"{m.group(1)}.v{m.group(2)}.tmem")
    if not tmem_path.exists():
        return None
    tmem = tmem_path.read_bytes()
    try:
        info = json.loads(tile_json.read_text(encoding="utf-8"))
        width, height = int(info["width"]), int(info["height"])
        tile = {key: int(info["tile"][key]) for key in ("fmt", "siz", "tmem", "line", "palette")}
    except (ValueError, KeyError, TypeError):  # a medias: se cerró el juego mientras lo escribía
        return None
    if len(tmem) < TMEM_BYTES:
        return None
    if width <= 0 or height <= 0 or width * height > 1 << 20:
        return None
    tlut = info.get("tlut", "None")
    if not isinstance(tlut, str):
        tlut = TLUT_BY_NUMBER.get(tlut, "None")
    info["tlut"] = tlut
    image = Image.new("RGBA", (width, height))
    image.putdata(decode(tmem, tile, width, height, tlut))
    return m.group(1), int(m.group(2)), info, image


def describe(info):
    tile = info["tile"]
    name = f"{FMT_NAMES.get(tile['fmt'], '?')}{SIZ_BITS.get(tile['siz'], '?')}"
    tlut = info.get("tlut", "None")
    if tlut != "None":
        name += f" + paleta {tlut}"
    return name


# ---- desarrollo ----

def cmd_desarrollo(args):
    folder = Path(args.carpeta_juego or Path(os.environ.get("LOCALAPPDATA", "")) / "MarioParty3Recompiled")
    path = folder / "graphics.json"
    if not folder.is_dir():
        print(f"No encuentro la carpeta del juego: {folder}", file=sys.stderr)
        return 1
    try:
        config = json.loads(path.read_text(encoding="utf-8-sig")) if path.exists() else {}
    except json.JSONDecodeError as e:
        print(f"{path} no es JSON válido ({e}); no lo toco", file=sys.stderr)
        return 1
    if not isinstance(config, dict):
        print(f"{path} no tiene un objeto JSON; no lo toco", file=sys.stderr)
        return 1
    config["developer_mode"] = args.estado == "si"
    path.write_text(json.dumps(config, indent=4), encoding="utf-8")
    print(f"developer_mode = {str(config['developer_mode']).lower()} en {path}")
    return 0


# ---- png ----

def cmd_png(args):
    dump, out = Path(args.volcado), Path(args.salida)
    out.mkdir(parents=True, exist_ok=True)
    entries, versions = [], set()
    for tile_json in sorted(dump.glob("*.tile.json")):
        loaded = load_dump(tile_json)
        if loaded is None:
            print(f"  sin usar: {tile_json.name}", file=sys.stderr)
            continue
        texture_hash, version, info, image = loaded
        versions.add(version)
        name = png_name(texture_hash, version)
        image.save(out / name)
        entries.append((name, texture_hash, info, image.size, tile_json.stat().st_mtime))
    if len(versions) > 1:
        print(f"Aviso: el volcado mezcla versiones de hash {sorted(versions)}", file=sys.stderr)
    # El índice va en el orden en que se volcaron: las texturas de una misma pantalla quedan juntas.
    entries.sort(key=lambda e: e[4])
    rows = []
    for name, texture_hash, info, (w, h), _ in entries:
        scale = max(1, min(8, 128 // max(w, h)))
        rows.append(
            f'<figure><img src="{name}" width="{w * scale}" height="{h * scale}">'
            f"<figcaption>{texture_hash}<br>{w}×{h} {html.escape(describe(info))}</figcaption></figure>")
    (out / "indice.html").write_text(
        "<!DOCTYPE html><meta charset=utf-8><title>Texturas volcadas</title><style>"
        "body{font:12px sans-serif;background:#888}figure{display:inline-block;margin:6px;vertical-align:top;"
        "text-align:center}img{image-rendering:pixelated;background:repeating-conic-gradient(#bbb 0 25%,#eee 0 50%)"
        " 0 0/16px 16px}figcaption{font-family:monospace}</style>"
        f"<p>{len(entries)} texturas, en el orden en que se volcaron.</p>" + "\n".join(rows),
        encoding="utf-8")
    print(f"{len(entries)} texturas en {out} (abre indice.html para verlas)")
    return 0


# ---- color ----

def parse_range(text):
    """De "330-20" a (330, 20). Una vuelta entera ("0-360") son todos los tonos."""
    try:
        a, b = (float(x) for x in text.split("-"))
    except ValueError:
        raise argparse.ArgumentTypeError(f"{text!r} no es un rango de tonos (por ejemplo, 330-20)") from None
    return (0.0, 360.0) if b - a >= 360 else (a % 360, b % 360)


def in_range(hue, rng):
    a, b = rng
    return a <= hue <= b if a <= b else hue >= a or hue <= b


def pixels_of(image):
    """Los píxeles de la imagen (getdata desaparece en Pillow 14)."""
    flat = getattr(image, "get_flattened_data", None)
    return list(flat() if flat else image.getdata())


def recolor(image, hue_range, target_hue, min_sat, saturation, value):
    image = image.convert("RGBA")
    data = []
    for r, g, b, a in pixels_of(image):
        h, s, v = colorsys.rgb_to_hsv(r / 255, g / 255, b / 255)
        if a > 0 and s >= min_sat and in_range(h * 360, hue_range):
            h = target_hue / 360
            s = min(1.0, s * saturation)
            v = min(1.0, v * value)
            r, g, b = (round(c * 255) for c in colorsys.hsv_to_rgb(h, s, v))
        data.append((r, g, b, a))
    out = Image.new("RGBA", image.size)
    out.putdata(data)
    return out


def cmd_color(args):
    out = Path(args.salida)
    out.mkdir(parents=True, exist_ok=True)
    done = 0
    for name in args.texturas:
        path = Path(name)
        parsed = parse_png_name(path.name)
        if not parsed or not path.exists():
            print(f"  no encuentro {name} (tiene que ser <hash>.v<versión>.png del volcado convertido)",
                  file=sys.stderr)
            continue
        image = recolor(Image.open(path), args.rango, args.tono % 360, args.min_saturacion, args.saturacion,
                        args.brillo)
        if args.escala > 1:
            image = image.resize((image.width * args.escala, image.height * args.escala), Image.NEAREST)
        image.save(out / png_name(*parsed))
        done += 1
    print(f"{done} texturas recoloreadas en {out}")
    return 0 if done else 1


# ---- paquete ----

def cmd_paquete(args):
    folder = Path(args.carpeta).resolve()  # así "." también tiene nombre, el del .rtz
    textures, versions, seen = [], set(), set()
    for png in sorted(p for p in folder.rglob("*") if p.is_file() and p.suffix.lower() == ".png"):
        parsed = parse_png_name(png.name)
        if not parsed:
            print(f"  no va en el pack (el nombre no es <hash>.v<versión>.png): {png.name}", file=sys.stderr)
            continue
        texture_hash, version = parsed
        if texture_hash in seen:
            print(f"  repetida, no va en el pack: {png.name}", file=sys.stderr)
            continue
        seen.add(texture_hash)
        if version is not None:
            versions.add(version)
        # Dentro del .rtz va con el nombre normalizado (hash y extensión en minúsculas): RT64 busca la imagen
        # probando ".dds" y ".png", y el zip distingue mayúsculas.
        folder_rel = png.parent.relative_to(folder).as_posix()
        arcname = png_name(texture_hash, version)
        if folder_rel != ".":
            arcname = f"{folder_rel}/{arcname}"
        textures.append({"path": arcname, "hashes": {"rt64": texture_hash}, "_file": png})
    if not textures:
        print(f"No hay ninguna <hash>.v<versión>.png en {folder}", file=sys.stderr)
        return 1
    if len(versions) > 1:
        print(f"Las texturas vienen de volcados con versiones de hash distintas {sorted(versions)}: un pack solo "
              "puede tener una. Vuelve a volcar las que falten con la misma versión del juego.", file=sys.stderr)
        return 1
    if args.version_hash is not None:
        if versions and args.version_hash not in versions:
            print(f"--version-hash {args.version_hash} no es la de los archivos ({versions.pop()})", file=sys.stderr)
            return 1
        version = args.version_hash
    elif versions:
        version = versions.pop()
    else:
        version = 5
        print("Aviso: los nombres no dicen la versión del hash; uso 5 (la de los .v5 del volcado). Si tu volcado "
              "dice otra, pásala con --version-hash.", file=sys.stderr)
    database = {
        "configuration": {
            "configurationVersion": 3,
            "autoPath": "rt64",
            "defaultOperation": "stream",
            "defaultShift": "half",
            "hashVersion": version,
        },
        "textures": textures,
    }
    files = {t["path"]: t.pop("_file") for t in textures}
    (folder / "rt64.json").write_text(json.dumps(database, indent=4), encoding="utf-8")
    pack = Path(args.salida) if args.salida else folder.parent / (folder.name + ".rtz")
    with zipfile.ZipFile(pack, "w", zipfile.ZIP_DEFLATED) as z:
        z.write(folder / "rt64.json", "rt64.json")
        for arcname, path in files.items():
            z.write(path, arcname)
    print(f"{len(textures)} texturas en {pack}")
    return 0


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = parser.add_subparsers(dest="cmd", required=True)

    p = sub.add_parser("desarrollo", help="activa o quita el modo desarrollador del juego (inspector con F1)")
    p.add_argument("estado", choices=["si", "no"])
    p.add_argument("--carpeta-juego", help="por defecto, %%LOCALAPPDATA%%\\MarioParty3Recompiled")
    p.set_defaults(func=cmd_desarrollo)

    p = sub.add_parser("png", help="convierte un volcado de RT64 a PNG + indice.html")
    p.add_argument("volcado", help="carpeta elegida en 'Start dumping textures'")
    p.add_argument("salida", help="carpeta para los PNG")
    p.set_defaults(func=cmd_png)

    p = sub.add_parser("color", help="recolorea PNG del volcado convertido")
    p.add_argument("salida", help="carpeta del pack (se crea)")
    p.add_argument("texturas", nargs="+", help="<hash>.v<versión>.png a recolorear")
    p.add_argument("--rango", type=parse_range, default="330-20",
                   help="tonos a cambiar, en grados (330-20 = rojos, 0-360 = todos)")
    p.add_argument("--tono", type=float, default=120, help="tono nuevo en grados (0 rojo, 120 verde, 220 azul)")
    p.add_argument("--min-saturacion", type=float, default=0.25, help="ignora grises por debajo (0-1)")
    p.add_argument("--saturacion", type=float, default=1.0, help="multiplica la saturación")
    p.add_argument("--brillo", type=float, default=1.0, help="multiplica el brillo")
    p.add_argument("--escala", type=int, default=1, help="agranda la imagen (RT64 acepta cualquier múltiplo)")
    p.set_defaults(func=cmd_color)

    p = sub.add_parser("paquete", help="escribe rt64.json y empaqueta la carpeta como .rtz")
    p.add_argument("carpeta", help="carpeta con las <hash>.v<versión>.png nuevas")
    p.add_argument("--salida", help="ruta del .rtz (por defecto, <carpeta>.rtz)")
    p.add_argument("--version-hash", type=int, help="la .vN del volcado; solo si los nombres no la llevan")
    p.set_defaults(func=cmd_paquete)

    args = parser.parse_args()
    return args.func(args)


if __name__ == "__main__":
    sys.exit(main())
