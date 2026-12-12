# SPDX-License-Identifier: GPL-3.0-only
"""Minimal reader for Injustice 1 packages (UE3 file version 573, licensee 49)."""
import struct, sys, pathlib
sys.path.insert(0, str(pathlib.Path(__file__).resolve().parent))
from upk_unpack import read_chunk, unpack, MAGIC

class Reader:
    def __init__(s, d, o=0): s.d, s.o = d, o
    def i(s): v, = struct.unpack_from('<i', s.d, s.o); s.o += 4; return v
    def u(s): v, = struct.unpack_from('<I', s.d, s.o); s.o += 4; return v
    def h(s): v, = struct.unpack_from('<H', s.d, s.o); s.o += 2; return v
    def q(s): v, = struct.unpack_from('<Q', s.d, s.o); s.o += 8; return v
    def s_(s):
        n = s.i()
        if n >= 0:
            r = s.d[s.o:s.o + n]; s.o += n; return r.rstrip(b'\0').decode('latin1')
        r = s.d[s.o:s.o - 2 * n]; s.o -= 2 * n; return r.decode('utf-16le').rstrip('\0')

class Package:
    def __init__(s, path):
        d = unpack(pathlib.Path(path).read_bytes())
        r = Reader(d); assert r.u() == MAGIC
        s.ver, s.lic = r.h(), r.h(); s.hdr = r.u()
        s.kore = d[r.o:r.o + 4]; r.o += 4; s.tag2 = r.u() if False else None
        s.raw = d; s.r = r
        s.image = s._inflate(d)
    def _inflate(s, d):
        k = d.find(bytes.fromhex('e8000000'), 0x50, 0x400) - 4
        s.enginever_off = k
        r = Reader(d, k + 8); flags = r.u(); n = r.u()
        if not flags or not 0 < n < 4096: return d
        out = bytearray(d)
        for _ in range(n):
            uo, us, co, cs = r.u(), r.u(), r.u(), r.u()
            data, _e = read_chunk(d, co)
            if len(out) < uo + us: out += bytes(uo + us - len(out))
            out[uo:uo + us] = data
        return bytes(out)

if __name__ == '__main__':
    for f in sys.argv[2:]:
        p = Package(f); o = pathlib.Path(sys.argv[1]); o.mkdir(parents=True, exist_ok=True)
        (o / pathlib.Path(f).name).write_bytes(p.image)
        print(pathlib.Path(f).name, hex(p.enginever_off), len(p.raw), len(p.image))
