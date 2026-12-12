// SPDX-License-Identifier: GPL-3.0-only
#include "fight_reader.h"

#include <cmath>
#include <cstdio>

#include "memory.h"

namespace ija {
namespace {

constexpr uintptr_t kGame = 0x33FC6F4;
constexpr uintptr_t kPlayers = 0x384, kPlayerCount = 0x388, kRoundState = 0x398, kMatchMode = 0x39C;
constexpr uintptr_t kInfoFighter = 0x0C, kInfoSerial = 0x10;
constexpr uintptr_t kObjectSerial = 0x04, kFighterActor = 0x10, kActorLocation = 0xE4;
constexpr uintptr_t kArenaLeftEnd = 0x33FC8DC, kArenaAxis = 0x33FC904, kArenaSet = 0x33FC8D0;
constexpr uintptr_t kLeftLimit = 0x33FC8F4, kRightLimit = 0x33FC8FC;
constexpr uint32_t kRoundLive = 8;

}  // namespace

FightRead read_fight() {
    FightRead out;
    const uintptr_t slide = game_slide(), game = read_pointer(kGame + slide);
    if (!game) return out;
    out.mode = static_cast<uint32_t>(read_pointer(game + kMatchMode));
    out.round = static_cast<uint32_t>(read_pointer(game + kRoundState));
    const uintptr_t players = read_pointer(game + kPlayers);
    if (!players || read_pointer(game + kPlayerCount) < 2) return out;

    uint8_t arena_set = 0;
    float origin[3], axis[3];
    if (!read_bytes(kArenaSet + slide, &arena_set, 1) || !arena_set || !read_bytes(kArenaLeftEnd + slide, origin, sizeof origin) ||
        !read_bytes(kArenaAxis + slide, axis, sizeof axis) || !read_bytes(kLeftLimit + slide, &out.view.left, 4) ||
        !read_bytes(kRightLimit + slide, &out.view.right, 4))
        return out;

    for (int i = 0; i < 2; ++i) {
        const uintptr_t info = read_pointer(players + 4 * i), fighter = info ? read_pointer(info + kInfoFighter) : 0;
        if (!fighter) return out;
        const uint32_t serial = static_cast<uint32_t>(read_pointer(info + kInfoSerial));
        if (serial == 0xFFFFFFFF || read_pointer(fighter + kObjectSerial) != serial) return out;
        float at[3];
        const uintptr_t actor = read_pointer(fighter + kFighterActor);
        if (!actor || !read_bytes(actor + kActorLocation, at, sizeof at)) return out;
        out.fighter[i] = fighter;
        out.view.x[i] = (at[0] - origin[0]) * axis[0] + (at[1] - origin[1]) * axis[1] + (at[2] - origin[2]) * axis[2];
        out.view.height[i] = at[2];
        if (!std::isfinite(out.view.x[i]) || std::fabs(out.view.x[i]) > 100000) return out;
    }
    // Entrances are part of the round; a fighter not yet there is parked far below.
    const bool present = out.view.height[0] > -1000 && out.view.height[1] > -1000;
    out.view.live = out.round == kRoundLive && present && out.view.left < out.view.right;
    return out;
}

std::string describe(const FightRead& read) {
    char line[200];
    std::snprintf(line, sizeof line, "mode %u round %u live %d x %.0f %.0f height %.0f %.0f limits %.0f %.0f", (unsigned)read.mode, (unsigned)read.round,
                  read.view.live, read.view.x[0], read.view.x[1], read.view.height[0], read.view.height[1], read.view.left, read.view.right);
    return line;
}

}  // namespace ija
