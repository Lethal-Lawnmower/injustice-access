# SPDX-License-Identifier: GPL-3.0-only
"""Extract Scaleform movies (GFX/CFX/FWS/CWS) from unpacked packages, inflated."""
import sys, re, zlib, struct, pathlib
out = pathlib.Path(sys.argv[1]); out.mkdir(parents=True, exist_ok=True)
for f in sys.argv[2:]:
    d = pathlib.Path(f).read_bytes(); n = 0
    for m in re.finditer(rb'(CFX|GFX|FWS|CWS)([\x05-\x14])', d):
        size, = struct.unpack_from('<I', d, m.start() + 4)
        if not 20 < size < 1 << 26: continue
        body = d[m.start() + 8:]
        if m.group(1)[0:1] == b'C':
            try: body = zlib.decompressobj().decompress(body)
            except zlib.error: continue
        body = body[:size - 8]
        name = pathlib.Path(f).stem + (f'_{n}' if n else '') + '.swf'; n += 1
        (out / name).write_bytes(b'FWS' + m.group(2) + struct.pack('<I', len(body) + 8) + body)
        print(name, m.group(1).decode(), 'v', m.group(2)[0], size, len(body) + 8)
