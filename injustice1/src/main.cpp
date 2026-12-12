// SPDX-License-Identifier: GPL-3.0-only
// dinput8.dll stand-in: passes DirectInput through to the real library and
// starts the accessibility mod. No game file is changed.
#include <windows.h>
#include <unknwn.h>

#include <string>

#include "hooks.h"
#include "log.h"
#include "speech.h"

namespace {

HMODULE real_dinput8() {
    static const HMODULE module = [] {
        wchar_t path[MAX_PATH];
        GetSystemDirectoryW(path, MAX_PATH);
        return LoadLibraryW((std::wstring(path) + L"\\dinput8.dll").c_str());
    }();
    return module;
}

DWORD WINAPI start(void* self) {
    wchar_t path[MAX_PATH];
    GetModuleFileNameW(static_cast<HMODULE>(self), path, MAX_PATH);
    std::wstring folder(path);
    folder = folder.substr(0, folder.find_last_of(L"\\/")) + L"\\InjusticeAccess";
    const std::wstring log = folder + L"\\injustice-access.log";
    MoveFileExW(log.c_str(), (folder + L"\\injustice-access.previous.log").c_str(), MOVEFILE_REPLACE_EXISTING);
    ija::log_open(log);
    ija::speech::start(folder);
    if (!ija::hooks::install(folder + L"\\injustice-access.ini"))
        ija::speech::say("Injustice Access does not recognize this version of the game. Menus will not be read.", false);
    return 0;
}

}  // namespace

extern "C" HRESULT WINAPI proxy_DirectInput8Create(HINSTANCE instance, DWORD version, REFIID iid, void** out, IUnknown* outer) {
    using Create = HRESULT(WINAPI*)(HINSTANCE, DWORD, REFIID, void**, IUnknown*);
    const HMODULE module = real_dinput8();
    const auto create = module ? reinterpret_cast<Create>(reinterpret_cast<void*>(GetProcAddress(module, "DirectInput8Create"))) : nullptr;
    return create ? create(instance, version, iid, out, outer) : E_FAIL;
}

BOOL WINAPI DllMain(HINSTANCE instance, DWORD reason, void*) {
    if (reason == DLL_PROCESS_ATTACH) {
        DisableThreadLibraryCalls(instance);
        CloseHandle(CreateThread(nullptr, 0, start, instance, 0, nullptr));
    }
    return TRUE;
}
