// SPDX-License-Identifier: GPL-3.0-only
// "Remove Other Mod.exe": takes away the registry entry that starts another accessibility mod with Injustice 2.
// Asks first, and deletes no files. Everything is said in ordinary message boxes, which every screen reader reads.
//   no argument   opened by the player
//   /after-game   started by the mod: waits until the game is closed
//   /remove       the part that needs administrator rights; shows nothing, the exit code is the Windows error
#include <windows.h>
#include <shellapi.h>
#include <tlhelp32.h>

#include <string>

#include "../src/other_mod.h"

namespace {
using namespace ija;

int box(const std::wstring& text, UINT kind) {
    return MessageBoxW(nullptr, text.c_str(), L"Injustice Access: remove other mod", kind | MB_SETFOREGROUND | MB_TOPMOST);
}

bool game_runs() {
    const HANDLE list = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (list == INVALID_HANDLE_VALUE) return false;
    PROCESSENTRY32W entry{};
    entry.dwSize = sizeof entry;
    bool found = false;
    for (BOOL more = Process32FirstW(list, &entry); more && !found; more = Process32NextW(list, &entry))
        found = lstrcmpiW(entry.szExeFile, L"Injustice2.exe") == 0;
    CloseHandle(list);
    return found;
}

// Steam may close the game and start it again at once, so it has to be gone for a while.
void wait_for_end_of_game() {
    for (int gone = 0; gone < 4; gone = game_runs() ? 0 : gone + 1) Sleep(1000);
}

DWORD remove_entry() {
    if (!other_mod::starts_with_game()) return ERROR_SUCCESS;
    HKEY key;
    LSTATUS error = RegOpenKeyExW(HKEY_LOCAL_MACHINE, other_mod::kKey, 0, KEY_QUERY_VALUE | KEY_SET_VALUE | KEY_WOW64_64KEY, &key);
    if (error != ERROR_SUCCESS) return error;
    error = RegDeleteValueW(key, other_mod::kValue);
    DWORD keys = 1, values = 1;
    RegQueryInfoKeyW(key, nullptr, nullptr, nullptr, &keys, nullptr, nullptr, &values, nullptr, nullptr, nullptr, nullptr);
    RegCloseKey(key);
    // Windows keeps other settings here too; only an empty key goes.
    if (error == ERROR_SUCCESS && !keys && !values) RegDeleteKeyExW(HKEY_LOCAL_MACHINE, other_mod::kKey, KEY_WOW64_64KEY, 0);
    return error;
}

// Runs this program again with administrator rights; Windows asks the player.
DWORD remove_as_administrator(const wchar_t* self) {
    SHELLEXECUTEINFOW run{};
    run.cbSize = sizeof run;
    run.fMask = SEE_MASK_NOCLOSEPROCESS | SEE_MASK_NOASYNC;
    run.lpVerb = L"runas";
    run.lpFile = self;
    run.lpParameters = L"/remove";
    run.nShow = SW_SHOWNORMAL;
    if (!ShellExecuteExW(&run)) return GetLastError();
    if (!run.hProcess) return ERROR_INVALID_HANDLE;
    DWORD code = ERROR_GEN_FAILURE;
    WaitForSingleObject(run.hProcess, INFINITE);
    GetExitCodeProcess(run.hProcess, &code);
    CloseHandle(run.hProcess);
    return code;
}

}  // namespace

int WINAPI wWinMain(HINSTANCE, HINSTANCE, PWSTR arguments, int) {
    if (std::wstring(arguments) == L"/remove") return static_cast<int>(remove_entry());
    const bool after_game = std::wstring(arguments) == other_mod::kAfterGame;
    if (after_game) {
        CreateMutexW(nullptr, FALSE, L"InjusticeAccessRemoveOtherMod");  // held until this program ends
        if (GetLastError() == ERROR_ALREADY_EXISTS) return 0;
        wait_for_end_of_game();
    }
    if (!other_mod::starts_with_game()) {
        if (!after_game) box(L"There is nothing to remove. No other accessibility mod is set to start with Injustice 2.", MB_ICONINFORMATION);
        return 0;
    }
    std::wstring question = L"You might have another Injustice 2 mod installed. These mods will conflict with each other. If you already deleted its files, the game cannot start until it is turned off.\n\n"
                            L"Turn the other mod off? Windows will then ask for permission. Injustice Access stays, and no files are deleted.";
    if (after_game) question += L"\n\nIf you choose No, you will not be asked again.";
    wchar_t self[MAX_PATH];
    GetModuleFileNameW(nullptr, self, MAX_PATH);
    if (box(question, MB_YESNO | MB_ICONQUESTION) != IDYES) {
        if (after_game) {
            const std::wstring path(self);
            const HANDLE kept = CreateFileW((path.substr(0, path.find_last_of(L"\\/") + 1) + other_mod::kKept).c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
            if (kept != INVALID_HANDLE_VALUE) CloseHandle(kept);
        }
        return 0;
    }
    const DWORD error = remove_as_administrator(self);
    if (error == ERROR_CANCELLED) {
        box(L"Nothing was changed, because Windows did not get permission. To try again, open Remove Other Mod and choose Yes both times.", MB_ICONWARNING);
        return 1;
    }
    if (error != ERROR_SUCCESS || other_mod::starts_with_game()) {
        box(L"The other mod could not be turned off. Windows error " + std::to_wstring(error) + L".", MB_ICONERROR);
        return 1;
    }
    box(L"Done. The other mod no longer starts with Injustice 2. You can start the game as usual.", MB_ICONINFORMATION);
    return 0;
}
