#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""make_release.py VERSION : packs Injustice 2 Access into dist/VERSION (refuses to reuse an old folder).

InjusticeAccess2-VERSION.zip        by hand, Windows and Linux; "Copy into game folder" goes next to Injustice2.exe
windows/, proton/, proton.json      for the Accessibility Mod Manager, see ../injustice1/docs/mod-manager.md

bin/prism.dll must be the one built with Microsoft's tools (.github/workflows/windows.yml): it knows every screen
reader. No settings file is packed: the mod creates it when a setting is changed."""
import json, pathlib, shutil, sys, zipfile
root = pathlib.Path(__file__).resolve().parent.parent
first = root.parent / 'injustice1'
prism, texts = root / 'third_party/prism', first / 'third_party/prism'
version = sys.argv[1]
out = root / 'dist' / version
if 'NvdaCtlr'.encode('utf-16le') not in (prism / 'bin/prism.dll').read_bytes(): sys.exit('bin/prism.dll does not know NVDA: take the one from the workflow')
out.mkdir(parents=True)

mod = {
    'dinput8.dll': root / 'build/dinput8.dll',
    'InjusticeAccess/prism.dll': prism / 'bin/prism.dll',
    'InjusticeAccess/licenses/LICENSE.txt': root.parent / 'LICENSE',
    'InjusticeAccess/licenses/LICENSE-EXCEPTION.md': root.parent / 'LICENSE-EXCEPTION.md',
    'InjusticeAccess/licenses/PROVENANCE.md': first / 'third_party/PROVENANCE.md',
    'InjusticeAccess/licenses/MinHook-LICENSE.txt': first / 'third_party/minhook/LICENSE.txt',
    'InjusticeAccess/licenses/Prism-LICENSE.txt': texts / 'LICENSE',
    'InjusticeAccess/licenses/Prism-NOTICE.txt': texts / 'NOTICE',
}
for path in sorted((texts / 'LICENSES').rglob('*')):
    if path.is_file(): mod[f'InjusticeAccess/licenses/Prism-parts/{path.relative_to(texts / "LICENSES")}'] = path
bridge = {
    'InjusticeAccess/prism_orca_bridge.dll': prism / 'bin/prism_orca_bridge.dll',
    'InjusticeAccess/wine/prism_orca_bridge.dll.so': prism / 'wine/prism_orca_bridge.dll.so',
}

# Not in the manager's packages (user, 2026-12-14): by hand, and as a download of its own.
remover = {'InjusticeAccess/Remove Other Mod.exe': root / 'build/Remove Other Mod.exe'}


def content(target, source):  # Windows line ends, for older Notepads
    data = source.read_bytes()
    return data.replace(b'\r\n', b'\n').replace(b'\n', b'\r\n') if target.endswith('.txt') else data


name = f'InjusticeAccess2-{version}'
by_hand = {'Start Here.txt': root / 'docs/start-here.txt'}
by_hand |= {f'Copy into game folder/{target}': source for target, source in (mod | bridge | remover).items()}
by_hand['Copy into game folder/InjusticeAccess/injustice2-access-proton.sh'] = root / 'tools/injustice2-access-proton.sh'
with zipfile.ZipFile(out / f'{name}.zip', 'w', zipfile.ZIP_DEFLATED) as z:
    for target, source in by_hand.items(): z.writestr(f'{name}/{target}', content(target, source))

shutil.copy(root / 'build/Remove Other Mod.exe', out / 'Remove.Other.Mod.exe')

game = 'Binaries/Retail'
managed = mod | {'InjusticeAccess/README.txt': root / 'docs/start-here.txt'}
for system, files in (('windows', managed), ('proton', managed | bridge)):
    for target, source in files.items():
        place = out / system / game / target
        place.parent.mkdir(parents=True, exist_ok=True)
        place.write_bytes(content(target, source))
(out / 'proton.json').write_text(json.dumps({
    'steamAppId': '627270',
    'gameDisplayName': 'Injustice 2',
    'gameExecutable': f'{game}/Injustice2.exe',
    'launchMode': 'direct',
    'bridgeDirectory': f'{game}/InjusticeAccess/wine',
    'wineDllOverrides': ['dinput8=n,b'],
    'wineDllProxyPaths': {'dinput8': f'{game}/dinput8.dll'},
}, indent=2))
print(out.relative_to(root), len(by_hand), 'files by hand,', len(managed), 'for Windows,', len(managed | bridge), 'for Proton')
