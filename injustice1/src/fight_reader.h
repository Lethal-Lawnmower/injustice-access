// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <string>

#include "fight_cues.h"

// Reads the fighters out of the game. Structures and evidence: "Fighters" in
// docs/engine-findings.md.
namespace ija {

struct FightRead {
    FightView view;
    uint32_t mode = 0, round = 0;   // the game's match mode and round state, for the log
    uintptr_t fighter[2] = {};
};

FightRead read_fight();
std::string describe(const FightRead& read);

}
