# SPDX-License-Identifier: GPL-3.0-only
"""dis.py EXE ADDR[:MAXINS] ... : disassemble functions, annotating pushed strings."""
import sys, struct, pefile, capstone
pe = pefile.PE(sys.argv[1], fast_load=True); base = pe.OPTIONAL_HEADER.ImageBase; img = pe.get_memory_mapped_image()
md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
def s(v):
    o = v - base
    if not 0x1000 < o < len(img): return ''
    b = img[o:o + 60].split(b'\0')[0]
    return f'  ; "{b.decode()}"' if len(b) > 2 and all(32 <= c < 127 for c in b) else ''
for a in sys.argv[2:]:
    a, _, n = a.partition(':'); a = int(a, 16); n = int(n or 140); print(f'==== {a:#x}')
    far = 0
    for k, i in enumerate(md.disasm(img[a - base:a - base + 8000], a)):
        note = ''
        for t in i.op_str.replace('[', ' ').replace(']', ' ').replace(',', ' ').split():
            if t.startswith('0x') and len(t) >= 8:
                note += s(int(t, 16))
                if i.mnemonic[0] == 'j': far = max(far, int(t, 16))
        print(f'{i.address:x} {i.mnemonic} {i.op_str}{note}')
        if k > n or (i.mnemonic == 'ret' and i.address >= far): break
