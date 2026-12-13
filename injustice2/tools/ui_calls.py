# SPDX-License-Identifier: GPL-3.0-only
"""ui_calls.py EXE CACHE : per function, the UI calls it makes in order, with their constant strings.
Output is derived from the game; keep it in private/."""
import re, sys, pathlib
sys.path.insert(0, str(pathlib.Path(__file__).resolve().parent))
from binary import Binary, BASE
CALLS = {0x11E81B0: ('element', 'r8'), 0x1214CF0: ('play', 'rdx'), 0x1214E40: ('stop', 'rdx'), 0x1214DA0: ('playframe', 'edx'), 0x1214EF0: ('stopframe', 'edx'),
         0x1216370: ('text', 'rdx'), 0x12175C0: ('text', 'rdx'), 0x12161D0: ('textA', 'rdx'), 0x12162F0: ('text', 'rdx'), 0x12162B0: ('text', 'rdx'), 0x12164E0: ('html', 'rdx'), 0x1216550: ('html', 'rdx'),
         0x12165E0: ('html', 'rdx'), 0x1215130: ('invoke', 'rdx'), 0x1215030: ('invoke', 'rdx'), 0x12169E0: ('visible', 'edx'), 0x1216990: ('image', 'rdx'), 0x1216D60: ('setxscale?', 'rdx'), 0x1216EE0: ('setfloatA', 'rdx'),
         0x1216B40: ('setfloatB', 'rdx'), 0x1217100: ('setfloatC', 'rdx'), 0x1205850: ('screen', 'rcx')}
WIDE = {'ecx': 'rcx', 'edx': 'rdx', 'r8d': 'r8', 'r9d': 'r9'}
b = Binary(sys.argv[1], sys.argv[2]); functions = set()
for target in CALLS:
    for r in b.refs.get(target, []): functions.add(b.function(r) or 0)
text_end = sum(b.sections['.text'])
for f in sorted(functions - {0}):
    regs, stack, lines = {}, {}, []
    for i in b.dis(f):
        ops = i.op_str.split(', ', 1)
        if i.mnemonic in ('call', 'jmp') and i.op_str.startswith('0x'):
            t = int(i.op_str, 16) - BASE
            if t in CALLS:
                name, reg = CALLS[t]; lines.append(f'  {i.address - BASE:x} {name} {regs.get(WIDE.get(reg, reg), "?")}')
            elif i.mnemonic == 'call':
                shown = [f'{k}={v}' for k, v in regs.items() if k in ('rcx', 'rdx', 'r8', 'r9') and v.startswith("'")]
                if shown: lines.append(f'  {i.address - BASE:x} call {t:#x} {" ".join(shown)}')
            if i.mnemonic == 'call':
                for k in ('rcx', 'rdx', 'r8', 'r9', 'rax'): regs.pop(k, None)
            continue
        if i.mnemonic == 'call':
            shown = [f'{k}={v}' for k, v in regs.items() if k in ('rcx', 'rdx', 'r8', 'r9') and v.startswith("'")]
            if shown: lines.append(f'  {i.address - BASE:x} call {i.op_str} {" ".join(shown)}')
            for k in ('rcx', 'rdx', 'r8', 'r9', 'rax'): regs.pop(k, None)
        elif len(ops) == 2 and i.mnemonic == 'lea' and 'rip' in ops[1]:
            s = b.note(i); m = re.search(r"'(.*)'", s); regs[ops[0]] = repr(m[1]) if m else s[2:].strip() or '?'
        elif len(ops) == 2 and i.mnemonic in ('mov', 'lea', 'xor', 'movsxd', 'movzx'):
            d = WIDE.get(ops[0], ops[0])
            if i.mnemonic == 'xor' and ops[0] == ops[1]: regs[d] = '0'
            elif i.mnemonic == 'mov' and re.fullmatch(r'-?(0x)?[0-9a-f]+', ops[1]): regs[d] = ops[1]
            elif i.mnemonic == 'mov' and WIDE.get(ops[1], ops[1]) in regs: regs[d] = regs[WIDE.get(ops[1], ops[1])]
            else: regs.pop(d, None)
        elif i.mnemonic.startswith('cmov') and len(ops) == 2 and ops[1] in regs and ops[0] in regs: regs[ops[0]] += '|' + regs[ops[1]]
    if lines: print(f'{f:#x} callers {len(b.refs.get(f, []))}'); print('\n'.join(lines))
