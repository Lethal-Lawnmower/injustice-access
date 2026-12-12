#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Install or remove the mod. Only adds files; never changes a game file.
  install_linux.py GAME_DIR [--build build] | install_linux.py GAME_DIR --uninstall
GAME_DIR is the folder that holds Injustice.exe."""
import argparse, hashlib, json, pathlib, shutil, sys
root = pathlib.Path(__file__).resolve().parent.parent
EXE = '5587ba470628e838a1ae523810014c3a981f70e6e298d0a16ef3bfa6976dab18'
digest = lambda p: hashlib.sha256(p.read_bytes()).hexdigest()
a = argparse.ArgumentParser(); a.add_argument('game', type=pathlib.Path)
a.add_argument('--build', type=pathlib.Path, default=root / 'build'); a.add_argument('--uninstall', action='store_true')
a = a.parse_args(); mod = a.game / 'InjusticeAccess'; manifest = mod / 'installed.json'
old = json.loads(manifest.read_text()) if manifest.exists() else {}
if a.uninstall:
    if not old: sys.exit('The mod is not installed here.')
    for name, sha in old.items():
        p = a.game / name
        if p.exists() and digest(p) == sha: p.unlink()
        elif p.exists(): print('kept, changed since install:', name)
    manifest.unlink()
    ini = mod / 'injustice-access.ini'
    if ini.exists() and digest(ini) == digest(root / 'injustice-access.ini'): ini.unlink()
    for d in (mod / 'wine', mod / 'licenses', mod):
        try: d.rmdir()
        except OSError: print('kept, not empty:', d.name)
    sys.exit(print('Removed. Clear the Steam launch option too.'))
if not (a.game / 'Injustice.exe').exists(): sys.exit('Injustice.exe is not in that folder.')
if digest(a.game / 'Injustice.exe') != EXE: sys.exit('Unknown game version; not installing.')
p = root / 'third_party/prism'
files = {'dinput8.dll': a.build / 'dinput8.dll', 'InjusticeAccess/prism.dll': p / 'bin/prism.dll',
         'InjusticeAccess/prism_orca_bridge.dll': p / 'bin/prism_orca_bridge.dll',
         'InjusticeAccess/wine/prism_orca_bridge.dll.so': p / 'wine/prism_orca_bridge.dll.so',
         'InjusticeAccess/licenses/Prism-LICENSE.txt': p / 'LICENSE', 'InjusticeAccess/licenses/Prism-NOTICE.txt': p / 'NOTICE',
         'InjusticeAccess/licenses/MinHook-LICENSE.txt': root / 'third_party/minhook/LICENSE.txt'}
for name in files:
    t = a.game / name
    if t.exists() and old.get(name) != digest(t): sys.exit(f'{name} exists and is not ours; stopping.')
done = {}
for name, src in files.items():
    t = a.game / name; t.parent.mkdir(parents=True, exist_ok=True); n = t.with_name(t.name + '.new'); shutil.copyfile(src, n); n.replace(t)  # safe while the game runs
    done[name] = digest(t)
ini = mod / 'injustice-access.ini'
if not ini.exists(): shutil.copyfile(root / 'injustice-access.ini', ini)  # the player's own settings are kept
manifest.write_text(json.dumps(done, indent=1)); print('Installed', len(done), 'files.')
