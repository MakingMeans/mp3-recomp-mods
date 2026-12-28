#!/usr/bin/env python3
"""Revisa los 7 mods como conjunto, sin compilarlos: que se puedan tener todos activos a la vez y que las fichas cuadren.

- Cada función parcheada o enganchada existe en los símbolos del juego (syms/).
- Dos mods no parchean la misma función, y ninguno engancha una función que otro mod reemplaza.
- Cada hook tiene un nombre distinto.
- Cada opción que lee el código está en el mod.toml, y al revés.
- La versión del mod.toml es la última del CHANGELOG.
"""
import collections
import glob
import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
checks = fails = 0


def check(cond, message):
    global checks, fails
    checks += 1
    if not cond:
        fails += 1
        print("      FALLO: " + message)


def read(path):
    with open(os.path.join(ROOT, path), encoding="utf-8") as f:
        return f.read()


def without_comments(code):
    return re.sub(r"/\*.*?\*/|//[^\n]*", "", code, flags=re.S)


def expand(code):
    """Las macros de los mods que crean hooks (SHOP, APPLY_ON_ENTER...) con el nombre de la función del juego."""
    out = code.replace("\\\n", " ")
    for name, param, body in re.findall(r"#define (\w+)\((\w+)\)\s+(.*RECOMP_HOOK.*)", out):
        for arg in re.findall(r"^%s\((\w+)\)" % name, out, flags=re.M):
            one = re.sub(r"##%s\b" % param, arg, body)
            out += "\n" + re.sub(r"#%s\b" % param, '"%s"' % arg, one).replace("RECOMP_HOOK", "\nRECOMP_HOOK")
    return re.sub(r"#define [^\n]*", "", out)


def main():
    if hasattr(sys.stdout, "reconfigure"):
        sys.stdout.reconfigure(encoding="utf-8")
    symbols = set(re.findall(r'name = "(\w+)", vram', read("syms/marioparty3.us.syms.toml")))
    changelog = read("CHANGELOG.md")
    patched, hooked, hook_names = collections.defaultdict(set), collections.defaultdict(set), collections.Counter()
    mods = sorted(os.path.basename(os.path.dirname(p)) for p in glob.glob(os.path.join(ROOT, "mods", "*", "mod.toml")))
    check(len(mods) == 7, "se esperaban 7 mods y hay %d" % len(mods))
    for mod in mods:
        files = sorted(glob.glob(os.path.join(ROOT, "mods", mod, "src", "*.c")))
        code = expand("\n".join(without_comments(read(os.path.relpath(p, ROOT))) for p in files))
        toml = read("mods/%s/mod.toml" % mod)
        for name in re.findall(r"RECOMP_PATCH\s+[\w\s*]*?(\w+)\s*\(", code):
            patched[name].add(mod)
        for name, hook in re.findall(r'RECOMP_HOOK(?:_RETURN)?\("(\w+)"\)\s*[\w\s*]*?(\w+)\s*\(', code):
            hooked[name].add(mod)
            hook_names[hook] += 1
        check(code.count("RECOMP_HOOK") == sum(1 for _ in re.finditer(r'RECOMP_HOOK(?:_RETURN)?\("', code)),
              "%s: hay un hook que esta prueba no sabe leer" % mod)
        options = set(re.findall(r'^id = "(\w+)"', toml.split("[[manifest.config_options]]", 1)[-1], flags=re.M))
        used = set(re.findall(r'(?:recomp_get_config_u32|config)\("(\w+)"\)', code))
        used |= {s for s in re.findall(r'"(\w+)"', code) if s in options}  # las que se leen de una lista de nombres
        check(used == options, "%s: opciones solo en el código %s, solo en el mod.toml %s"
              % (mod, sorted(used - options), sorted(options - used)))
        version = re.search(r'^version = "([\d.]+)"', toml, flags=re.M).group(1)
        name = re.search(r'^id = "(\w+)"', toml, flags=re.M).group(1)
        title = re.search(r'^display_name = "(.+)"', toml, flags=re.M).group(1)
        check(name == "mp3_" + mod, "%s: id %s" % (mod, name))
        # El CHANGELOG pone "**Nombre** (versión)", a veces con el nombre recortado; la primera es la última.
        listed = [v for label, v in re.findall(r"\*\*([^*]+)\*\* \((\d+\.\d+\.\d+)\)", changelog) if title.startswith(label)]
        check(not listed or listed[0] == version,
              "%s: versión %s en el mod.toml y %s en el CHANGELOG" % (mod, version, listed[:1]))
        check('game_id = "marioparty3"' in toml, "%s: game_id" % mod)
        check(re.search(r'^minimum_recomp_version = "0\.2\.18"', toml, flags=re.M), "%s: versión mínima del juego" % mod)
    for name in sorted(set(patched) | set(hooked)):
        check(name in symbols, "%s no está en syms/" % name)
    for name, who in sorted(patched.items()):
        check(len(who) == 1, "%s la reemplazan dos mods: %s" % (name, ", ".join(sorted(who))))
        check(not hooked.get(name, set()) - who,
              "%s la reemplaza %s y la engancha %s" % (name, sorted(who), sorted(hooked.get(name, set()))))
    for hook, times in hook_names.items():
        check(times == 1, "hay %d hooks llamados %s" % (times, hook))
    check(len(patched) >= 4 and len(hooked) >= 30,
          "solo se leyeron %d parches y %d funciones enganchadas" % (len(patched), len(hooked)))
    print("juntos: %d comprobaciones, %d fallos (%d parches, %d funciones enganchadas)"
          % (checks, fails, len(patched), len(hooked)))
    return 1 if fails else 0


if __name__ == "__main__":
    sys.exit(main())
