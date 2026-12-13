# Current state

Updated 2026-12-13.

## Release 0.1.2, 2026-12-13

Approval: the user, 2026-12-13, "Yeah, go ahead and do that." to: check the one-line speech rule, fix what is found, then release 0.1.2 on GitHub and
in the manager's beta channel. Later releases need a new yes.

The rule (item, description and position in one speech call, position last; from another developer, see `../../injustice2/docs/current-state.md`):
everything already was one call, but a description followed the position. Now "MYSTERY, Each match grants a mystery buff..., 7 of 20"
(`UiModel::announce_focus`). Replay of 14 logs: only this order changed. Released with it: the coverage sweep and the story minigames below. None of it was heard in the game.

Published: `v0.1.2` on GitHub and in the beta channel; downloads match the catalog's checksums. 126 model checks, load test, 14 hook sites and the Windows
workflow pass. Next: the user updates through the manager and plays; then read the log with the list "To check in the game" in coverage.md.

## Coverage sweep, 2026-12-13 (user: "do a heavy sweep like we did with Injustice 2")

Every text field of every interface movie compared with the mod: [coverage.md](coverage.md). New: legal lines, account pages and
terms, pop-up titles, counters, clock, lives and prompts of the tutorial and S.T.A.R. Labs, hits in practice, boosts, most online texts.
New files: `src/widgets.cpp`, `src/labels.h`, and `src/paged_document.*`, which Injustice 2 now uses too for its licence text. Model tests
of both games, replay of 14 logs (only wanted additions), both builds, load test and Injustice 2 site test pass.
**Not heard in the game, released as 0.1.2.** Next: the list "To check in the game" there.

## Story minigames, 2026-12-13 (user: "Do a heavy pass on story mode QTE events")

All seven worked out from the files: `story-minigames.md`. Fixed in the source: silent first minigame, repeated buttons,
whole card row, mash prompts, misses. Model tests, replay of the old logs (unchanged output), build and silent load test pass.
**Not heard in the game, released as 0.1.2.** Grundy's aiming game stays inaccessible. Next: the user decides about the options
proposed there; then a story run with the log.

## Summary

The third build ran in the game on 2026-12-12 from 13:26 (log `private/run4.log`): all 11
hooks set, no errors. Settings, hero card, archives, S.T.A.R. Labs mission grid, costumes,
difficulty and arenas all spoke. A fourth build fixes what that log showed and is
installed; it **loads at the next start of the game**. It was checked by replaying that log.

Fixed in the fourth build:

- Table rows dropped numbers that looked like copies (6 losses beside 68 %); rows now
  name their columns: "RANK 2, BATMAN, WINS 13, LOSSES 6, WIN % 68%".
- Story difficulty read all five choices; now only the chosen one, and each change.
- S.T.A.R. Labs and archive descriptions are read complete, not only the changed parts.
- Archives: category name, position, costs, key and card counts; no button help in between.
- Hero card statistics are spoken; scrolling adds only new rows.
- Clashes (requested by the user on 2026-12-12): "Clash available", "Opponent can clash", the
  bets that can be paid with their buttons, role, opponent's bars, "Bet placed", result.
  Built from one logged clash; not yet heard in the game. `Player=2` in the settings file reads
  the right side instead of the left.
- Button help is spoken once per screen, without plain accept and back ("X ALTERNATE SKINS,
  Y OPTIONS, Start HELP").
- Super meter: "Meter 1" to "Meter 3" for the own side, "Super ready" for either. Off with
  `Meter=0`.
- Costume and difficulty lists: title on entry and "2 of 7".

## Verified

| Check | Level |
|---|---|
| Main menu, settings, message boxes, fighter select, arena cursor, pause menu | real game, first build, from the log |
| Third build: settings, hero card, archives (Extras), S.T.A.R. Labs grid, costumes, difficulty, arenas | real game, from the log |
| Fourth build: the same screens | `private/run3.log` and `run4.log` replayed |
| Third build: the same screens, fight messages, combos and results | real log of that session replayed through the new logic (`tests/replay_log.cpp`) |
| Every other screen in the table below | paths from scripts and movies; a few with synthetic tests |
| 11 hook sites match the executable; model tests; silent load test | static and synthetic |

Speech heard: confirmed by the user on 2026-12-12 for the first build.

## Approvals

- 2026-12-12, user: build a full screen-reader mod; Injustice 1 first, Injustice 2 later.
- 2026-12-12, user ("Go ahead and deploy"): install into the Injustice 1 folder, one Steam
  restart to set this game's launch option, start the game. Boundary stated to the user:
  no button presses are sent. Done; Steam's old settings are in
  `private/localconfig-before-20261212.vdf` (private; do not restore it over newer ones).
- 2026-12-12, user: check the logs, then one extensive reverse engineering session to
  cover as much as possible in one go. Done; the result is the third build.
- 2026-12-12, user ("go ahead and deploy the new build"): third build deployed; the user closed
  the game and the agent started it through Steam. No button presses sent.
- Not yet given: sending input, licence, GitHub, publishing.

## Defaults chosen by the agent, open for the user to change

- Fight: messages such as First Hit and Wakeup Attack, and finished combos, are spoken
  with the player in front. Both can be turned off in `InjusticeAccess/injustice-access.ini`.
  Timer, health and super meter are not spoken.
- Subtitles are not spoken, because the same lines have voice acting.

## Next steps

1. User restarts the game (fourth build) and reports what is silent, wrong or too much.
2. Read the new log, replay it, and correct paths that differ from the scripts. Most
   likely to need it: ladders, archives, S.T.A.R. Labs, story button prompts, online. Still unseen: S.T.A.R. Labs missions
   themselves, full move list, other archive categories.
3. Repeat key, health/meter readout key and button-help key: needs the user's choice of keys.
4. Per-frame hook for `GetVariable`, so texts fixed inside movies are readable.

The Ghidra import ran out of memory twice (2 GB, then 9 GB) and is not needed for this; see
`private/ghidra/import.log`.

## Audit before the fifth deployment (2026-12-12)

Method: both session logs replayed; every focus label without speech and every text never
spoken was listed.

- No cursor movement was silent. Never opened in the game, so unchecked: controller setup,
  audio settings, and gameplay rows 3 to 7 (same rule as rows 1 and 2).
- Still silent on purpose: timer, interactive object prompt (about 45 times in one fight),
  quick move reference on the pause menu, WB ID pages loaded in the background.
- The game's "ACCESSIBILTY MODE" (Gameplay settings, row 6, off in this profile) is its own
  sound cue for interactive objects; see "Interaction sound cues" in the engine findings. The
  user asked for such a cue on 2026-12-12 and switched the mode on that day. Decision: use the game's, add no second sound unless
  the user finds it missing or unsuitable. Whether it was heard is not yet reported.
- Health on demand: see the speech button below.

## Coverage

"Log" = checked against a real session. "Built" = implemented from scripts and movies,
not seen in the game.

| Area | Spoken | State |
|---|---|---|
| Main menu, pause menu, menu after a fight | item, "new", position, questions | Log |
| Settings | name, value or slider percentage | Log |
| Message boxes | message, answers and their buttons | Log |
| Fighter select; costume and difficulty lists | fighter, "selected", player 2; list title, item, position | Log |
| Arena select | arena, area; interactive objects and transitions on/off | Log; options Built |
| Fight display, results | messages, combos; winner, XP lines | Log |
| Clashes | availability, bets, result | Built from one logged clash |
| Move list | name, notation, starred; details when their box is open | Built |
| Practice and AI options, controller setup | name, value | Built |
| Unlocks, level up, content pop-ups | title and visible lines | Built |
| Ladders | ladder, description; opponent and stage texts; stats | Built |
| S.T.A.R. Labs | mission text, objectives, total stars | Log |
| S.T.A.R. Labs during a mission | hints, objectives, results | Built |
| Story | pause menu and fights | Log |
| Story | chapter select, titles, button prompts, minigames except aiming at Grundy | Built |
| Hero card | menu, pictures, history table, statistics | Log |
| Archives | category, item, cost, position | Log for Extras, else Built |
| Store | item, description, price | Built |
| Online lists, rooms, pop-ups, WB ID | row, columns, labels | Built |
| Legal lines, terms, practice damage, mission counters, clock and lives, online popups and King of the Hill | see `coverage.md` | Built |
| Subtitles, credits | - | not spoken |

## User decision, 2026-12-12: speech button

The controller's Select (Back) button is for repeat, health and similar readouts, "kind of like
Street Fighter 6". This replaces the F1/F2 proposal. Confirmed working in the
game by the log of 2026-12-12 (`private/run5.log`): a press in a fight reads both sides' health and meter and the time; in menus,
on pause and after the fight it repeats the last speech; holding it for half a second always
repeats. The short press / hold split is the agent's proposal, open to the user's correction.
The game still receives the button. What it does with Select in practice mode is unchecked.

## Session of 2026-12-12, 14:01 (`private/run5.log`)

Fifth build, one fight (Scorpion against Batman, won), settings, move list, level-up.

- Worked: 12 hooks, Select in the fight (4 presses, raw frames and speech agree), meter,
  audio/video/gameplay settings, save question, level-up and unlocks. No clash took place.
- Fixed in the sixth build, checked by replaying the log, not yet run in the game:
  move list repeated its button help on every move, read empty labels, skipped the first move,
  never named the sections, and was silent about data equal to the move before; unlocks now
  name the item before the condition.
- The game uses Select in the move list itself ("Show/Hide In-Game"). A press there does that
  and repeats the last speech. User to decide if that is a problem.

## Second fight of that session (`private/run6.log`)

- Bug found: Select read health and time of the previous fight, because the game never closes
  the old fight display and the mod took whichever had the highest address. The meter was right.
  Fixed in the sixth build (the newest display counts), with a test; not yet run in the game.
- First clash with speech: "Clash! No meter. Attacking. Opponent has 4", 80 ms after it opened,
  then "Player 2, CLASH SUCCESS, 15% Health Regen". Betting with own meter is still unseen live.
- Slider percentages in all settings were reversed (reported by the user). Fixed in the seventh
  build from the game's saved values; not yet run in the game.

Research on fight audio (2026-12-12): `docs/research-fight-audio.md`. Approved and built later the same day, see below.

## Approval, 2026-12-12: fight audio and settings menu

The user approved extensive reverse engineering and building as much of the fight-audio
recommendation (`docs/research-fight-audio.md`) as is best for the game, and two subagents to
research a native, visible accessibility settings menu inside the game. Boundaries: original game
files stay unchanged, no gameplay input is sent, nothing is published.

## Session of 2026-12-12, 14:05 (`private/run9.log`)

- Confirmed live: setting percentages, S.T.A.R. Labs missions, a clash with bets, Select in the
  current fight (frames and speech agree).
- Fixed in the eighth build, checked by replaying this log: "MISSION UNSUCCESSFUL" was spoken when
  a mission started; "Challenge Complete" was not spoken; a tied clash was given to player 2;
  the demo fight after the title screen talked.
- Select also opens the game's own mission details in a mission; they are read after the status.

## Eighth build, 2026-12-12: fight sounds and settings menu

Run once, see the ninth build below. Checked before: model tests, sound rules, menu tests, 14 hook sites
against the exe, load test, sound output under Proton with silent samples.

- `fight_reader`: both fighters, arena limits, match mode and round state from game memory.
- `fight_cues`, `tones`, `audio`: side switch, hit height, arena edge, distance (off at first).
  Cues only while the round state is 8. Positions, modes and contacts are logged.
- Select in a fight now starts with the opponent's side and distance.
- Settings menu drawn by the mod (`settings_menu`, `overlay`): hold Select and press Start, or F2;
  in menus and on the pause menu, refused in a running fight. Changes apply at once and are saved on
  closing. While it is open the game sees a pad at rest and no key presses.
- Agent's choices, open for the user: the opening buttons, default volumes, hit height only for
  attacks on you, distance sound off.

To check with the next log: the distance words and the edge limits in `fight_cues.cpp` are
estimates; that low positions are on the left of the screen (proven from the input code only);
`contact` lines against what happened; that the menu shows, opens and closes, and that no button sticks.

## Settings menu inside the game's own screens: next stage

`docs/menu-native-findings.md`: feasible by patching the loaded MainMenu script, so that Settings gets
a sixth entry. Static evidence only; a mistake crashes the main menu, so it needs staged tests in
the game, each with an ini switch. The drawn menu (`docs/menu-overlay-findings.md`) stays either way: the
native page could not be opened from pause.

A load test failure (exit 53) on this date came from a full `/tmp` quota, not from the mod; set `TMPDIR`
to a folder on another drive.

## Ninth build, 2026-12-12: silence on pause, ideas from buu420's mods

User request: fight sounds must stop in the pause menu; look at how buu420 builds fighting-game mods
(`docs/research-buu420-fighting-mods.md`).

Seen in `private/run10.log` (eighth build): the settings menu opened, spoke and saved twice; all sound
outputs opened; contacts were logged. The cause of the pause bug: the round state stays 8 and the
positions stay readable while the game is paused.

- Fight sounds stop, including one already playing, when `ui_s_MainMenu` opens over a fight or a menu item is
  spoken. They return when the fighters move or a hit lands after standing still. If the fight never
  stops behind the menu they return after 3 seconds. Combo, message and health speech still waiting is dropped.
- Also silent while another program is in front (`WM_ACTIVATEAPP`).
- Distance beep changed to 800 Hz, 80 ms, 150 to 1500 ms. It no longer rises in pitch.
- New settings, off at first: "Say the new side" (`SideSpoken`), "Health in words" (`HealthSteps`).
- Distance words, beep scale and edge limits recalibrated from run 10: rounds open 250 apart, attacks
  touched at 54 to 195.
- No sounds while a fighter is not in the arena yet (height -40000 during entrances).

Installed while the game was running, so it takes effect at the next start. **Not yet run in the game.**
Checked: model, sound-rule and menu tests, replay of run 10 (the combo spoken over the pause menu is gone),
14 hook sites, load test. Next log: look for "fight sounds paused" / "fight sounds on" around each pause,
and "window in the background".

## Tenth build, 2026-12-12: silence in super moves and the win pose

User: the sounds must also stop during supers and the final scene; "overall, looks good".
The user switched on both new settings (side and health in words).

- `private/run11.log` (ninth build): the pause worked live, five pauses each with "paused" and "on".
- The round state stays 8 in these scenes too. The display shows them: the super meter movies play `showAnim`
  BuildOff / BuildOn around a super move; a clash starts with `clash` BuildOn and ends with the fight display's BuildOn;
  the win pose starts with `ui_i_Stats` WinAnim BuildOn and has no end.
- `UiModel::in_scene()` follows that, plus the entrance before the display appears and a knockout (both bars empty).
  A clock step 1.5 s after a scene began ends it, in case the display never returns.
- In a scene: no fight sounds, no side in words, no position on Select; health in words waits until it is over.
  If the fighters changed sides in the scene, the side sound is heard after it.

Checked: tests, replay of runs 4, 8, 9, 10 and 11 (scenes match the logged supers, clashes and wins), 14 sites, load test.
**Not yet run in the game.** Next log: "fight scene starts" / "fight scene ends".

## GitHub and the project note, 2026-12-12

- User: note that this is a personal project for their own use, that people buy the game at their own discretion,
  and that they do not normally want audio cues. Added to the README.
- User asked whether to upload to GitHub. Recommended: yes, as a private repository. **Not yet approved; nothing
  created or uploaded.**
- Looked at the file list and searched for personal data: no game files outside the ignored `private/`; the only
  machine path is the game folder in `CLAUDE.md`. Before any upload: move that path out, check where
  `third_party/prism/wine` came from, read the docs once for game text. Before going public: choose a licence.

## Publication and licence, 2026-12-12

- User: the repository can be public. Others may use the code as long as their derived project is open source.
- Recommended: GPL-3.0-or-later, which matches that wish for anything distributed. Superseded by the decision below.
- Bundled parts are compatible: MinHook BSD 2-clause; Prism MPL-2.0, whose files do not carry the
  "Incompatible With Secondary Licenses" notice in the copies here. Its notices must stay.
- Suggested addition: an explicit permission (GPL section 7) to load the mod into the game, which is not open source.
- **Decision, user, 2026-12-12: GPL version 3, public repository, no game assets.** Recorded as GPL-3.0-only, because "or later" was
  not put to the user. First commit made locally. The ready-built Prism files are left out until rebuilt.
- 2026-12-12, user: approved the README change, the first commit and the GitHub command-line tool, then the public repository.
  A release follows after that. The landing page uses the user's own words, lightly edited.

## Repository, 2026-12-12

Public: <https://github.com/Lethal-Lawnmower/injustice-access>, branch `main`, GPL-3.0, created with the user's approval.

Next, also requested by the user: a release. Needed first:

1. Rebuild `prism.dll` and the Orca bridge from one clean Prism revision, and publish the bridge's source with it.
2. Try the tenth build in the game: pause, a super, a clash, the end of a match.
3. A package with install steps that do not need the source tree.

## Clean Prism for the release, 2026-12-12

- Prism 0.18.4 has the Orca1 support that used to be a local change. `prism.dll` and the bridge are now built from that tag,
  Orca only: no speech on Windows with these files.
- The first bridge crashed inside libdbus: 32-bit Windows code aligns the stack to 4 bytes. Fixed with
  `-mincoming-stack-boundary=2`. Link-time optimization crashed the compiler, so it is off.
- `tests/run_speech_test.sh`: the mod's greeting reached a stand-in for Orca on a private D-Bus under Proton Experimental.
  **Not yet heard through the real Orca in the game.** The old files are in `private/prism-0.18.3-before`.
- Installed in the game folder together with the tenth build. Package: `tools/make_release.py`, steps in `docs/start-here.txt`.
- Not published. Waiting for the user's test of this build: speech at all, pause, a super, the end of a match.

## Windows support, 2026-12-12

- User asked why the release was Linux only and approved adding Windows before publishing.
- `.github/workflows/windows.yml` builds 32-bit Prism with Microsoft's tools and all its speech backends, builds and tests the
  mod, then loads it on Windows beside the real NVDA 2026.3.2. NVDA's log shows it speaking the mod's greeting.
- The same `prism.dll` passed the stand-in Orca test three times under Proton, so one package serves both systems.
  It is installed in the game folder with the tenth build.
- The package is now one folder to copy; on Windows no launch option.
- **Not established**: anything in the game on Windows; (corrected on 2026-12-12: Steam offers "Launch", the game itself, and
  "Launcher"; the launcher window does not have to open first); JAWS and Windows voices.
- Not published. Waiting for the user's test in the game.

## Release 0.1.0, 2026-12-12

- User, after playing the release files in the game: "Looks good". Taken as the answer to "say publish it if it all sounds right".
- `private/run12.log`: Prism 0.18.4 through Orca, 14 sites, one full fight; sounds off in the pause and after the win; no
  errors. No super or clash happened in that log, so silence during a super is still checked by replay only.
- Published as an early release (pre-release): <https://github.com/Lethal-Lawnmower/injustice-access/releases/tag/v0.1.0>
- Next: reports from Windows players; the "Not yet checked" screens; a native Accessibility entry in the game's Settings.

## First ladder in the game, 2026-12-12 (after release 0.1.0)

Log: `private/run13.log`; "Mystery" ladder as Scorpion, six opponents beaten, stopped at the seventh (Solomon Grundy). The user
finds ladders too long for now, so do not ask for a whole one.

- Worked: every ladder's name and description, fighter choice, the fight, a clash, the XP list, sounds off in the pause.
- Found: "OPPONENT 1: ZOD" was shown but never spoken. The game opens the movie as `ui_ps_ladder`, the table said
  `ui_ps_Ladder`. Names are now compared without regard to capitals. All other names seen in logs already matched.
- Added: place in the ladder list ("7 of 20").
- Found: "Bet placed" has never been spoken in any live log, though the replay speaks it. Likely cause, not proven: the clash
  display changes so often that the wait for a pause never ended, and the log leaves such repeats out. A bet no longer waits for that.
- Model test (with both cases) passes; replays of runs 4 and 6 to 12 are unchanged. Installed after the game was closed; not yet
  heard in the game.
- A super ended the last round against The Flash: the scene began with it and lasted until the next fight, so the silence during
  supers is now seen in a live log. Replay of the whole session: all seven opponents and all three clash bets are spoken.
- Not checked: a locked ladder (all 20 are open here), ladder endings and their statistics.
- The fixes are not in release 0.1.0; a 0.1.1 needs the user's test and approval.

## Release 0.1.1 and the mod manager, 2026-12-12

- User: "we can do the GitHub release, but I want to use the accessibility mod manager while I'm testing", pointing to the
  Bejeweled 3 notes. Taken as approval for a 0.1.1 test release on GitHub and a `beta` entry in their catalog.
- `private/run14.log`: positions in the ladder list are spoken in the game ("SURVIVOR, 5 of 20").
- Packages and steps: [mod-manager.md](mod-manager.md). Both pass `amm-author package validate`; the manager's launcher
  set the right variables on a pretend game folder. Installing through the manager is the user's test and still open.
- Before that test: remove the hand-installed files (`tools/install_linux.py GAME_DIR --uninstall`, keeps changed settings) and
  the old launch option, with the game and Steam closed.
- Corrected: the notes of 0.1.0 said the launcher window opens first on Windows. That was an assumption.
- Published: GitHub release v0.1.1 and the catalog entry (catalog commit 7d27d87); public files match their hashes.

### Paused, 2026-12-12 about 16:10

- User: "close it. I can't test right now, so that's all I can do for now." The game and Steam were closed for them.
- `private/run14.log`: "OPPONENT 1: LEX LUTHOR" was spoken, so both ladder fixes are confirmed in the game ("Towers looks good").
  "Bet placed" is still unproven in a real clash.
- The hand install and the old launch option are removed, so **the game has no mod until it is installed through the manager**. The
  user's `injustice-access.ini` and the logs stay. Back to the hand install: `tools/install_linux.py GAME_DIR` plus the launch option.
- **Next**: with Steam closed, the user installs 0.1.1 (beta) in the manager; then read `injustice-access.log`.
- Open offer: X on the ladder list spins through about twelve ladders in a second; stay quiet and read only the last one.
- To check: leaderboards speak the title and column names; whether there were rows to read is unknown.

### Manager description, 2026-12-12

- User asked for a professional description in the manager, to see it first, then: "keep it a little more concise, but yes".
  The shortened text was published in the catalog; the release itself is unchanged.
- User was surprised that 0.1.1 was already in the manager. Ask plainly before every publication, also of test builds.

## Manager install confirmed, Windows package checked, 2026-12-12

- User: "Installed perfectly. Looks great." The installed files equal the Proton package; 14 hooks, speech through Orca.
- `.github/workflows/check-release.yml` (run 49045349341) installs the published 0.1.1 Windows package under
  `C:\Program Files (x86)\Steam\...`, scans it and loads it: Microsoft Defender found no threats, the files equal the hand-install zip,
  the real NVDA spoke both lines, and without any speech the stand-in still runs normally. Run it for every release.
- Channels: the manager defaults to `stable`, but its source (v2.0.14) switches to beta when a game has nothing else, so the mod
  is visible. Its update notice looks only at the default channel, so people on `stable` may not be told about beta updates.
- Still open on Windows: the game itself, JAWS, Windows voices, and the manager's own install.
- Known weakness: speech is chosen once, when the game starts. A screen reader started later is not picked up. Proposed for the
  next version: keep looking until one is found.
