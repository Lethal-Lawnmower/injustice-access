# SPDX-License-Identifier: GPL-3.0-only
"""Unpack Injustice 1 (UE3, NetherRealm) .xxx packages to plain package images.

Two layouts are handled:
  * fully compressed file: magic, block size, total sizes, block table, zlib blocks
  * package with a plain summary whose bodies are stored in compressed chunks
Usage: upk_unpack.py OUT_DIR FILE...
"""
import struct, sys, zlib, pathlib

MAGIC = 0x9E2A83C1

def read_chunk(d, o):
    """Decompress one FCompressedChunk stream at o; returns (data, end offset)."""
    magic, block, csize, usize = struct.unpack_from('<4I', d, o)
    if magic != MAGIC or not 0 < block <= 0x1000000:
        raise ValueError(f'no chunk header at {o:#x}')
    n = (usize + block - 1) // block
    table = [struct.unpack_from('<2I', d, o + 16 + 8 * i) for i in range(n)]
    p = o + 16 + 8 * n
    out = bytearray()
    for c, u in table:
        raw = zlib.decompress(d[p:p + c])
        if len(raw) != u:
            raise ValueError('block size mismatch')
        out += raw
        p += c
    return bytes(out), p

def unpack(d):
    if struct.unpack_from('<I', d, 4)[0] in (0x20000, 0x10000, 0x40000):
        return read_chunk(d, 0)[0]
    return d

if __name__ == '__main__':
    out = pathlib.Path(sys.argv[1]); out.mkdir(parents=True, exist_ok=True)
    for f in sys.argv[2:]:
        d = pathlib.Path(f).read_bytes()
        try:
            r = unpack(d)
            (out / pathlib.Path(f).name).write_bytes(r)
            print(pathlib.Path(f).name, len(d), '->', len(r), r[:12].hex())
        except Exception as e:
            print(pathlib.Path(f).name, 'FAILED', e)
