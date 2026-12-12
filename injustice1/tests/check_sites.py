# SPDX-License-Identifier: GPL-3.0-only
"""Checks every hook site in src/hooks.cpp against the real executable. Usage: check_sites.py Injustice.exe"""
import re, sys, pathlib, pefile
src = (pathlib.Path(__file__).parent.parent / 'src/hooks.cpp').read_text()
pe = pefile.PE(sys.argv[1], fast_load=True); img = pe.get_memory_mapped_image(); bad = 0
for name, addr, pat in re.findall(r'\{"(\w+)", (0x[0-9A-F]+), "([^"]*)"', src):
    o = int(addr, 16) - pe.OPTIONAL_HEADER.ImageBase; want = pat.split()
    ok = len(want) >= 12 and all(w == '??' or int(w, 16) == img[o + i] for i, w in enumerate(want))
    bad += not ok; print('ok  ' if ok else 'FAIL', name, addr)
sys.exit(bad)
