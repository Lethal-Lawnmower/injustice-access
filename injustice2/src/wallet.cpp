// SPDX-License-Identifier: GPL-3.0-only
#include "wallet.h"

#include <cstring>

#include "log.h"
#include "memory.h"

namespace ija {
namespace {

constexpr uintptr_t kBalance = 0xB39030;  // int (int controller, int currency)
constexpr uint8_t kBalanceCode[] = {0x48, 0x89, 0x5C, 0x24, 0x10, 0x48, 0x89, 0x6C, 0x24, 0x18, 0x57, 0x48, 0x83, 0xEC, 0x20, 0x48, 0x63, 0xFA, 0xE8};
constexpr uintptr_t kUsers = 0x43DC370;   // the list of users: pointer to an array of pointers, then the count
constexpr uintptr_t kUserHandle = 0, kUserValid = 8, kUserProfile = 0x20, kHandleController = 8;

}  // namespace

bool read_wallet(Wallet& out) {
    const uintptr_t slide = game_slide(), users = read_pointer(slide + kUsers);
    uint8_t code[sizeof kBalanceCode];
    if (!read_bytes(slide + kBalance, code, sizeof code) || memcmp(code, kBalanceCode, sizeof code)) { log_write("currency: unexpected code"); return false; }
    const uintptr_t first = users ? read_pointer(users) : 0;
    uint32_t count = 0;
    if (!first || !read_bytes(users + 8, &count, sizeof count)) { log_write("currency: no user yet"); return false; }
    for (uint32_t i = 0; i < count && i < 8; ++i) {
        const uintptr_t user = read_pointer(first + 8 * i), handle = user ? read_pointer(user + kUserHandle) : 0;
        int controller = -1, valid = -1;
        if (!handle || !read_pointer(user + kUserProfile) || !read_bytes(user + kUserValid, &valid, 4) || valid == -1 ||
            !read_bytes(handle + kHandleController, &controller, 4) || controller < 0) continue;
        bool any = false;
        for (size_t kind = 0; kind < out.amount.size(); ++kind) {
            out.amount[kind] = reinterpret_cast<int (*)(int, int)>(slide + kBalance)(controller, static_cast<int>(kind));
            if (out.amount[kind] < 0) { log_write("currency: kind %d is %d", static_cast<int>(kind), out.amount[kind]); return false; }
            any |= out.amount[kind] > 0;
        }
        // Nothing at all may also mean that the profile has not been loaded.
        if (!any) log_write("currency: all four are 0");
        return any;
    }
    log_write("currency: no signed-in user among %u", count);
    return false;
}

}  // namespace ija
