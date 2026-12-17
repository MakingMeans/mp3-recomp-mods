#!/usr/bin/env python3
"""Decodifica un banco de mensajes de MP3 (ROM 0x121CAA0) y muestra entradas. Uso: mp3_msg.py rom.z64 banco [desde hasta]"""
import struct, sys
def lz(src, size):
    win = bytearray(1024); wp = 958; out = bytearray(); i = 0; flag = 0
    while len(out) < size:
        flag >>= 1
        if not flag & 0x100:
            flag = 0xFF00 | src[i]; i += 1
        if flag & 1:
            c = src[i]; i += 1; out.append(c); win[wp] = c; wp = (wp + 1) & 0x3FF
        else:
            b1 = src[i]; ln = src[i+1]; i += 2
            b1 |= (ln & 0xC0) << 2; ln = 3 + (ln & 0x3F)
            for k in range(ln):
                c = win[(b1 + k) & 0x3FF]; out.append(c); win[wp] = c; wp = (wp + 1) & 0x3FF
    return bytes(out[:size])
rom = open(sys.argv[1], 'rb').read(); bank = int(sys.argv[2], 0)
base = 0x121CAA0
n = struct.unpack('>I', rom[base:base+4])[0]
off = struct.unpack('>I', rom[base+4+4*bank:base+8+4*bank])[0]
f = base + off
size, typ = struct.unpack('>II', rom[f:f+8])
data = lz(rom[f+8:f+8+size*2+64], size) if typ == 1 else rom[f+8:f+8+size]
cnt = struct.unpack('>I', data[:4])[0]
lo, hi = (int(sys.argv[3], 0), int(sys.argv[4], 0)) if len(sys.argv) > 4 else (0, cnt)
for e in range(lo, min(hi, cnt)):
    o = struct.unpack('>I', data[4+4*e:8+4*e])[0]
    L = struct.unpack('>h', data[o:o+2])[0]
    t = data[o+2:o+2+L]
    s = ''.join(chr(c) if 0x20 <= c < 0x7F else '{%02X}' % c for c in t)
    print('0x%02X%02X: %s' % (bank, e, s))
