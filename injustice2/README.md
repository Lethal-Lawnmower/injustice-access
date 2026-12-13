# Injustice Access for Injustice 2

**Not ready to use.** A first build loads in the game. By its log it speaks menus, fighter select, fights, results, gear pages and leaderboards and the first tower fights; story and lobby have not been tried. There is no download.

State: [docs/current-state.md](docs/current-state.md). How the game works: [docs/engine-findings.md](docs/engine-findings.md),
[docs/screens.md](docs/screens.md).

## Build and test

Needs CMake and MinGW-w64 for x86_64. Sources shared with the first game are used from `../injustice1`.

```sh
cmake -S . -B build -DCMAKE_TOOLCHAIN_FILE="$PWD/tools/mingw-x86_64.cmake" -DCMAKE_BUILD_TYPE=Release
cmake --build build
g++ -std=c++20 -Isrc -I../injustice1/src -o reader_test tests/reader_test.cpp src/reader.cpp src/lessons.cpp src/document.cpp src/move_list.cpp src/practice.cpp src/screens.cpp src/power.cpp ../injustice1/src/text.cpp && ./reader_test
```

- What each label of a movie shows: `tools/label_check.py`; its results go into `src/*.inc` through `tools/hidden_clips.py`.
- Screens where the cursor stays silent: `tests/focus_sweep.cpp` with the output of `tools/screen_map.py`.
- Speech files: `../injustice1/tools/build_prism_linux.sh WORK_DIR 64`, then copy `WORK_DIR/out` into `third_party/prism`.
- Loading and speech: `IJA_PRISM=$PWD/third_party/prism ../injustice1/tests/run_speech_test.sh build PROTON_DIR`
- Hook sites against your own copy of the game, without running it: `tests/run_site_test.sh build PATH/Injustice2.exe PROTON_DIR`

`tools/` holds the scripts for studying your own copy of the game. Nothing from the game is in this repository.
Third-party parts are those of the first game: [PROVENANCE.md](../injustice1/third_party/PROVENANCE.md).
