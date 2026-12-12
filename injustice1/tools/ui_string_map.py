# SPDX-License-Identifier: GPL-3.0-only
"""ui_string_map.py EXE START END : strings (ASCII and UTF-16) referenced by each function in a code range.

Functions are found by their usual prologue, so a few small ones are merged with the one before."""
import re, struct, sys
import pefile

pe = pefile.PE(sys.argv[1], fast_load=True)
base, image = pe.OPTIONAL_HEADER.ImageBase, pe.get_memory_mapped_image()
start, end = (int(a, 16) for a in sys.argv[2:4])
rdata = pe.sections[1]
low, high = base + rdata.VirtualAddress, base + rdata.VirtualAddress + rdata.Misc_VirtualSize


def string_at(address):
    raw = bytes(image[address - base:address - base + 200])
    m = re.match(rb'[\x20-\x7e\n\t]{2,}\0', raw)
    if m:
        return repr(m.group()[:-1].decode())
    m = re.match(rb'(?:[\x20-\x7e\n\t]\0){2,}\0\0', raw)
    return 'L' + repr(m.group()[:-2].decode('utf-16le')) if m else None


function, seen = None, []
for address in range(start, end):
    o = address - base
    if image[o - 1:o + 3] == b'\xcc\x55\x8b\xec' or (image[o - 1] == 0xCC and image[o] not in (0xCC,)):
        if seen:
            print(hex(function), ' | '.join(seen))
        function, seen = address, []
    v, = struct.unpack_from('<I', image, o)
    if low <= v < high and image[o - 1] in (0x68, *range(0xB8, 0xC0), 0x05, 0x45, 0x44, 0x46, 0x86, 0x06, 0x07, 0x47, 0x24, 0x85, 0x15, 0x35):
        s = string_at(v)
        if s and s not in seen:
            seen.append(s)
if seen:
    print(hex(function), ' | '.join(seen))
