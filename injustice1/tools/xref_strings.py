# SPDX-License-Identifier: GPL-3.0-only
"""xref_strings.py EXE REGEX : list .rdata strings matching REGEX and code addresses that reference them."""
import sys, re, struct, bisect, pefile
pe = pefile.PE(sys.argv[1], fast_load=True); b = pe.OPTIONAL_HEADER.ImageBase; i = pe.get_memory_mapped_image()
t, r = pe.sections[0], pe.sections[1]
rx = re.compile(sys.argv[2].encode()); tab = {}
for m in re.finditer(rb'[\x20-\x7e]{3,}\0', i[r.VirtualAddress:r.VirtualAddress + r.Misc_VirtualSize]):
    if rx.search(m.group()[:-1]): tab[b + r.VirtualAddress + m.start()] = m.group()[:-1].decode()
hits = {k: [] for k in tab}; tx = i[t.VirtualAddress:t.VirtualAddress + t.Misc_VirtualSize]
for o in range(len(tx) - 4):
    v = tx[o] | tx[o+1] << 8 | tx[o+2] << 16 | tx[o+3] << 24
    if v in hits: hits[v].append(hex(b + t.VirtualAddress + o))
for k, v in tab.items(): print(hex(k), repr(v), ' '.join(v for v in hits[k][:12]))
