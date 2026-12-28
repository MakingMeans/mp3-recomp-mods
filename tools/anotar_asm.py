#!/usr/bin/env python3
"""Anota la salida de llvm-objdump de un overlay de MP3 con los símbolos del port.

Uso: anotar_asm.py <objdump.txt> <syms.toml> <datasyms.toml> <seccion_overlay> > anotado.s
Divide por funciones del overlay, pone nombre a los jal y resuelve pares lui/addiu|load|store a símbolo+offset.
"""
import bisect
import re
import sys

SEC = re.compile(r'^name = "([^"]*)"')
FUNC = re.compile(r'\{ name = "([^"]+)", vram = (0x[0-9A-Fa-f]+), size = (0x[0-9A-Fa-f]+)')
DATA = re.compile(r'\{ name = "([^"]+)", vram = (0x[0-9A-Fa-f]+)')
LINE = re.compile(r'^([0-9a-f]{8}):\s+(\S+)\s*(.*)$')
INDEXED = "  # (índice)"
STORES = {"sb", "sh", "sw", "sd", "swl", "swr", "sc", "swc1", "sdc1", "swc2", "sdc2"}
# s0-s7, gp y fp: una función llamada los devuelve como estaban.
SAVED = {"$%d" % r for r in (*range(16, 24), 28, 30)} | {"$s%d" % r for r in range(9)} | {"$gp", "$fp"}


def load(path, rx, sections):
    out = {}
    cur = None
    for line in open(path):
        m = SEC.match(line)
        if m:
            cur = m.group(1)
            continue
        if cur in sections:
            m = rx.search(line)
            if m and "NON_MATCHING" not in m.group(1):
                out[int(m.group(2), 16)] = (m.group(1), int(m.group(3), 16) if rx is FUNC else 0)
    return out


def main():
    dump, syms, datasyms, ovl = sys.argv[1:5]
    extra = sys.argv[5:]
    funcs = load(syms, FUNC, {".main", "." + ovl} | {"." + e for e in extra})
    # Las secciones de datos llevan sufijos (.data, .bss...) según la versión: vale cualquiera que contenga el nombre.
    data = {}
    cur = None
    for line in open(datasyms):
        m = SEC.match(line)
        if m:
            cur = m.group(1)
            continue
        if cur is not None and ("main" in cur or ovl in cur or any(e in cur for e in extra)):
            m = DATA.search(line)
            if m and "NON_MATCHING" not in m.group(1):
                data[int(m.group(2), 16)] = (m.group(1), 0)
    allsym = dict(data)
    allsym.update({k: (v[0], v[1]) for k, v in funcs.items()})
    keys = sorted(allsym)

    def name_at(addr):
        i = bisect.bisect_right(keys, addr) - 1
        if i < 0:
            return None
        base = keys[i]
        off = addr - base
        if off > 0x2000:
            return None
        n = allsym[base][0]
        return n if off == 0 else "%s+0x%X" % (n, off)

    ovl_funcs = load(syms, FUNC, {"." + ovl})
    hi = {}  # registro -> parte alta de la dirección que lleva
    jump = ""  # salto cuyo delay slot es la instrucción actual
    for raw in open(dump):
        m = LINE.match(raw.strip())
        if not m:
            continue
        addr = int(m.group(1), 16)
        op, args = m.group(2), re.sub(r"\s*<[^>]*>", "", m.group(3))
        if addr in ovl_funcs:
            print("\n# ---- %s (0x%X bytes)" % ovl_funcs[addr])
            hi = {}
        note = ""
        a = [x.strip() for x in args.split(",")]
        if op in ("jal", "j") and a and a[0].startswith("0x"):
            t = int(a[0], 16)
            if t < 0x10000000:
                t |= addr & 0xF0000000
            nm = name_at(t)
            if nm:
                args = nm
        elif op in ("addu", "add") and len(a) == 3 and (a[1] in hi or a[2] in hi):
            hi[a[0]] = hi[a[1]] if a[1] in hi else hi[a[2]]
            note = INDEXED
        elif op == "lui":
            hi[a[0]] = int(a[1], 0) << 16
        elif op in ("addiu", "ori") and len(a) == 3 and a[1] in hi:
            v = (hi[a[1]] + int(a[2], 0)) & 0xFFFFFFFF
            nm = name_at(v)
            if nm:
                note = "  # " + nm
        else:
            mm = re.match(r"(-?0x[0-9a-f]+|-?\d+)\((\$\w+)\)", a[-1]) if a else None
            if mm and mm.group(2) in hi:
                v = (hi[mm.group(2)] + int(mm.group(1), 0)) & 0xFFFFFFFF
                nm = name_at(v)
                if nm:
                    note = "  # " + nm
        if op != "lui" and note != INDEXED and op not in STORES and not op.startswith(("b", "j")):
            hi.pop(a[0], None)  # la instrucción escribe otra cosa en ese registro
        print("%08X  %-8s %s%s" % (addr, op, args, note))
        # Tras el delay slot: una llamada solo conserva los registros guardados, y a lo que sigue a un salto sin
        # condición se llega desde otro sitio.
        if jump == "jal" or jump == "jalr":
            hi = {r: v for r, v in hi.items() if r in SAVED}
        elif jump:
            hi = {}
        jump = op if op in ("jal", "jalr", "j", "jr", "b") else ""


if __name__ == "__main__":
    main()
