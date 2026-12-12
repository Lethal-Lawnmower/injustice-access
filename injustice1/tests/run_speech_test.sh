#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# Checks the whole way from the mod through Prism and the bridge to Orca, with a
# stand-in for Orca on a private D-Bus. Nothing reaches your own screen reader.
# Usage: tests/run_speech_test.sh BUILD_DIR PROTON_DIR
set -eu
here=$(cd "$(dirname "$0")" && pwd)
if [ -z "${IJA_PRIVATE_BUS:-}" ]; then IJA_PRIVATE_BUS=1 exec dbus-run-session -- "$0" "$@"; fi
out=$(mktemp)
XDG_RUNTIME_DIR=$(mktemp -d); export XDG_RUNTIME_DIR; chmod 700 "$XDG_RUNTIME_DIR"
python3 "$here/fake_orca.py" > "$out" & orca=$!
trap 'kill $orca 2>/dev/null || true; cat "$out"; rm -rf "$out" "$XDG_RUNTIME_DIR"' EXIT
n=0; until grep -q ready "$out"; do n=$((n + 1)); [ $n -lt 50 ] || exit 1; sleep 0.1; done
IJA_SPEAK=1 "$here/run_load_test.sh" "$1" "$2"
grep -q "heard: Injustice Access" "$out" && echo "speech arrived"
