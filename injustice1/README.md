# Injustice Access

A screen-reader mod in development for Injustice: Gods Among Us Ultimate Edition (Steam).
It reads the game's own interface text and focus and speaks them through
[Prism](https://github.com/ethindp/prism). No OCR; no game file is changed.

Status: in development; menus, fighter select, fights and the fight sounds work in the game, some
screens are still untested there. See [docs/current-state.md](docs/current-state.md)
and [docs/engine-findings.md](docs/engine-findings.md).

## Build and test (Linux)

The Prism files are not in the repository. `prism.dll` comes from the Windows workflow on GitHub, the two
bridge files for Linux from `tools/build_prism_linux.sh WORK_DIR`; put them in `third_party/prism/bin/` and `wine/`.
`tools/make_release.py VERSION` packs a release for both systems; its instructions are `docs/start-here.txt`.

Needs CMake, MinGW-w64 i686, Python 3 and a Proton with 32-bit Unix libraries.

```sh
cmake -S . -B build -DCMAKE_TOOLCHAIN_FILE="$PWD/tools/mingw-i686.cmake" -DCMAKE_BUILD_TYPE=Release
cmake --build build
g++ -std=c++20 -o /tmp/ui_model_test tests/ui_model_test.cpp src/ui_model.cpp src/widgets.cpp src/screens.cpp src/text.cpp src/paged_document.cpp && /tmp/ui_model_test
tests/run_load_test.sh build PROTON_DIR     # silent
tests/run_speech_test.sh build PROTON_DIR   # speech up to a stand-in for Orca; needs python-dbus and python-gobject
python3 tests/check_sites.py Injustice.exe  # needs pefile
```

`tests/replay_log.cpp` (compiled like `ui_model_test`) takes a log from a real session and
prints what the current logic would speak.

## Install

```sh
python3 tools/install_linux.py GAME_DIR              # --uninstall removes it
```

Steam launch option: `sh "PROJECT/tools/injustice-access-proton.sh" %command%`.
Log: `InjusticeAccess/injustice-access.log` in the game folder. Settings: `injustice-access.ini` next to it.

## Layout

`src/main.cpp` DirectInput stand-in and start-up; `hooks.cpp` game hooks; `ui_model.cpp`
decides what to say (no game or Windows code); `widgets.cpp` counters, clocks and other displays; `screens.cpp` per-screen data; `speech.cpp` Prism. `tools/` has the
package, movie and executable analysis scripts. `private/` is local only.

Licence: GPL version 3, see `../LICENSE` and `../LICENSE-EXCEPTION.md`. Third-party parts: `third_party/PROVENANCE.md`.

## Research

What is read and what is not: `docs/coverage.md`. Story minigames (button prompts): `docs/story-minigames.md`; `tools/mko_disasm.py MODULE_DIR MODULE [FUNCTION]` lists the game's scripts. Fight audio in other games: `docs/research-fight-audio.md`. buu420's fighting-game mods: `docs/research-buu420-fighting-mods.md`.

## Speech button

Select (Back) on the controller:

- In a fight: health and super meter of both sides, and the time.
- In menus, on pause and after a fight: repeats the last speech.
- Held for half a second: always repeats.

## Fight sounds and settings menu

Hold Select and press Start, or press F2, in any menu or on the pause menu. Up and down move, left and
right change, Y or F1 explains, X or Delete restores the default, B or Escape saves and closes.
"Listen to a sound" plays each fight sound after its name. The settings are kept in `injustice-access.ini`.

More tests: `g++ -std=c++20 -o /tmp/cues tests/fight_cues_test.cpp src/fight_cues.cpp src/tones.cpp src/settings.cpp`
and `g++ -std=c++20 -o /tmp/menu tests/settings_menu_test.cpp src/settings_menu.cpp`.
