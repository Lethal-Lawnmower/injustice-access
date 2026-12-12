# A native "Accessibility" settings page: findings

2026-12-12. Static analysis only: `Injustice.exe` (SHA-256 `5587ba47...dab18`, base 0x400000),
`MainMenu.mko`, `MenuScreen.mko`, `ui_s_Options`, and the existing logs. **Nothing here has been
run in the game.** "Proven" below means read in the code or data. Research scripts: `mksdis.py`
(MKScript disassembler), `menus.py`, `asm.py`, `lay2.py` in the session scratchpad, in
a local `menu-native/` folder (temporary; copy to `tools/` to keep).

## Result

Feasible. Best route: **add one menu entry and one small script function to the loaded
`MainMenu.mko` in memory** (route b). The entry sits in the game's Settings bar; the function opens
the game's `ui_s_Options` movie and then calls the mod once per script tick. No game file changes.

The game's menu needs no input blocking: `MainMenuLoop` calls an entry's function and continues
only when it returns. The game's own settings pages work the same way.

| Route | Verdict |
|---|---|
| b. Entry and function added in memory | Recommended |
| c. Enter through a real page (for example Gameplay) and replace its rows | Fallback: its loop still runs, so input natives must be filtered and its saving avoided |
| a. Movie opened by the mod, game menu frozen by faking `XInputGetState` | Worst: keyboard arrives by raw input, not XInput; opening and closing must be timed by hand |

## MKScript format

- Module object: +0x14 name, +0x20 function count, +0x5C name hash, +0x68 "bound" flag, +0xA0
  static data, +0xA8 function table (array of pointers), +0xB0 external functions, +0xE0 code.
  The loader at 0xA98340 sets these.
- Names are hashed with FNV-1 (multiply, then xor; seed 0x811C9DC5): `MainMenu.mko` = 0xEE109CEE.
- Function entry (0x30 bytes; pointers absolute once loaded): +0 name, +4 hash, +8 code,
  +0x10 initial locals, +0x14 their size, +0x18 argument count, +0x24 and +0x28 extra counts.
  Function numbers start at 1.
- Instruction: handler, then argument count (low 16 bits) and operand flags (high 16), then the
  arguments. A zero word returns. On binding, 0xA7D2A0 replaces handler codes by **direct native
  pointers**, and the interpreter 0xA99FD0 simply calls them (0xA9A2E2). So a script instruction
  can call a function in our DLL.
- Current VM: `[0x3480C9C]`; its arguments at +0x4C; a native returns by writing VM+0x28.
  Current module: `[0x3480CA0]`.

| Handler | Meaning | Form used |
|---|---|---|
| 0xA770E0 | call native | `h, 0x15000n, function, args` |
| 0xA996E0 | call external script function | `h, 0x15000n, 0x80000000 + number, args` |
| 0xA770C0 | jump if VM+0x28 is zero | `h, 0x10001, words` |
| 0xA92FE0 | jump | `h, 0x10002, words, 0` |

Jump distances count from the end of the instruction.

## The Settings menu is a data table

In the static data of `MainMenu.mko`:

- Menu at +0x600: items pointer (+0x588), count 5, exit function 54 (`SettingsExitCallback`).
- Item, 24 bytes: name, function number, +8 localise the name, +0xC enabled, +0x10 visible,
  +0x14 "new" category. Present: ControllerConfig 59, AudioSettings 86, VideoSettings 87,
  GameplaySettings 105, WBID 112.
- `FillMenuBar` (MenuScreen code 0x6C7C) prints the name directly when +8 is 0. So a plain
  "ACCESSIBILITY" label needs no localisation entry.
- The bar has 12 places; six were in use on the pause menu in `private/run9.log`.
- `MainMenuLoop` (code 0x1FAC) passes the item's number to native 0xA96F00, then 0xA96DA0: a plain
  table lookup with no range check.
- Trap: `SettingsSubmenu` (code 0x8370) changes the WBID item in the original table just before it
  opens the menu. A copied table must be refreshed after that and before `AdvanceMenu`. The
  instruction at code 0x8828 (handler 0xA7DEC0) is the right moment: replace its handler by a
  function that refreshes the copy and then jumps to 0xA7DEC0.

## Installing it

Hook 0xA98A70 (`__thiscall`, no arguments, module in `ecx`; starts `55 8B EC 6A FF 68`). It binds a
module on first use and runs before every script call. After the original returns, if the name hash
is 0xEE109CEE and the table is not ours yet:

1. Check the values: count 187, menu count 5, the five function numbers, handler at 0x8828.
2. Copy the function table, append our entry as number 188, set the pointer and count.
3. Point the menu at our six-item copy, count 6, and replace the handler at 0x8828.

A mismatch means no changes and a log line. A module loaded again is a new object and is patched
again. The table pointers are inside the module's block (+0xD0) and the destructor code seen uses
only +0xD0, so replacing them should not affect freeing; this is read from the code, not tested.

## The page function

Every instruction form below occurs in the game's scripts (checked by `asm.py`). Numbers are
external functions of `MainMenu.mko`; native addresses take the module slide.

1. external 0x25 `StopMenuTimeout`; 0x61 `OptionScreen_Load` (waits until loaded)
2. native: ours, fill title and rows
3. external 0x6E `OptionScreen_BuildOn`(2 = video layout); native 0xE320F0 wait (10)
4. native: ours, focus the first row
5. loop: wait (1); native: ours, returns 1 to stay, 0 to leave
6. external 0x6F `OptionScreen_BuildOff`(2); wait (10); 0x62 `OptionScreen_TearDown`;
   0x0D `StartMenuTimeout`; two zero words

Loading, animation and closing are thus the game's own code in the game's order, on the thread that
already runs the scripts. No thread question is left for the page itself. The mod must never do
this from its tick thread.

## Filling rows from our native

The game's natives call scripts like this (0xECF926-0xECF967): function number =
0xA7D4A0(`ecx` module, name, 1); 0xA846E0(`ecx` = context of at least 0x18 bytes);
0xA84700(context, module, number); 0xA76C50(argument), cdecl, up to 12 times; 0xA9A4E0(context).
The result is at context+0x14. 0xA97E60 restores the outer VM afterwards. Only functions that do
not wait may be called this way; all below qualify. The module is 0xA8D640("MenuScreen.mko").

| MenuScreen function | Arguments (rows from 0) |
|---|---|
| `OptionScreen_SetTitle` | 2, wide text, 1 |
| `OptionScreen_SetVideoLine` | row, wide text (name) |
| `OptionScreen_SetVideoLinePCMKString` | row, wide text (value) |
| `OptionScreen_SetVideoLineValue` | row, 0-100; frame = value + 1, so pass 100 - percent |
| `OptionScreen_SetVideoFocus`, `OptionScreen_EnterVideoFocus` | row, 0 gain / 1 lose / 2 off |

The existing hooks are reached by these calls, so their mutex must not be held during them.

## Rows the layout holds

Final positions, from the movie's frames:

| Rows | Video layout | Use |
|---|---|---|
| 1-5 | value text | toggles and choices |
| 6-7 | text or slider; value above 100 shows the text | either |
| 8-11 | slider only | percentages |
| 12 | name only, set apart | reset to default |

So up to 7 toggles or choices, 4 sliders and one action fit on one page. The Gameplay layout shows
only 7 rows: rows 8 and 9 exist but stay transparent on top of each other. Its rows all take text,
so it suits a longer scrolling list, with percentages as text. A second page is the other option.

## Input

- 0xA2D9E0(pad, mask): newly pressed. 0xA2D960: held. 0xA2DAF0: mark as used. All cdecl; pad 0 =
  any active device. The settings loops use the same functions.
- Masks: up 1, down 2, left 4, right 8; accept from 0xA78F00, back from 0xA78EF0 (0x20 and 0x80).
- The exe registers raw input and creates keyboard devices (0xA296E5). That their keys reach this
  same device list is inferred, not traced to the end.
- Mark back as used before leaving, as `MainMenuLoop` does, or Settings may close as well.

## Speech

Menu label, title, names, values and focus pass through the hooks the mod already has, on paths it
already reads (`video.contents.optionN`). One change is needed: `has_slider` in `src/ui_model.cpp`
treats rows 6-7 as sliders always, so a text value there would be spoken as a percentage. Until
that is changed, rows 6-7 should be sliders.

## Not established

- Everything at runtime, including the look of the page (needs a sighted check or a screenshot
  described in text).
- Whether the main menu module is compared or copied for online play.
- The page is reachable from the main menu only. The pause menu has no Settings entry of this kind.
- What happens on an online invitation while the page is open; the game's own pages block alike.

## Test stages

1. Hook 0xA98A70, log and check only; change nothing.
2. Add the entry with function 105 (Gameplay). Expect "ACCESSIBILITY, 6 of 6" and the normal
   Gameplay page. Check the WBID entry, back, a fight and the return to the menu.
3. Own function without rows: opens, closes on back, Settings still responds.
4. Rows and focus, then values and saving, then the keyboard.

Each stage needs a setting in the mod's ini file to turn it off, so that a crash cannot lock the
user out of the menu.
