// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <string>

#include "fight_cues.h"

// Reads the fighters out of Injustice 2. Structures and evidence: "Fighters" in
// docs/engine-findings.md.
namespace ija {

struct FightRead {
    FightView view;
    uint32_t state = 0, round = 0, flags = 0;  // for the log; flag 4 lets fighters lose health
    uintptr_t fighter[2] = {};
    float health[2] = {-1, -1};       // part of a full bar; below 0 when it made no sense
    float meter[2] = {-1, -1};        // 0 to 1, four bars; for the log only
};

FightRead read_fight();
std::string describe(const FightRead& read);
// Injustice 2's numbering of attacks, see "Attack kind" in docs/engine-findings.md.
AttackKind attack_kind_2(uint32_t game_kind);

}
