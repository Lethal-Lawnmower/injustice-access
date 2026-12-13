#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# Start-up test under Wine in a throwaway prefix. Speaks nothing unless IJA_SPEAK is set.
# Usage: tests/run_load_test.sh BUILD_DIR PROTON_DIR
# For Injustice 2 set IJA_PRISM to the folder with its 64-bit Prism files.
# Needs a Proton with 32-bit Unix libraries: the speech bridge is a 32-bit module.
set -eu
here=$(cd "$(dirname "$0")/.." && pwd); prism=${IJA_PRISM:-$here/third_party/prism}; build=$(cd "$1" && pwd)
export PATH="$2/files/bin:$PATH" WINESERVER="$2/files/bin/wineserver"
run=$(mktemp -d); prefix=$(mktemp -d)
trap 'WINEPREFIX="$prefix" wineserver -k 2>/dev/null || true; rm -rf "$prefix" "$run"' EXIT
trap 'exit 1' INT TERM
mkdir "$run/InjusticeAccess"
cp "$build/dinput8.dll" "$build/load_test.exe" "$run/"
cp "$prism"/bin/*.dll "$run/InjusticeAccess/"
unset DISPLAY WAYLAND_DISPLAY
export WINEDLLOVERRIDES="mscoree,mshtml=;dinput8=n,b" WINEPREFIX="$prefix" WINEDEBUG=-all
[ -n "${IJA_SPEAK:-}" ] || export IJA_SILENT=1
export WINEDLLPATH="$prism/wine"
wine wineboot -i >/dev/null 2>&1
(cd "$run" && wine ./load_test.exe)
cat "$run/InjusticeAccess/injustice-access.log"
grep -q "using backend" "$run/InjusticeAccess/injustice-access.log"
grep -q "nothing was hooked" "$run/InjusticeAccess/injustice-access.log"
