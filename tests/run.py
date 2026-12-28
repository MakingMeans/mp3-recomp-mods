#!/usr/bin/env python3
"""Compila y ejecuta las pruebas de los mods en el PC, sin el juego ni la ROM.

Cada tests/test_<mod>.c se compila junto con el código de mods/<mod>/src/ tal cual, con el compilador del sistema
(gcc por defecto; otro con la variable CC). Uso, desde cualquier carpeta:
    python tests/run.py            todas las pruebas
    python tests/run.py rare_items solo esa
"""
import glob
import os
import platform
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
CC = os.environ.get("CC", "gcc")
CFLAGS = [
    "-std=gnu11", "-O1", "-g", "-Wall", "-Wextra", "-Wno-unused-parameter",
    # MSG_PTR de los mods pasa un puntero como número de 32 bits, igual que en la N64.
    "-Wno-pointer-to-int-cast", "-Wno-int-to-pointer-cast",
    "-include", "tests/host.h", "-I", "include", "-I", "tests",
]
# Direcciones por debajo de 4 GB, para que ese número de 32 bits siga siendo el puntero.
if platform.system() == "Windows":
    LDFLAGS = ["-Wl,--image-base=0x10000000,--disable-dynamicbase,--disable-high-entropy-va"]
else:
    LDFLAGS = ["-no-pie"]


def main():
    if hasattr(sys.stdout, "reconfigure"):
        sys.stdout.reconfigure(encoding="utf-8")
    os.chdir(ROOT)
    tests = sorted(glob.glob("tests/test_*.c"))
    wanted = sys.argv[1:]
    if wanted:
        tests = [t for t in tests if os.path.basename(t)[5:-2] in wanted]
    # Herramientas en Python (tests/test_<herramienta>.py).
    scripts = sorted(glob.glob("tests/test_*.py"))
    if wanted:
        scripts = [t for t in scripts if os.path.basename(t)[5:-3] in wanted]
    found = {os.path.splitext(os.path.basename(t))[0][5:] for t in tests + scripts}
    unknown = [name for name in wanted if name not in found]
    if unknown or not found:
        print("No hay pruebas de: " + (", ".join(unknown) or "nada"))
        return 1
    os.makedirs("tests/build", exist_ok=True)
    failed = []
    for test in tests:
        mod = os.path.basename(test)[5:-2]
        sources = sorted(glob.glob("mods/%s/src/*.c" % mod))
        exe = os.path.join("tests", "build", "test_" + mod + (".exe" if platform.system() == "Windows" else ""))
        cmd = [CC] + CFLAGS + ["-I", "mods/%s/src" % mod, "-o", exe, "tests/harness.c", test] + sources + LDFLAGS
        print("== %s" % mod, flush=True)
        build = subprocess.run(cmd, capture_output=True, text=True, encoding="utf-8", errors="replace")
        if build.stdout or build.stderr:
            print(build.stdout + build.stderr, end="")
        if build.returncode != 0:
            print("  no compila")
            failed.append(mod)
            continue
        result = subprocess.run([exe], capture_output=True, text=True, encoding="utf-8", errors="replace")
        print(result.stdout + result.stderr, end="", flush=True)
        if result.returncode != 0:
            failed.append(mod)
    for script in scripts:
        name = os.path.basename(script)[5:-3]
        print("== %s (tools)" % name, flush=True)
        result = subprocess.run([sys.executable, script], capture_output=True,
                                text=True, encoding="utf-8", errors="replace")
        print(result.stdout + result.stderr, end="", flush=True)
        if result.returncode != 0:
            failed.append(name)
    print()
    if failed:
        print("Con fallos: " + ", ".join(failed))
        return 1
    print("Todas las pruebas pasan (%d mods, %d de herramientas)." % (len(tests), len(scripts)))
    return 0


if __name__ == "__main__":
    sys.exit(main())
