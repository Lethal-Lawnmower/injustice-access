// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <array>
#include <string>

namespace ija {

// In the game's own order, see "Currency" in docs/engine-findings.md.
struct Wallet { std::array<int, 4> amount{}; };  // credits, source crystals, regen tokens, guild credits

// Calls a function of the game, so only from the thread that runs its menus.
bool read_wallet(Wallet& out);

// "45,478 CREDITS, 2,700 SOURCE CRYSTALS, 4 REGEN TOKENS, 0 GUILD CREDITS"
inline std::wstring wallet_text(const Wallet& wallet) {
    static constexpr const wchar_t* kNames[] = {L" CREDITS", L" SOURCE CRYSTALS", L" REGEN TOKENS", L" GUILD CREDITS"};
    std::wstring out;
    for (size_t i = 0; i < wallet.amount.size(); ++i) {
        std::wstring digits = std::to_wstring(wallet.amount[i]);
        for (int at = static_cast<int>(digits.size()) - 3; at > 0; at -= 3) digits.insert(at, 1, L',');
        out += (out.empty() ? L"" : L", ") + digits + kNames[i];
    }
    return out;
}

}
