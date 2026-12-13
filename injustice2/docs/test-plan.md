# Injustice 2: first test, in order

Done on 2026-12-12: 1, 4, 6, 7, 8, most of 14, 15 and 16. Still to do: button settings (2), match options (5b), 9 to 13, 17, 18.

Restart the game first. After the round, quit and say so; the log (`InjusticeAccess/injustice-access.log`) shows what each screen did.
Ids are for notes: "4 is silent" is enough. **F3** reads the whole screen, **Select** repeats (in a fight: health, meter, time, distance).

| # | Do | Should say |
|---|---|---|
| 1 | Press a button at the title, move through the main menu | menu title once, then "STORY, 1 of 5" and a description |
| 2 | Open Settings, change one value, open the button settings | row with value; new value alone; "Heavy Attack, B" |
| 3 | Press F2 outside a fight | the mod's own settings menu |
| 4 | Single fight: fighter select | fighter names; on a locked one the reason |
| 5 | Shader picker, arena select | shader name; arena name |
| 5b | Arena select: open the match options, switch one | each option with its state and button; then only the changed one |
| 6 | Fight one round, block some hits | "FIGHT", combos, meter bars, "Power ready" or the fighter's own words, interactive objects |
| 7 | Press Select in the fight; pause | status; pause menu |
| 8 | Win or lose | winner, rewards, then the menu |
| 9 | Multiverse: move through the groups | name, kind and **time left of that same event**. The pairing is inferred from the layout |
| 10 | Open an event, look at its details | title, description, conditions line by line with "complete" or "not complete" |
| 11 | Tower: move over events, then opponents | event name and place first, then its own requirements, scores and rewards; opponents as "AQUAMAN, OPPONENT 1, 1 of 4", "defeated" where it applies, modifiers each with its description |
| 12 | Finish one tower fight | results line by line, chests by name |
| 13 | Chests (Brother Eye) | chest kinds and counts; what came out |
| 14 | Gear and customizing, shaders | gear card; shader name and level |
| 15 | Leaderboards | "5, NAME, Wins 34": value with its heading |
| 16 | Profile card, history page | whole table once; when scrolling only the new line |
| 17 | Story chapters | chapter, "fight" or "movie", "complete", "locked" |
| 17a | Online or offline fight as either player, "Your side" on Automatic | "You" and "Opponent" fit; log line `sides:` |
| 19 | Tutorial, first lesson | instruction with buttons, "Correct" and the count, tasks; hold Select: the instruction again |
| 20 | Character tutorial with a combo | the steps in order, then each step's result |
| 21 | Practice: options, frame data on, record the opponent, Select in the fight | one page title; values after a move; "Recording", "Stopped"; does Select also reset the positions? |
| 22 | Pause, move list; tag a move with Y; F3 in the fight | heading, move, buttons, then its properties; "Tagged 1/10"; the tagged moves |
| 23 | Loading screens | the tip |
| 18 | Online lobby | player name, wins and losses, "away" |

Leave online play (18) for last: no anti-cheat was found in the game folder, but how the servers treat a modified game is not known.

Most useful to hear about: silence, something said twice, a wrong pairing (9, 15, 2), texts from another screen.
