#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# Steam launch option for Injustice 2 with the mod installed:
#   sh "PATH/TO/injustice2-access-proton.sh" %command%
# Lets Wine load the mod and lets Prism find the Linux screen reader bridge.
game=
for arg do
  case $arg in */Binaries/Retail/Injustice2.exe) game=$(dirname "$arg") ;; esac
done
# Without the mod, start the unmodified game.
[ -n "$game" ] && [ -f "$game/InjusticeAccess/prism.dll" ] || exec "$@"
export WINEDLLOVERRIDES="dinput8=n,b${WINEDLLOVERRIDES:+;$WINEDLLOVERRIDES}"
export WINEDLLPATH="$game/InjusticeAccess/wine${WINEDLLPATH:+:$WINEDLLPATH}"
exec "$@"
