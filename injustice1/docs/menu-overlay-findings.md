# Settings menu drawn by the mod itself

Research, 2026-12-12. Nothing here is in `src/` or was run in the game. This is the route that does
not depend on the game's Scaleform menus. Static addresses are for the build named in
`engine-findings.md`. The prototype is in
a local `menu-overlay/` folder, which a reboot can erase: copy
`overlay.*`, `settings_menu.*`, `model_test.cpp`, `window_test.cpp` and the two `.sh` files if this
route is chosen.

## Recommendation

A small renderer of our own. Windows' text drawing (GDI) paints the whole menu into a picture, and
`StretchRect` copies it onto the back buffer just before `Present`. The panel is opaque, so no
shader, texture or render state of the game is touched. Menu logic, input and speech work without
the picture: if drawing fails, the menu stays usable by ear.

## How the game draws (static)

- `Injustice.exe` imports `Direct3DCreate9Ex` from `d3d9.dll`, not `Direct3DCreate9`. Called at
  `0x502E11`, `0x51A158`, `0x52629F`.
- The device pointer is the global `0x345E0E8`. `CreateDeviceEx` is called at `0x526D78`, flags
  `0x146` (hardware vertex processing, multithreaded, FPU preserve, no driver management).
- Present parameters come from `0x4F2E20`: one X8R8G8B8 back buffer, no multisampling (the structure
  is cleared and no write to those fields was found, although the profile has MSAA_8), COPY in a window, DISCARD in
  full screen. A multisampled back buffer would make `StretchRect` fail; log its description once.
- `0x4F3FA0` ends a frame: `EndScene` at `0x4F40D4`, then plain `Present` at `0x4F4250`. `0x4F2F50`
  presents five times after device creation. No use of `PresentEx` or `ResetEx` was found next to a
  load of the device pointer.
- Size changes go through `0x526190`: plain `Reset` at `0x526632`, repeated until it succeeds, or
  release and a new `CreateDeviceEx`.
- The engine starts a thread named `RenderingThread` (`0x6D7C30`). Frames are therefore taken to be
  presented on another thread than the one reading input; not observed at runtime.

## Hook design

- Wait in the existing tick thread until `0x345E0E8` is set, then hook methods 17 (`Present`) and 16
  (`Reset`) from that device's method table with MinHook. Hooking the code, not the table, also
  covers a device made later. `EndScene` is unsuitable: the game calls it in several places per frame.
- The picture exists only while the menu is open, is released in `Reset`, and is repainted only
  when the menu changes. Holding nothing while closed keeps device re-creation safe.
- Under Proton the Steam overlay is a Vulkan layer below DXVK, so it should appear above our menu
  and not compete for the hook. On Windows it hooks `Present` too, and the two chain. Both untested.

## Own renderer or Dear ImGui

| | Own | Dear ImGui 1.91.9b with its D3D9 backend |
|---|---|---|
| Licence | project's own | MIT, notice required |
| 32-bit MinGW code | about 32 KB with menu logic | about 940 KB; compiles |
| Game's render state | untouched | saved and restored each frame |
| Text | any installed font, any size | needs a font file for large text |

ImGui also brings its own focus and input model, which would have to be kept in step with speech.

## Readability

White on black, bold, text height about 4.5 % of the panel; the focused row is black on yellow and
also has a ">" mark, so colour is not the only sign. Sliders show a bar and the number. Nine rows
are visible and the list scrolls. The explanation of the focused row is at the bottom. Looked at in
saved pictures at 640x480, 1280x720 and 1920x1080: nothing cut off.

## How the game reads input (static)

- Keyboard: raw input. `0x9E5548` registers usage page 1, usage 6, flag `RIDEV_DEVNOTIFY` only, so
  ordinary key messages still arrive as well. The window procedure `0x9E4510` takes keys
  from `WM_INPUT` (`0x9E4D56`) and typed text from `WM_CHAR`; it does not use `WM_KEYDOWN`.
- DirectInput 8 is used only for game controllers that are not XInput devices
  (`0xA2AA10`, 0x110-byte state). Such a controller cannot drive or be held back by this design.
- XInput: `0xA27D40` and `0xA27FB0` read pads, worker `0xA2ABEE` looks for connected ones. All go
  through the thunk `0xF7548E`, which the mod already hooks. The game uses the current state, not
  events, so a neutral state is a clean release.

## Withholding input

- Pad: return success with neutral buttons, sticks and triggers for all four pads while the menu is
  open. After closing, each button stays hidden until let go, so the B that closes the menu does not
  also go "back" in the game.
- Keyboard: hook `0x9E4510` (stdcall, 4 arguments; first bytes
  `55 8B EC 6A FF 68 ?? ?? ?? ?? 64 A1 00 00 00 00 50 83 EC 6C`). While open, take `WM_KEYDOWN` for the
  menu, hide `WM_CHAR` and key presses in `WM_INPUT` (still call `DefWindowProc` for it), and pass
  releases of keys the game saw pressed. Everything else passes, including Alt+F4 and focus changes.

## Opening

Options, for the user to decide:

1. **Hold Select, press Start** (recommended), and F2 on the keyboard. The game never sees that Start.
   Select itself still reaches the game, as it does today.
2. Both sticks pressed in. What the game does with them was not checked.
3. An extra row in the game's own menu: depends on the Scaleform research.

Open in menus and on the pause menu, not in a running fight: the fight would go on while the pad is
withheld, and the mod cannot pause it without sending a button. There, say "Pause the fight first".
`UiModel::fighting_` already tells the two apart. Not safe against a timer: online play and
fighter select with a countdown go on.

## Speech

Every action answers and interrupts. Opening: "Accessibility settings. Combos, On, 1 of 12". Moving:
"Distance sound volume, 70%, 6 of 12". Changing: only the value, also at 0 and 100 %. Y or F1 reads the
explanation, X or Delete restores the default, B or Escape saves and closes: "Settings saved and
closed", or that saving failed. Held directions repeat after 450 ms, then every 120 ms; sliders move by 5.

## Saving

Changes apply at once through a callback. On closing, `WritePrivateProfileStringW` writes
`injustice-access.ini`. Under Proton comments and existing keys survived; line ends became
Windows style. "Read when the game starts" in its first line would need rewording.

## What was run

- `model_test` (native): opening, refusal in a fight, repeats, limits, second pad, saving, no button or
  key left stuck. Passed, with made-up input.
- `window_test.exe` (32-bit, Proton Experimental's DXVK 3.2.1, Radeon RX 7900 XT), in a headless KWin with
  its own D-Bus, X server and prefix; nothing appeared on the desktop. The device was made with the
  game's values. Passed: both hooks, picture on the back buffer, render state and target unchanged, `Reset` with the menu
  open, full screen, a second device, about 17500 frames with the menu changing on another thread and a
  `Reset` every 100 frames, and no reference left after closing.
- Cost: 0.08 ms for a whole test frame with the menu open; up to 5.3 ms for one that repaints at 2560x1440.
- First defect found: the arrow mark was missing from the substitute font and showed as a box.
  Replaced by ">".

## Not tested

Anything in the game; real keyboard or controller input, including the `0x9E4510` hook, which is
designed but not written; Prism (the prototype prints its lines); the Steam overlay; alt-tab in full
screen; Windows; HDR. Which font the game's prefix picks for "Arial" may differ from the pictures.

## Integration steps

1. Add `settings_menu.*` and `overlay.*` to `src/` and CMake; link `gdi32`. `model_test` joins `tests/`.
2. `hooks.cpp`: build the rows from the ini in `install`; `apply_setting(row)` calls `set_options`;
   `save_settings(rows)`; `menu_view()` copies the view under `g_mutex`.
3. `h_get_pad_state`: call `PadRouter::filter` under `g_mutex`, then `speech_button` only if the chord is not
   active. `UiModel` needs `cancel_speech_button()` (otherwise opening also reads the status) and
   `is_fighting()`.
4. New hook `h_window_proc` at `0x9E4510` with `KeyGate`. A mismatch there should cost only the
   keyboard, not the whole mod.
5. `tick_thread`: when the device appears, call `overlay::attach` once and log result and back buffer format.
6. While the menu is open, speech from game screens must not interrupt it.
