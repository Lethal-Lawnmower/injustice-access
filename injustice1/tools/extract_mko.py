# SPDX-License-Identifier: GPL-3.0-only
"""extract_mko.py STARTUP_PACKAGE OUT_DIR : carve compiled MKScript modules (*.mko) out of an unpacked package.

Each module is a string property (name) followed by a blob: u32 version (0x49A in Startup.xxx; other packages differ), u32 0, u32 size, u32 1,
u32 magic 0xCBD72710. The output is game data: keep it in private/."""
import pathlib, re, struct, sys

data = pathlib.Path(sys.argv[1]).read_bytes()
out = pathlib.Path(sys.argv[2])
out.mkdir(parents=True, exist_ok=True)
for m in re.finditer(rb'([A-Za-z0-9_]+\.mko)\0(?=.{4}\0{4}.{8}\x10\x27\xd7\xcb)', data, re.S):
    start = m.end()
    version, zero, size, one, magic = struct.unpack_from('<5I', data, start)
    if magic != 0xCBD72710:
        continue
    (out / m.group(1).decode()).write_bytes(data[start:start + 16 + size])
    print(f'{m.group(1).decode():36} {size:8}')
