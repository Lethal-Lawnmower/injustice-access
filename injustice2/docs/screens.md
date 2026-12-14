# Injustice 2: screens

What the reader knows about the movies, from the movies' own structure (`tools/screen_map.py`) and the program's UI calls
(`tools/ui_calls.py`), 2026-12-12. Not seen in the running game. The table the mod uses is `src/screens.cpp`;
`tools/check_fields.py` compares its text fields with the movies. Fields of the gear card cannot be compared this way: the card is
attached while the game runs, and its names come from the program (widget 0xD51110).

## The rule

A clip with the cursor plays `GainFocus`, `Gain_Focus`, `SnapToGainFocus`, `Focused`, `InFocus` or a variant; `LoseFocus` and the like take it away.
The texts inside that clip, or inside the numbered clip around it, are the item. `LinesN` and `CellsN` on the list give the number of
places in use; without them, places with text are counted. `Off`, `Hide` and `BuildOff...` hide a clip and what is in it.

`tools/hidden_clips.py` makes three lists from the movies and their scripts:

- `src/hidden_clips.inc`: clips that rest without their texts until a label shows them.
- `src/own_clips.inc`: clips the movie opens itself; labels prove nothing there.
- `src/start_parts.inc`: parts missing until the clip around them gets a label, such as the rows of the closed match options.

Labels that begin with `BuildOff` but hide only a part: `is_hidden_label` in `src/reader.cpp`. `TitleOff` hides. `Locked` rows of the record options, match
replay and button settings show no text; left as it is.

Exceptions:

| Movie | Cursor |
|---|---|
| `ui_ps_CharGrid` | cells have pictures only; the name is in `P1module`/`P2module.charNameVis.nameText` |
| `ui_ps_ArenaSelect` | `cellN.SetHighlightState(label)`; the name is in `grid.p1ArenaName` |
| loadouts (`CAPSelect`, `AILoadout`) | `Selected` on `Cell_N.backing` is the cursor |
| `ui_s_TowersProgression` | `ladderCells.Cell_N.playerCell`: `SelectedTop`, `TopToSelected`, ... |
| `ui_ps_SkinSelect` | pictures; the name of the shader or turtle under the cursor is in `skinSelect_PN` / `turtleSelect_PN.panelHeader.headerText` |
| `ui_s_CAPCustomization` | shaders are pictures; the name is in `Dyes.dyeHeader.dyeName`. `calloutVis.callouts.callout_N` names the part of the body for `Sections.grid.Cell_N`, 0 to 4; 5 and 6 abilities, 7 shader, 8 augment |

The lobby follows the rule: `PlayerListGridSelectElement.Cell_N` gets `GainFocus` (0xA805C0). `SnapCellFocus` and `ChangeCellFocus` only move the
rows apart. The list scrolls under nine rows, so no "3 of 9" is said; new names in the focused row make it read again.

Texts of a row that stand outside it (`companions_of` in `src/reader.cpp`):

| Cursor | Belongs to it |
|---|---|
| `ui_s_Towers` `groupSelect...lineItemN` | `typeModule.typeN`, `timerModule.timerN`. Scripts place them, so equal numbers are inferred. Name from `portalDetails.titleModule.titleText` |
| `ui_s_Towers` `towerSelect...lineItemN` | No text on the lines; name from `eventDetails.eventDesc.eventTitle`, set together with the cursor. `eventsAll.eventN` only marks the place and is silent |
| `ui_s_TowersProgression` `Cell_N` | Name and number from `infoVis.info.iconBox`; 22 cells exist, those labelled `Off` are not counted |
| `ui_s_ControllerConfig` `Inputs.Cell_N`, `Elements.Cell_N` | action in `Types.Cell_(N-1)` and `Types.Cell_(N-2)`, by height on the screen |
| `ui_o_Theater` `Focus_N` | `Cell_N` |
| `ui_o_Leaderboard` `cellN.focus.rowM` | heading `headerM`; with `Guilds` `header(M-1)` |

`ReqN`, `BonusN` (`eventLine`), `RewardN` (`chestReward`), `colsN`, `ModN`, `ModifierN` and `NRewards` show the first N lines; the rest is transparent or
absent. There is no `modifier_5`; the numbers jump from 4 to 6.

Match options on arena select have no cursor: each button switches one option (`matchOptionsPanelBacking.left/right.buttonN`, paired with `optionN` by height). The
panel is read when it opens, then each change alone: "COMPETITIVE MODE, ON: Left Shoulder".

## Read without focus

Message boxes, tutorials, rewards, end of round, event results, chest contents, descriptions, event and portal details, tower opponents and
their modifiers, gear card, practice help, connection messages. In a fight: centre message, notifications, small notes, challenge,
clash, combo counters, meter bars, interactive objects.

## Fighter panel (`src/stats.cpp`)

| Screen | Panel | Spoken |
|---|---|---|
| `ui_ps_CharGrid` | `playerSelectPos.playerSelectGrid.P1module`, `P2module` + `.charModVis.charModule` | after the fighter's name; changed figures after the loadout |
| `ui_s_CAPCustomization` | `BaseScreen.selectedCharacter.module.module` | after the loadout's name; changed figures after "equipped" |
| `ui_i_EndRound` | `characterModuleBase.moduleLeft`, `moduleRight` + `.module.module` | own side, when `levelUp` gets `Flash` |
| `ui_i_pauseLoadouts` | `pauseMods.charModVisP1`, `P2` + `.charModule` | after the loadout |
| `ui_c_LoadScreen` | `loadStatsVis.pauseMods.charModVisP1`, `P2` + `.charModule` | not spoken |

Nothing is said while the panel is hidden. "STR", "ABL", "DEF" and "HP" are spoken in full; other languages as the game writes them.

## Gaps known from the files

- Pictures without text, read as their place only: guild banners. The "Fight!" animation has no text either.
- Move list rows: the label of `Cell_N.FocusElement` decides which of `FocusText0` to `4` are there: `Normal`, `Trait` 0 and 1; `Centered` (heading) 2; `Bullet`, `TraitBullet` 3 and 4.
  The others keep old texts. Properties: `FrameDataLayer.Cell_0` to `8`, heading in `Text0`, value in `Text1` (path 0xF625D0; values not seen in a log yet).
- Account names are spoken where the cursor is, as the game shows them, and never logged. Typed text and chat are neither spoken nor logged.
- Skin picker: which shader is equipped is not read.

## Character power displays

`ui_i_GM_<Fighter>`, 41 movies inside the packages `CHAR_*_MSTR_ScriptAssets.xxx`. Built in 0x709380 to 0x70BB00. No text at all; the frame labels
tell the state. The left one gets no root label, the right one gets `Right`. `src/power.cpp` turns them into speech:

| Labels | Said |
|---|---|
| `ReadyToActive...`, `Activate`, `TriggerActive...` | Power on (or Fire, Explosive, Poison on) |
| `ActiveToFilling`, `ActiveToReady`, `Deactivate`, ... | Power over |
| `TriggerFillReady`, `FillingToReady`, `BecomeAvailable` | Power ready, once |
| `meter` `TriggerFull` (Supergirl, Starfire, Black Manta, Blue Beetle, Brainiac) | Power full. The meaning is taken from the name |
| `fillState` of three meters (Batman, Captain Cold, Firestorm, Leonardo) | 2 of 3 charges |
| Black Canary `visualiserMaster` | Power low, medium, high |
| Catwoman `Scratch_N`, Raphael `Rage_N` | Power N of 5 |
| Wonder Woman, Hellboy | Hermes on, Hermes over, and so on |
| Green Arrow `ArrowN` | Fire arrow, Ice arrow, ... |
| Sub-Zero, Robin | Clone or Armor, Sword or Staff |

Of the opponent only on and over are said. It follows the "meter" setting. Left out: the letters of the Joker's laugh, Scarecrow's range, which
machine Cyborg calls. Labels of Black Canary, Cheetah, Scarecrow, Deadshot and Green Arrow were recorded in demo fights; the rest is from the files.
