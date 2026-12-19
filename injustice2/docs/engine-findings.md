# Injustice 2: engine findings

Build: Steam app 627270, build id 21995972, `Binaries/Retail/Injustice2.exe`, 74,712,064 bytes, SHA-256
`bcc57c211ce246317f63ba5db40471ed66839b62d829ea8caa947fbd392df79a`, 64-bit, preferred base
0x140000000. Addresses below are offsets from the base (RVA). Everything is static analysis of
2026-12-12; nothing has been seen in the running game yet.

## Engine and files

- Unreal Engine 3 (package version 732, licensee 157), Scaleform GFx 4, Direct3D 11, DirectInput 8,
  XInput 9.1.0. Normal sections, readable code, class names (RTTI) present; no packer found.
- The program imports `DINPUT8.dll` only for `DirectInput8Create`, like Injustice 1.
- `Asset/*.xxx`: Oodle blocks. `tools/unpack.cpp` unpacks them with the game's own
  `oo2core_4_win64.dll` (run with Wine, game not needed). `tools/packages.py` reads them.
- Movies: 79 `SwfMovie` names, GFX version 15/17, ActionScript 3. The fight display and the main menu are in
  `UI_I_PERMANENTUI_ScriptAssets.xxx`, most others in their own `ui_*.xxx`.
- Scripts: 333 loose `MKScript/*.mko` with readable function names.
- `Coalesced.*` are encrypted, as in Injustice 1, and not needed.

## UI element class (`UIElement`, constructor 0x11E81B0(this, parent, name))

| Offset | Meaning |
|---|---|
| +0x08 | index into the serial table |
| +0x20, +0x28 | full path in the movie, `_root.a.b` (char*), length with the final zero |
| +0x30 | `GFx::Value*` of the clip: +0x10 interface, +0x18 type (&0x8F: 0xA = display object), +0x20 data |
| +0x38 | 1 = the call is queued for another thread |
| +0x50, +0x58, +0x5C | parent pointer, parent index, parent serial |
| +0x60 (`UIScreen` only) | `GFx::Movie*` |
| +0x68 (`UIScreen` only) | `FGFxMovie*`; its +0x08 is the movie name (char*), +0x10 the length, +0x48 `GFx::Movie*` |

A parent is valid while index < 6000 and `serials[index] == serial`; the table is at 0x43EC270.
`UIScreen` constructor 0x11E8380, destructor 0x11EA340. 0x1214530 walks to the root.
So every element leads to its movie name; the first game needed a hook on the loader for that.

## Functions that change the display

| RVA | Meaning | Injustice 1 |
|---|---|---|
| 0x1214CF0 | `GotoAndPlay(element, label)`, 680 callers | PlayLabel |
| 0x1214DA0 | `GotoAndPlay(element, frame)` | PlayFrame |
| 0x1214E40 | `GotoAndStop(element, label)` | StopAtLabel |
| 0x1214EF0 | `GotoAndStop(element, frame)` | StopAtFrame |
| 0x12175C0 | `SetText(element, wide text)`; reached by 0x1216370 (292 callers) | SetText |
| 0x12164E0 | `SetHtmlText(element, wide text)` | SetHtmlText |
| 0x1216550, 0x12165E0 | same with null allowed: null clears directly, bypassing 0x12164E0 | - |
| 0x1215030 | `Invoke(element, name)` | CallByName |
| 0x1215150 | `InvokeArgs(element, name, format, va_list)`; 0x1215130 is the variadic form | InvokeArgs |
| 0x12169E0 | `SetVisible(element, on)` | none |
| 0x1031C80 | `LoadMovie(engine, name, ...)` returns `FGFxMovie*`; appends `.gfx` | LoadMovie |
| 0x100B440 | `FGFxMovie` destructor | DestroyLoader |

Found through the class names of the queued versions (`ScaleformSetTextAsyncWork` and others, 0x32A7E00 to
0x32A8108). No other code calls the label and frame functions of the display interface. Three small
functions set text on a value without an element (0x700380, 0xDAB7C0, 0x120B870); nothing refers to them.
`tools/binary.py` does these lookups (functions, class names, references, disassembly).

`SetText` also takes the text of 0x120B1C0 and 0x120B390 (screen, child path, text), which make a child for the call.

## Button pictures in texts

Texts name actions: `[Confirm]`, `[Cancel]`, `[!1Confirm]` (for player 1), `[FP]`, `[Interact]`, `[Towards]`. 0x5687C0(self,
`std::wstring*`) replaces them by the button of the device in use, just before the text reaches the movie (called by the value-level
SetText 0x1209260): `[A]`, `[LSH]`, `[RTRIG]`, `[PS4_L2]`, `[X360_Start]`, or a key as `[vk0D_INT]` (Windows key code in hexadecimal,
then the keyboard language). `[Qsmall]`, `[Qlarge]`, `[Qadjust1]` only make space. The mod compares the text before and after and so learns
which button an action has; the names are in `src/screens.cpp`. The string is Microsoft's: 16 bytes or a pointer, size at +0x10, capacity at
+0x18 (pointer from 8 on). Message boxes put the button in a text of its own, `optionLeftButton` beside `optionLeft`.

`[Towards]` and `[Away]` become `[TowardsLeft]`, `[TowardsRight]`, `[AwayLeft]`, `[AwayRight]` (0x56F4E0). The ending is not the direction: the movies' picture table draws
TowardsLeft as right, TowardsRight as left, AwayLeft as left, AwayRight as right.

## Licence, lessons, practice (2026-12-13, from the code; none seen running)

- Licence: after the title the script `StartEULAFromAttract` opens `ui_s_LegalDocumentViewer`. 0x7CE0B0 puts the whole document into `AgreementText.Text` with one call; a picture is
  announced by label `image` (0x7CC1C0). Scrolling calls `scrollWindowTextDown` or `...Up` on the field, a line each. Buttons: accept, privacy, terms (both in the browser).
- Combo lessons: `ui_s_TutorialWindows`, label `Zero` to `Five` on `Screen.Grid.gridPos` gives the number of steps, `Meter_N.Button.Text` the buttons, `TextStateVis` the result.
- Practice: 0x7D6A30 writes the six frame figures in every frame to `frameDataLeft` or `frameDataRight`: start-up, active, recovery, advantage on block, on hit, on cancel.
  Recorder: 0xF604D0, 0xF605A0. Reset of positions: 0x7C8440, without any text.

## Story: the choice between two fighters (2026-12-13, from the files; not seen running)

The only timed event in the story. 20 choices in the story data (`DCF2STORYDATA`, fields `mQTE*`): chapter 3 (four: Black Canary or Green Arrow), 6 (four: Blue Beetle or
Firestorm), 7 (four: Cyborg or Catwoman), 10 (four: Aquaman or Black Adam), 11 (three: Superman or Batman), 12 (one; it decides the ending).

- Input is open from movie frame 20 to 140, in the first one to 240, in chapter 12 to 420. At 30 frames per second (assumed) that is about 4, 7 and 13 seconds.
- Left or right must be **held** for 60 ticks, about a second; letting go starts again. Held already when input opens counts.
- It cannot fail. When time runs out, the side being held wins, and **the left fighter if nothing is held**. The sides change from fight to fight.
- Update 0xB6D760, left 0xB8BB40, right 0xB8B910, stick 0xF893A0, end 0xF7BFF0. The chosen name plays `BlinkOut`, the other `FadeOut`; `baseScreen.stick.fill` plays `LeftGrow` or `RightGrow`.
- The program also has random button prompts in cutscenes (0xB8EF30), but none of the 100 cinema packages contains a `CinemaTrackQTE`.

Spoken: "Left: X, Right: Y" and then the game's prompt (names first since this pass), the name while the stick is held, and "X, chosen", also when the time ran out.

## Pad, keyboard, window

| RVA | Meaning |
|---|---|
| 0x2CBBB2C | jump to `XInputGetState` (called from 0xFA77B6, 0xFA7D79); 0x2CBBB32 is `XInputSetState` |
| 0x24322EA | jump to `DirectInput8Create` (0x7E4CFF, 0x7E88BC) |
| 0x2322FB0 | window procedure, registered at 0x230C060. No raw input: keys come as WM_KEYDOWN, so returning 0 keeps one from the game |
| 0x30B87C0, 0x30B8850 | imports `D3D11CreateDevice`, `CreateDXGIFactory` |

## Text entry (guild name, tag, motto)

`QLOCSteamSystemChatPad` (vtable 0x3180BD0, instance at `*0x43DC598`), opened by 0x8515F0 (caller for the guild name 0x5FE220). It has two ways:

| Condition | What happens |
|---|---|
| `ISteamUtils` +0x88 (overlay enabled) and +0xD0 (Steam in Big Picture), tests at 0x85173B and 0x85175D | Steam's own text entry, `ISteamUtils` +0xA0 `ShowGamepadTextInput`. Drawn by the Steam overlay, not by the game, so the mod cannot read it. If Steam refuses, the entry ends as cancelled and nothing is said |
| otherwise (0x85184B) | the game's message box with title, text and an accept button. Keys come from the physical keyboard (handler 0x83B830), the text of the box is renewed after every key, and the game waits in a loop until it closes |

Loadout names use it too (texts `ChangeLoadoutNameTitle`, `ChangeLoadoutNameDesc`; which function calls it there was not traced). Arguments: object, most letters, mode, title (pointer to a string object), unknown, present text.
The mod hooks 0x8515F0 and, if the setting asks for it, turns the `je` at 0x85175F into `jmp`, so the Big Picture test always leads to the own box. The box loop runs inside the function, Steam's way returns at once with state 1.

Method names by their place in the `ISteamUtils` interface; the code was read, the second way has not been seen running. State at 0x43CEE08: 1 open, 3 and 4 finished; +0x7C of the object: cancelled.

## Fight

The game object is at `*0x4186538`:

| Offset | Meaning |
|---|---|
| +0x1010 + 8 i | player info, 0 to 3 (getter 0x596C20, 397 callers) |
| +0x1034 | game state. Names in 0x597060: INIT, LOADING_FIGHT, ATTRACT, MAINMENU, ONLINE, PROFILES, PSELECT, PLAY, ... The numbers 0, 1, 2, ... are assumed to follow that order, so 7 = PLAY |
| +0x1038 | round state (getter 0x596F00). Compared with 0, 2, 3, 4, 5, 7, 10, 12; which one is a running round is **not known** |
| +0x103C | match mode (0x596F20) |

Player info: +0x20 fighter, +0x28 index and +0x2C serial of that handle (0xADC110, same table as the UI), +0x334 super meter (0 to 1 for four bars; added by 0xACB5A0, written by 0xAF9F90). Corrected 2026-12-12: +0x2D8 (float, 0xAE0280),
first taken for the meter, stays 100; meaning unknown.
Fighter: +0x20 actor, actor +0xF8 position (three floats, 0x172CB30), +0xA20 player info, +0xA44 health (float, taken as 0 to 1), +0xA50 and
+0xA54 earlier health.
Arena: 0x418B7E0 set, 0x418B7E8 left end, 0x418B7F4 right end, 0x418B810 direction, 0x418B830 and 0x418B834 the limits the game compares with.
Place along the arena = (position - left end) · direction, as in Injustice 1.

`ApplyHealthChange(fighter, float change, kind, flag)` is 0x92C310; damage is negative (callers 0x92C210, 0x92C650, 0x92C760, 0x941A00).

**Attack kind**, from the practice display (0x7AE7B0): 0 high; 1, 6, 7 high or low (mid); 2, 4, 5 low; 3 "medium" (overhead); 8 to 13 no block;
14 to 21 throw; 22 none. Blocked attacks: see "Contact" below.

Display: 0x6B8920 invokes `SetShield(0, a)` and `SetHealth(a, b)` on `shieldBar.meterFill` and `healthBar.meterFill` (parts of 1), 0x6B7940
`SetDecay`. HUD built in 0x70C000, health 0x6DF930, super meter 0x6E17D0 (`vis.meterFill.overlayNN` with `Fill` or `Off`), interactive objects
0x6E0550.

Character power displays: 0x709380 to 0x70BB00, one function per fighter; labels in screens.md.

## Fighter panel and ability card (2026-12-14, panel from the code and session logs; ability texts from the code only)

Fighter panel, filled by 0xD508E0 (10 callers): `charLevel.centerLevelText.levelValue`, and under `stats`, for `strStat`, `ablStat`, `defStat`, `hrtStat`:
`centerText.statName` and `valueCompare.centerText.statValue`. On fighter select the values come in the same frame as the name, in Customize in the same frame as
the equipped gear. After a fight the panel counts the experience up; at a new level `levelUp` gets `Flash` and the new values follow in the same frame.

Gear card, filled by 0xD67F10. For an ability (card +0x968 == 1) its frame is `AbilityExpanded` or `AbilityCollapsed`, otherwise `Expanded` or `Collapsed`.
`abilityShortText.Text` is written by 0xD739C0 from the joined attribute descriptions (0xC9FEA0): what the move does. `abilityDetailsAll.Text` comes from 0xCABB30,
key `%s_Flavor`: by the tester's report, what it replaces. Both fields keep their text when other gear is shown.

## Whose fighter (2026-12-13, from the code; partly seen in the running game)

Player info +0x30 points to a controller slot, or is 0. Slots: 12 of 0x2B8 bytes at 0x445C730; +0 number, +0x10 linked slot, +0x18 flags (0x400: off), +0x20 time of the
last use. 0 to 7 are controllers of this computer, 8 to 11 are virtual. 0x16F1350 turns a slot into a real one: itself, or the one it is linked to, or -1. 0xAE4EB0(player info)
gives the local controller number that way, and 0x599C50 looks for the player with a given number. So the fighter whose slot leads to a real controller is played here.

Read in the main menu after an online match: both players had no slot; slot 9 was last used at the end of that match, 0, 1 were in use, 8, 10, 11 never. That fits a virtual
slot 8 + player index with the user as the second player, but the assignment itself was not seen. Seen later on 2026-12-13 (`sides:` in the log): the own fighter has slot 0, the computer's none, an online opponent slot 8.

## Skins and shaders

`UISkinSelectScreen`: filled by 0xA3D930. +0x850 array of names (0x20 each), +0x858 count, +0x860 pictures (`ui_g_DyeIcons`). Headers: handles at
+0x490 and +0x690 (shaders), +0x90 and +0x290 (turtles). On a cursor move 0xA41D21 writes the shader's name there, 0xA41E16 the turtle's.
Gear screen: the name of the shader (0xCABDC0) goes to `Dyes.dyeHeader.dyeName` in 0xEB5C70. All end in the hooked 0x12175C0 (0x1216370 and 0x12162F0 lead there).

Names of players in guild lists are passed to the script function `setPlayerNameText` (0xF1C890, 0xF1CA90), not set as text.

## Contact, 0x941A00 (2026-12-12, from the code; confirmed in two fights the same day)

`Contact(victim, scale, damage, extra, attacker, blocked, move id, kind, hit, flag, int, int)`. Attacks come from 0x92E400: `hit+0xA4` not 0 means blocked, with
the blocked damage from +0xC0 and +0xC8. Kind 0x16 is no attack; poison and scripted damage come through 0x942030. The mod hooks this function in place of
`ApplyHealthChange`, so blocked attacks arrive with their flag.

The function stops before any damage when flag 4 at game+8 is not set; `ApplyHealthChange` has similar checks. In the 64 recorded demo fights (27 fighters)
there is a "FIRST HIT" in each but the health bars and health texts of the game itself stay full. So the health the mod reads agrees with the game, and the old
damage hook could not fire there. Flag 4 means "the round is running": in two
played fights it was on only then (c04 or 2c04; c08 between the two life bars, 12c0a after the last hit, 0 during the entrance).

Each fighter has two life bars. Health falls from 1 to 0, a contact with damage 100 ends the bar, then health is 1 again. The display marks it with `RedOn` on
`flawlessIndicator`. `leftComboCounter` and `rightComboCounter` stand on the side of the fighter who is hit: `Start`, texts, `Finish`, then the texts once more.

## Currency (2026-12-14, from the code)

0xB39030 `int (controller, currency)` gives a balance; the vault (0xF936E0) writes its four results into `wallet.walletPos`, in the order of 0xF980A0:
0 `entryCoins` (credits), 1 `entryPremium` (source crystals), 2 `entryRerollTokens` (regen tokens), 3 `entryGuildCoins` (guild credits).
It adds a guarded number of the profile (entries 2, 5, 44, 3 of the table at profile + 0x4BD7D8) and one from the online service. It allocates and locks, so it must run on the game's own thread.
Users: 0x43DC370 points to an array of pointers and a count. User +0 is the handle (its +8 is the controller number), +8 is -1 without a login, +0x20 the profile.

## Arena objects (2026-12-13, from session logs)

`HUDBase.interactableLeft` and `Right` get `BuildOn` when the player's prompt appears and `BuildOff` when it goes (306 times on the left in all
logs; half of them last under 0.6 s). Where the object stands is not in the prompt.

## Anti-cheat (2026-12-12)

The game folder has no files or strings of EasyAntiCheat, BattlEye or another known anti-cheat. The program holds a list of names of overlays and tools, "Cheat
Engine" among them (0x31D7720, used in 0xBA3AF0); what it is used for was not examined. How the online servers treat a modified game is not known.

## Where a clip rests

Movies stop themselves with `stop()` in frame scripts. `tools/label_check.py` plays each label to its stop and lists which texts are there and not
transparent, which settles what a label shows; its name does not (`BuildOffMatchPref` hides one part only). Movies also open clips from their own scripts. The
hooks see only labels played by the program, so such clips (`src/own_clips.inc`) never count as hidden.

## Row counts by frame number (2026-12-12, third session)

`ui_s_Towers` plays `eventDetails.gotoAndStop (N)` and `rewardBox.bonusBox.gotoAndStop (N)`. In the movie, frame 1 of these clips is labelled
`Req0` / `Bonus0`, frame 2 `Req1` / `Bonus1` and so on up to 11; frame 12 of `eventDetails` is `NoDetails`. So frame N shows N - 1 rows. The other rows keep
the texts of the event before. Evidence: frame labels in the movie and the calls in the session log (FIRST TUTORIAL: frame 2, one requirement; SECOND: frame 3, two).

## Length of a scrolling list (2026-12-12)

`ui_s_GearCharacterSelect` calls `charSelectVis.scrollBar.meter.TweenScrollBar (from, to)`: the visible part in percent. Logged: (0, 44.7368) at the top, steps of 2.63158 per row,
(55.2632, 100) at the end. 17 rows / 0.447368 = 38 fighters; from / 100 * 38 = first row on the screen. `ui_s_Inventory` calls the same function, but its rows hold several items, so it is not used there.

## Kinds of gear

The kinds 0 to 3 are written to the pages as the labels "Common", "Rare", "Legendary", "Rarity4" (0xA39100, 0xAE4210, 0xF7FDD0), but are common, rare, EPIC and LEGENDARY on the screen.
Evidence: in all logs `rarityState (Legendary)` comes with the text "EPIC" (4 of 4); the gear filter (0xEFF740) and reward names (0x704F20) call kind 2 "Epic", and the filter calls kind 3 "Legendary".
Only the filter page has labels with the real names. No log has a piece of kind 3 yet.

## Mother box count, timers, objectives, selling, single hits (2026-12-16, subagents; static unless said)

- `ui_s_LootChestUnlock` `lootDrops.lootDropCells.ArrangeDropCells (N)`: the number of items (logged 2, 3, 4). Its ActionScript lays out 5 as 6 (`LootDropNavigationCells_8.as`). The reader keeps N as label "cellsN" of `lootDropCells`.
- Fight timer `ui_i_HUD_Health` `HUDBase.top.timerVis.timer.text`: one value a second (logged); first value 240 (versus, towers, online), 120 (AI battles), 600 (benchmark), "0" with `timerVis` Off in practice and lessons. New HUD movie per match; stops for about 16 s when a life bar ends, during supers and clashes. No time-out logged.
- Multiverse objectives: `portalDetails.titleModule.portalAlign.goalVisPos.goalVis` labels Expand, Expanded, Collapse; rows `goal#` (19) On/Off, `goal#.goalText` Incomplete/Complete/Reward/Header/Rarity4Reward decides which of towerGoalText, towerReward, towerRewardHeader, legendaryReward shows (movie frames). `reqModule` is never named by the program.
- Multiverse time: `portalDetails.titleModule.timerText.Text` rewritten about every 16 ms (590 writes in one log, all empty).
- Gear inventory: grid of 9 columns and 6 rows (cells 0-53, 112 px apart, `ui_s_Inventory` sprite 147); `scrollBar.meter.TweenScrollBar (from, to)` with to - from = 600 / rows (64 items: 75; 84: 60). Button masks (0x1411F5BB0): 0x10 Y, 0x20 A, 0x40 X, 0x80 B, 0x100 Start, 0x200 Select. Marking: flag +0xEC, `backing` EnterMarking/ExitMarking; wallet "%s (+%s)" label Positive (sum at 0x140F03570); confirm box `ManageInventoryConfirmSellFormatted` with the total; warnings written to `warningMessage.msg.Text`, then "Trigger".
- Gear card (0xD67F10, 7 callers): writes `setTitle.gearSetName.Text` empty, plays `setTitle` Disabled/Enabled/ShowSetName and `setBonuses.setBonus#` Hidden/Incomplete, then writes the set name, `gearSetList.*`, `setBonus#.completionText.Text` ("[n/m]") and `.detailText.Text`. The name shows on screen only on an expanded card.
- Contact (0x941A00): the second float is the damage as part of one life bar (0.0661, health 1.000 to 0.934); 100.0 marks the hit that ends a bar. The HUD combo damage is that times the fighter's health per bar (949 to 1129, not found in memory). The combo counter starts at the second hit (no "1 HIT" in any log; second hit at most 1300 ms after the first in 177 combos).


## Timed fights and clashes (2026-12-19, subagents; static unless said)

- No normal fight runs out of time: 38 timed matches in all logs, at most 166 of 240 seconds used (logged).
- Boss battles: 396 ladder definitions use `BossBattle_LadderMissionEntry` (LadderDefinitions.mko), which sets 240 seconds and registers `BossBattle_BossWinsTimeCondition`
  (boss wins on time, inferred from the name). The event's picture `ui_s_Towers ...eventDetails.eventDesc.headerImage` has labels Standard, Modifier, SingleMod, Boss, ChAssist,
  Sidekick, GroupBattle, Completed (screen_map); only Standard and SingleMod are logged.
- Timer modifiers (Modifiers.mko, values inferred from partly decoded bytecode): `NoTimer` levels 1-7 set 45, 30, 25, 15, 10, 60, 90 seconds; `RoundTimer10/15/20/30`; `TimerIncrease`/`TimerDecrease`;
  Time pickups (`PickUpTimeItem`, `TimeLevel1-4`) add time. Local versus ROUND TIME: 10 to 90, 240 or infinite. Whether a modifier writes before or after the HUD's first "240" is unknown.
- The HUD timer `ui_i_HUD_Health HUDBase.top.timerVis.timer.text` is the only fight timer text; no low-time colour.
- `ui_c_LoadScreen towerModule` is bound (0xAE7650) but never written in any log, also before Multiverse fights.
- Clash (logged, 4 clashes in session-e and the crash log): buttons `clashVis.buttons{Left,Right}.button1..4.button.buttonText` written when the HUD opens ("[!1X]", Y, A, B);
  during the scene `buttons{Left,Right}` play BuildOnN (N = full meter bars: 0.461 gave 1, 0.726 gave 2; a side without bars gets none) and `iconLeft/Right.iconState` Attacker/Defender;
  then `clashVis` Start, each side's buttons Off when it bets, Reveal, Result. "Wager" is never played.
