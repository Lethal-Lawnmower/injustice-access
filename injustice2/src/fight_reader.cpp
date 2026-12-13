// SPDX-License-Identifier: GPL-3.0-only
#include "fight_reader.h"

#include <cmath>
#include <cstdio>

#include "memory.h"

namespace ija {
namespace {

constexpr uintptr_t kGame = 0x4186538;
constexpr uintptr_t kFlags = 8, kPlayers = 0x1010, kState = 0x1034, kRoundState = 0x1038;
constexpr uintptr_t kInfoFighter = 0x20, kInfoIndex = 0x28, kInfoSerial = 0x2C, kInfoMeter = 0x334;
constexpr uintptr_t kSerials = 0x43EC270;
constexpr uint32_t kSerialCount = 0x1770;
constexpr uintptr_t kFighterActor = 0x20, kFighterHealth = 0xA44, kActorLocation = 0xF8;
constexpr uintptr_t kArenaLeftEnd = 0x418B7E8, kArenaAxis = 0x418B810;
constexpr uintptr_t kLeftLimit = 0x418B830, kRightLimit = 0x418B834;
constexpr uint32_t kStatePlay = 7;  // GS_PLAY
constexpr uintptr_t kInfoPad = 0x30, kPads = 0x445C730, kPadSize = 0x2B8, kPadLink = 0x10, kPadFlags = 0x18;
constexpr uint32_t kPadCount = 12, kRealPads = 8, kPadOff = 0x400;

uint32_t read_u32(uintptr_t address, uint32_t failed) {
    uint32_t value = 0;
    return read_bytes(address, &value, sizeof value) ? value : failed;
}

}  // namespace

// The same steps as the game's 0xAE4EB0 and 0x16F1350.
Sides read_sides() {
    Sides out;
    const uintptr_t slide = game_slide(), game = read_pointer(slide + kGame);
    for (int i = 0; game && i < 2; ++i) {
        const uintptr_t info = read_pointer(game + kPlayers + 8 * i), pad = info ? read_pointer(info + kInfoPad) : 0;
        const uint32_t slot = pad ? read_u32(pad, kPadCount) : kPadCount;
        if (slot >= kPadCount) continue;
        out.slot[i] = static_cast<int>(slot);
        const uintptr_t entry = slide + kPads + kPadSize * slot;
        if (read_u32(entry + kPadFlags, kPadOff) & kPadOff) continue;
        uint32_t real = read_u32(entry, kPadCount);
        if (real >= kRealPads) {
            const uintptr_t link = read_pointer(entry + kPadLink);
            real = link ? read_u32(link, kPadCount) : kPadCount;
        }
        out.here[i] = real < kRealPads;
    }
    return out;
}

FightRead read_fight() {
    FightRead out;
    const uintptr_t slide = game_slide(), game = read_pointer(slide + kGame);
    if (!game) return out;
    out.flags = read_u32(game + kFlags, 0);
    out.state = read_u32(game + kState, 0);
    out.round = read_u32(game + kRoundState, 0);
    if (out.state != kStatePlay) return out;

    for (int i = 0; i < 2; ++i) {
        const uintptr_t info = read_pointer(game + kPlayers + 8 * i), fighter = info ? read_pointer(info + kInfoFighter) : 0;
        const uint32_t index = info ? read_u32(info + kInfoIndex, kSerialCount) : kSerialCount;
        if (!fighter || index >= kSerialCount || read_u32(slide + kSerials + 4 * index, 0) != read_u32(info + kInfoSerial, 1)) return out;
        out.fighter[i] = fighter;
        float value = -1;
        if (read_bytes(fighter + kFighterHealth, &value, sizeof value) && value >= 0 && value <= 1.001f) out.health[i] = value;
        if (read_bytes(info + kInfoMeter, &value, sizeof value) && std::isfinite(value)) out.meter[i] = value;
    }

    float origin[3], axis[3];
    if (!read_bytes(slide + kArenaLeftEnd, origin, sizeof origin) ||
        !read_bytes(slide + kArenaAxis, axis, sizeof axis) || !read_bytes(slide + kLeftLimit, &out.view.left, 4) ||
        !read_bytes(slide + kRightLimit, &out.view.right, 4))
        return out;
    const float length = axis[0] * axis[0] + axis[1] * axis[1] + axis[2] * axis[2];
    bool ok = std::fabs(length - 1) < 0.01f && out.view.left < out.view.right;
    for (int i = 0; i < 2; ++i) {
        float at[3];
        const uintptr_t actor = read_pointer(out.fighter[i] + kFighterActor);
        if (!actor || !read_bytes(actor + kActorLocation, at, sizeof at)) return out;
        out.view.x[i] = (at[0] - origin[0]) * axis[0] + (at[1] - origin[1]) * axis[1] + (at[2] - origin[2]) * axis[2];
        out.view.height[i] = at[2];
        // A fighter outside the arena is parked or still entering.
        ok = ok && std::isfinite(out.view.x[i]) && out.view.x[i] > out.view.left - 500 && out.view.x[i] < out.view.right + 500;
    }
    out.view.live = ok && out.health[0] > 0 && out.health[1] > 0;
    return out;
}

std::string describe(const FightRead& read) {
    char line[260];
    std::snprintf(line, sizeof line, "state %u round %u flags %x live %d x %.0f %.0f height %.0f %.0f limits %.0f %.0f health %.3f %.3f meter %.3f %.3f", (unsigned)read.state,
                  (unsigned)read.round, (unsigned)read.flags, read.view.live, read.view.x[0], read.view.x[1], read.view.height[0], read.view.height[1], read.view.left, read.view.right,
                  read.health[0], read.health[1], read.meter[0], read.meter[1]);
    return line;
}

AttackKind attack_kind_2(uint32_t kind) {
    switch (kind) {
        case 0: return AttackKind::High;
        case 1: case 6: case 7: return AttackKind::Mid;
        case 2: case 4: case 5: return AttackKind::Low;
        case 3: return AttackKind::Overhead;
        default: return kind >= 8 && kind <= 13 ? AttackKind::Unblockable : kind >= 14 && kind <= 21 ? AttackKind::Throw : AttackKind::Unknown;
    }
}

}  // namespace ija
