# Coverage sweep, 2026-12-13

User: "do a heavy sweep like we did with Injustice 2. Tutorials, pop-ups, EULAs, NDAs". Every text field of the game's 71
interface movies (3190 paths, from `tools/swf_tree.py`) was compared with what the mod reads, and the screen scripts were read
(`tools/mko_disasm.py`) to see when each display is shown.

**Level of evidence:** files, scripts, model tests and replay of 14 old logs. Nothing here has been heard in the game yet.
"Log" below means the display occurs in an old log and the new code speaks it in the replay.

## New in the source

| Where | What is spoken | Evidence |
|---|---|---|
| Start | copyright and trademark lines; the save warning cuts them off when it replaces them | Log |
| Warner Bros. account (WBID) | title and text of each page when it opens; buttons that are not plain accept or back | scripts |
| Terms of service, privacy policy | "A accept, B decline", then the document in parts; right stick next or previous part, speech button reads on | scripts |
| Pop-ups | title before the message (errors, account notices) | scripts |
| Tutorial, S.T.A.R. Labs | "1 of 3" and plain counters, "Correct" after a shown move, flat texts ("Press A to continue"), free texts with buttons | one text in a log, rest scripts |
| S.T.A.R. Labs | extra detail line of a mission, "Star earned", "Mission successful, 1 star" | Log |
| S.T.A.R. Labs | mission clock when it appears and at 30, 10 and 5 seconds; lives left; break-free prompts; button zones, sniper and meter buttons | scripts |
| Practice | height and damage of the hits of a combo ("HIGH 2%, MID 3%"), if the game's damage display is on | Log |
| After a fight | experience boosts ("MATCH XP BOOST, 4x"), wins and losses | Log |
| Online | daily challenge, bonuses, every news message once; filter, player count, "connecting", status texts; opponent's record in a challenge; arena vote | "READING STATS" in a log, rest scripts |
| King of the Hill | challenge, pot, survivor lines and their completion, bets with their clock | scripts |
| Hall of fame, boosts on the hero card, button help of online lists | texts | one help line in a log, rest scripts |

Texts longer than 4096 letters were cut off; the limit is now a million.

## Facts from the scripts

- `ui_s_WBID` is loaded at every start (15 times in the logs) and filled in at once. A page counts only after `BuildOn` on
  `mainMenu`, `legal`, `create` or `existing`. `WBIDScreen_ShowLegalDialog` shows `TermsOfService`, then `PrivacyPolicy`; it calls
  `ScrollLegalUp`/`ScrollLegalDown` on `legal` again and again while the stick is held.
- The terms go through script function `be331c0a`, thunk 0xE4A270, 0xC6C570, which ends in the hooked `SetHtmlText` 0xC5C130.
- There is no NDA and no licence file in the game folder. Besides the start screen and the WBID documents there is no legal text.
- Pop-ups: `FrameTop.Pos` plays `TitleOn` for boxes with a title. `CancelCountdown` writes the message anew every second; only
  the first one is spoken.
- `ui_i_ScenarioWidgets` is set up when a mission loads, so each display counts only after its `BuildOn`.
  `rangeCounter*` score and total, `infiniteCounter*` score, `LifeDots_N.Lives` `N_Dots` and `Dot_i` `LoseDot`, `moveHelper` `Success`,
  `results.success.Star_Rating` `StarsN` (half a second after the result in the one log).
- `MeterVertical_N ... Buttons`: `Show_4` shows four buttons to mash, `Show_1` only `TopBtn` (the other three are transparent in the movie).
- The arena vote prompt is filled in offline too, but its clip is built on only for a vote.

## Still not read

- **Subtitles** (`ui_c_subtitles`): the lines have voice acting. **Credits** (`ui_s_kredits`).
- **Pictures**: names in Green Arrow's book and Deathstroke's contracts, the arrow of the tutorial that points at the meter
  (the message beside it is read), the wind arrow of the mission clock, Shazam letters.
- **Aiming**: Grundy minigame, sniper scope, arrow scope. The button is read, not the target. See `story-minigames.md`.
- On purpose: the running input list in practice, time left of boosts and daily challenges, bets won by others on the hill,
  the prompt at interactive objects (the game has its own sound, "ACCESSIBILTY MODE"), the names "SELECT AN ARENA" and of the
  ladder above the opponent, quick moves on the pause screen (they are in the move list).
- Online ping, shown as a picture.
- Typed account details and the text entry box, always.

## To check in the game

1. Start: copyright lines, then the save warning, then "PRESS ...".
2. Tutorial, first chapters: counters, "Correct", prompts not cut off by each other.
3. One S.T.A.R. Labs mission with a clock and one with lives.
4. After a fight: whether wins and losses are too much.
5. Online menu: whether the news messages disturb.
6. The WBID page only if an account is wanted anyway; whether its server still answers is unknown.
