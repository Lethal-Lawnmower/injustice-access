#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""stage_manager_packages.py OUT_DIR : lays out the files for the Accessibility Mod Manager.

Makes OUT_DIR/windows, OUT_DIR/proton and OUT_DIR/proton.json. Steps: docs/mod-manager.md.
The settings file is left out on purpose: the mod works without one and creates it when a
setting is changed, so the manager never replaces a player's settings."""
import json, pathlib, shutil, sys
root = pathlib.Path(__file__).resolve().parent.parent
prism = root / 'third_party/prism'
out = pathlib.Path(sys.argv[1])
out.mkdir(parents=True)  # refuses to reuse an old folder
game, mod = 'DiscContentPCG', 'DiscContentPCG/InjusticeAccess'
both = {
    f'{game}/dinput8.dll': root / 'build/dinput8.dll',
    f'{mod}/prism.dll': prism / 'bin/prism.dll',
    f'{mod}/README.txt': root / 'docs/start-here.txt',
    f'{mod}/licenses/LICENSE.txt': root.parent / 'LICENSE',
    f'{mod}/licenses/LICENSE-EXCEPTION.md': root.parent / 'LICENSE-EXCEPTION.md',
    f'{mod}/licenses/PROVENANCE.md': root / 'third_party/PROVENANCE.md',
    f'{mod}/licenses/MinHook-LICENSE.txt': root / 'third_party/minhook/LICENSE.txt',
    f'{mod}/licenses/Prism-LICENSE.txt': prism / 'LICENSE',
    f'{mod}/licenses/Prism-NOTICE.txt': prism / 'NOTICE',
}
for path in sorted((prism / 'LICENSES').rglob('*')):
    if path.is_file(): both[f'{mod}/licenses/Prism-parts/{path.relative_to(prism / "LICENSES")}'] = path
bridge = {
    f'{mod}/prism_orca_bridge.dll': prism / 'bin/prism_orca_bridge.dll',
    f'{mod}/wine/prism_orca_bridge.dll.so': prism / 'wine/prism_orca_bridge.dll.so',
}
for target, files in (('windows', both), ('proton', both | bridge)):
    for name, source in files.items():
        place = out / target / name
        place.parent.mkdir(parents=True, exist_ok=True)
        shutil.copyfile(source, place)
(out / 'proton.json').write_text(json.dumps({
    'steamAppId': '242700',
    'gameDisplayName': 'Injustice: Gods Among Us Ultimate Edition',
    'gameExecutable': f'{game}/Injustice.exe',
    'launchMode': 'direct',
    'bridgeDirectory': f'{mod}/wine',
    'wineDllOverrides': ['dinput8=n,b'],
    'wineDllProxyPaths': {'dinput8': f'{game}/dinput8.dll'},
}, indent=2))
print('staged', len(both), 'files for Windows,', len(both | bridge), 'for Proton')
