// SPDX-License-Identifier: GPL-3.0-only
#pragma once
namespace ija {

// What the player wants to hear in a fight. Both games' readers use it.
struct SpeechOptions {
    bool fight_messages = true;  // "Wakeup Attack", "First Hit" and the like
    bool clashes = true;         // the betting in a clash, and when a clash is possible
    int player = 1;              // whose buttons are read in a clash: 1 left, 2 right
    bool meter = true;           // own meter bars filling up, and either super being ready
    bool combos = true;          // hit count and damage when a combo ends
    bool health_steps = false;   // health in words at every quarter of a bar
    bool position = true;        // where the opponent stands, on the speech button
};

}
