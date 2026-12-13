# Injustice 1: engine findings

Build: Steam app 242700, build id 388796, `Injustice.exe` SHA-256
`5587ba470628e838a1ae523810014c3a981f70e6e298d0a16ef3bfa6976dab18`, 32-bit, image base
0x400000. All addresses are virtual addresses in that file. Evidence is static analysis
(2026-12-12) unless a line says "runtime".

## Engine and files

- Unreal Engine 3 (package version 573, licensee 49) with Scaleform GFx 4. No packer on
  the executable. `bink2w32`, FMOD, D3D9, DirectInput 8, XInput 1.3.
- `Asset/*.xxx` are packages with zlib blocks. `tools/upk.py` unpacks them.
- Every screen is a package `ui_*.xxx` with one Scaleform movie. `tools/extract_swf.py`
  extracts them; FFDec decompiles them. Some are ActionScript 2 (v8), some 3 (v17).
- The movies contain layout and animation only. There are almost no calls back to the
  game: **native code owns the text, the focus and the selection**.
- `Config/Coalesced.ini` and `Localization/Coalesced.*` are encrypted. Not needed: text is
  read after the game has resolved it.

## Scaleform `Movie` forwarders

`ecx` = `GFx::Movie*`; each forwards to a virtual on `[ecx+0xC]`.

| Address | Virtual | Meaning |
|---|---|---|
| 0xF91060 | +0xA0 | `bool GetVariable(Value* out, const char* path)` |
| 0xF91080 | +0x9C | `SetVariable(const char* path, const Value*, int type)` |
| 0xF91170 | +0xC0 | `InvokeArgs(path, Value* result, const char* fmt, va_list)` |

`GFx::Value`: +8 object interface, +0xC type (bit 6 = managed), +0x10 data.
Type 7 = wide string, 0xA (masked with 0x8F) = display object.

## Game UI element class

Constructor 0xC5A020(parent, name). Text variant adds vtable 0x17D1404.

| Offset | Meaning |
|---|---|
| +0x1C | path of the element in its movie (string data; length at +0x20) |
| +0x28 | `GFx::Value*` of the clip, when resolved |
| +0x30 / +0x34 | parent handle: pointer and serial |
| +0x68 | on the root: `GFx::Movie*`. On a text element: its wide text |

- 0xC36C40: walk parents to the root element.
- 0xC5BF00: `TextElement::SetText(const wchar_t*)`.
- 0xC48000: `Root::SetText(path, text)`. 0xC3E430: the same with wide text.
- 0xC3E120: `Element::Play(element, "gotoAndPlay" or "x.gotoAndPlay", fmt, ...)`. Focus
  changes are visible here as frame labels.
- 0xC3E080: `Element::Call(name)`, for example `PlayBuildOnGeneric` on message boxes.

Shared list widgets live around 0xDF3900-0xDF9800 (`MenuItemNav%d`, `Cell_Item_%02d`).

## Movie loader

- 0xC846C0 `LoadMovie(this, const char* name, ...)`: the only function found that creates
  movies (7 callers). Appends `.gfx` to the name and returns the loader object.
- Loader: +0x04 movie name, +0x38 `GFx::Movie*`. 0xC3CA60 is its destructor.

## Focus

Focus is shown by playing a frame label on the item's clip. Labels vary by movie:
`GainFocus`, `Gain_Focus`, `gainFocus`, `focused`, `Focus`, `Select_Build_On`,
`BuildFocusFromLeft/Right`, `toggle_focus`, `slider_focus`, `single_focus` and others.
The list is in `src/ui_model.cpp`. The item's texts are children of the same clip.
`tools/swf_tree.py` prints the clips, labels and text fields of a movie.

## Open questions

- Text fixed inside a movie (not set by code) is not seen by the hooks. `GetVariable` can
  read it, but must be called on the game's own thread; no per-frame hook exists yet.
- What a locked or disabled item plays when the cursor is on it (ladder list, archives).
- Story button meters can show one button (`Show_1`); which of the four texts is visible then is not
  worked out, so that state stays silent. No shipped minigame uses it (`Show_4` is spoken).

Answered since the first version: move notation and button names ("Buttons"), direct
calls that bypass the hooks ("Functions that change the display").

## Runtime findings (first session, 2026-12-12)

- Button prompts are text tokens: `[A]`, `[Start]`, `[LSH]`, `[Key_G]`; move notation is
  for example `[D][L][X]`. This replaces the earlier note about button-font glyphs.
- `ui_ps_vs` sets fighter names as text: `leftName` (player 1), `rightName` (player 2).
  This answers the open question above.
- Grid cursors: `focuses.focus_slot_N.number_P` plays `focused`, `selected`, `off`; P is the
  player. The cell is `panels.slot_N`; arena names are `arenaName.ArenaTitle` under it.
- Settings sliders: `sliderBar.slider.gotoAndStop(frame)`, 101 frames, frame 1 = 100 %, frame 101 = 0 %.
  Corrected 2026-12-12 after the user reported full bars read as 0 %; builds up to the sixth had
  it reversed. Evidence: the game's `options.ini` next to the logged frames: CinVolume 1.0 = 1,
  SFX/VO/Env 0.9 = 11, Music 0.5 = 51, Anisotropy 16 = 1, Texture and Shadow_Quality 0 (best) = 1.
- The skins/options panels in fighter select played no label through the first six hooks.
  Two more entry points were added: 0xC36C80 `Element::GotoAndPlay(label)` (169 callers,
  virtual +0x88) and 0xC36D20 `Element::GotoAndStop(frame)` (virtual +0x84).
- The pause menu is `ui_s_MainMenu` again, with `ui_i_movelist` for the quick reference.
  Its questions are `_root.dialogPopup` (`BuildOn`), not a `ui_c_msg_box` movie.
- WB ID fields hold account details: never logged or spoken (`is_private_field`).

## Functions that change the display (complete list, 2026-12-12)

All code that reaches a Scaleform display object through a game UI element goes through
these. Found by checking every caller of the `GFx::Value` object interface in the UI
code; 0xC44000-0xC59xxx are Unreal's own `GFxObject` functions and look unused.

| Address | Meaning | Hook |
|---|---|---|
| 0xC36C80 | `GotoAndPlay(label)` | PlayLabel |
| 0xC36CC0 | `GotoAndPlay(frame)` | PlayFrame |
| 0xC36CF0 | `GotoAndStop(label)`, used for locks and card faces | StopAtLabel |
| 0xC36D20 | `GotoAndStop(frame)` | StopAtFrame |
| 0xC5BF00 | `SetText(const wchar_t*)` | SetText |
| 0xC5C130 | `SetHtmlText(const wchar_t*)`, returns bool, `ret 4` | SetHtmlText |
| 0xC3E080 | `Call(name)`; FocusGain 0xC471D0 and FocusLost 0xC471E0 use it | CallByName |
| 0xF91080, 0xF91170 | everything written by path, including `loadMovie` | SetVariable, InvokeArgs |

## Screen scripts (.mko)

Most screens are driven by compiled MKScript modules, not by native code. They sit inside
packages (`Startup.xxx`, `ScenarioMode.xxx`, `DC*_Minigame.xxx`) and reach the movies
through native thunks at 0xE49280-0xE4A5C0. A module starts with its name, and its
function names and path strings are readable. `tools/extract_mko.py PACKAGE OUT` carves
them; `tools/ui_string_map.py EXE START END` lists the strings each native function uses.
These two, plus the movie trees, are the evidence for the paths below.

## Buttons

The game writes tokens and each movie replaces them by pictures
(`setImageSubstitutions`). The picture names give the meaning: `[U][D][L][R]`,
`[A][B][X][Y]`, `[LSH][RSH][LTRIG][RTRIG]`, `[LThumb][RThumb]`, `[Start][Select]`,
`[TowardsUp]`, `[AwayDown]` etc., `[,]` `[+]` `[-]` as separators, `[Key_*]` and `[Key_NM_*]` for
the keyboard and number pad. Names spoken for them are in `speak_tokens`.

## Screens

Paths and labels per movie are data in `src/screens.cpp` (texts without focus) and in
`item_clips`/`states_of` in `src/ui_model.cpp` (which clip stands for which item). Facts
that are not obvious there:

- Menu bars have 12 places; unused ones are set to "". That makes "2 of 5" reliable.
- `BreadCrumb` holds "SINGLE PLAYER" even inside Settings, so it is not spoken.
- The settings code moves a slider for every row, but only video rows 6-11 and audio rows
  2-7 contain one. Rows with a value text show that instead.
- `leftClashResults`/`rightClashResults` are filled with "FIRST HIT" when the fight loads;
  they count only after `BuildOn`.
- Combo counter: `NextCount`, `CurrentCount`, then `PercentCount`. Nothing in the texts marks the
  end, so a combo counts as finished after one second without change.
- The left half of the fight display is taken as player 1. That follows `leftName` =
  player 1 in fighter select; it is not confirmed separately for the fight display.
- S.T.A.R. Labs grid: `CellNN.HighlightState` `BuildOn` is the cursor; `ScreenContents`
  `Locked`; `MissionNum.Stars` `OneStar`.. ; objectives play `Completed1`-`Completed3`.
- Online lists share one cursor (`focusGroup.focusN`) for the list that is built on.
- `ui_c_text_entry_box` shows typed text in `dynamic_text.messaging`, which can be a
  password: never logged or spoken.
- Legal pages, tutorial and mission displays, online screens: `coverage.md`.
- Story minigames, the Joker's card game included: `story-minigames.md`.
- Runtime, third build: fighter select lists play `single_on` on used places and `off` on
  unused ones; archive cells get a `lockState` each; gameplay options put their value in
  `optionsToggle.option_1` while closed and all choices while open, the chosen one with
  `Gain_Focus`. S.T.A.R. Labs sets the mission text about 130 ms after a page change.

## Clashes (runtime, one clash in `private/run4.log`, 2026-12-12)

All in `ui_i_HealthHUD`. No text says "clash"; the state is in labels.

- `info.leftClash`/`info.rightClash` `BuildOn`: that player's clash icon appears; `BuildOff` when used.
- `clash` `BuildOn` opens the betting, `BuildOff` ends it (3.3 s in the log).
- `clash.leftButtons|rightButtons.buttons.button0-3`: `Active`/`Inactive`, with the button token in
  `buttonSide.button.text` (`[X] [Y] [A] [B]`); `.icon` is `Attack` or `Defend`.
- Left had three full meter bars and buttons 0-2 active; right had four bars and all active.
  So buttonN is taken to bet N+1 bars. The amount itself is not written anywhere.
- `Button_Hit` on a side = bet made. At the end it can also play in the same moment as
  `clash` `BuildOff`; that is not announced. Which button was hit is not shown.
- The result is `left/rightClashResults`: "CLASH SUCCESS", "25% Health Regen".
- Super meter: `ui_i_SM_<character>`, opened player 1 first, then player 2, right after the fight
  display (seven fights compared with `info.leftName`/`rightName`). `meter.segN.fillAmount.flash`
  `Flash` = bar N+1 full; `logoAnim` `Super_Activate` = all four.
- `leftShield`/`rightShield` is the first health bar, `leftHealth`/`rightHealth` the second. The
  clash icon appeared when the first was gone, before the first damage to the second.

## Health, meter and the controller (static analysis, 2026-12-12)

- `0xDA6700` draws a health bar: frame = 101 - trunc(100 * fraction), with frame 101 only for
  exactly 0 (otherwise 100). It goes to `<side>Shield.bar` or `<side>Health.bar` through
  `StopAtFrame`. `underBar.bar` gets a second, trailing value and is not read.
- `0xDA8E80` draws the super meter: frame = 1 - trunc(-199 * fraction), the same frame for
  `meter.seg0-3.fillAmount`. So the fraction covers the whole meter, four bars.
- `0xF7548E` is the import thunk of `XInputGetState` (ordinal 2, slot `0x16F97B0`); the game
  calls it in three places. The mod reads Back/Select there and passes it on unchanged.
- Runtime (`private/run5.log`): frames moved as expected; a 9% combo took the player's bar from
  frame 20 to 28, so the combo percentage appears to be of one bar. Each button press logs the raw frame numbers
  (`speech button, fight leftShield.bar=...`).

## Interaction sound cues (static analysis, 2026-12-12)

- `MainMenu.mko` lists the gameplay settings in screen order: Vibration, StoryDifficulty,
  MatchTime, Subtitles, ZombieMode, `InteractionSoundCues`. Row 6 on screen is "ACCESSIBILTY MODE".
- `0xCB6E80` returns the setting at `0x34A993F`. At `0xD6BFF4` the game plays `Button_On` on
  player 1's prompt, then, if the setting is on, starts `PlayerOneInteractableSoundCue`; when the
  prompt goes off it calls `0xD2EBE0` for the same slot (taken to stop the cue). Player 2 has
  the same code at `0xD6C09C` with its own slot and `PlayerTwoInteractableSoundCue`.
- So the cue follows the same event as the on-screen prompt. How it sounds is not known.

## Move list (runtime, 2026-12-12)

`ui_i_movelist`, rows `MovesListNav.MovesList_Main.LineItem00-12`, focus `Select_Build_On`. Rows are
refilled on scrolling. A section name is a row with frame label `Header` and `Header.Text`.
`AddInfoBox` holds the data; every value is first set to "N/A", then to the real one.

## Fighters (static analysis, 2026-12-12)

- `*0x33FC6F4` is the game object; `[+0x384]` is an array of player-info pointers, `[+0x388]`
  presumably its count (`0xD7A990` reads entries 0 and 1 as player 1 and 2).
- `0xDAD780(info)`: fighter = `info+0x0C`, valid when `[fighter+4] == [info+0x10]` and that is not -1.
- `0xA53400(fighter, out)`: `actor = [fighter+0x10]`; location = floats at `actor+0xE4/E8/EC`
  (x, y, z), rotation at `+0xF0` (`0xE89D00` uses both together).
- Arena line (statics, filled per arena): left end point `0x33FC8DC` (3 floats), right end point
  `0x33FC8E8`, unit axis `0x33FC904`, width `0x33FC910`; left limit `0x33FC8F4`, right limit
  `0x33FC8FC` (first float of each pair), set flag byte `0x33FC8D0`.
  `0xD63D90(out2, pos)`: `out[0] = (pos - leftEnd) . axis`, `out[1] = pos.z`.
  `0xD2E440(fighter)` returns that along-line value; `0xCD9F61` takes the absolute difference of two
  fighters as their distance.
- `0xD32DF0(fighter)`: 1 when the opponent is further along the axis (the fighter is on the left).
- `0xD64330(pos,out)` picks the nearer arena end; `0xD64470`/`0xD64560` test against the limits.
- Health: floats at `fighter+0x384` (two bars; index of the current one at `+0x39C`). Stance word
  `+0x374` (bit `0x400` airborne moves, `0x4000` attacking/reacting; exact names unproven).
- **Attack kind** = dword at `+0x44` of the attack's properties. Proof is the game's own block test
  `0xD41A90(defender; attacker, props, ?, ?)`, returns 1 when blocked: kinds 0, 1, 5 can be blocked
  standing (`0xD419E0`) or crouching (`0xD41A40`); 2 and 4 only crouching = **low**; 3 only
  standing = **overhead**. `0xD36800` makes kind 0 miss a crouching defender = **high**, so 1 and 5
  are **mid**. 6-8 "HitNoBlock", 9-14 "HitThrow" (`0xDCC640`, practice display).
- `0xD33230(victim; float change, int kind)` applies every health change (negative is damage).
- `[game+0x398]` round state, 8 while a round is played; `[game+0x39C]` match mode, 1 is practice.
- Screen direction: in `0xDAD240` the fighter that is lower on the arena line gets pad bit 4 (left) for "back"
  and 8 (right) for "forward". So lower is the left of the screen.
- Native settings page: `menu-native-findings.md`. Drawing, keyboard and pad input: `menu-overlay-findings.md`.

Runtime, 2026-12-12 (`private/run10.log`): the round state stays 8 while the game is paused and positions freeze, so
it does not show a pause. During entrances a fighter can be parked at height -40000. Limits 0 to 3000, opening x 1375 and 1625.
