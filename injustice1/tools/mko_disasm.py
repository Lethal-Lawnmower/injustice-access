# SPDX-License-Identifier: GPL-3.0-only
"""mko_disasm.py MODULE_DIR MODULE [FUNCTION] : lists the instructions of an Injustice 1 script module (*.mko).

Names of called script functions come from the function tables of all modules in MODULE_DIR; native
functions stay hashes. The output is derived from game data: keep it in private/.
File: 16 bytes of outer header (magic last), 15 u32 counts, function records, ..., strings, data, bytecode.
Instruction: u32 operation, u16 payload count, u16 flags, payload. Strings are offsets plus 1."""
import pathlib, struct, sys

class Module:
    def __init__(self, path):
        d = self.data = path.read_bytes()
        start = d.index(bytes.fromhex('1027d7cb')) + 4
        head = struct.unpack_from('<15I', d, start)
        self.count, self.externs, self.code_size = head[0], head[2], head[8]
        self.strings_size, self.data_size = head[9], head[10]
        at = start + 60 + 4 * (self.count + 1)
        self.functions = []
        for _ in range(self.count):
            record = struct.unpack_from('<12I', d, at); at += 48
            for _ in range(record[9]):
                at += 4 + 4 * struct.unpack_from('<I', d, at)[0]
            self.functions.append(record)
        self.tables = at
        # The strings begin where the first function's name fits and end before the data and the bytecode.
        self.strings = self.find_strings()
        self.code = self.strings + 1 + self.strings_size + self.data_size
    def find_strings(self):
        from re import finditer
        name = self.functions[0][0]
        for m in finditer(rb'[A-Za-z_][A-Za-z0-9_]*\0', self.data):
            base = m.start() - name
            if base > self.tables and all(self.data[base + f[0] - 1] == 0 and self.data[base + f[0]] not in (0,) for f in self.functions): return base
        raise ValueError('no string table')
    def text(self, offset):
        at = self.strings + offset
        return self.data[at:self.data.index(b'\0', at)].decode('latin1')

def value(m, word):
    number, = struct.unpack('<f', struct.pack('<I', word))
    if word & 0xC0000000 == 0x40000000 and word & 0x3FFFFFFF < 0x10000: return f'data[{word & 0x3FFFFFFF:#x}]'
    if 1e-4 < abs(number) < 1e7 and word > 0x10000: return f'{number:g}f'
    if 0 < word < m.strings_size:
        s = m.text(word)
        if m.data[m.strings + word - 1] == 0 and len(s) > 2: return f'{word}|"{s}"'
    return str(word if word < 0x80000000 else word - (1 << 32))

def listing(m, names, record):
    at = m.code + record[2]; end = at + record[3]; pc = record[2]
    print(f'\n== {m.text(record[0])} arguments={record[6]} locals={record[5]:#x}')
    while at < end:
        op, count, flags = struct.unpack_from('<IHH', m.data, at)
        if op == 0: at += 4; pc += 4; continue
        words = struct.unpack_from(f'<{count}I', m.data, at + 8)
        shown = [value(m, w) for w in words]
        if op == 0xC: name, shown = m.text(m.functions[words[0] - 1][0]), shown[1:]
        elif op == 0xD: name, shown = 'extern ' + m.extern(words[0] & 0xFFFF, names), shown[1:]
        elif op == 0xE: name, shown = 'native ' + names.get(words[0], f'{words[0]:08x}'), shown[1:]
        elif op in (0xA, 0xB, 0x11):
            jump = struct.unpack('<i', struct.pack('<I', words[0]))[0]
            name, shown = f'op{op:x} -> {pc + 8 + 4 * count + 4 * jump:#x} ({jump})', shown[1:]
        else: name = f'op{op:x}'
        print(f'  {pc:#06x} {name}({", ".join(shown)})' + (f' #{flags:x}' if op not in (0xA, 0xB, 0xC, 0xD, 0xE, 0x11) and flags else ''))
        at += 8 + 4 * count; pc += 8 + 4 * count

def extern(self, index, names):
    # Extern records: 7 words, the first is the hash of the name.
    if not hasattr(self, 'extern_at'):
        # The first place with a record for every extern, most of them known. Zeros stand before the table.
        best = (0, 0)
        for at in range(self.tables, self.strings - 28 * self.externs, 4):
            keys = [struct.unpack_from('<I', self.data, at + 28 * i)[0] for i in range(self.externs)]
            if all(key > 0xFFFF for key in keys): best = max(best, (sum(key in names for key in keys), -at))
        self.extern_at = -best[1]
    key, = struct.unpack_from('<I', self.data, self.extern_at + 28 * (index - 1))
    return names.get(key, f'{key:08x}')
Module.extern = extern

if __name__ == '__main__':
    folder = pathlib.Path(sys.argv[1]); names = {}
    for path in sorted(folder.glob('*.mko')):
        try: other = Module(path)
        except Exception as error: print(path.name, 'skipped:', error, file=sys.stderr); continue
        for f in other.functions: names[f[1]] = other.text(f[0])
    m = Module(folder / sys.argv[2])
    print(m.count, 'functions', hex(m.code), hex(len(m.data)))
    for record in m.functions:
        if len(sys.argv) < 4 or sys.argv[3] in m.text(record[0]): listing(m, names, record)
