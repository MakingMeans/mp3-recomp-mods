#!/usr/bin/env python3
"""Resumen del asm de la decompilación de Mario Party 3 (mariopartyrd/marioparty3).

Uso, en WSL, dentro de la carpeta de la decomp después de `make setup`:
    python3 -I resumen_asm.py asm > resumen.txt

Imprime solo un RESUMEN (nombres de funciones, offsets de campos, números de mensaje y si hay
comprobaciones contra cero). No imprime instrucciones del juego, así que el resultado se puede pegar
en el chat sin pegar código extraído de la ROM. El asm en sí no se sube a ningún sitio.

Preguntas que responde:
  1. Qué funciones de boardresult leen gamePrize / coinPrize / hatenaPrize y si comparan con cero.
  2. Qué funciones llama la ceremonia y con qué números de mensaje.
  3. Qué funciones de todo el juego usan el búfer de guardado (D_800D0E50) junto con GwPlayer,
     y qué campos de GW_PLAYER tocan (para saber si los contadores de premios se guardan).
"""
import os
import re
import sys
from collections import Counter, defaultdict

PLAYER_SIZE = 0x38
PLAYER_FIELDS = {
    0x06: "gameCoin", 0x08: "bonusCoin", 0x0A: "coin", 0x0E: "star",
    0x18: "itemNo[0]", 0x19: "itemNo[1]", 0x1A: "itemNo[2]",
    0x28: "gamePrize", 0x2A: "coinPrize",
    0x2C: "hatenaPrize", 0x2D: "redPrize", 0x2E: "bluePrize", 0x2F: "eventPrize",
    0x30: "kupaPrize", 0x31: "battlePrize", 0x32: "itemPrize", 0x33: "bankPrize",
    0x34: "gamblePrize", 0x35: "duelNo", 0x36: "unk_36[0]", 0x37: "unk_36[1]",
}
PRIZES = {0x28, 0x2A, 0x2C}
MSG_FUNCS = ("func_8005B43C_main", "func_8005B6BC_main")
LOADS = {"lb", "lbu", "lh", "lhu", "lw"}
STORES = {"sb", "sh", "sw"}
ZERO_BRANCHES = {"beqz", "bnez", "blez", "bgtz", "bltz", "bgez"}

INSN = re.compile(r"^\s*/\*.*?\*/\s*([a-z0-9.]+)\s*(.*)$")
GLABEL = re.compile(r"^\s*(?:glabel|nonmatching|dlabel)\s+(\S+)")
MEM = re.compile(r"^(\$\w+),\s*(-?0x[0-9A-Fa-f]+|-?\d+)\((\$\w+)\)")
SYMOFF = re.compile(r"GwPlayer\s*\+\s*(0x[0-9A-Fa-f]+|\d+)")
SETIMM = re.compile(r"^(\$a[0-3]),\s*(?:\$zero,\s*)?(-?0x[0-9A-Fa-f]+|-?\d+)$")


def field(off):
    off %= PLAYER_SIZE
    return PLAYER_FIELDS.get(off, "0x%02X" % off)


def parse(path):
    """Devuelve {función: [(mnemónico, operandos)]}."""
    funcs, cur = {}, None
    with open(path, errors="replace") as f:
        for line in f:
            m = GLABEL.match(line)
            if m:
                cur = m.group(1)
                funcs.setdefault(cur, [])
                continue
            m = INSN.match(line)
            if m and cur:
                funcs[cur].append((m.group(1), m.group(2).strip()))
    return funcs


def analyze(insns):
    info = {"calls": Counter(), "msgs": [], "fields_read": Counter(), "fields_written": Counter(),
            "prize_zero_checks": Counter(), "uses_gwplayer": False, "uses_savebuf": False}
    regs = {}
    pending_call = None
    for i, (op, args) in enumerate(insns):
        if "GwPlayer" in args:
            info["uses_gwplayer"] = True
        if "D_800D0E50" in args:
            info["uses_savebuf"] = True
        # Valores inmediatos en a0..a3 (para números de mensaje).
        m = SETIMM.match(args) if op in ("li", "addiu", "ori") else None
        if m:
            regs[m.group(1)] = int(m.group(2), 0)
        elif op not in STORES and not op.startswith("b"):
            regs.pop(args.split(",")[0].strip(), None)  # el registro ya lleva otra cosa
        if pending_call is not None:  # la instrucción de delay slot ya se aplicó
            if pending_call in MSG_FUNCS:
                info["msgs"].append((pending_call, regs.get("$a1")))
            regs = {}
            pending_call = None
        if op == "jal":
            info["calls"][args] += 1
            pending_call = args
        # Accesos a campos de GW_PLAYER: por símbolo + offset, o por registro + offset (heurístico).
        off = None
        m = SYMOFF.search(args)
        if m:
            off = int(m.group(1), 0)
        elif op in LOADS | STORES:
            mm = MEM.match(args)
            if mm:
                o = int(mm.group(2), 0)
                if 0 <= o < PLAYER_SIZE:
                    off = o
        if off is not None and op in LOADS | STORES:
            name = field(off)
            (info["fields_read"] if op in LOADS else info["fields_written"])[name] += 1
            if op in LOADS and (off % PLAYER_SIZE) in PRIZES:
                dst = args.split(",")[0].strip()
                for op2, args2 in insns[i + 1:i + 12]:
                    if op2 in ZERO_BRANCHES and args2.split(",")[0].strip() == dst:
                        info["prize_zero_checks"][name] += 1
                        break
                    if args2.split(",")[0].strip() == dst and op2 not in ZERO_BRANCHES:
                        break
    return info


def main():
    root = sys.argv[1] if len(sys.argv) > 1 else "asm"
    if not os.path.isdir(root):
        sys.exit("No encuentro '%s'. Corre primero `make setup` en la carpeta de la decomp." % root)
    allfuncs = {}
    for dirpath, _, files in os.walk(root):
        for fn in files:
            if fn.endswith(".s"):
                for name, insns in parse(os.path.join(dirpath, fn)).items():
                    allfuncs[name] = (os.path.relpath(dirpath, root), insns)

    print("== 1-2. boardresult: lecturas de premios, llamadas y mensajes ==")
    print("(los accesos 'por registro' son heurísticos: un offset 0x28-0x37 puede no ser de GwPlayer)")
    for name in sorted(n for n in allfuncs if n.endswith("_boardresult")):
        info = analyze(allfuncs[name][1])
        prize_reads = {k: v for k, v in info["fields_read"].items() if k in ("gamePrize", "coinPrize", "hatenaPrize")}
        print("\n%s  (%d instrucciones, usa GwPlayer: %s)" % (name, len(allfuncs[name][1]),
                                                             "sí" if info["uses_gwplayer"] else "no"))
        if prize_reads:
            print("  lee premios:", dict(prize_reads))
            print("  comprueba contra cero tras leer:", dict(info["prize_zero_checks"]) or "no")
        if info["fields_written"]:
            print("  escribe campos:", dict(info["fields_written"]))
        print("  llama a:", ", ".join("%s x%d" % kv for kv in info["calls"].most_common()) or "-")
        if info["msgs"]:
            print("  mensajes:", ", ".join("%s(a1=%s)" % (f.replace("func_", ""), "0x%X" % v if v is not None else "?")
                                           for f, v in info["msgs"]))

    print("\n== 3. Guardado: funciones que usan el búfer D_800D0E50 ==")
    found = False
    for name, (d, insns) in sorted(allfuncs.items()):
        info = analyze(insns)
        if info["uses_savebuf"]:
            found = True
            print("%s [%s] usa GwPlayer: %s" % (name, d, "sí" if info["uses_gwplayer"] else "no"))
            print("  llama a:", ", ".join(k for k, _ in info["calls"].most_common(12)) or "-")
    if not found:
        print("ninguna en el asm (el búfer puede llenarse desde C ya decompilado o con otro nombre)")

    print("\n== 3b. Funciones de todo el juego que leen o escriben premios (0x28-0x37) junto a GwPlayer ==")
    for name, (d, insns) in sorted(allfuncs.items()):
        info = analyze(insns)
        if not info["uses_gwplayer"]:
            continue
        touched = {k: v for k, v in (info["fields_read"] + info["fields_written"]).items()
                   if k in ("gamePrize", "coinPrize") or k.endswith("Prize") or k.startswith("unk_36")}
        if touched:
            print("%s [%s]: %s" % (name, d, dict(touched)))


if __name__ == "__main__":
    main()
