#!/usr/bin/env python3
"""Pruebas de tools/texturas.py con TMEM sintéticas (python tests/test_texturas.py).

Cada prueba coloca una imagen conocida en TMEM como lo hace la N64 (y RT64 al cargar texturas: filas impares con las
palabras de 32 bits cambiadas, RGBA32 con RG en la mitad baja y BA en la alta, paleta en la mitad alta con una
entrada cada 8 bytes) y comprueba que el decodificador devuelve la imagen. También empaqueta un .rtz y lo lee.
"""

import argparse
import contextlib
import io
import json
import os
import sys
import tempfile
import zipfile
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent.parent / "tools"))
import texturas as tx  # noqa: E402
from PIL import Image  # noqa: E402

checks = fails = 0


def quiet(fn, args):
    """Llama a una orden de la herramienta sin sus mensajes."""
    with contextlib.redirect_stdout(io.StringIO()), contextlib.redirect_stderr(io.StringIO()):
        return fn(args)


def check(ok, what):
    global checks, fails
    checks += 1
    if not ok:
        fails += 1
        print("  FALLA: " + what)


def put(tmem, address, rel, value, stride, odd_row, upper=False):
    """Escribe un byte en TMEM como lo deja la carga en la N64 (palabras cambiadas en las filas impares)."""
    if odd_row:
        row_start = (rel // stride) * stride
        word = (rel - row_start) // 4
        rel = row_start + ((word ^ 1) * 4) + (rel & 3)
    final = (address + rel) & (0x7FF if upper else 0xFFF)
    tmem[final | (0x800 if upper else 0)] = value


def tile(fmt, siz, line, tmem_words=0, palette=0):
    return {"fmt": fmt, "siz": siz, "line": line, "tmem": tmem_words, "palette": palette}


def rgba16_of(r, g, b, a):
    return ((r >> 3) << 11) | ((g >> 3) << 6) | ((b >> 3) << 1) | (1 if a else 0)


def expand5(c):
    c >>= 3
    return (c << 3) | (c >> 2)


def test_rgba16():
    w, h = 8, 4
    t = tile(tx.FMT_RGBA, tx.SIZ_16B, line=2, tmem_words=4)  # 8 texels * 2 bytes = 16 bytes = 2 palabras de 64 bits
    tmem = bytearray(4096)
    want = []
    for y in range(h):
        for x in range(w):
            r, g, b, a = (x * 32) & 0xFF, (y * 64) & 0xFF, ((x + y) * 24) & 0xFF, (x + y) % 3 != 0
            v = rgba16_of(r, g, b, a)
            rel = y * 16 + x * 2
            put(tmem, 32, rel, v >> 8, 16, y & 1)
            put(tmem, 32, rel + 1, v & 0xFF, 16, y & 1)
            want.append((expand5(r), expand5(g), expand5(b), 255 if a else 0))
    got = tx.decode(tmem, t, w, h, "None")
    check(got == want, "RGBA16 con filas impares cambiadas")


def test_rgba32():
    w, h = 4, 4
    t = tile(tx.FMT_RGBA, tx.SIZ_32B, line=1)  # 4 texels * 2 bytes por mitad = 8 bytes
    tmem = bytearray(4096)
    want = []
    for y in range(h):
        for x in range(w):
            px = (x * 60, y * 70, 200 - x * 10, 255 - y * 50)
            rel = y * 8 + x * 2
            put(tmem, 0, rel, px[0], 8, y & 1)
            put(tmem, 0, rel + 1, px[1], 8, y & 1)
            put(tmem, 0, rel, px[2], 8, y & 1, upper=True)
            put(tmem, 0, rel + 1, px[3], 8, y & 1, upper=True)
            want.append(px)
    got = tx.decode(tmem, t, w, h, "None")
    check(got == want, "RGBA32 repartido entre las dos mitades")


def test_ci4_palette():
    w, h = 16, 2
    pal_no = 3
    t = tile(tx.FMT_CI, tx.SIZ_4B, line=1, palette=pal_no)  # 16 texels * 4 bits = 8 bytes
    tmem = bytearray(4096)
    colors = [(i * 16, 255 - i * 16, (i * 37) & 0xFF, i != 0) for i in range(16)]
    for i, (r, g, b, a) in enumerate(colors):
        v = rgba16_of(r, g, b, a)
        entry = 0x800 + (pal_no << 7) + (i << 3)
        tmem[entry], tmem[entry + 1] = v >> 8, v & 0xFF
    want = []
    for y in range(h):
        for x in range(0, w, 2):
            hi, lo = (x + y) % 16, (x + 1 + 3 * y) % 16
            put(tmem, 0, y * 8 + x // 2, (hi << 4) | lo, 8, y & 1)
        for x in range(w):
            idx = (x + y) % 16 if x % 2 == 0 else (x + 3 * y) % 16
            r, g, b, a = colors[idx]
            want.append((expand5(r), expand5(g), expand5(b), 255 if a else 0))
    got = tx.decode(tmem, t, w, h, "RGBA16")
    check(got == want, "CI4 con paleta RGBA16 (nibble alto = texel par)")


def test_ci8_ia16_palette():
    w, h = 8, 2
    t = tile(tx.FMT_CI, tx.SIZ_8B, line=1)
    tmem = bytearray(4096)
    want = []
    for y in range(h):
        for x in range(w):
            idx = y * 8 + x + 100
            entry = 0x800 + (idx << 3)
            tmem[entry], tmem[entry + 1] = idx, 255 - idx  # IA16: intensidad, alfa
            put(tmem, 0, y * 8 + x, idx, 8, y & 1)
            want.append((idx, idx, idx, 255 - idx))
    got = tx.decode(tmem, t, w, h, "IA16")
    check(got == want, "CI8 con paleta IA16")


def test_ia8_i4():
    w, h = 8, 2
    tmem = bytearray(4096)
    want_ia8, want_i4 = [], []
    for y in range(h):
        for x in range(w):
            v = (x * 2 + y) << 4 | (15 - x)
            put(tmem, 0, y * 8 + x, v, 8, y & 1)
            want_ia8.append((((v >> 4) & 15) * 17,) * 3 + ((v & 15) * 17,))
    got = tx.decode(tmem, tile(tx.FMT_IA, tx.SIZ_8B, line=1), w, h, "None")
    check(got == want_ia8, "IA8")
    tmem = bytearray(4096)
    for y in range(h):
        for x in range(0, w, 2):
            put(tmem, 0x100, y * 8 + x // 2, (x << 4) | (x + 1), 8, y & 1)
        for x in range(w):
            want_i4.append((x * 17,) * 4)
    got = tx.decode(tmem, tile(tx.FMT_I, tx.SIZ_4B, line=1, tmem_words=0x20), w, h, "None")
    check(got == want_i4, "I4 (alfa = intensidad, como en RT64)")


def test_recolor_and_pack():
    red = Image.new("RGBA", (2, 1))
    red.putdata([(200, 20, 20, 255), (128, 128, 128, 255)])
    out = tx.recolor(red, tx.parse_range("330-20"), 120, 0.25, 1.0, 1.0)
    (r, g, b, a), grey = tx.pixels_of(out)
    check(g > r and g > b and a == 255, "el rojo pasa a verde: %r" % ((r, g, b, a),))
    check(grey == (128, 128, 128, 255), "el gris no cambia")
    check(all(tx.in_range(x, tx.parse_range("0-360")) for x in range(361)), "0-360 son todos los tonos")
    check([tx.in_range(x, tx.parse_range("330-20")) for x in (329, 330, 0, 20, 21)] ==
          [False, True, True, True, False], "330-20 pasa por el 0")
    try:
        tx.parse_range("rojo")
        check(False, "un rango mal escrito debe dar error")
    except argparse.ArgumentTypeError:
        pass

    with tempfile.TemporaryDirectory() as tmp:
        dump, pngs, pack_dir = Path(tmp, "volcado"), Path(tmp, "png"), Path(tmp, "mario.azul")
        dump.mkdir()
        tmem = bytearray(4096)
        for i in range(0, 32, 2):
            tmem[i], tmem[i + 1] = 0xF8, 0x01  # rojo opaco en RGBA16
        h = "0123456789abcdef"
        (dump / f"{h}.v4.tmem").write_bytes(bytes(tmem))
        (dump / f"{h}.v4.tile.json").write_text(json.dumps(
            {"tile": {"fmt": 0, "siz": 2, "line": 1, "tmem": 0, "palette": 0}, "width": 4, "height": 4,
             "tlut": "None"}))
        # Dos volcados a medias (el juego se cerró mientras los escribía) no deben parar los demás.
        for name, text in (("00000000000000aa", '{"tile": {"fmt"'), ("00000000000000bb", '{"width": 4, "height": 4}')):
            (dump / f"{name}.v4.tmem").write_bytes(bytes(tmem))
            (dump / f"{name}.v4.tile.json").write_text(text)

        class A:
            pass
        a = A()
        a.volcado, a.salida = str(dump), str(pngs)
        check(quiet(tx.cmd_png, a) == 0 and (pngs / f"{h}.v4.png").exists(), "png escribe <hash>.v4.png")
        check(f'src="{h}.v4.png"' in (pngs / "indice.html").read_text(encoding="utf-8"), "indice.html la enlaza")
        img = Image.open(pngs / f"{h}.v4.png").convert("RGBA")
        check(img.size == (4, 4) and img.getpixel((0, 0)) == (255, 0, 0, 255), "el PNG decodificado es rojo 4x4")

        a = A()
        a.salida, a.texturas, a.rango, a.tono = str(pack_dir), [str(pngs / f"{h}.v4.png")], tx.parse_range("330-20"), 220
        a.min_saturacion, a.saturacion, a.brillo, a.escala = 0.25, 1.0, 1.0, 4
        check(quiet(tx.cmd_color, a) == 0, "color recolorea")
        img = Image.open(pack_dir / f"{h}.v4.png").convert("RGBA")
        r, g, b, _ = img.getpixel((5, 5))
        check(img.size == (16, 16) and b > r and b > g, "color: azul, agrandado x4 y con la versión en el nombre")

        # Un editor que guarda en mayúsculas: también va al pack, con el hash en minúsculas.
        h2 = "FEDCBA9876543210"
        img.save(pack_dir / f"{h2}.V4.PNG")
        (pack_dir / "notas.png").write_bytes(b"")
        a = A()
        a.carpeta, a.salida, a.version_hash = str(pack_dir), None, None
        check(quiet(tx.cmd_paquete, a) == 0, "paquete crea el .rtz")
        rtz = Path(tmp, "mario.azul.rtz")
        check(rtz.exists(), "el .rtz se llama como la carpeta, aunque tenga un punto")
        with zipfile.ZipFile(rtz) as z:
            names = set(z.namelist())
            db = json.loads(z.read("rt64.json"))
        check(names == {"rt64.json", f"{h}.v4.png", f"{h2.lower()}.v4.png"},
              "el .rtz lleva rt64.json y las texturas con el nombre normalizado: %r" % names)
        check(db["configuration"]["hashVersion"] == 4 and db["configuration"]["autoPath"] == "rt64",
              "hashVersion sale de los nombres: %r" % db["configuration"])
        check(sorted(db["textures"], key=lambda t: t["path"]) ==
              [{"path": f"{h}.v4.png", "hashes": {"rt64": h}},
               {"path": f"{h2.lower()}.v4.png", "hashes": {"rt64": h2.lower()}}],
              "entradas de las texturas: %r" % db["textures"])

        other = Path(tmp, "otra")
        other.mkdir()
        img.save(other / f"{h}.v4.png")
        cwd = os.getcwd()
        os.chdir(other)
        a.carpeta = "."
        check(quiet(tx.cmd_paquete, a) == 0 and Path(tmp, "otra.rtz").exists(), "la carpeta actual (.) da otra.rtz")
        os.chdir(cwd)
        a.carpeta = str(pack_dir)

        a.version_hash = 5
        check(quiet(tx.cmd_paquete, a) == 1, "--version-hash distinto del de los nombres: error")
        a.version_hash = None
        (pack_dir / "1111111111111111.v5.png").write_bytes((pack_dir / f"{h}.v4.png").read_bytes())
        check(quiet(tx.cmd_paquete, a) == 1, "versiones mezcladas: error")

    # Volcado con el TLUT como número (por si una versión de RT64 lo guarda así).
    with tempfile.TemporaryDirectory() as tmp:
        dump = Path(tmp)
        tmem = bytearray(4096)
        tmem[0] = 0x10  # CI4: texel 0 = índice 1, texel 1 = índice 0
        tmem[0x808], tmem[0x809] = 0x07, 0xC1  # entrada 1: verde opaco en RGBA16
        (dump / "aaaaaaaaaaaaaaaa.v5.tmem").write_bytes(bytes(tmem))
        (dump / "aaaaaaaaaaaaaaaa.v5.tile.json").write_text(json.dumps(
            {"tile": {"fmt": 2, "siz": 0, "line": 1, "tmem": 0, "palette": 0}, "width": 2, "height": 1, "tlut": 1}))
        _, _, info, image = tx.load_dump(dump / "aaaaaaaaaaaaaaaa.v5.tile.json")
        check(info["tlut"] == "RGBA16" and image.getpixel((0, 0)) == (0, 255, 0, 255),
              "TLUT numérico: %r %r" % (info["tlut"], image.getpixel((0, 0))))


def test_developer_mode():
    with tempfile.TemporaryDirectory() as tmp:
        game = Path(tmp)
        (game / "graphics.json").write_text('{"res_option": "Original"}')

        class A:
            pass
        a = A()
        a.carpeta_juego, a.estado = str(game), "si"
        check(quiet(tx.cmd_desarrollo, a) == 0, "desarrollo si")
        config = json.loads((game / "graphics.json").read_text())
        check(config == {"res_option": "Original", "developer_mode": True}, "conserva lo demás: %r" % config)
        a.estado = "no"
        quiet(tx.cmd_desarrollo, a)
        check(json.loads((game / "graphics.json").read_text())["developer_mode"] is False, "desarrollo no")

        (game / "graphics.json").write_bytes(b'\xef\xbb\xbf{"res_option": "Original"}')
        a.estado = "si"
        check(quiet(tx.cmd_desarrollo, a) == 0, "graphics.json con BOM")
        (game / "graphics.json").write_text("{roto")
        check(quiet(tx.cmd_desarrollo, a) == 1 and (game / "graphics.json").read_text() == "{roto",
              "JSON roto: no lo toca")


def main():
    for test in (test_developer_mode, test_rgba16, test_rgba32, test_ci4_palette, test_ci8_ia16_palette, test_ia8_i4,
                 test_recolor_and_pack):
        test()
    print("texturas: %d comprobaciones, %d fallos" % (checks, fails))
    return 1 if fails else 0


if __name__ == "__main__":
    sys.exit(main())
