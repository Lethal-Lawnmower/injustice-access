# How buu420's fighting-game mods work

Read on 2026-12-12 from the public repositories at github.com/buu420: READMEs, the cue code of
Radar Clash and Soul Guide, and the combat design document of Fighting Chance. Other sources were
only searched, not read in full. What is stated here is what those files say; none of the mods was run.

| Mod | Game | Revision | Licence |
|---|---|---|---|
| Echo Stone | Marvel vs. Capcom: Infinite | dcc4ed2 | GPL-3.0 |
| Fighting Chance | Ultra Street Fighter IV | 028b079 | GPL-3.0 |
| Radar Clash | Marvel vs. Capcom Fighting Collection | 42fa06b | GPL-3.0 |
| Soul Guide | Soulcalibur VI | bc887b0 | GPL-3.0 |

**No code was copied.** Copying any would put GPL-3.0 obligations on this project, which has no licence yet.

## The shared design

- **One distance beep.** 800 Hz, 80 ms. Only its speed changes: 150 ms between beeps when close, 1500 ms
  when far. The scale is the fighters' distance when the round opens, not attack reach. Centred in
  Radar Clash, Echo Stone and Fighting Chance; panned toward the opponent in Soul Guide.
- **Sides in words**: "left side" / "right side" for your own fighter, only after the change has settled
  (125 ms in Soul Guide, two samples in Radar Clash).
- **Health in words** at each ten percent (Echo Stone, Radar Clash, Soul Guide); Fighting Chance combines rapid damage.
- **Meter in words** when a stock or a super becomes ready.
- **Silence** in menus, on pause, when the game loses focus and when readings are stale.
- **Keys**: F5 tracked player, F6 beep, F7 status, F8 repeat, F9 sides (Fighting Chance differs). Reset at each start.
- Screen-reader menus through Prism, move lists, and a check of the game build before hooking.
- Beyond fights: recorded descriptions of movies in Echo Stone and Soul Guide.

None of their READMEs mentions sounds for hit height, throws or the arena's edge.

## What was taken over (ideas only)

| Idea | Here |
|---|---|
| Silence on pause and lost focus | Always |
| 800 Hz, 80 ms beep, 150 to 1500 ms | Distance sound; panned to the opponent; slowest at twice the opening distance |
| Side in words | Setting "Say the new side", off at first; names the opponent's side, like the Select button |
| Health in words | Setting "Health in words", off at first; every quarter of a bar, after the combo |

Not taken over: F-key toggles (our settings menu does this, saved, and from the pad).
Radar Clash also stops combat cues online. Whether this mod should is open for the user.
