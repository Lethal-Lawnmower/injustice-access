#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# Checks all hook sites in src/hooks.cpp against the game's file. The game is not run or changed.
# Usage: tests/run_site_test.sh BUILD_DIR PATH/Injustice2.exe PROTON_DIR
set -eu
here=$(cd "$(dirname "$0")/.." && pwd); build=$(cd "$1" && pwd)
export PATH="$3/files/bin:$PATH" WINESERVER="$3/files/bin/wineserver" WINEDEBUG=-all
WINEPREFIX=$(mktemp -d); export WINEPREFIX WINEDLLOVERRIDES="mscoree,mshtml="
trap 'wineserver -k 2>/dev/null || true; rm -rf "$WINEPREFIX"' EXIT
trap 'exit 1' INT TERM
unset DISPLAY WAYLAND_DISPLAY
wine wineboot -i >/dev/null 2>&1
sed -n 's/^    {"\([A-Za-z]*\)", 0x\([0-9A-F]*\), "\([0-9A-F ]*\)".*/\1 \2 \3/p' "$here/src/hooks.cpp" | wine "$build/site_test.exe" "Z:$2"
