// SPDX-License-Identifier: GPL-3.0-only
// Hooks on the game's Scaleform layer. Addresses, conventions and evidence are
// in docs/engine-findings.md. Each site's first bytes are checked before
// anything is changed; one mismatch means no hooks at all.
#include "hooks.h"

#include <windows.h>
#include <xinput.h>

#include <MinHook.h>

#include <atomic>
#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <map>
#include <mutex>
#include <string>

#include "audio.h"
#include "fight_reader.h"
#include "log.h"
#include "overlay.h"
#include "memory.h"
#include "settings.h"
#include "speech.h"
#include "tones.h"
#include "ui_model.h"

namespace ija {

constexpr uintptr_t kPreferredBase = 0x400000;

bool read_bytes(uintptr_t address, void* out, size_t size) {
    SIZE_T done = 0;
    return address >= 0x10000 &&
           ReadProcessMemory(GetCurrentProcess(), reinterpret_cast<void*>(address), out, size, &done) && done == size;
}

uintptr_t read_pointer(uintptr_t address) {
    uintptr_t value = 0;
    return read_bytes(address, &value, sizeof value) ? value : 0;
}

uintptr_t game_slide() {
    static const uintptr_t slide = reinterpret_cast<uintptr_t>(GetModuleHandleW(nullptr)) - kPreferredBase;
    return slide;
}

namespace hooks {
namespace {

std::mutex g_mutex;  // guards g_model, g_cues, g_fight, g_menu and the input filters
std::atomic<bool> g_menu_open = false;  // lets the drawing thread skip the lock

// While the settings menu is open, the game's screens behind it stay silent.
UiModel g_model([](const std::wstring& text, bool interrupt) {
    if (!g_menu_open) speech::say(to_utf8(speak_tokens(text)), interrupt);
});

FightCues g_cues([](Cue cue, float pan, float volume, float pitch) { audio::play(make_tone(cue, pan, volume, pitch)); },
                 [](const std::wstring& text) { speech::say(to_utf8(text), false); });
std::atomic<bool> g_in_front = true;  // another program in front: no fight sounds
FightRead g_fight;  // what the last tick saw

template <typename Char>
bool read_string(uintptr_t address, std::basic_string<Char>& out) {
    constexpr size_t kMax = 1 << 20;  // the terms of the Warner Bros. account come as one text
    out.clear();
    while (out.size() < kMax) {
        // Stay inside one page per read so a string at the end of a mapping works.
        const size_t chunk = (0x1000 - (address & 0xFFF)) / sizeof(Char);
        Char buffer[0x1000 / sizeof(Char)];
        const size_t count = chunk ? chunk : 1;
        if (!read_bytes(address, buffer, count * sizeof(Char))) return false;
        for (size_t i = 0; i < count; ++i) {
            if (!buffer[i]) return true;
            out += buffer[i];
        }
        address += count * sizeof(Char);
    }
    return true;
}

// ---- settings menu --------------------------------------------------------

std::wstring g_settings_file;

void setting_changed(const MenuRow& row);
bool save_settings(const std::vector<MenuRow>& rows) {
    bool ok = true;
    for (const MenuRow& row : rows)
        if (!is_listen_row(row))
            ok = WritePrivateProfileStringW(row.section.c_str(), row.key.c_str(), std::to_wstring(row.value).c_str(), g_settings_file.c_str()) && ok;
    if (!ok) log_write("settings: not saved, error %lu", GetLastError());
    return ok;
}

SettingsMenu g_menu(default_settings(), [](const std::wstring& text) { speech::say(to_utf8(text), true); }, setting_changed, save_settings);

void play_sample(Cue cue, int volume, uint32_t delay_ms) {
    std::vector<float> samples(2 * (kSampleRate / 1000) * delay_ms);
    const std::vector<float> tone = make_tone(cue, 0, volume / 100.0f, 1);
    samples.insert(samples.end(), tone.begin(), tone.end());
    audio::play(std::move(samples));
}

// Applies a changed row at once. Sounds are heard at the volume just chosen.
void setting_changed(const MenuRow& row) {
    g_model.set_options(speech_options(g_menu.rows()));
    const FightCues::Options cues = cue_options(g_menu.rows());
    g_cues.set_options(cues);
    if (is_listen_row(row)) {
        static constexpr Cue kOrder[] = {Cue::SideSwitch, Cue::OwnWall, Cue::OtherWall, Cue::High, Cue::Mid, Cue::Low, Cue::Overhead, Cue::Throw, Cue::Unblockable, Cue::Distance};
        play_sample(kOrder[row.value - row.first], 60, 1100);  // after the name
    } else if (row.kind == MenuRow::Slider && row.value) {
        play_sample(row.key == L"WallVolume" ? Cue::OwnWall : row.key == L"HitHeightVolume" ? Cue::Mid : row.key == L"DistanceVolume" ? Cue::Distance : Cue::SideSwitch, row.value, 0);
    }
}

void open_menu() {
    g_menu_open = true;
    g_menu.open();
    log_write("settings menu opened");
}

void menu_command(SettingsMenu::Command command) {
    g_menu.command(command);
    if (g_menu_open && !g_menu.is_open()) { g_menu_open = false; log_write("settings menu closed"); }
}

// Sounds and the pad go on in a running fight, so the menu must wait for a pause.
bool may_open() { return !g_model.is_fighting(); }
void refuse_menu() { speech::say("Pause the fight first", true); }

MenuView menu_view() {
    if (!g_menu_open) return {};
    std::lock_guard lock(g_mutex);
    return g_menu.view();
}

// ---- game structures ------------------------------------------------------

constexpr uintptr_t kElementPath = 0x1C, kElementPathLength = 0x20;
constexpr uintptr_t kElementParent = 0x30, kElementParentSerial = 0x34;
constexpr uintptr_t kRootMovie = 0x68;
constexpr uintptr_t kLoaderName = 0x04, kLoaderMovie = 0x38;
constexpr uintptr_t kValueType = 0x0C, kValueData = 0x10;
constexpr uint32_t kTypeMask = 0x8F, kTypeString = 6, kTypeWideString = 7;

// Same walk as the game's 0xC36C40: follow parents while the handle is valid.
uintptr_t movie_of_element(uintptr_t element) {
    for (int depth = 0; depth < 32 && element; ++depth) {
        const uintptr_t parent = read_pointer(element + kElementParent);
        const uint32_t serial = static_cast<uint32_t>(read_pointer(element + kElementParentSerial));
        if (!parent || serial == 0xFFFFFFFF || read_pointer(parent + 4) != serial) return read_pointer(element + kRootMovie);
        element = parent;
    }
    return 0;
}

std::string element_path(uintptr_t element) {
    std::string path;
    if (read_pointer(element + kElementPathLength)) read_string(read_pointer(element + kElementPath), path);
    return path;
}

// ---- events ---------------------------------------------------------------

// The game repeats some calls every frame; log only what differs per target.
std::map<std::pair<uintptr_t, std::string>, std::string> g_logged;

bool is_new(uintptr_t movie, const std::string& path, const std::string& value) {
    std::string& last = g_logged[{movie, path}];
    if (last == value && !value.empty()) return false;
    last = value;
    return true;
}

void forget_logged(uintptr_t movie) {
    std::erase_if(g_logged, [&](const auto& entry) { return entry.first.first == movie; });
}

void on_text(uintptr_t movie, const std::string& path, const std::wstring& text) {
    // What the player types as account details is never logged or spoken.
    if (is_private_field(path)) return;
    std::lock_guard lock(g_mutex);
    if (is_new(movie, path, to_utf8(text))) log_write("text  %s | %s = \"%s\"", g_model.movie_name(movie).c_str(), path.c_str(), to_utf8(text).c_str());
    g_model.text_set(movie, path, text, GetTickCount());
}

void on_invoke(uintptr_t movie, const std::string& path, const std::string& argument) {
    std::lock_guard lock(g_mutex);
    if (is_private_field(path)) return;
    // Meters and timers are moved by frame number many times a second.
    const bool in_fight = g_model.movie_name(movie).compare(0, 5, "ui_i_") == 0;
    const bool meter = path.find("LoadBar") != std::string::npos ||
                       (!argument.empty() && argument.find_first_not_of("0123456789") == std::string::npos &&
                        in_fight);
    if (!meter && (!in_fight || is_new(movie, path, argument))) log_write("call  %s | %s (%s)", g_model.movie_name(movie).c_str(), path.c_str(), argument.c_str());
    const size_t dot = path.rfind('.');
    const std::string method = path.substr(dot == std::string::npos ? 0 : dot + 1);
    if (method == "gotoAndPlay" || method == "gotoAndStop")
        g_model.label_played(movie, dot == std::string::npos ? "" : path.substr(0, dot), argument, GetTickCount());
    else
        g_model.function_called(movie, path, GetTickCount());
}

// Formats a Scaleform argument list for the log. Stops at anything unknown,
// because the size of an unknown argument is unknown too.
std::string format_arguments(const char* format, va_list args) {
    std::string spec, out;
    if (!format || !read_string(reinterpret_cast<uintptr_t>(format), spec)) return out;
    for (size_t i = 0; i < spec.size(); ++i) {
        if (spec[i] != '%') { out += spec[i]; continue; }
        const std::string rest = spec.substr(i + 1);
        char number[64];
        if (rest.compare(0, 1, "s") == 0 || rest.compare(0, 2, "hs") == 0) {
            std::string value;
            if (read_string(reinterpret_cast<uintptr_t>(va_arg(args, const char*)), value)) out += value;
            i += rest[0] == 'h' ? 2 : 1;
        } else if (rest.compare(0, 2, "ls") == 0) {
            std::wstring value;
            if (read_string(reinterpret_cast<uintptr_t>(va_arg(args, const wchar_t*)), value)) out += to_utf8(value);
            i += 2;
        } else if (rest[0] == 'd' || rest[0] == 'i' || rest[0] == 'u') {
            std::snprintf(number, sizeof number, "%d", va_arg(args, int));
            out += number;
            i += 1;
        } else if (rest[0] == 'f') {
            std::snprintf(number, sizeof number, "%g", va_arg(args, double));
            out += number;
            i += 1;
        } else {
            return out + "...";
        }
    }
    return out;
}

// ---- hook bodies ----------------------------------------------------------
// The game's member functions are __thiscall; __fastcall with an unused second
// register argument has the same layout.

using LoadMovie = uintptr_t(__fastcall*)(uintptr_t, uintptr_t, const char*, uint32_t, uint32_t, uint32_t);
using DestroyLoader = void(__fastcall*)(uintptr_t, uintptr_t);
using SetVariable = uint32_t(__fastcall*)(uintptr_t, uintptr_t, const char*, uintptr_t, uint32_t);
using InvokeArgs = uint32_t(__fastcall*)(uintptr_t, uintptr_t, const char*, uintptr_t, const char*, va_list);
using SetText = void(__fastcall*)(uintptr_t, uintptr_t, const wchar_t*);
using PlayLabel = uint32_t(__fastcall*)(uintptr_t, uintptr_t, const char*);
using StopAtFrame = uint32_t(__fastcall*)(uintptr_t, uintptr_t, uint32_t);
using SetHtmlText = uint32_t(__fastcall*)(uintptr_t, uintptr_t, const wchar_t*);
using CallByName = void(__fastcall*)(uintptr_t, uintptr_t, const char*);

LoadMovie o_load_movie;
DestroyLoader o_destroy_loader;
SetVariable o_set_variable;
InvokeArgs o_invoke_args;
SetText o_set_text;
CallByName o_call_by_name;
PlayLabel o_play_label;
StopAtFrame o_stop_at_frame;
StopAtFrame o_play_frame;
PlayLabel o_stop_at_label;
SetHtmlText o_set_html_text;

uintptr_t __fastcall h_load_movie(uintptr_t self, uintptr_t edx, const char* name, uint32_t a, uint32_t b, uint32_t c) {
    std::string movie_name;
    read_string(reinterpret_cast<uintptr_t>(name), movie_name);
    const uintptr_t loader = o_load_movie(self, edx, name, a, b, c);
    if (const uintptr_t movie = loader ? read_pointer(loader + kLoaderMovie) : 0) {
        std::lock_guard lock(g_mutex);
        forget_logged(movie);
        g_model.movie_opened(movie, movie_name);
        log_write("open  %s", movie_name.c_str());
    } else {
        log_write("open  %s failed", movie_name.c_str());
    }
    return loader;
}

void __fastcall h_destroy_loader(uintptr_t self, uintptr_t edx) {
    if (const uintptr_t movie = read_pointer(self + kLoaderMovie)) {
        std::lock_guard lock(g_mutex);
        log_write("close %s", g_model.movie_name(movie).c_str());
        forget_logged(movie);
        g_model.movie_closed(movie);
    }
    o_destroy_loader(self, edx);
}

uint32_t __fastcall h_set_variable(uintptr_t movie, uintptr_t edx, const char* path, uintptr_t value, uint32_t kind) {
    const uint32_t type = static_cast<uint32_t>(read_pointer(value + kValueType));
    // Bit 6 marks engine-managed strings, whose data is one pointer further away.
    if (!(type & 0x40) && ((type & kTypeMask) == kTypeString || (type & kTypeMask) == kTypeWideString)) {
        std::string name;
        std::wstring text;
        const uintptr_t data = read_pointer(value + kValueData);
        bool ok = read_string(reinterpret_cast<uintptr_t>(path), name);
        if ((type & kTypeMask) == kTypeWideString) {
            ok = ok && read_string(data, text);
        } else {
            std::string narrow;
            ok = ok && read_string(data, narrow);
            const int size = MultiByteToWideChar(CP_UTF8, 0, narrow.data(), (int)narrow.size(), nullptr, 0);
            text.resize(size);
            MultiByteToWideChar(CP_UTF8, 0, narrow.data(), (int)narrow.size(), text.data(), size);
        }
        if (ok) on_text(movie, name, text);
    }
    return o_set_variable(movie, edx, path, value, kind);
}

uint32_t __fastcall h_invoke_args(uintptr_t movie, uintptr_t edx, const char* path, uintptr_t result,
                                  const char* format, va_list args) {
    std::string name;
    if (read_string(reinterpret_cast<uintptr_t>(path), name)) {
        va_list copy;
        va_copy(copy, args);
        on_invoke(movie, name, format_arguments(format, copy));
        va_end(copy);
    }
    return o_invoke_args(movie, edx, path, result, format, args);
}

void __fastcall h_set_text(uintptr_t element, uintptr_t edx, const wchar_t* value) {
    std::wstring text;
    const uintptr_t movie = movie_of_element(element);
    const std::string path = element_path(element);
    if (movie && !path.empty() && read_string(reinterpret_cast<uintptr_t>(value), text)) on_text(movie, path, text);
    o_set_text(element, edx, value);
}

void __fastcall h_call_by_name(uintptr_t element, uintptr_t edx, const char* name) {
    std::string method;
    const uintptr_t movie = movie_of_element(element);
    if (movie && read_string(reinterpret_cast<uintptr_t>(name), method))
        on_invoke(movie, element_path(element) + "." + method, "");
    o_call_by_name(element, edx, name);
}

uint32_t __fastcall h_play_label(uintptr_t element, uintptr_t edx, const char* label) {
    std::string name;
    const uintptr_t movie = movie_of_element(element);
    if (movie && read_string(reinterpret_cast<uintptr_t>(label), name))
        on_invoke(movie, element_path(element) + ".gotoAndPlay", name);
    return o_play_label(element, edx, label);
}

uint32_t __fastcall h_stop_at_frame(uintptr_t element, uintptr_t edx, uint32_t frame) {
    if (const uintptr_t movie = movie_of_element(element))
        on_invoke(movie, element_path(element) + ".gotoAndStop", std::to_string(frame));
    return o_stop_at_frame(element, edx, frame);
}

uint32_t __fastcall h_play_frame(uintptr_t element, uintptr_t edx, uint32_t frame) {
    if (const uintptr_t movie = movie_of_element(element))
        on_invoke(movie, element_path(element) + ".gotoAndPlay", std::to_string(frame));
    return o_play_frame(element, edx, frame);
}

uint32_t __fastcall h_stop_at_label(uintptr_t element, uintptr_t edx, const char* label) {
    std::string name;
    const uintptr_t movie = movie_of_element(element);
    if (movie && read_string(reinterpret_cast<uintptr_t>(label), name))
        on_invoke(movie, element_path(element) + ".gotoAndStop", name);
    return o_stop_at_label(element, edx, label);
}

uint32_t __fastcall h_set_html_text(uintptr_t element, uintptr_t edx, const wchar_t* value) {
    std::wstring text;
    const uintptr_t movie = movie_of_element(element);
    const std::string path = element_path(element);
    if (movie && !path.empty() && read_string(reinterpret_cast<uintptr_t>(value), text)) on_text(movie, path, text);
    return o_set_html_text(element, edx, value);
}

// The game's block test, called while an attack touches a fighter. Its answer is kept.
using IsBlocked = uint32_t(__fastcall*)(uintptr_t, uintptr_t, uintptr_t, uintptr_t, uintptr_t, uint32_t);
IsBlocked o_is_blocked;
constexpr uintptr_t kAttackKind = 0x44;

uint32_t __fastcall h_is_blocked(uintptr_t victim, uintptr_t edx, uintptr_t attacker, uintptr_t attack, uintptr_t detail, uint32_t extra) {
    const uint32_t blocked = o_is_blocked(victim, edx, attacker, attack, detail, extra);
    uint32_t kind = 0;
    if (read_bytes(attack + kAttackKind, &kind, sizeof kind)) {
        std::lock_guard lock(g_mutex);
        const int player = victim == g_fight.fighter[0] ? 0 : victim == g_fight.fighter[1] ? 1 : -1;
        static int logged = 0;
        if (++logged <= 400) log_write("contact player %d kind %u blocked %u, %s", player + 1, (unsigned)kind, (unsigned)blocked, describe(g_fight).c_str());
        if (player >= 0) g_cues.contact(player, attack_kind(kind), blocked != 0, GetTickCount());
    }
    return blocked;
}

using GetPadState = DWORD(WINAPI*)(DWORD, XINPUT_STATE*);
GetPadState o_get_pad_state;

// The game still receives the speech button. Only while the settings menu is
// open, and until its last button is let go, the game sees a pad at rest.
PadRouter g_pads;

DWORD WINAPI h_get_pad_state(DWORD pad, XINPUT_STATE* state) {
    static uint32_t held_pads = 0;  // guarded by g_mutex
    const DWORD result = o_get_pad_state(pad, state);
    if (pad < XUSER_MAX_COUNT) {
        std::lock_guard lock(g_mutex);
        const uint32_t now = GetTickCount();
        bool down = false, chord = false;
        if (result == ERROR_SUCCESS && state) {
            XINPUT_GAMEPAD& real = state->Gamepad;
            down = real.wButtons & XINPUT_GAMEPAD_BACK;
            PadInput seen = {real.wButtons, real.bLeftTrigger, real.bRightTrigger, real.sThumbLX, real.sThumbLY, real.sThumbRX, real.sThumbRY};
            bool wants_open = false, refused = false;
            const auto command = g_pads.filter(static_cast<int>(pad), seen, now, g_menu_open, may_open(), wants_open, refused, chord);
            if (wants_open) open_menu();
            if (refused) refuse_menu();
            if (command != SettingsMenu::None) menu_command(command);
            real = {seen.buttons, seen.left_trigger, seen.right_trigger, seen.lx, seen.ly, seen.rx, seen.ry};
        }
        if (chord) g_model.cancel_speech_button();
        const uint32_t before = held_pads;
        held_pads = down ? held_pads | (1u << pad) : held_pads & ~(1u << pad);
        if (held_pads || before) g_model.speech_button(held_pads != 0, now);
        if (chord) g_model.cancel_speech_button();
        if (!before && held_pads) log_write("speech button, %s; %s", g_model.bar_frames().c_str(), describe(g_fight).c_str());
    }
    return result;
}

// The game's window procedure. It takes keys from raw input; the menu takes
// them from the ordinary key messages, which arrive as well.
using WindowProc = LRESULT(WINAPI*)(HWND, UINT, WPARAM, LPARAM);
WindowProc o_window_proc;
KeyGate g_keys;

bool menu_key(WPARAM key) {
    switch (key) {
        case VK_UP: menu_command(SettingsMenu::Up); return true;
        case VK_DOWN: menu_command(SettingsMenu::Down); return true;
        case VK_LEFT: menu_command(SettingsMenu::Left); return true;
        case VK_RIGHT: menu_command(SettingsMenu::Right); return true;
        case VK_HOME: menu_command(SettingsMenu::First); return true;
        case VK_END: menu_command(SettingsMenu::Last); return true;
        case VK_RETURN: case VK_SPACE: menu_command(SettingsMenu::Accept); return true;
        case VK_F1: menu_command(SettingsMenu::Help); return true;
        case VK_DELETE: menu_command(SettingsMenu::Default); return true;
        case VK_F2: case VK_ESCAPE: menu_command(SettingsMenu::Back); return true;
    }
    return false;
}

LRESULT WINAPI h_window_proc(HWND window, UINT message, WPARAM wide, LPARAM data) {
    if (message == WM_ACTIVATEAPP) { g_in_front = wide != 0; log_write("window %s", wide ? "in front" : "in the background"); }
    // The raw and the ordinary message of one key press come in either order.
    static WPARAM used_key = 0;
    static uint32_t used_at = 0;
    if (message == WM_KEYDOWN || message == WM_CHAR || message == WM_INPUT) {
        std::unique_lock lock(g_mutex);
        const uint32_t now = GetTickCount();
        if (message == WM_CHAR && g_menu_open) return 0;
        if (message == WM_KEYDOWN) {
            const bool repeated = data & (1 << 30), was_open = g_menu_open;
            if (was_open) {
                if (!repeated || wide == VK_UP || wide == VK_DOWN || wide == VK_LEFT || wide == VK_RIGHT) menu_key(wide);
            } else if (wide == VK_F2 && !repeated) {
                may_open() ? open_menu() : refuse_menu();
            }
            if (was_open || wide == VK_F2) { used_key = wide; used_at = now; return 0; }
        }
        if (message == WM_INPUT) {
            RAWINPUT raw;
            UINT size = sizeof raw;
            if (GetRawInputData(reinterpret_cast<HRAWINPUT>(data), RID_INPUT, &raw, &size, sizeof(RAWINPUTHEADER)) != static_cast<UINT>(-1) && raw.header.dwType == RIM_TYPEKEYBOARD) {
                const USHORT key = raw.data.keyboard.VKey;
                const bool just_used = key == used_key && now - used_at < 100;
                if (!g_keys.pass(key, raw.data.keyboard.Flags & RI_KEY_BREAK, g_menu_open || just_used || key == VK_F2)) {
                    lock.unlock();
                    return DefWindowProcW(window, message, wide, data);  // frees the input
                }
            }
        }
    }
    return o_window_proc(window, message, wide, data);
}

struct Site {
    const char* name;
    uintptr_t address;
    const char* bytes;  // hex, "??" for relocated bytes
    void* detour;
    void** original;
};

const Site kSites[] = {
    {"LoadMovie", 0xC846C0, "55 8B EC 6A FF 68 ?? ?? ?? ?? 64 A1 00 00 00 00 50 83 EC 4C", (void*)h_load_movie, (void**)&o_load_movie},
    {"DestroyLoader", 0xC3CA60, "55 8B EC 6A FF 68 ?? ?? ?? ?? 64 A1 00 00 00 00 50 51 53 56", (void*)h_destroy_loader, (void**)&o_destroy_loader},
    {"SetVariable", 0xF91080, "55 8B EC 8B 49 0C 8B 01 8B 80 9C 00 00 00 5D FF E0", (void*)h_set_variable, (void**)&o_set_variable},
    {"InvokeArgs", 0xF91170, "55 8B EC 8B 49 0C 8B 01 8B 80 C0 00 00 00 5D FF E0", (void*)h_invoke_args, (void**)&o_invoke_args},
    {"SetText", 0xC5BF00, "55 8B EC 6A FF 68 ?? ?? ?? ?? 64 A1 00 00 00 00 50 83 EC 2C", (void*)h_set_text, (void**)&o_set_text},
    {"PlayLabel", 0xC36C80, "55 8B EC 8B 51 28 33 C0 85 D2 74 2A 8B 4A 0C 81 E1 8F 00 00 00", (void*)h_play_label, (void**)&o_play_label},
    {"StopAtFrame", 0xC36D20, "55 8B EC 8B 51 28 33 C0 85 D2 74 1C 8B 4A 08 8B 01", (void*)h_stop_at_frame, (void**)&o_stop_at_frame},
    {"PlayFrame", 0xC36CC0, "55 8B EC 8B 51 28 33 C0 85 D2 74 1C 8B 4A 08 8B 01 8B 52 10 8B 80 84 00 00 00 56 8B 75 08 6A 00", (void*)h_play_frame, (void**)&o_play_frame},
    {"StopAtLabel", 0xC36CF0, "55 8B EC 8B 51 28 33 C0 85 D2 74 1C 8B 4A 08 8B 01 8B 52 10 8B 80 88 00 00 00 56 8B 75 08 6A 01", (void*)h_stop_at_label, (void**)&o_stop_at_label},
    {"SetHtmlText", 0xC5C130, "55 8B EC 6A FF 68 ?? ?? ?? ?? 64 A1 00 00 00 00 50 83 EC 0C", (void*)h_set_html_text, (void**)&o_set_html_text},
    {"GetPadState", 0xF7548E, "FF 25 B0 97 ?? ?? FF 25 58 90 ?? ??", (void*)h_get_pad_state, (void**)&o_get_pad_state},
    {"WindowProc", 0x9E4510, "55 8B EC 6A FF 68 ?? ?? ?? ?? 64 A1 00 00 00 00 50 83 EC 6C", (void*)h_window_proc, (void**)&o_window_proc},
    {"IsBlocked", 0xD41A90, "55 8B EC 51 56 57 8B 7D 08 8B F1 C7 45 FC 00 00 00 00 85 FF 74 13", (void*)h_is_blocked, (void**)&o_is_blocked},
    {"CallByName", 0xC3E080, "55 8B EC 56 8B F1 8B 46 28 85 C0 74 32", (void*)h_call_by_name, (void**)&o_call_by_name},
};

// Without these only the pad's menu and speech button, the hit sounds or the
// keyboard in the settings menu are missing.
bool is_optional(const Site& site) {
    return site.detour == (void*)h_get_pad_state || site.detour == (void*)h_is_blocked || site.detour == (void*)h_window_proc;
}

bool bytes_match(uintptr_t address, const char* pattern) {
    for (const char* p = pattern; *p; address += 1) {
        unsigned expected = 0;
        uint8_t actual = 0;
        if (!read_bytes(address, &actual, 1)) return false;
        if (p[0] != '?' && (std::sscanf(p, "%2x", &expected) != 1 || expected != actual)) return false;
        p += p[2] ? 3 : 2;
    }
    return true;
}

// Match mode and round state whenever they change, and positions every few
// seconds: the evidence for the estimates in fight_cues.cpp.
void log_fight(uint32_t now) {
    static uint32_t mode = 0, round = 0, last = 0;
    const bool changed = g_fight.mode != mode || g_fight.round != round;
    if (!changed && !(g_fight.view.live && now - last > 3000)) return;
    mode = g_fight.mode;
    round = g_fight.round;
    last = now;
    log_write("fight %s", describe(g_fight).c_str());
}

// The drawing device exists some time after the start. Without it the menu
// still works by speech.
void attach_overlay() {
    constexpr uintptr_t kDevice = 0x345E0E8;
    static bool done = false;
    if (done) return;
    auto* const device = reinterpret_cast<IDirect3DDevice9*>(read_pointer(kDevice + game_slide()));
    if (!device) return;
    done = true;
    log_write("settings menu: drawing %s", overlay::attach(device, menu_view) ? "ready" : "failed");
}

DWORD WINAPI tick_thread(void*) {
    for (;;) {
        Sleep(15);
        attach_overlay();
        std::lock_guard lock(g_mutex);
        const uint32_t now = GetTickCount();
        g_fight = read_fight();
        log_fight(now);
        if (g_model.demo()) g_fight.view.live = false;
        g_fight.view.scene = g_model.in_scene();
        // The fight stays "live" for the game while its pause menu is open.
        static uint32_t menus = 0;
        static bool was_paused = false, was_scene = false;
        if (menus != g_model.menus_over_fight() || !g_in_front) g_cues.pause(now);
        menus = g_model.menus_over_fight();
        g_cues.update(g_fight.view, now);
        if (g_fight.view.scene != was_scene) {
            was_scene = !was_scene;
            log_write("fight scene %s", was_scene ? "starts" : "ends");
            if (was_scene) audio::stop();
        }
        if (g_cues.paused() != was_paused) {
            was_paused = !was_paused;
            log_write("fight sounds %s", was_paused ? "paused" : "on");
            if (was_paused) audio::stop();
        }
        g_model.tick(now);
    }
}

}  // namespace

bool install(const std::wstring& settings_file) {
    g_settings_file = settings_file;
    std::vector<MenuRow> rows = default_settings();
    for (MenuRow& row : rows)
        if (!is_listen_row(row)) row.value = valid_value(row, GetPrivateProfileIntW(row.section.c_str(), row.key.c_str(), row.standard, settings_file.c_str()));
    g_menu.load(rows);
    g_model.set_options(speech_options(rows));
    g_model.set_position_source([] { return g_cues.position(); });
    g_cues.set_options(cue_options(rows));
    const uintptr_t slide = game_slide();
    for (const Site& site : kSites) {
        if (!bytes_match(site.address + slide, site.bytes)) {
            if (is_optional(site)) continue;  // skipped below as well
            log_write("hooks: %s does not match this game build; nothing was hooked", site.name);
            return false;
        }
    }
    if (MH_Initialize() != MH_OK) return false;
    for (const Site& site : kSites) {
        if (!bytes_match(site.address + slide, site.bytes)) {
            log_write("hooks: %s does not match, left out", site.name);
            continue;
        }
        const MH_STATUS status = MH_CreateHook(reinterpret_cast<void*>(site.address + slide), site.detour, site.original);
        if (status != MH_OK) {
            log_write("hooks: %s failed: %s", site.name, MH_StatusToString(status));
            if (is_optional(site)) continue;
            MH_Uninitialize();
            return false;
        }
    }
    const MH_STATUS status = MH_EnableHook(MH_ALL_HOOKS);
    log_write("hooks: %u sites, %s", (unsigned)(sizeof kSites / sizeof kSites[0]), MH_StatusToString(status));
    if (status != MH_OK) {
        MH_Uninitialize();
        return false;
    }
    CloseHandle(CreateThread(nullptr, 0, tick_thread, nullptr, 0, nullptr));
    return true;
}

}  // namespace hooks
}  // namespace ija
