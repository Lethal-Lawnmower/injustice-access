#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# The parts of the remover that need no window, under Wine in a throwaway prefix: tests/run_remover_test.sh BUILD_DIR PROTON_DIR
# The message boxes are tried on Windows by tests/remover_test.ps1 (.github/workflows/windows.yml).
set -eu
here=$(cd "$(dirname "$0")/.." && pwd); build=$(cd "$1" && pwd)
export PATH="$2/files/bin:$PATH" WINESERVER="$2/files/bin/wineserver" WINEDEBUG=-all
run=$(mktemp -d); WINEPREFIX=$(mktemp -d); export WINEPREFIX
trap 'wineserver -k 2>/dev/null || true; rm -rf "$WINEPREFIX" "$run"' EXIT
trap 'exit 1' INT TERM
unset DISPLAY WAYLAND_DISPLAY
export WINEDLLOVERRIDES="mscoree,mshtml=;dinput8=n,b" IJA_SILENT=1 WINEDLLPATH="$here/third_party/prism/wine"
mkdir "$run/InjusticeAccess"
cp "$build/dinput8.dll" "$build/load_test.exe" "$run/"; cp "$here"/third_party/prism/bin/*.dll "$run/InjusticeAccess/"
wine wineboot -i >/dev/null 2>&1
key='HKLM\SOFTWARE\Microsoft\Windows NT\CurrentVersion\Image File Execution Options\Injustice2.exe'
log="$run/InjusticeAccess/injustice-access.log"
entry() { wine reg add "$key" /v Debugger /d "$1" /f >/dev/null 2>&1; }
has() { wine reg query "$key" "$@" >/dev/null 2>&1; }
ok() { echo "ok   $1"; }
bad() { echo "FAIL $1"; exit 1; }
load() { (cd "$run" && wine ./load_test.exe >/dev/null 2>&1); grep "other mod" "$log" || true; }

load; grep -q "other mod" "$log" && bad "silent without the entry"; ok "silent without the entry"
entry 'C:\other.exe'; load; grep -q "other mod" "$log" && bad "other debuggers do not count"
wine "$build/Remove Other Mod.exe" /remove; has /v Debugger || bad "other debuggers stay"; ok "other debuggers stay"
entry 'C:\game\INJUSTICE2_Launcher.exe'; load; grep -q "other mod.*not started" "$log" || bad "warns without the remover"; ok "warns without the remover"
cp "$build/Remove Other Mod.exe" "$run/InjusticeAccess/"
touch "$run/InjusticeAccess/other-mod-kept.txt"; load; grep -q "player keeps it" "$log" || bad "respects No"; ok "respects No"
wine reg add "$key" /v Other /d 1 /f >/dev/null 2>&1
wine "$build/Remove Other Mod.exe" /remove || bad "remove"; has /v Debugger && bad "entry removed"; has /v Other || bad "other values stay"; ok "only the entry is removed"
wine reg delete "$key" /v Other /f >/dev/null 2>&1; entry 'C:\game\Injustice2_Launcher.exe'
wine "$build/Remove Other Mod.exe" /remove || bad "remove"; has && bad "empty key removed"; ok "empty key removed"
