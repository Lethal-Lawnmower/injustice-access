// SPDX-License-Identifier: GPL-3.0-only
#include "other_mod.h"

#include "log.h"
#include "speech.h"

namespace ija::other_mod {

void warn(const std::wstring& folder) {
    if (!starts_with_game()) return;
    if (GetFileAttributesW((folder + L"\\" + kKept).c_str()) != INVALID_FILE_ATTRIBUTES) {
        log_write("other mod: starts with the game; the player keeps it");
        return;
    }
    const std::wstring remover = folder + L"\\" + kRemover;
    std::wstring command = L"\"" + remover + L"\" " + kAfterGame;
    STARTUPINFOW how{};
    how.cb = sizeof how;
    PROCESS_INFORMATION process{};
    const bool started = CreateProcessW(remover.c_str(), command.data(), nullptr, nullptr, FALSE, 0, nullptr, folder.c_str(), &how, &process);
    log_write("other mod: starts with the game; remover %s (%lu)", started ? "waits for the end of the game" : "not started", started ? 0 : GetLastError());
    if (started) {
        CloseHandle(process.hThread);
        CloseHandle(process.hProcess);
    }
    speech::say(started ? "Another accessibility mod is running too, which can cause problems. When you close the game, you will be asked whether to turn it off."
                        : "Another accessibility mod is running too, which can cause problems. Please uninstall it.", false);
}

}  // namespace ija::other_mod
