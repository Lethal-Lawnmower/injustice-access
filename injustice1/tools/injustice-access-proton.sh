#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# Steam launch option for Injustice: Gods Among Us with the mod installed:
#   sh "PATH/TO/injustice-access-proton.sh" %command%
# Lets Wine load the mod, lets Prism find the Linux screen reader bridge, and
# starts the game directly: the separate launcher window is not accessible.
# Set IJA_LAUNCHER=1 to keep the launcher.
game=
for arg do
  case $arg in */DiscContentPCG/Injustice*.exe) game=$(dirname "$arg") ;; esac
done
# Without the mod, start the unmodified game.
[ -n "$game" ] && [ -f "$game/InjusticeAccess/prism.dll" ] || exec "$@"
if [ -z "$IJA_LAUNCHER" ]; then
  n=$#
  while [ "$n" -gt 0 ]; do
    arg=$1; shift; n=$((n - 1))
    case $arg in */InjusticeLauncher.exe) arg=$game/Injustice.exe ;; esac
    set -- "$@" "$arg"
  done
fi
export WINEDLLOVERRIDES="dinput8=n,b${WINEDLLOVERRIDES:+;$WINEDLLOVERRIDES}"
export WINEDLLPATH="$game/InjusticeAccess/wine${WINEDLLPATH:+:$WINEDLLPATH}"
exec "$@"
