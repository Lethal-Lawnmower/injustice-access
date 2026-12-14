// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <windows.h>

#include <cwctype>
#include <string>

// Another accessibility mod for this game starts through a Windows registry entry: "Debugger" below the name of the
// game's program makes Windows run that mod's launcher in place of the game. The entry stays when its files are deleted.
namespace ija::other_mod {

inline constexpr wchar_t kKey[] = LR"(SOFTWARE\Microsoft\Windows NT\CurrentVersion\Image File Execution Options\Injustice2.exe)";
inline constexpr wchar_t kValue[] = L"Debugger";
inline constexpr wchar_t kRemover[] = L"Remove Other Mod.exe";
inline constexpr wchar_t kAfterGame[] = L"/after-game";
// Written by the remover when the player wants to keep the other mod; then nobody asks again.
inline constexpr wchar_t kKept[] = L"other-mod-kept.txt";

// Only that mod's launcher counts: a "Debugger" set by anything else is none of our business.
inline bool is_its_launcher(std::wstring command) {
    for (wchar_t& c : command) c = static_cast<wchar_t>(std::towlower(c));
    return command.find(L"injustice2_launcher.exe") != std::wstring::npos;
}

// Reading needs no administrator rights. Mod and remover are 64-bit, so both see the 64-bit registry.
inline bool starts_with_game() {
    wchar_t command[2048];
    DWORD size = sizeof command;
    return RegGetValueW(HKEY_LOCAL_MACHINE, kKey, kValue, RRF_RT_REG_SZ | RRF_RT_REG_EXPAND_SZ | RRF_NOEXPAND, nullptr, command, &size) == ERROR_SUCCESS
        && is_its_launcher(command);
}

// Says that the other mod is there and starts the remover, which waits for the game to close. `folder` is InjusticeAccess.
void warn(const std::wstring& folder);

}  // namespace ija::other_mod
