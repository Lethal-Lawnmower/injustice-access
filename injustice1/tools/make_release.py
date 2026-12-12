#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""make_release.py VERSION : packs dist/InjusticeAccess-VERSION.zip for Windows and Linux.

Everything in its "Copy into game folder" goes next to Injustice.exe."""
import pathlib, sys, zipfile
root = pathlib.Path(__file__).resolve().parent.parent
prism = root / 'third_party/prism'
name = f'InjusticeAccess-{sys.argv[1]}'
game, mod = 'Copy into game folder', 'Copy into game folder/InjusticeAccess'
files = {
    'Start Here.txt': root / 'docs/start-here.txt',
    f'{game}/dinput8.dll': root / 'build/dinput8.dll',
    f'{mod}/injustice-access.ini': root / 'injustice-access.ini',
    f'{mod}/injustice-access-proton.sh': root / 'tools/injustice-access-proton.sh',
    f'{mod}/prism.dll': prism / 'bin/prism.dll',
    f'{mod}/prism_orca_bridge.dll': prism / 'bin/prism_orca_bridge.dll',
    f'{mod}/wine/prism_orca_bridge.dll.so': prism / 'wine/prism_orca_bridge.dll.so',
    f'{mod}/licenses/LICENSE.txt': root.parent / 'LICENSE',
    f'{mod}/licenses/LICENSE-EXCEPTION.md': root.parent / 'LICENSE-EXCEPTION.md',
    f'{mod}/licenses/PROVENANCE.md': root / 'third_party/PROVENANCE.md',
    f'{mod}/licenses/MinHook-LICENSE.txt': root / 'third_party/minhook/LICENSE.txt',
    f'{mod}/licenses/Prism-LICENSE.txt': prism / 'LICENSE',
    f'{mod}/licenses/Prism-NOTICE.txt': prism / 'NOTICE',
}
for path in sorted((prism / 'LICENSES').rglob('*')):
    if path.is_file(): files[f'{mod}/licenses/Prism-parts/{path.relative_to(prism / "LICENSES")}'] = path
out = root / 'dist' / f'{name}.zip'; out.parent.mkdir(exist_ok=True)
with zipfile.ZipFile(out, 'w', zipfile.ZIP_DEFLATED) as z:
    for target, source in files.items():
        if target.endswith(('.txt', '.ini')):  # Windows line ends, for older Notepads
            z.writestr(f'{name}/{target}', source.read_bytes().replace(b'\r\n', b'\n').replace(b'\n', b'\r\n'))
        else: z.write(source, f'{name}/{target}')
print(out.relative_to(root), len(files), 'files,', out.stat().st_size, 'bytes')
