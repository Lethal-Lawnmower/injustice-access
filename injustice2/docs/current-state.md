# Injustice 2: current state

2026-12-12. **A first build exists. It has never run in the game.** Everything rests on static analysis and offline tests.

## Approvals

- User, 2026-12-12: do the same early research and development as for Injustice 1 and carry over as much as possible.
  Reading the game's files, building and offline tests are allowed.
- User, later on 2026-12-12: yes to installing the build into the game folder and setting the launch option. The user cannot test yet, so the
  first run stays open. Still not allowed without asking: starting the game, any publication.

## Installed here

`dinput8.dll` and `InjusticeAccess` are in `Binaries/Retail` (new files only). The Steam launch option is **not set yet**: Steam was running and
overwrites the file on exit. Until it is set, Proton uses its own `dinput8.dll` and the game starts without the mod. Set it with Steam closed:
`sh "GAME FOLDER/Binaries/Retail/InjusticeAccess/injustice2-access-proton.sh" %command%`
To remove: delete both and clear the launch option.

## What carried over from Injustice 1

| Part | State |
|---|---|
| Speech, sounds, fight cue logic, settings, settings menu, text cleaning, loader | the same source files, compiled for 64-bit |
| Stand-in `dinput8.dll`, hooks on text, labels, calls, movies, pad, window | same method, all addresses found again; the functions match one to one |
| Fighters, arena, health, attack kinds | same structure, new offsets, some new numbers |
| Screen knowledge | new: movies are ActionScript 3 with other names. A general focus rule covers most |
| Drawn settings menu | not carried over (Direct3D 11 instead of 9); the menu works by speech only |

## Written and checked offline

- `src/reader.cpp` and `screens.cpp`: menus, values, position, locked and new, message boxes with their buttons, fighter and arena names, rewards,
  tutorials, towers, fight messages, clash, combos, meter, health and position on Select.
- Reader test on deduced event sequences: passes. Text fields compared with the movies: all found except the attached gear card.
- `tests/run_site_test.sh`: all 17 hook sites match the installed program, and MinHook can hook each (file mapped, not run).
- Load test under Proton in a throwaway prefix: DirectInput passes through, 64-bit Prism finds Orca, speech reaches a stand-in for Orca.

## Only the running game can tell

1. Whether the events come as expected; the log in `InjusticeAccess/injustice-access.log` shows every text, label and call.
2. The round state of a running fight, the health and meter scales, the game state number (logged as `fight ...`).
3. Whether blocked attacks reach the damage function, and distances for "close" and "far" (they are Injustice 1's).
4. Whether `SetHealth` is called while paused. If so, F2 wrongly says "Pause the fight first" there.
5. Whether Select and F2 do something in the game already.
6. Whether the game accepts the stand-in `dinput8.dll`. Online play has not been looked at.

## Next

Set the launch option, let the user start the game once, read the log, correct the table. Then skins, lobby, guilds, leaderboards.
