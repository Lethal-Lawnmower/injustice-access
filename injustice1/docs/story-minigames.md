# Story minigames

2026-12-13. From the scripts (`tools/mko_disasm.py`) and movies of the game, all seven minigame modules.
**None of this has been seen running or heard**: no log contains a story minigame. Ticks are taken as 60 per
second. Script function names are the game's; constants come from the modules' code and data.

## Rules they share

- A lost minigame never stops the story. It changes the health the next fight starts with: the player's after
  mistakes, the opponent's after successes. Only the Mini-Master achievement needs them all perfect.
- Where a fixed number of buttons is asked for, the buttons are drawn at random on every attempt. They cannot be learned by heart.
- In the sequences, any wrong face button fails the whole round.
- To try one again: leave to the main menu and continue the story.

## The seven

| Chapter | Module | Who | What to do | Time |
|---|---|---|---|---|
| 1 | `DC012` | Batman, Lex | one random button at a time, about ten | Lex comes closer; he runs after the sixth hit |
| 2 | `DC026` | Green Lantern, Sinestro | rounds of 1, 1, 2, 2, 2, 2 buttons, and a meter filled by mashing all four | 300 ticks a round (5 s) |
| 4 | `DC047` | Joker, Nightwing | eight rows of cards, up to 13 in the last ones, entered from left to right | not worked out |
| 5 | `DC053` | Green Arrow, Grundy | aim a reticle with the left stick and shoot: 8, 7, 6, 5 hits | Grundy walks closer |
| 8 | `DC097` | Batman, Green Arrow | rounds of 1, 1, 1, 1, 1, 2, 3 buttons | 300 ticks first, then 200 (3.3 s) |
| 11 | `DC128` | Wonder Woman, Bane | rounds of 2 and 3, then 4 buttons, then mashing all four | 276 ticks (4.6 s); 168 (2.8 s) for four |
| 12 | `DC143` | Superman, Black Adam | a button for each thrown car, one to four cars in the air; then lightning | windows shrink from 180 to 35 ticks |

A missed round in `DC097` costs 5 %, with two buttons 10 %, with three 15 %.

## What the movies show

- `ui_i_buttonMatchGame` (chapter 1): text in `promptAnim.buttonPrompt.container.buttonContainer.button`, then
  `promptAnim` plays `BuildOn`; `BuildOff` after the press.
- Sequences (`ui_i_StoryWidgets*`): `Sequence.ButtonSequence` plays `Buttons_N`, its child `backing` plays `BuildOn`,
  **then** the texts `Button_Group.Btn_0N.Btn.text` are set. A pressed button plays `Press_Off`, a failed round
  `Btn_Flash_Incorrect` on its buttons.
- Meter: `MeterVertical_1.Orientation.MeterVerticalAnim.Buttons` plays `Show_4` in chapter 2; the four button texts
  are below it. Chapter 11 uses `ButtonMash.ButtonMash` as well.
- Cards: `CardRow.Card_N` `Off`, `BuildOn`, `BuildReady` (raised), `Throw`, `Fail`; the button is the frame label of
  `Card_Color.Card_All` (`Xbox_X`, `[Key_A]`); `Card_Color` is `Normal`, `Green`, `Red`, `Disabled`. The row is filled half a
  second before the first card is raised. A right button only turns the card green; no other card is raised. A wrong one
  turns it red and the rest grey, and after a throw the **same** card is raised: the row goes on from there.
- Cars: `FreeFormMsgs.FreeText_0N.Buttons.text`, `BuildOn`, and `BuildOff` once blocked or hit. `LifeDots_1.Lives.Dot_N` plays `LoseDot`.
- Grundy: `rangeCounter.rangeCounterAnim.counter.score.text` and `.total.text`. The reticle has only a position.

## What was wrong in the mod up to 0.1.1, and is changed in the source

- The chapter 1 minigame was silent: its movie was not in the table.
- The same button twice in a row was spoken once only, because an unchanged text was ignored. By chance that hits one in
  four single-button rounds. `Buttons_N` now makes the mod forget the round before.
- The number of buttons was read from `backing`; the script plays it on `ButtonSequence`. Both are accepted.
- Cards: only the raised card was spoken, so nothing after a right button. Now the whole row when a card is raised, and
  what is left after every right one; the next button always comes first and interrupts.
- New: "Mash" before the four buttons of a meter, "Missed", "Life lost", hits and total in the Grundy game.

## Not accessible: Grundy (chapter 5)

Aiming needs to see the target. The score is spoken, but nothing says where to aim. It needs an aiming sound or an option
that aims or wins. The loss is health at the start of the next fight; the story goes on.

## Proposals, nothing built (they change how the game plays, so the user decides)

1. **Pass minigames automatically**, off by default, best chosen per minigame. It is the only complete answer for Grundy.
2. **More time**: longer windows for rounds and cars.
3. **Aiming sound** for Grundy: left and right by stereo, height by pitch, a click on target. Needs the target's position.
4. **A tone for each button** beside or instead of speech, for the last cars, whose windows are shorter than a word.

The last cars (35 ticks, about 0.6 s) and the rounds of four (2.8 s) are where speech alone may be too slow. Whether it
is has to be tried in the game. Pausing is said to leave the buttons on screen; not checked with the mod.

## Sources outside the files

- <https://www.ludo.guide/guide/injustice-gods-among-us/t-o-r-y-m-o-d-e> (all minigames, the pause trick)
- <https://www.supercheats.com/injustice-gods-among-us/walkthrough/game-modes>
- <https://www.trueachievements.com/a175641/minimaster-achievement>
