# Injustice Access for Injustice 2

**Early version.** It speaks menus, fighter select, fights, results, gear, Mother Boxes, leaderboards and tower fights. The licence agreement, combo lessons, guild creation, story and online lobby
are written from the game's files and have not been tried in the game. One crash in a fight is unexplained. Download and how to install: [releases](https://github.com/Lethal-Lawnmower/injustice-access/releases), "Injustice 2 Access".

State: [docs/current-state.md](docs/current-state.md). How the game works: [docs/engine-findings.md](docs/engine-findings.md),
[docs/screens.md](docs/screens.md).

In tutorials, right stick up and down go through the text piece by piece, and right stick click (or F3) reads all of it.

Outside fights, left stick click or F4 says how many credits, source crystals, regen tokens and guild credits you have.

On Windows, if another accessibility mod for this game was installed before, "Remove Other Mod" from the releases page turns it off. It asks first and deletes no files.

## Build and test

Needs CMake and MinGW-w64 for x86_64. Sources shared with the first game are used from `../injustice1`.

```sh
cmake -S . -B build -DCMAKE_TOOLCHAIN_FILE="$PWD/tools/mingw-x86_64.cmake" -DCMAKE_BUILD_TYPE=Release
cmake --build build
g++ -std=c++20 -Isrc -I../injustice1/src -o reader_test tests/reader_test.cpp src/reader.cpp src/lessons.cpp src/document.cpp src/move_list.cpp src/practice.cpp src/screens.cpp src/power.cpp src/stats.cpp src/button_line.cpp ../injustice1/src/text.cpp ../injustice1/src/paged_document.cpp && ./reader_test
```

- What each label of a movie shows: `tools/label_check.py`; its results go into `src/*.inc` through `tools/hidden_clips.py`.
- Screens where the cursor stays silent: `tests/focus_sweep.cpp` with the output of `tools/screen_map.py`.
- Speech files: `../injustice1/tools/build_prism_linux.sh WORK_DIR 64`, then copy `WORK_DIR/out` into `third_party/prism`.
- Loading and speech: `IJA_PRISM=$PWD/third_party/prism ../injustice1/tests/run_speech_test.sh build PROTON_DIR`
- Turning off another mod: `tests/run_remover_test.sh build PROTON_DIR`; its message boxes are tried on Windows by the workflow.
- Hook sites against your own copy of the game, without running it: `tests/run_site_test.sh build PATH/Injustice2.exe PROTON_DIR`

`tools/` holds the scripts for studying your own copy of the game. Nothing from the game is in this repository.
Third-party parts are those of the first game: [PROVENANCE.md](../injustice1/third_party/PROVENANCE.md).
