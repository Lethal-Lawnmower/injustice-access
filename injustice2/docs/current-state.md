# Injustice 2: current state

2026-12-12. **A build loads in the game and, by its log, speaks the menus, fighter and arena select, whole fights, results, gear pages and leaderboards, and the first tower fights.** Story, lobby and the rest of the towers have not been tried.


## The user's session of 2026-12-19 (build from `haptics` with the reports of 2026-12-16; log kept as `private/session-20261219.log`)

- **Objectives (Y), heard working:** each Y plays `goalVis` "Expand" and the list is read ("OBJECTIVES, 2/3, COMPLETE FIRST TUTORIAL EVENT, complete, 1/1, ...");
  Y again plays "Collapse" and is silent. Four times, no repeat or cut.
- **Mother Box count:** one box opened with 3 items, read "1 of 3" to "3 of 3", right. A five-item box is still not seen.
- **Multiverse timer:** on the event list nothing was said from `timerText`; no countdown.
- **User, 2026-12-19: "When you press Y, it should automatically stop what it's reading and read the results, the rewards."** The list waited behind the event's
  description. Now the objectives opened with Y interrupt (within 3 s of `Expand`); reader test updated. Not heard yet.
- **Not tried:** selling in the inventory, a fight (round timer, single hits).
- **Fixed from this log:** the pre-order banner (`ui_s_Upsell`) said "UpsS_B CONTINUE UpsB_A PRE-ORDER NOW"; its button tokens `UpsS_`/`UpsB_` (small, big) now read "B CONTINUE A PRE-ORDER NOW".
  Reader tests with sanitizers pass.

## Release 0.1.11, 2026-12-19

`injustice2-v0.1.11` on GitHub and in the beta channel, from `main` (no vibration cues): practice attack levels, guild page, Multiverse AI difficulty and headings, opponent
level on the ladder, move highlights on every pause. Downloads match the built files and the catalog's checksums; no remover in the manager packages. Heard before release:
difficulty, practice levels, the highlights bug (fixed after). Not heard: the guild page. The user's game has the `haptics` build of the same source.

## Release 0.1.10, 2026-12-19

`injustice2-v0.1.10` on GitHub and in the beta channel, built from `main` (no vibration cues): selling gear, Y objectives, clash bets, timer calls only where time matters,
single hits (off), set bonus counts, Mother Box count, quiet Multiverse timers, pre-order banner, benchmark pictures. Downloads match the built files and the catalog's checksums;
the manager packages hold no remover. Heard in the game before release: objectives (before the interrupt change), Mother Box count, quiet Multiverse list. The user's game has the
`haptics` build of the same source (installed 2026-12-19); updating through the manager would replace it with 0.1.10 without vibrations.

## Second deep pass, 2026-12-19 (user: "do another deep pass"; 6 subagents, reports kept outside the repo)

Done in this pass (reader tests with sanitizers pass; replay of all logs shows only these changes):
- **Clash bets were never announced.** The mod waited for `clashVis` "Wager", which the game never plays: all 4 logged clashes go roles and `buttonsLeft/Right` BuildOnN during the
  scene, then Start, Reveal, Result. Now Start says "Clash, you attack, 1 bar. Bet: X" (N = full bars; only buttons 1 to N shown), or "No bars to bet" when the side got no BuildOn.
  That button k bets k bars is inferred and not said. The test now uses the logged order.
- **Benchmark pictures** `[FPS_high]` and the like were said raw ("FPS_high"); now "high", "medium", "low", "unknown".
- **Fight timer** limited, see the correction above.
- **After 0.1.10, user 2026-12-19: "Go ahead, fix those."** (practice attack levels, guild info page, Multiverse difficulty and headings). Built, not released, not heard in the game:
  - Practice: each attack level from the practice display is said: "MID", "LOW, blocked", "Opponent's OVERHEAD" (the contact of the same tick says who was hit); not when
    `DamageBase` is Off. Replay of the tutorial log (no contacts in replays): 50 levels said. Unit test with contacts.
  - Guild page (A on a guild): name, motto, ID, members, level needed, trophies and recent trophies, as one interrupting line; its button line is said again ("[A] JOIN").
    The join request panel (label `Message`) only when shown (not logged). Replay: "<guild>, GUILD ID ..., MEMBERS: 49, LVL REQ: 15, TOTAL TROPHIES: 72, RECENT TROPHIES: ...".
  - Multiverse event: "AI DIFFICULTY 2 of 5" from the meter's label; headings REQUIREMENTS, PERFORMANCE REWARDS, COMPLETION REWARDS before their lists (hidden with empty lists);
    the ladder says the opponent's level ("GORILLA GRODD, level 6, OPPONENT 1, 1 of 5").
  - **Heard in the game (user's log of 2026-12-19, second session; user: "I think we're good"):** "AI DIFFICULTY 1 of 5", Y cuts in with the objectives, practice levels
    ("HIGH", "MID", "LOW" with each hit), "Damage of single hits" switched on in the settings and said ("Hit, 2.7 percent"). Not tried: the guild page, a boss battle, a clash.
  - Found in that log, fixed: the pause menu's move highlights were read only the first time; later pauses said only the fighter's name ("BATMAN"), because a reopened
    frame re-read only the first field of the group. `ui_i_movelist` now re-reads all fields, like the Multiverse event. Replay: the same fix shows in the log of 2026-12-13-d.
  - Left out: the EventResults headings `matchHeader`/`extrasHeader` (a group speaks field by field, so they would come before all rows, not before their own; no log of that screen).

Found, not done yet (ranked; details in engine-findings.md where marked):
1. Practice: attack level of each hit (`ui_i_PracticeHUD` `Damage.Cell#.HitText`: HIGH, MID, LOW, OVERHEAD, THROW), written with each contact, never said.
2. Single hits in the game's own units: `HUDBase.top.{side}Player.hitDamagePos.module.dmgText.damage{Left|Right}.text` ("62.75"), and the health per bar `healthHP.hp{Left|Right}.text` ("887.25 / 950.00").
3. Guild info page (A on a guild) silent: texts of the attached movie `ui_k_GuildInfoModule` under `infoModulePage.infoModule.module.infoPanel/messagePanel`. Guild list rows lack the headings OPEN SLOTS, LVL REQ.
4. Multiverse event: AI difficulty said without value (`AIDifficultyMeter.AIMeter` label level1-5); headings REQUIREMENTS, PERFORMANCE REWARDS, COMPLETION REWARDS; the opponent's level on the ladder; EventResults `matchHeader`/`extrasHeader`.
5. Inventory position (scroll formula from 0xD66400, not logged); SUMMARY page slot stats (`[STR]%d [ABL]%d [DEF]%d [HRT]%d`); set pieces' `gearSetList`; Vault boxes left (`curChestBalance`); AI battle rows without headings.
6. Online menu side panel (pending challenges, room matchmaking); Y for the news banners; "CRITICAL" on the last bar; what the meter allows ("SUPERMOVE AVAILABLE"); XP after a fight (`ui_i_EndRound` `messageText`, never said).
7. The load screen's tower module is never filled in Injustice 2 (its entry in screens.cpp is dead); modifiers are already read on the ladder.
Logs wanted: a boss battle, a timer modifier, scrolling the inventory, the SUMMARY page, a set piece received, the guild info page.

## Reports from the second tester, passed on 2026-12-16 (built, not released, not heard in the game)

The user asked for a deep pass with 10 subagents (2026-12-16); their findings are static (movies, program, logs) unless said otherwise. Built into the user's game from `haptics`.

1. **Mother boxes say 6 for 5 items.** Cause found: the mod counted cells with text. The movie lays out a five-item box as six (`ArrangeDropCells`: `if(param1 == 5) param1 = 6`),
   and the sixth cell keeps text of an earlier box. The engine passes the real number in `lootDrops.lootDropCells.ArrangeDropCells (N)` (logged with 2, 3 and 4). Now that number is the count, and cells past it are hidden.
   Not seen with a five-item box yet.
2. **Multiverse timers count down aloud.** `ui_s_Towers` `portalDetails.titleModule.timerText.Text` (and `ui_s_TowersProgression` `lockStates.timerState.timerText.Text`) are rewritten
   about every frame; in our logs always empty, so their look and which one the tester heard are inferred. Both now follow the guild rule: said with their event, then only F3 reads them.
   Fight timer, user's design: "one at halftime, 10 seconds left, 5 seconds left, and then a 3, 2, 1 countdown". The HUD timer (`ui_i_HUD_Health` `HUDBase.top.timerVis.timer.text`) starts at 240 (versus,
   towers, online), 120 (AI battles), 0 and hidden in practice; each match is a new HUD movie. Now: "Half time, 120 seconds" (half of the first value), "10 seconds", "5 seconds", "3", "2", "1",
   once a round, not interrupting, also when a stop skips a value; setting "Round timer" (Fight, on). Replay: the only change in all logs is "Half time, 120 seconds" in long fights.
   **Correction, 2026-12-19 (user):** "I thought that the countdown timer was only for that one mode that needed the timer." The tester's message asked only about the menu
   timers; the fight call-outs were applied to every timed fight by mistake. To do: limit them to the mode(s) with a countdown that matters (research running), not released until then.
   The user asked to push this as an update on 2026-12-19, then said "wait, hold on" before anything was published; no release yet.
   **Done 2026-12-19 (research by a subagent, engine-findings.md "Timed fights"):** the calls are only made where the time matters: a Multiverse boss battle (the event's
   `headerImage` played `Boss`; the boss wins on time), a first value of 90 or less (timer modifiers, short ROUND TIME in versus), or a fight whose time jumps (a modifier cuts it
   at the start: the new value is the start; time picked up: "Time added, N seconds", the marks come again). Normal fights are silent; the time stays in the Select status.
   Replay of all logs: the five "Half time, 120 seconds" of normal fights are gone. No log has a boss battle, a timer modifier or a pickup: none of this is seen in the game.
3. **Objectives of a multiverse (Y).** The list is `portalDetails.titleModule.portalAlign.goalVisPos.goalVis` ("OBJECTIVES", "2/3"): rows `goal#` only show on `Expand`/`Expanded`,
   and nothing read them then. Now Y reads them all: "OBJECTIVES, 2/3, COMPLETE FIRST EVENT, complete, 1/1, ..., REWARD: ACCESS TO THE MULTIVERSE!". Each row shows only the part its label
   (Complete, Incomplete, Header, Reward, Rarity4Reward) shows; Collapse hides them again. The label Y plays is inferred (no log of a Y press); the tester may mean another panel.
4. **Damage of single hits** ("could we maybe get an option in practice mode ... to have damage of single hits read?"; user: "Let's have this an option.").
   The combo counter starts at the second hit (never "1 HIT" in any log), so the source is the contact hook: its damage is the part of one life bar (0.0661 took health 1.000 to 0.934).
   Setting "Damage of single hits" (Fight, off): "Hit, 6.6 percent" or "Opponent's hit, 5.0 percent", 1.4 s after a hit no other unblocked hit followed (logs: second hit of a combo at most 1.3 s later).
   Blocked hits and the hit that ends a life bar (damage 100) are silent. Not in the game's own units: the health per bar (949 to 1129 in logs) is not found.
5. **Gear sets** ("it doesn't seem to tell you what set it's a part of"). The program (0xD67F10) writes `setTitle.gearSetName.Text` and the bonuses on every card through hooked calls,
   so the reader already had them; a test of a set piece from a Mother Box says "Pilot Helmet, level 2, SET BONUS, Intergalactic Pilot, +20 Strength 1/2" (the pieces needed are new).
   Why the tester heard nothing is not found: where they got it is not known (reward after a fight, the pop-up, the inventory). Next: a log with a set piece.

Also from the pass (selling, see below): marking mode, warnings and the credits while marking. Not done, from the coverage audit: guild info panel (A on a guild: ID, trophies, join message),
headings of the guild list columns (OPEN SLOTS, LVL REQ) and of the event details (REQUIREMENTS, PERFORMANCE REWARDS, COMPLETION REWARDS), the number of boxes left in the Vault (`curChestBalance`),
the stats of the SUMMARY page slots. A position in the inventory grid (9 columns, 6 rows, scroll bar = 600 / rows) waits for a log of scrolling.

## Selling gear, 2026-12-14 (asked for by the user and a second tester; not released, not heard in the game)

User, passing on the second tester's words: "is there any chance of making the screens in Injustice where you sell gear more accessible? Right now it's not really explained how to do it."
Selling is on the INVENTORY page of Customize Characters (LB/RB from EQUIP GEAR, SUMMARY): the movie `ui_s_Inventory`, a grid of 54 cells (`gearGrid.cell#`) beside a gear card. Its button line is
"[Y] FAVORITE   [A] MARK FOR SALE   [X] BULK MARK" (logged). The movie loads hidden with the customize page; **no log of ours has anyone moving in that grid**, so the order of the game's calls is deduced from the movie's labels only.
What the mod said before, by a synthetic test: "level 5, common, Ocean Wave Strap, ..., 1 of 3": level before the name, a position counted over the 54 cells instead of all gear, and no word about marks.
Changed (`reader.cpp`): the cell takes its name from the card (`gearCard.gearName.Text`), then its level; no position in that grid; a cell playing `BuildOnMarked` or `Marked` is "marked for sale", said with the piece;
A on the piece under the cursor says "marked for sale" or "not marked for sale" (only `BuildOnMarked` / `BuildOffMarked`, so scrolling stays silent); the button line is said again each time the grid gets the cursor.
From the program (2026-12-16, subagent): A starts marking (`gearGrid.backing` "EnterMarking"); the button line becomes "[Y] Lock [A] MarkForSale [Start] SellMarked [B] ClearMark" (key names; English assumed),
so Start sells and B takes the marks away (B is now said there). The wallet shows "%s (+%s)" with label "Positive": credits and what the marked gear adds; now said as "Credits 48,006 (+44)".
Confirming: a yes/no box with `ManageInventoryConfirmSellFormatted` and that total. Warnings ("cannot mark equipped/favorite/legendary gear") play "Trigger" at every try; now said every time.
An empty cell now says "empty" (it said the old rarity). X (bulk mark) most likely opens `ui_s_GearFilter` (inferred). Review findings left open: the card's name could belong to the previous piece if the game
writes it more than 60 ms after the cursor moves (not seen either way). Next: a log of the user's own game: INVENTORY, move, A, A again, X and back, Start and say no.
Checked: reader tests with sanitizers, replay of all logs.

## Guild page counts down aloud, 2026-12-14 (reported by the tester; released in 0.1.9, not heard in the game)

"the guild page reads the timer in seconds by the way. so that needs fixing haha."
The page writes the time left of both challenges (`challengeTimeRemaining`) again and again, and the mod said every new value. Now it is said with the challenge; after that only F3 reads it.
No log of ours has the page of a guild with challenges: how the game writes the time is not known, and that this is what the tester meant is inferred.
Checked: reader tests with sanitizers, replay of all logs. Released 2026-12-14 as `injustice2-v0.1.9` and in the beta channel; downloads match the built files and the catalog.

## Tutorial texts cut off, and Select, 2026-12-14 (reported by the tester; tried by the user, released in 0.1.8)

"the tooltips giving information get interupted with the okay button. also while you can hold select to repeat the combo or move when performing, that activates the ai demonstration"
User: "Could we bind the tutorial help stages and text to the right stick? And then right stick click in to repeat the entire screen, maybe? Well, the entire tutorial text?"

- The log of 2026-12-13 has it in every lesson: the text, 1.2 seconds later "[A] OK" as a new instruction, which interrupted. The button is now queued behind the text.
- While the line "[Select] View Demo" is shown the mod leaves Select alone, pressed or held. Elsewhere it works as before.
- Right stick up and down: text, task, count, tip, tasks, steps of the combo, buttons, each with its place ("0 / 3, 2 of 3"). Right stick click, or F3: all of it. Said once after the first text.
  Only while `ui_i_Tutorial` is open. The stick is not kept from the game: none of its lessons names it, and by the controller page nothing in a fight is on it.

Checked: reader tests with sanitizers; replay of all logs: only "OK" and the new hint changed; 18 hook sites. In the game (user, log of 2026-12-14, first lesson): text, "A OK", the hint, every piece and
the click. Pushing the stick down never counted as "Hold Duck", so it does not move the fighter. Not yet: the combo lessons of the fighters, and Select with "View Demo". Released 2026-12-14 as `injustice2-v0.1.8` and in the beta channel; downloads match the built files and the catalog.

## Another accessibility mod on the same PC, 2026-12-14 (user: "build the warn and the remover, as long as it's easy for them to do"; released in 0.1.7)

Several Windows players had trouble while another mod for this game was still installed. That mod's public installer was read, not run, and nothing of it is used here: it writes
`Debugger` below `HKLM\SOFTWARE\Microsoft\Windows NT\CurrentVersion\Image File Execution Options\Injustice2.exe`, so that Windows starts `Injustice2_Launcher.exe` instead of the game.
Both mods then run together; if its files are deleted first, the entry stays. Whether this caused all of the reports is not known.

- The mod reads that value at start (`src/other_mod.cpp`). If it names that launcher, it says so and starts `Remove Other Mod.exe`, which asks once the game is closed.
- The remover (`remover/`) uses ordinary message boxes, asks, gets administrator rights through Windows, and removes that value only. Other programs' values, other settings and all files stay.
  After "No" the mod does not ask again (`other-mod-kept.txt`); the remover can still be opened by hand.
- Wording from the user, 2026-12-14: "you might have another injustice mod installed. These mods will conflict with each other. Please remove the previous mod or something."
- User, 2026-12-14: "Don't put the remover on the manager." It is in the package by hand and a download of its own on GitHub. The manager's packages have the spoken warning only.

Checked: `tests/run_remover_test.sh` under Wine. On Windows with NVDA, `tests/remover_test.ps1` in the workflow (run 49361660270): all
questions and answers work and are spoken, and with the entry left behind and the launcher gone, the game's program does not start. Not tried: Windows' own permission question (that machine
does not ask), the question after the real game closes, and a PC with the other mod really installed. Released 2026-12-14 as `injustice2-v0.1.7` and in the catalog's beta channel; downloads match the built files and the catalog's checksums.

## Practice mode, from the user's session of 2026-12-14 (fixed in 0.1.4, not heard in the game)

By the log, spoken for the first time: currency (main menu and practice), gear of both fighters in the pause menu, Y and X on arena select, figures of the fighters.
- AI options were lost: the user set "BLOCK ESCAPE" and "THROW ESCAPE" to ON five times, and they were back at OFF. The page says "[A] ACCEPT [B] CANCEL [Y] DEFAULT" and the mod did not.
  B throws the changes away, Y sets everything back. All three are now said when one of the option pages opens, B too, which is left out elsewhere.
- "BLOCK ESCAPE" ON also sets "BLOCK MODE" to "ALWAYS"; that is now said with it: "ON, BLOCK MODE: ALWAYS".
- The opponent chosen for practice was announced as "You, SUPERMAN": the game gives the player the other side for that moment. Now "Opponent, SUPERMAN". Alone on arena select there is no "You" before the arena.
- The pause menu no longer says the player's own name after "MOVE LIST" (it says who paused; kept online).

Checked: reader tests; replay of all logs: only these lines changed. "THROW ESCAPE" in the AI options is about the opponent escaping. To be thrown, the first lesson of BASIC MOVES has "Escape 2 Throws".

## What the buttons do, and boxes that cannot be bought yet, 2026-12-14 (asked for by the tester; released in 0.1.4, not heard in the game)

"you can equip stuff straight from the motherbox screen after opening. the mod didn't tell me that. another little thing where the controls on an item don't read yet."
The button line of 14 pages is now read after the item (`src/button_line.cpp`): Vault, Customize, inventory, gear filter, arena select, guilds, Multiverse, towers, AI battles, leaderboard,
Hero Card, options, brightness. Each button once for each visit of the page. In the Vault the Y button depends on the item, so "Y EQUIP CURRENT GEAR PIECE" and "Y BUY MOTHER BOX" come
with every item that has them. Left out: B (always back) and the right stick (turns the picture). F2, "Say what buttons do", on at first.

User, yes to the proposal: on a bronze, silver or gold box of which some are left, once for each visit: "open these before you can buy more". These are the mod's own words, for a rule the game
does not state (0xF79A80, and the price in the logs comes only at 0). Not said for the other boxes: whether they are sold was not seen.

Checked: reader tests with sanitizers; replay of all logs: only lines with these hints changed. Seen in logs: Vault, Customize, arena select, guilds, AI battles, Hero Card, a filter of the inventory.
The inventory itself, Multiverse, towers, leaderboard, options and brightness are from the game's files only.

## How much currency you have, 2026-12-14 (asked for by the tester, key chosen by the user; tried by the user, released in 0.1.4)

"another thing I've found that doesn't read is the amount of credits you have overall. I wanted to buy some boxes but it only told me how much they cost."
User: "I think we should map this to left stick click for currency". Left stick click, or F4, outside fights: "45,478 CREDITS, 2,700 SOURCE CRYSTALS, 4 REGEN TOKENS, 0 GUILD CREDITS".
In a fight and in the F2 menu it does nothing. The game still gets the click; no prompt in any of our logs uses it in a menu.
The numbers come from the function the vault itself uses (`src/wallet.cpp`), called on the window's thread and only if the menus are filled by that thread. If they cannot be had, or all four
are 0 (the profile may not be loaded), it says "No currency to read" and the log has the reason ("currency: ...").

To check in the game: the log line "currency: ..." against the figures in the vault; that the two threads are the same.
The same message: boxes can only be bought when none of that kind is left to open. That is the game's rule; the mod does not say it.

## Sound for arena objects, 2026-12-14 (asked for by the tester, passed on by the user; released in 0.1.4, not heard in the game)

"an audio cue that is distinct to let you know about stage interactables." When the game's Interact prompt appears for the player: a quick rising sweep and a high ping,
from the middle, because the prompt does not tell where the object is. F2 menu: "Arena object sound", 60 percent at first, 0 is off; also under "Listen to a sound".
A prompt that returns within 0.3 s counts as the same object (`src/arena_prompt.h`). Not heard during scenes. The log says "arena object, sound 60%".

Checked: tests for the prompt rule and the tone, build without warnings.

## Third report from the Windows tester, 2026-12-14 (passed on by the user; released in 0.1.4, not heard in the game)

1. Comparing new gear after a fight said only one piece. Confirmed in our log of 2026-12-12: only the worn one was spoken. Now in one line:
   "New: Durable Ultimate Savage Pauldrons, ... Equipped: Inlaid Shoulder Guard, ...". Opening the details without comparing says the new piece again.
2. The gear of both fighters in the pause menu was silent, because the mod took the panel for hidden (`pauseMods` rests on "Off" and no label is ever logged).
   Now after the first line of the pause menu: "You: BATMAN, level 7, STRENGTH ..., Equipped: ...", then "Opponent: ...". Once for each match; moving the cursor cuts it off.
   How the game opens the panel was not found in the code. That it can be seen comes from the tester; its texts are written at the pause.
3. Speech and sounds must stay an option when vibrations come. They do: the vibrations are separate sliders and replace nothing.

Checked: reader tests with sanitizers; replay of all logs: only these lines are new.

## Loadouts: what is in them, and their names, 2026-12-14 (reported by the user; released in 0.1.4, not heard in the game)

1. "when selecting a character, pressing square/x ... shows your loadout. currently what you have equipped in there doesn't read." Now "Loadout 2, STRENGTH 1242, ...,
   Equipped: Gotham Defender's Cowl, ...". Empty places are left out; a locked loadout says only "locked". The loadout choice before a fight has the same panel and code, but no log shows it.
2. "you can rename loadouts in customise, yes you can with y/triangle. haven't check if that reads yet." By the code it uses the same text entry as guild names:
   in Big Picture Steam's keyboard, which the mod cannot read. New:
   - the loadout list says its buttons once: "Y CHANGE LOADOUT NAME X COPY LOADOUT"; also "X PASTE LOADOUT B CANCEL" while copying
   - when Steam's keyboard opens, the mod says the prompt and that it cannot read this keyboard
   - F2 menu, "Type names in the game's own box", **off** at first: the game's own box opens in Big Picture too, for a computer keyboard. The name is spoken after every key and not logged.
     This answers the open decision under "Typing a guild name" with a setting the user can try
   - the new name is spoken when it appears in the list

Checked: reader tests with sanitizers, replay of all logs, 18 hook sites. The text entry itself, both ways, has **never been seen running**; whether the own box takes keys in Big Picture is open.

## Second report from the Windows tester, 2026-12-14 (passed on by the user; released in 0.1.4, not heard in the game)

1. New abilities, and abilities to equip in Customize, only said what they replace. The mod read `abilityDetailsAll` but not `abilityShortText`, which holds what
   the move does. Now: name, what it does, what it replaces. From the code only: no log of ours contains an ability with its text.
   Other gear no longer gets the replacement text of the last ability, which the game leaves in the card.
2. Strength, ability, defense and health were never read. Now (`src/stats.cpp`, places in screens.md):
   - fighter select: "BATMAN, level 7, STRENGTH 1255, ABILITY 1406, DEFENSE 1057, HEALTH 1129"; another loadout says the figures that change
   - Customize: each loadout with its figures; after equipping gear the figures that change
   - after a fight, own fighter only: "BATMAN, new level 8, STRENGTH 1283 (+28), ..."
   - loadout choice before a fight: code only, not in any log

Checked: reader tests pass with sanitizers; replay of all session logs: only lines with these figures changed, three new-level lines are new.
Open: hearing it in the game; whether the figures are too long on fighter select (they come after the name, and moving on cuts them off).

## Report from a Windows tester, 2026-12-13 (passed on by the user; mod version and screen reader not known yet)

1. "it says the slot, but not what you already have in there" (customize). It can mean the loadouts or the places for gear; both changed:
   a loadout is followed by "Equipped: ..." with the names the page shows; an ability slot with nothing in it says "Ability, empty".
   Gear places emptied by the game also say "empty"; that case is not in any log. Tests and replay of all session logs pass:
   only these lines are new. **Not heard in the game, released as 0.1.3.**
2. "the menu items are being interrupted by 6 of 10, 7 of 10". Not reproduced: in our logs the main menu was already one line. But many pages
   spoke item and position first and the description as a second line. Advice of another developer, passed on by the user the same day:
   item, description and position always in one call. Now the rule for every page (`Reader::add_details`): "OPTIONS, Adjust Game Settings, 4 of 10",
   "BLOOM, HIGH, Feature explanation: ..., 4 of 13". Replay of all session logs: no word lost, only order and joining changed.
   Still lines of their own: page headings, button hints, daily challenges, frame data (waits on purpose), and text the game writes late.
   **Not heard in the game, released as 0.1.3; whether it cures the tester's problem is open.** Still wanted: their log, screen reader, mod version.

## Idea: controller haptics, 2026-12-13 (user: "I just thought of a great idea ... haptic vibrations with haptic vision")

Use the user's own project Haptic Vision (DualSense haptics, public, GPL 3,
https://github.com/Lethal-Lawnmower/haptic-vision) in this mod. Nothing is designed, built or approved for
release yet; the user has not said which moments should vibrate and can test from the morning of 2026-12-14.
The session working on Haptic Vision was asked how to call its Windows library, how it behaves with Steam
Input and the game's own rumble, and which effects suit a fighting game. No answer yet.
Next: the user's choice of moments, then check which fight events the mod can read reliably.

## Approvals

- User, 2026-12-12: do the same early research and development as for Injustice 1 and carry over as much as possible.
  Reading the game's files, building and offline tests are allowed.
- User, later on 2026-12-12: yes to installing the build into the game folder and setting the launch option. The user cannot test yet, so the
  first run stays open. The user then asked for one start so
  Steam could prepare its shaders. Still not allowed without asking: starting the game again, any publication.

- User, 2026-12-13: "Publish a release and upload to the mod manager." Given for 0.1.0 of Injustice 2: GitHub release `injustice2-v0.1.0` and the beta channel of the catalog.
  Later releases need a new yes.
- User, 2026-12-13: "Okay, put out an update and I'll install from the mod manager." Given for 0.1.1 (Away, guild pages, item counts), same places.
- User, 2026-12-13: "Yes." to the question whether to publish the fixes of the second session as 0.1.2 now. Same places. Later releases need a new yes.
- User, 2026-12-13: "push it, and I'll let them know." to the question whether to release the Windows report's fixes as 0.1.3. Same places. Later releases need a new yes.
- User, 2026-12-14, after playing with the arena sound, currency and practice mode: "let's just release it. And yeah, it went great." Given for 0.1.4, without the vibration cues. Same places. Later releases need a new yes.
- User, 2026-12-14: "Okay, just push it out as an update when you're done with it." Given for the epic gear fix as 0.1.5. Same places. Later releases need a new yes.
- User, 2026-12-14: "Yep. Release it." to the question whether to release the fix for supers as 0.1.6. Same places. Later releases need a new yes.
- User, 2026-12-14: "Yeah," to the question whether to release the warning and the remover as 0.1.7, on GitHub and the manager's beta channel, with the remover as its own small download too. Then: "Don't put the remover on the manager." Later releases need a new yes.
- User, 2026-12-14, after trying the tutorial: "Looks great. Push it, update it." Given for the tutorial texts and the right stick as 0.1.8. Same places. Later releases need a new yes.
- User, 2026-12-14: "Yeah, go ahead." to the question whether to release the guild countdown fix now as 0.1.9 or wait. Same places. Later releases need a new yes.
- User, 2026-12-19: "Just push the update, and yes, my game is closed." Given for 0.1.10 (the reports of 2026-12-16 and the second deep pass), built from `main` without the vibration cues. Same places. Later releases need a new yes. (Earlier that day the user had asked "Is it okay if we push this as an update?" and then "wait, hold on" before anything was published.)
- User, 2026-12-19: "Go ahead, are we ready for a new release?" Given for 0.1.11 (practice attack levels, guild page, Multiverse difficulty and headings, opponent level, move highlights on every pause), from `main` without the vibration cues. Same places. Later releases need a new yes.

## Release 0.1.0, 2026-12-13

Packed with `tools/make_release.py`, three zips: by hand, Windows and Proton for the manager (game `injustice-2`). `dinput8.dll` is the build installed here. `prism.dll` is new:
built with Microsoft's tools on GitHub, because the one used here so far only knows Orca. With it the mod loaded and spoke through NVDA on GitHub's Windows, and through the stand-in
for Orca under Proton 11 and Experimental. Not tried: the game on Windows, and an installation through the manager.

## Tutorial and move list heard in the game, 2026-12-13 10:13 to 10:23 (user, build of 0.1.0)

By the log: the learn hub, the first lesson (instruction, five tasks, each "complete, 2 of 5"), move highlights, three pages of the move list with all properties, variants and their
notes, the benchmark question and result. No crash. Combo lessons, practice and the licence are still unseen.

- Wrong in 0.1.0: `[Away]` was spoken as "Left". The game turns it into `[TowardsRight]` (left side) or `[TowardsLeft]` (right side), not into an `Away...` token as assumed. Fixed after
  the release: always "Away". The log confirms the arrows: on the left side `[Towards]` is TowardsLeft, drawn to the right.

## Release 0.1.1, 2026-12-13

`injustice2-v0.1.1` on GitHub and in the beta channel: `[Away]`, guild pages, item counts. Downloads checked against the catalog's checksums. Next: the user updates through the manager and
tries the guild page.

## Release 0.1.2, 2026-12-13

`injustice2-v0.1.2` on GitHub and in the beta channel: guild cards, tutorial checklists, hero card positions, quieter tutorials, the Default button. Downloads checked against the catalog's
checksums. Next: the user updates through the manager; what happens when typing a guild name is still to be found out.

## Epic gear was called legendary, 2026-12-14 (tester's report; fixed in 0.1.5, not heard in the game)

"the game says when viewing gear legendary, when it should just say epic ... actually it says legendary and epic on the same piece". The mod spoke the label of the colour behind the piece, and the
game's label for epic is "Legendary"; "EPIC" came from the card's text. Now "epic", once; real legendary gear (label "Rarity4"), which had no word in the lists, says "legendary".
Evidence: engine-findings.md, "Kinds of gear". Reader tests pass; in the replay of all logs only the epic piece changed.

## Supers said only the first hits, 2026-12-14 (tester's report; fixed in 0.1.6, not heard in the game)

"if you hit a stage transition, it reads the damage ... the same isn't true of supers. it reads the first 5 hits or so, but at the end you don't see the full combo damage".
The mod closed a combo after 3 s without a hit and ignored what came later. The scene of a super pauses up to 7.5 s between hits. The game ends every combo itself ("Finish" 376 times for 376 "Start" in all logs),
so the mod waits for that; its own limit is now 30 s. Replay of all logs: only the 7 combos with such a pause changed, "2 HITS, 168.72 damage" became "18 HITS, 548.34 damage". Reader tests pass.
The same report confirms in the game: fighters' figures, level-up changes, currency.

## Release 0.1.6, 2026-12-14

`injustice2-v0.1.6` on GitHub and in the beta channel: only the fix for supers. Without the vibration cues. Downloads checked against the catalog's checksums. Next: the tester says how a super reads.

## Release 0.1.5, 2026-12-14

`injustice2-v0.1.5` on GitHub and in the beta channel: only the epic and legendary fix. Without the vibration cues. Downloads checked against the catalog's checksums. Next: a tester with legendary gear says how it reads.

## Release 0.1.4, 2026-12-14

`injustice2-v0.1.4` on GitHub and in the beta channel, built from `main`, so without the vibration cues: currency, what buttons do, arena object sound, fighters' figures, gear in the pause menu,
loadouts on fighter select, abilities, gear compare, Mother Box reminder, renaming with a keyboard, practice options. Downloads checked against the catalog's checksums. The user tried currency, the
arena sound, the figures and the pause menu ("it went great"). Not heard yet: the button line in the Vault, the reminder, the practice fixes. Next: the testers' reports on these.

## Release 0.1.3, 2026-12-13

`injustice2-v0.1.3` on GitHub and in the beta channel: one line of speech for item, description and position; what a loadout holds; empty ability slots; quieter Red Hood; health between
the life bars; stray "@"; story choices. Downloads checked against the catalog's checksums. Next: the Windows tester, told by the user, says whether the menus are still interrupted;
if so, their log, screen reader and version are needed.

## Online matches as player 2, 2026-12-13 11:38 to 12:05 (user, 0.1.2: "Got multiple good matches.")

Eight player matches against one opponent, after two fights against Black Adam. No crash. For the first time the user was player 2 online ("slots 8 9, here 0 1, own side 2"), with the
side on Automatic: own fighter, hits, health, rewards and "You" were on the right side all the time. Search, match found, accept, rematch, rewards, new gear and "Your opponent has left
the game" were all read.

Fixed after 0.1.2, in the source only (reader tests, replay, build and 17 hook sites pass; not heard in the game; released as 0.1.3):

- Red Hood's power is a quick move (median 0.4 s) and gave 160 times "Opponent: Power on", "Opponent: Power over". An opponent's is now said only when it lasts a second; 22 are left in the replay.
- The speech button between the two life bars said "You 0 percent of the last bar", as if the fight was lost. Now "Your first bar is empty".
- Move highlights of some fighters said "@" before the buttons ("@[Down][Away][FP]" in the game's text).
- `tests/replay_log.cpp` now takes the player's side from the log.

The typing test below was not made yet; Steam was still in Big Picture.

## Story choices, 2026-12-13 (user: "Do a heavy pass on story mode QTE events")

The choice between two fighters is the only timed event in the story; it cannot fail ("Story" in engine-findings.md). Changed in the source: names before the prompt, and "X, chosen".
Reader tests, build and 17 hook sites pass; not heard in the game; released as 0.1.3. The real minigames are in Injustice 1 (`injustice1/docs/story-minigames.md`).

## Typing a guild name, 2026-12-13 11:26 (user, 0.1.2: "I can't type in the thing.")

Steam runs in Big Picture here (`-uimode=4`), so the game hands the typing to Steam's overlay instead of opening its own box (see "Text entry" in engine-findings.md). The log has no
message box at those moments, which fits. Whether Steam's keyboard appeared is not known. Also heard in that session: the banner editor ("ICON, 1 of 3"); its pictures only say "1 of 44".

Next: the user tries it with Steam out of Big Picture, to see whether the game's own box opens, is read, and takes keys. If so, the mod can always use that box (the jump at 0x85175F). That
takes Steam's on-screen keyboard away from players without a keyboard, so it is the user's decision. Nothing built yet.

## Guild pages, 2026-12-13 (user: "Found a screen that doesn't read. The guild creation screen."; 0.1.0 from the mod manager)

The installation through the manager worked: files in place, mod loaded, a whole session logged. Two causes, both fixed after 0.1.0, replayed, not yet heard:

- The first three boxes of `createGuild.grid` (`InputOn`) were dropped whole as typed text. Now title and content are spoken, "empty" when nothing is in them. The content is still not
  logged (`is_guild_entry`), chat neither spoken nor logged. What the three titles say is unknown, because 0.1.0 did not log them.
- `ui_s_Guilds` and `ui_s_Inventory` count as closed until their root gets a label, and the game never plays one there. All titles and info texts of both were silent. Now "JOIN GUILD, YOU ARE
  CURRENTLY NOT IN A GUILD...", "CREATE GUILD", and in the gear pages "75 ITEMS", "7 / 60 ITEMS". Other pages with such a root do get their label in the logs, or were never opened.

Not seen: typing into a box, the banner editor, the page of one's own guild.

Confirmed the same day with 0.1.1, updated through the manager (user: "Looks like it works."; log): "JOIN GUILD, YOU ARE CURRENTLY NOT IN A GUILD...", "CREATE GUILD",
"ENTER GUILD NAME, empty, 1 of 7", "GUILD TAG, empty, 2 of 7", "GUILD MOTTO, empty, 3 of 7". Typing into a box is still not seen.

## Second session with 0.1.1, 2026-12-13 11:01 to 11:11 (user: "check the logs.")

By the log, heard for the first time: recommended guilds, match replays, hero card with background and icon, the block, throw and throw escape lessons with their counters. No crash.

Fixed after 0.1.1, in the source only (reader tests, replay of all logs, build and 17 hook sites pass; not heard in the game; released as 0.1.2):

- Guild cards said "MEMBERS: LVL REQ: TROPHIES: name, 15, 49, 72". Each figure now has its own heading: "name, LVL REQ: 15, MEMBERS: 49, TROPHIES: 72".
- Tutorial checklists with three tasks also listed two finished ones of the list before ("complete, 3 of 5"). `questCount` "Quests3" now limits them.
- Hero card backgrounds and icons always said "1 of 7": the cursor stays on the first cell while the list moves. No position is said there now, because the total is not known.
- "Clash ready" and "last life bar" are silent while `ui_i_Tutorial` is open; every exercise sets them again.
- Display settings said "DEFAULT, 0": the game writes a value to the unused slider of that button (`ui_s_Brightness` `Cell_4`). Not read any more.

Open: typing a guild name. After "ENTER GUILD NAME" nothing from the game was logged for 65 seconds, then the cursor moved on and the boxes were still empty. What the user did
then is not known. The game's executable has a handler for Steam's text entry (`OnGamepadTextInputDismissed`); whether that window opened is not known either.

## Installed here

**Removed on 2026-12-13** (user: "Yeah, remove the mod so I can test it from the manager."): files deleted, launch option cleared with Steam closed. Only
`InjusticeAccess/injustice-access.ini` stays, so the settings are kept. Testing goes through the mod manager from now on. What was installed before:

`dinput8.dll` and `InjusticeAccess` are in `Binaries/Retail` (new files only). The Steam launch option is
set (2026-12-12, with Steam closed at the user's word; a backup of the settings file lies beside it). It is:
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

## First start, 2026-12-12 17:09 (asked for by the user, for Steam's shaders; nobody played)

Proton Experimental. The game accepts the stand-in `dinput8.dll`; Prism found Orca; all 17 hooks went in. Movies, texts and labels arrived with the
expected names and paths, from the legal screen to the title. "PRESS ANY BUTTON" was sent to Orca. Game state 12, 0, then 2 while starting.

## From the recorded demo fights, 2026-12-12 17:10 to 17:20

The title screen starts fights of its own; the log holds seven. Learned and changed:

- All label calls arrive; the 3220 calls through a handle (0xB2C570) end in `GotoAndPlay`. The demo fills texts without ever showing them.
  The first build therefore said "MATCH REWARDS" and "FIRST HIT" there. Clips that begin on their `Off` frame now count as invisible until a label
  shows them (`src/hidden_clips.inc`, made by `tools/hidden_clips.py`). `attractLogo` marks the demo: no fight speech or sounds in it.
- State 7 is a fight. Round state stayed 0. Positions work: fighters start 250 apart as in Injustice 1, arena 0 to 3350. Health 1.0 is full.
- In some arenas the "set" flag is 0, so it is no longer asked for; whether the limits are right there is open.
- No health change, combo or damage call came in a demo, so those are still unproven.
- `tests/replay_log.cpp` plays a log through the current reader. On this log it now says only "PRESS ANY BUTTON".

## Screens

79 movies, 68 with text or a cursor. The table grew from 142 to 349 fields, so every screen with text has its titles, messages or descriptions
covered besides the items under the cursor. Not spoken by itself: column headers, button hints, currencies, frame data
(`tools/coverage.py` lists them). **F3** reads everything readable on the current screen, these included. Not proven in the game.

## The last gaps, 2026-12-12 (user: "reverse engineer to see if we can grab the remaining stuff")

All three had an answer in the game's own data; none has been heard in the game yet.

- **Skins and shaders**: both pickers write the name under the cursor into a header. Now spoken.
- **Lobby**: the cursor was covered; the rows were nameless because this mod dropped account names. They are spoken now, still not logged.
  Corrected with it: names in guild lists and chat arrive as function calls and would have been written to the log. The recorded log has none.
- **Character powers**: all 41 displays extracted, states spoken (`src/power.cpp`, table in screens.md).

Reader test passes, 17 of 17 hook sites match, 354 fields with only the 15 of the attached gear card not found in the files. Installed; the game
must be restarted to load it.

## First session in the running game, 2026-12-12 evening (user, about a minute and a half)

The build of the second pass loaded (17 hooks, Orca). Confirmed by the log: title, main menu with positions and descriptions, daily challenges with
"not complete", options, display and graphics settings with changing values, message boxes with their buttons, single-player menu, fighter select.
The log shows what was sent to the screen reader; the user has not yet commented on how it sounds.

Faults found in that log and fixed (replayed offline, not yet heard):

- The loadout picker on fighter select (X) was silent. It says "Loadout 2" now, and "locked".
- The box "Returning to previous settings in 10 seconds" started over every second. It is spoken once now.
- Graphics settings answered after 250 ms instead of 60, because the page plays the same labels in every frame. Repeated labels no longer count.
- The help text of a setting ended with the name of the setting.

Not reached: button settings, arena, fight, towers, results, gear, leaderboards, story, online.

## Second pass over towers, leaderboards and results, 2026-12-12 (asked for by the user before testing)

Found by comparing layouts, code and reader; all fixed, none heard in the game:

- Button settings were silent: `GainFocus` counted as losing the cursor there. Actions are named now; they stand in a list beside the buttons.
- Lists such as modifiers, results and event conditions were read column by column. Now line by line, with "complete" or "not complete".
- Lists keep old texts in lines that are only transparent (`Req2`, `Reward3`, `Bonus1`, `cols3`). Those lines are left out now.
- Multiverse groups say kind, time and threat level; leaderboards put the heading before each value; the fighter history reads only the line that scrolls in.
- "Locked" was forgotten as soon as the cursor came. Chests have names after all (frame labels). New: defeated, controlled, complete, open slot.

`tests/focus_sweep.cpp` puts the cursor on every list element of all 79 movies: 121 speak. The 18 silent ones are decoration, pictures whose name
comes from another field (fighters, arenas, shaders, chapters), guild banners, and invited players, whose names only exist in the running game.

Test list for the user: [test-plan.md](test-plan.md).

## Third pass, offline, 2026-12-12 (user: "knock out literally as much as you can, as long as you're documenting")

Installed; nothing of it heard in the game yet.

- What is visible is now computed from the movies and their scripts, not guessed from label names (`tools/label_check.py`, three lists in `src/*.inc`). Clips
  that rest without texts went from the `Off` ones only to all of them; clips the movies open themselves, such as reward lines, are no longer held back.
- The title of the main menu and its submenus was held back by that fault. In the replay of the user's session it is now said on entering a menu.
- New: match options on arena select, install status, loadout headers in pause, legendary rewards and goals of towers.
- Fight: hook moved from `ApplyHealthChange` to `Contact` (hits and blocks); super meter offset corrected; game flags logged.
- Checks: reader test passes, 17 of 17 sites match, sweep 121 speak and 18 silent as before, 366 fields with the same 15 not found, demo log still says only
  "PRESS ANY BUTTON".
- Considered and left: column headers, button hints, wallets (F3 reads them), frame data of the practice display, picture of the controls on the loading screen,
  opponent name at the start of a fight.
- Open decision for the user: whether the long help texts of the graphics settings should be spoken only on request.

## Second session in the running game, 2026-12-12 19:01 to 19:15 (user; build of the third pass)

Two single fights against the AI from fighter select to the rewards, both won; customizing Batman; benchmark; online menu, leaderboards, hero card; options.
The log shows the speech that was sent. The user said "check logs." and has not commented on the sound.

Confirmed: `Contact` reports every hit, and `blocked` is 1 on blocked ones (5 in a clash, 0 otherwise); damage 100 ends a life bar; super meter at +0x334;
flag 4 at game+8 is on exactly while the round runs (c04, d04 in a pause of the action, 2c04 after a clash; c08 between life bars, 12c0a after the last hit);
round state 1 in a fight, -1 in the benchmark; clash bets and result; F2 in a pause; Select in a fight and in menus.

Faults found and fixed (replayed from the log, installed, not yet heard):

- Combos were given to the wrong fighter: the counter stands on the side of the one who is hit. They are now said when the game closes the counter, once.
- Level numbers were bare and the first one was swallowed by the position ("1 of 17, AQUAMAN, 0"). Now "AQUAMAN, GEAR 0, level 1, 1 of 17"; gear says its rarity.
- The percent of health did not say which of the two life bars. New: "Opponent's last life bar", and "of the last bar" on Select.
- Repeat said the closed options box on fighter select; the fighter is said again when the box closes. The difficulty title is said once.
- The closed gear filter spoke on opening the gear pages. Price and condition now come with every shader, complete.
- Daily challenges came with every return to the main menu; now only when something changed. The online ticker spoke every eight seconds; now only F3.
- Hero card: the figures of each page were silent. Now "WINS: 57"; when scrolling only the new one.
- New: "BATMAN versus JOKER" while loading, "Winner: BATMAN".
- Sounds no longer play in the benchmark, the entrances and after the last hit.
- Account names were kept out of the text lines of the log but stood in the lines of what was spoken. They are replaced there now (shared with Injustice 1).

Open: match options were not opened; clash tips on the loading screen are not read.

## Third session in the running game, 2026-12-12 from 19:16 (user; "Check the logs.")

Gear pages, Vault (counts and locks of the mother boxes), The Multiverse, the first tutorial tower: all four fights, all won, with rewards. The game was still running when the log was read.

Confirmed in the log: combos on the right side, "last life bar" for both fighters, gear and level wording, "Winner".

Faults found and fixed (replayed from the log, 17 hook sites pass, installed, **not yet run in the game or heard**):

- Multiverse groups said only "1 of 10" and events "REQUIREMENTS, 1 of 8, 3, 2 of 3". Now "LEVEL 1-30 SECOND TUTORIAL, 2 of 3", then requirements, scores and rewards, complete for every event.
- Rows left over from the event before are no longer read: the page sets its number of rows by frame number (see engine-findings.md). Medals with a check mark say "complete".
- Tower ladder: "1 of 22" is now "AQUAMAN, OPPONENT 1, 1 of 4". The step that the game animates after a fight is silent.
- The gear fighter list spoke while still closed, on opening the Vault or gear pages. It now speaks when it opens.
- Fighter names were masked as account names in the log. Texts that also stand in ordinary fields stay readable. Speech was never affected.
- Wonder Woman: a blessing that stands on two icons was said twice (third fight); now once.

Not certain: whether the details of an event are too long now that they are complete.

## First mother box, 2026-12-12 19:30 (user: "I opened up a loot box."; build with the tower fixes)

A gold box with three pieces of gear. Everything was sent to speech, but headings came first and the figures bare ("AUGMENT, SET BONUS, STRENGTH, ... 13 (+13), 9 (+9), 0, 0").
Fixed (replayed from the log, installed, not yet heard):

- "Destructive Rawhide Puttees, CHEETAH LEGS, level 2, COMMON, STRENGTH 13 (+13), ABILITY 9 (+9), SELL PRICE: 44, 1 of 3". Figures of 0 and empty headings (augment, set bonus) are left out.
- The credits from the box are said: "+1,898 CREDITS". Credits are seen in the log; the names for the other three currencies are inferred from their field names.
- A opens the details: the card is read again, and once more when they close. All cards at once, column by column, no longer follow.
- Vault: "GOLD MOTHER BOX, 0" and "GOLD GUILD MOTHER BOX, 0" instead of the same "GOLD" twice. "locked" is gone there: the frame `Locked` came when the last box was used.
- The price comes with every box: "PRICE: 25,000 CREDITS, you have 26,916".

Seen but not spoken: "Y EQUIP CURRENT GEAR PIECE", "A SHOW DETAILS", "Y BUY MOTHER BOX" in the button line. Not seen yet: abilities, augments, sets, full inventory, buying.

## Vault and gear pages again, 2026-12-12 19:38 to 19:45 (user: "check the logs out."; build with the mother box fixes)

All 21 boxes the user had left (4 silver, 17 bronze) were opened. Confirmed in the log: gear cards in order, augments with their text, abilities ("Depth Charge, BLACK MANTA ABILITY"), epic gear,
details with A, credits, prices with the balance, "+1 REGEN TOKENS" (the balance went from 3 to 4), guild boxes. Also seen: regenerate and transform pages, shaders of Sub-Zero.

Faults found and fixed (replayed from the log, installed, not yet heard):

- The gear fighter list scrolls: 17 rows for 38 fighters. While scrolling only the changed field was said ("4", "1", "JOKER"), and the count was "of 17". Now "THE FLASH, GEAR 2, level 4, new, 20 of 38".
  Length and start come from the game's own scroll bar, `TweenScrollBar (from, to)` in percent.
- Credits of a box were said twice, before and after the first piece of gear. Now once, after it.
- "HOLD TO DECODE" could come just before the name of the box and be cut off. Now always after it.
- Shaders: "PRICE: 4,000 SOURCE CRYSTALS, you have 2,600" instead of "2,600 / 4,000"; "X GET MORE SOURCE CRYSTALS" once per visit.
- Places without a shader were silent. The game labels them `Empty`; now "empty".

Open: "Ability, 6 of 9" does not say that nothing is equipped there. `moveDesc` is empty then, but no label says so, and a slot with an ability has not been seen.

## Second tutorial tower, 2026-12-12 19:49 to 20:02 (user: "Check the logs."; still the build with the mother box fixes)

Won: four fights, 361,258 points, all three score goals. Confirmed in the log: event names and requirements, ladder ("AQUAMAN, OPPONENT 1, 1 of 4"), combos, powers, clash ready, winner, rewards; Wonder Woman's blessing once.

Faults found and fixed (replayed from the log, installed, not yet heard):

- Gear after a fight was as jumbled as the mother boxes had been, and said twice. Now "NEW GEAR ACQUIRED", then the card of the piece under the cursor. Gear cards on all other pages use the same order.
- Event results: equal figures were dropped ("PERFECT MATCH" and "CHALLENGES COMPLETED" had none). Now "PERFECT MATCH: 0 x 25,000 pts". The total is said once, when it has stopped counting: "TOTAL POINTS 361,258".
  New: "Goals reached: BRONZE MOTHER BOX, ...", from the goal lines that lit up (`Activate`).
- "W EQUIP CURRENT GEAR PIECE" with a pad in hand. The game had put in keyboard keys once ([Y] became `vk57`), and the mod kept that after the pad was used again. It now forgets them.
- Move list: the kind of moves comes before the move, and the count is that of the whole list ("1 of 31", headings included) instead of the rows on the screen. Rows that change while scrolling are read whole.
- Unlocks: "10,000 CREDITS" without a second "CREDITS"; no stray "STRENGTH, ABILITY, DEFENSE, HEALTH".

Not seen yet: scrolling in the move list, comparing gear with B, opening the card with X.

## Crash, 2026-12-12 20:47:34 (user: "I think we just encountered a crash.")

Build 90d9121, 38 minutes into the session, in the fight after JOKER in the third tutorial tower. Cause: **not known**.

- Established: the log ends inside the fight, about 20 ms after a hit for 52.85. At the same moment the game created `Injustice2.dmp` with 0 bytes. Its
  handler for unhandled exceptions (0x1422DFD60) writes that file, so it was a fault inside the process. `MiniDumpWriteDump` wrote nothing under Proton.
- The system log has no graphics error, no lack of memory and no killed process around that time. Peak memory of the game: 7.5 GB.
- Checked in the mod: the whole session replayed through the reader with address and undefined-behaviour checks, no error; `Contact` has 12 arguments in all
  four callers, as hooked; all reads of game memory are guarded. The hooks, the sound and the speech thread cannot be replayed, so the mod is not ruled out.
- New: `src/crash_log.cpp` adds each fault to `InjusticeAccess/injustice-access.crash.txt`: code, module and offset, registers, callers on the stack. The file
  exists only after a fault. A fault that the game handles itself is written too; the last one before the log ends counts. Tested with a program that breaks on
  purpose (`tests/crash_log_test.cpp`, run under Proton); not yet seen in the game.
- Next: after the next crash, read that file. `dinput8.dll+X` or `prism` in it points to the mod; only `Injustice2.exe`, the graphics driver or Wine files point away from it.
  Keep the DLL of each installed build in `private/builds/` so that offsets can be resolved.

## First online match, and the own side found by itself, 2026-12-13 (user: "Check logs. Also, can we have automatic player positioning?")

09:27 to 09:34, build c8ff12c: no crash, no crash file. One player match, lost. The user was player 2 (level 7 BATMAN, right; "Win 5 PLAYER MATCHES" stayed 0/5), the
mod was set to player 1, so in that match everything "yours" was the opponent's: health, combos, meter, power, hit sounds, sides.

- Request approved by asking for it: the side is found automatically. Setting "Your side": Automatic (standard), Player 1, Player 2; key `Side`. The old key `Player` is
  ignored, because it was saved without a choice. Evidence: "Whose fighter" in engine-findings.md. When both or neither fighter has a controller here, it stays player 1.
- Known side: fighter select says "You, BATMAN" and "Opponent, BLACK CANARY". Online the other cursor no longer interrupts and is read when it rests.
- "MATCH FOUND" now ends with the opponent's level, the figures of the page, ping, and Wi-Fi or LAN. The opponent's rewards start with "Opponent:".
- Putting on gear said "6" (the level); now "Trained LW 2009 Precision Armor, equipped".

- Gear list (user, same day: "announce what part of the body you're customizing? Head, stuff like that. And then the skin"): each place starts with the game's own
  label beside the character, "Head", "Torso", "Arms", "Legs", "Utility Belt" (the fifth differs by fighter). The eighth has no label there; it is called "Shader", as on
  the gear cards. Replayed from two logs, not yet heard.

Confirmed the same day, log of the next session: offline `slots 0 -1, here 1 0, own side 1` (the computer's fighter has no slot), online `slots 0 8, here 1 0, online 1,
own side 1`. Playing as the second player with the automatic side has not been seen yet.

## First launch, tutorials, practice, move list, pop-ups, 2026-12-13 (user: "Do one final pass"; "Yep, go ahead. Use as many subagents as needed.")

Four agents read the files and the program, one area each; their main claims were checked and everything was written and tested here. **Tests use invented event orders
where no log has the screen**: the licence, tutorials, practice mode and an opened move list have never been seen running with this build. Reader tests pass, the 17 hook sites
match, installed 2026-12-13. Saved sessions replayed: the only changes are those listed here.

- **Licence** (`src/document.cpp`, since 2026-12-13 with the shared `injustice1/src/paged_document.cpp`): texts were cut at 8192 letters without a word; the limit is now a million, logged when reached. The document is read in parts of a few
  sentences, "Part 1 of 40". A push of the right stick goes to the next or previous part, F3 reads on to the end. A document sent as a picture is named as such.
- **Tutorials and combo lessons** (`src/lessons.cpp`): the steps with their buttons ("3 steps: 1, X. 2, X. 3, Down, Toward, X"), each result with its step, "Correct" on every
  success, tasks with "complete, 1 of 3", the extra hint, arrows to parts of the display, the same instruction again in full. Holding Select repeats the instruction that stands.
  Lists: "complete" or "not complete", "trial", reward. Story choices between two fighters.
- **Directions**: `[TowardsLeft]` was called Left; the game draws an arrow to the right for it. Now "Toward" where the text said so, else the direction drawn.
- **Practice** (`src/practice.cpp`): only the open page's title; "Recording", "Playing", "Stopped"; frame data when it is switched on in the game, also in the Select status.
- **Move list** (`src/move_list.cpp`): heading when it changes, the move a variant belongs to, then type, start-up, damage and so on; no more text of another move in a reused
  row; rows that change under the cursor; tagging. F3 in a fight reads the tagged moves. The pause menu's "MOVE HIGHLIGHTS" are read.
- **Others**: loading screen tips (silent in every log so far), the same reward twice, price with unit in message boxes, back on the line after a box closes, completed daily
  challenges, modifiers in the pause menu, explanation with each audio preset and each button setting, network status.

Known and left: no word for the reset of positions in practice (no text exists; Select may be the game's button for it, not checked); kind of hit (high, low) from the practice
display; an action that loses its button when another one takes it; texts of the controller picture on loading screens (their buttons are only drawn); row names of the network status.

## Only the running game can tell

1. Whether the events after the title come as expected; the log in `InjusticeAccess/injustice-access.log` shows every text, label and call.
2. Answered 2026-12-12: round state, flags, health and meter, see the second session.
3. Hits and blocks: answered, they arrive rightly. Still open: distances for "close" and "far" (they are Injustice 1's).
4. Whether `SetHealth` is called while paused. If so, F2 wrongly says "Pause the fight first" there.
5. Whether Select, F2 and F3 do something in the game already.
6. How it behaves in online play. No known anti-cheat is in the folder; the policy of the servers is unknown.

## Next

Needs the user: lessons 19 to 23 of the test plan. The licence only comes up without a save; a fresh profile for it needs the user's yes, the save stays untouched.

The user plays through [test-plan.md](test-plan.md); then read the log and correct the table.
