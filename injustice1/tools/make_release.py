#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""make_release.py VERSION : packs dist/InjusticeAccess-VERSION-Linux.zip from the built mod."""
import pathlib, sys, zipfile
root = pathlib.Path(__file__).resolve().parent.parent
version = sys.argv[1]; name = f'InjusticeAccess-{version}-Linux'
files = {'Start Here.txt': root / 'docs/start-here.txt', 'LICENSE': root.parent / 'LICENSE', 'LICENSE-EXCEPTION.md': root.parent / 'LICENSE-EXCEPTION.md'}
for path in ('build/dinput8.dll', 'injustice-access.ini', 'tools/install_linux.py', 'tools/injustice-access-proton.sh', 'third_party/PROVENANCE.md',
             'third_party/minhook/LICENSE.txt', 'third_party/prism/LICENSE', 'third_party/prism/NOTICE', 'third_party/prism/bin/prism.dll',
             'third_party/prism/bin/prism_orca_bridge.dll', 'third_party/prism/wine/prism_orca_bridge.dll.so', 'third_party/prism/patches/mingw-without-sapi.patch'):
    files[path] = root / path
for path in sorted((root / 'third_party/prism/LICENSES').rglob('*')):
    if path.is_file(): files[str(path.relative_to(root))] = path
out = root / 'dist' / f'{name}.zip'; out.parent.mkdir(exist_ok=True)
with zipfile.ZipFile(out, 'w', zipfile.ZIP_DEFLATED) as z:
    for target, source in files.items(): z.write(source, f'{name}/{target}')
print(out.relative_to(root), len(files), 'files,', out.stat().st_size, 'bytes')
