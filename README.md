# Injustice Access

A screen-reader mod for **Injustice: Gods Among Us Ultimate Edition** on Steam.

This is mostly a personal project. I mainly wanted the menus to read. Everything else is a bonus I decided
to add, in case somebody comes across it.

Audio cues for fights are included. I'm not a fan of them in fighting games, but I tested them to make sure
they work, and they're there if you want them. You can turn each one off.

If you're hesitant about the game, don't buy it. Buy it at your own risk.

## What it does

- Reads menus, settings, message boxes and fighter select through your screen reader.
- In a fight, the Select button reads health, super meter and time. Clashes and combos are spoken.
- Optional sounds for distance, changing sides, attack height and the edge of the arena.
- Its own settings menu: hold Select and press Start, or press F2, in any menu or on the pause menu.

Some screens haven't been tested in the game yet. I play on Linux, through Proton with Orca. On Windows, speech was
checked with NVDA, but nobody has tried the mod in the game there yet. If you do, please
[say how it went](https://github.com/Lethal-Lawnmower/injustice-access/issues).

## Getting it

The easiest way is the [Accessibility Mod Manager](https://github.com/RealAmethyst/AccessibilityModManager): under Sources, add
`lethal-lawnmower`, then install Injustice Access. It is a beta release there for now.

By hand: download the zip from the [releases page](https://github.com/Lethal-Lawnmower/injustice-access/releases) and follow
"Start Here.txt" inside it. On Windows you copy some files into the game folder; on Linux you also set a launch option.

Build steps and details: [injustice1/README.md](injustice1/README.md).

No game files are included. This project isn't connected to the makers of the game. 

## Injustice 2

There is an early version for Injustice 2 as well: Injustice 2 Access, in the same places. Menus, fights, gear and the Multiverse
have been played with it; combo lessons, practice mode, story and the online lobby have not.
Details: [injustice2/README.md](injustice2/README.md).

## Licence

[GNU General Public License, version 3](LICENSE), with a [permission to load the mod into the game](LICENSE-EXCEPTION.md).
Use the code if you like; if you share something built on it, share its source under the same licence.
Third-party parts keep their own licences: [injustice1/third_party/PROVENANCE.md](injustice1/third_party/PROVENANCE.md).
