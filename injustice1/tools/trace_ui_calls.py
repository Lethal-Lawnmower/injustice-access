# SPDX-License-Identifier: GPL-3.0-only
"""Find which functions receive UI path strings. Usage: trace_ui_calls.py Injustice.exe"""
import sys, re, collections, struct, pefile, capstone
pe = pefile.PE(sys.argv[1], fast_load=True); base = pe.OPTIONAL_HEADER.ImageBase
img = pe.get_memory_mapped_image()
t = pe.sections[0]; tx = img[t.VirtualAddress:t.VirtualAddress + t.Misc_VirtualSize]; tva = base + t.VirtualAddress
r = pe.sections[1]; rd = img[r.VirtualAddress:r.VirtualAddress + r.Misc_VirtualSize]; rva = base + r.VirtualAddress
strs = {}
for m in re.finditer(rb'[\x20-\x7e]{4,}\0', rd):
    s = m.group()[:-1].decode()
    if (s.endswith(('.text', '.Text', '.gotoAndPlay', '.gotoAndStop', '.message', '._visible')) or s in ('gotoAndPlay', 'gotoAndStop', 'PlayBuildOnGeneric', 'UpdateHighlight', '_root')):
        strs[rva + m.start()] = s
md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
calls = collections.defaultdict(list)
for m in re.finditer(rb'\x68(....)|[\xb8-\xbf](....)', tx, re.S):
    v, = struct.unpack('<I', m.group(1) or m.group(2))
    if v not in strs: continue
    o = m.start(); seq = []
    for ins in md.disasm(tx[o:o + 90], tva + o):
        if ins.mnemonic == 'call':
            seq.append(ins.op_str)
            if len(seq) == 3: break
        if ins.mnemonic in ('ret', 'jmp'): break
    calls[tuple(seq[:2])].append((hex(tva + o), strs[v]))
for k, v in sorted(calls.items(), key=lambda x: -len(x[1]))[:45]:
    print(len(v), k, v[:4])
