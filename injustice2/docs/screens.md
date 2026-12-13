# Injustice 2: screens

What the reader knows about the movies, from the movies' own structure (`tools/screen_map.py`) and the program's UI calls
(`tools/ui_calls.py`), 2026-12-12. Not seen in the running game. The table the mod uses is `src/screens.cpp`;
`tools/check_fields.py` compares its text fields with the movies. Fields of the gear card cannot be compared this way: the card is
attached while the game runs, and its names come from the program (widget 0xD51110).

## The rule

A clip with the cursor plays `GainFocus`, `Gain_Focus`, `SnapToGainFocus`, `Focused`, `InFocus` or a variant; `LoseFocus` and the like take it away.
The texts inside that clip, or inside the numbered clip around it, are the item. `LinesN` and `CellsN` on the list give the number of
places in use; without them, places with text are counted. `Off`, `Hide` and `BuildOff...` hide a clip and what is in it.

A clip that begins on its `Off` frame is invisible until a label shows it (`src/hidden_clips.inc`).

Exceptions:

| Movie | Cursor |
|---|---|
| `ui_ps_CharGrid` | cells have pictures only; the name is in `P1module`/`P2module.charNameVis.nameText` |
| `ui_ps_ArenaSelect` | `cellN.SetHighlightState(label)`; the name is in `grid.p1ArenaName` |
| loadouts (`CAPSelect`, `AILoadout`) | `Selected` on `Cell_N.backing` is the cursor |
| `ui_s_TowersProgression` | `ladderCells.Cell_N.playerCell`: `SelectedTop`, `TopToSelected`, ... |
| `ui_o_ChatLobby` | `PlayerListGridSelectElement.SnapCellFocus`: arguments not studied, **not read yet** |

## Read without focus

Message boxes, tutorials, rewards, end of round, event results, chest contents, descriptions, event and portal details, tower opponents and
their modifiers, gear card, practice help, connection messages. In a fight: centre message, notifications, small notes, challenge,
clash, combo counters, meter bars, interactive objects.

## Gaps known from the files

- Pictures without text: skins and shaders (`ui_ps_SkinSelect` `Cell_N.skin`), chest types, dyes, the "Fight!" animation.
- Move list columns are read in the order the game fills them, and notation is spoken as the game writes it.
- Lobby cursor is not studied beyond the rule. Pictures without text are read as their place only, "3 of 8".
- The character power displays (`ui_i_GM_*`, one per fighter) are missing from the list of 79 movies and not studied.
- Account names and typed text are left out of speech and log on purpose. In a lobby that also hides other players' names.
