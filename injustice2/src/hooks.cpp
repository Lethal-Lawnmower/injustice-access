// SPDX-License-Identifier: GPL-3.0-only
// Hooks on Injustice 2's Scaleform layer, pad and window. Addresses and evidence
// are in docs/engine-findings.md. The game file must be the known build and each
// site's first bytes must match; otherwise nothing is hooked.
#include "hooks.h"

#include <windows.h>
#include <xinput.h>

#include <MinHook.h>

#include <algorithm>
#include <atomic>
#include <cstdarg>
#include <cstdio>
#include <map>
#include <mutex>
#include <set>
#include <string>

#include "audio.h"
#include "crash_log.h"
#include "fight_reader.h"
#include "arena_prompt.h"
#include "log.h"
#include "memory.h"
#include "other_mod.h"
#include "reader.h"
#include "screens.h"
#include "settings.h"
#include "speech.h"
#include "wallet.h"
#include "tones.h"

namespace ija {

bool read_bytes(uintptr_t address, void* out, size_t size) {
    SIZE_T done = 0;
    return address >= 0x10000 && ReadProcessMemory(GetCurrentProcess(), reinterpret_cast<void*>(address), out, size, &done) && done == size;
}

uintptr_t read_pointer(uintptr_t address) {
    uintptr_t value = 0;
    return read_bytes(address, &value, sizeof value) ? value : 0;
}

// The addresses in the docs are offsets from the start of the program.
uintptr_t game_slide() {
    static const uintptr_t base = reinterpret_cast<uintptr_t>(GetModuleHandleW(nullptr));
    return base;
}

namespace hooks {
namespace {

std::mutex g_mutex;  // guards everything below that is not atomic
std::atomic<bool> g_menu_open = false;

// While the settings menu is open, the game's screens behind it stay silent.
Reader g_reader([](const std::wstring& text, bool interrupt) {
    if (!g_menu_open) speech::say(to_utf8(text), interrupt);
});
FightCues g_cues([](Cue cue, float pan, float volume, float pitch) { audio::play(make_tone(cue, pan, volume, pitch)); },
                 [](const std::wstring& text) { speech::say(to_utf8(text), false); });
ArenaPrompt g_arena[2];  // left and right player
int g_player = 1, g_arena_volume = 0;  // whose prompt is heard, and how loud in percent
std::atomic<bool> g_in_front = true;  // another program in front: no fight sounds
FightRead g_fight;  // what the last tick saw

template <typename Char>
bool read_string(uintptr_t address, std::basic_string<Char>& out) {
    constexpr size_t kMax = 1 << 20;  // a whole licence agreement is one text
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
    log_write("text at %llx: longer than %u letters, the rest is missing", static_cast<unsigned long long>(address), static_cast<unsigned>(kMax));
    return true;
}
template <typename Char>
bool read_string(const Char* address, std::basic_string<Char>& out) { return read_string(reinterpret_cast<uintptr_t>(address), out); }

// ---- settings menu --------------------------------------------------------

std::wstring g_settings_file;

bool save_settings(const std::vector<MenuRow>& rows) {
    bool ok = true;
    for (const MenuRow& row : rows)
        if (!is_listen_row(row))
            ok = WritePrivateProfileStringW(row.section.c_str(), row.key.c_str(), std::to_wstring(row.value).c_str(), g_settings_file.c_str()) && ok;
    if (!ok) log_write("settings: not saved, error %lu", GetLastError());
    return ok;
}

void setting_changed(const MenuRow& row);

// As in Injustice 1, but this game shows who plays which fighter, so that is the standard.
// A key of its own: "Player" was saved by earlier builds without anybody choosing it.
constexpr wchar_t kArenaVolume[] = L"ArenaObjectVolume", kButtonHints[] = L"ButtonHints", kTimerCalls[] = L"TimerCalls", kSingleHits[] = L"SingleHits";
std::vector<MenuRow> settings_rows() {
    std::vector<MenuRow> rows = default_settings();
    for (MenuRow& row : rows) {
        if (row.key != L"Player") continue;
        row.key = L"Side";
        row.choices.insert(row.choices.begin(), L"Automatic");
        row.first = row.value = row.standard = 0;
        row.help = L"Automatic finds out which fighter is yours, also online. With two players on this computer, choose your own side here. "
                   L"Health, meter, clashes and all fight sounds follow it.";
    }
    const auto at = std::find_if(rows.begin(), rows.end(), [](const MenuRow& row) { return row.key == L"DistanceVolume"; });
    rows.insert(at, {MenuRow::Slider, L"Fight", kArenaVolume, L"Arena object sound",
                     L"A quick rising sweep and a high ping when you can use a part of the arena.", 60, 60, {}});
    for (MenuRow& row : rows)
        if (is_listen_row(row)) row.choices.push_back(L"Arena object");
    const auto combos = std::find_if(rows.begin(), rows.end(), [](const MenuRow& row) { return row.key == L"Combos"; });
    rows.insert(combos == rows.end() ? rows.end() : combos + 1, {MenuRow::Toggle, L"Fight", kTimerCalls, L"Round timer",
                L"Says half time, 10 seconds and 5 seconds left, then 3, 2, 1.", 1, 1, {}});
    const auto timer = std::find_if(rows.begin(), rows.end(), [](const MenuRow& row) { return row.key == kTimerCalls; });
    rows.insert(timer + 1, {MenuRow::Toggle, L"Fight", kSingleHits, L"Damage of single hits",
                L"A hit that does not start a combo, a projectile for example: its damage in percent of a life bar, said a moment later.", 0, 0, {}});
    rows.push_back({MenuRow::Toggle, L"Menus", kButtonHints, L"Say what buttons do",
                    L"After an item: the button line of the page, each button once, and the buttons for gear and boxes in the Vault with every item.", 1, 1, {}});
    rows.push_back({MenuRow::Toggle, L"Text", L"OwnTextBox", L"Type names in the game's own box",
                    L"For loadout and guild names. In Big Picture the game opens Steam's keyboard, which this mod cannot read. With this on it opens its own box instead: "
                    L"type on a computer keyboard and hear the name. Off brings Steam's keyboard back.", 0, 0, {}});
    return rows;
}

SettingsMenu g_menu(settings_rows(), [](const std::wstring& text) { speech::say(to_utf8(text), true); }, setting_changed, save_settings);

void play_sample(Cue cue, int volume, uint32_t delay_ms) {
    std::vector<float> samples(2 * (kSampleRate / 1000) * delay_ms);
    const std::vector<float> tone = make_tone(cue, 0, volume / 100.0f, 1);
    samples.insert(samples.end(), tone.begin(), tone.end());
    audio::play(std::move(samples));
}

int g_my_side = 0;  // as found in the game: 1 left, 2 right, 0 not known
Sides g_sides;

void apply_options() {
    int player = 0;
    for (const MenuRow& row : g_menu.rows())
        if (row.key == L"Side") player = row.value;
    const bool automatic = player == 0;
    if (automatic) player = g_my_side ? g_my_side : 1;
    SpeechOptions speech = speech_options(g_menu.rows());
    FightCues::Options cues = cue_options(g_menu.rows());
    speech.player = cues.player = player;
    g_reader.set_options(speech);
    g_reader.set_sides(automatic && g_my_side, automatic && g_my_side && g_sides.online());
    g_cues.set_options(cues);
    g_player = player;
    for (const MenuRow& row : g_menu.rows()) {
        if (row.key == kArenaVolume) g_arena_volume = row.value;
        if (row.key == kButtonHints) g_reader.set_button_hints(row.value);
        if (row.key == kTimerCalls) g_reader.set_timer_calls(row.value);
        if (row.key == kSingleHits) g_reader.set_single_hits(row.value);
    }
}

void find_my_side() {
    const Sides sides = read_sides();
    if (sides == g_sides) return;
    const int before = g_my_side;
    g_sides = sides;
    // The slots are taken away at the end of a match; its results still belong to the same player.
    if (sides.slot[0] >= 0 || sides.slot[1] >= 0) g_my_side = sides.mine();
    log_write("sides: slots %d %d, here %d %d, online %d, own side %d", sides.slot[0], sides.slot[1], sides.here[0], sides.here[1], sides.online(), g_my_side);
    if (before != g_my_side) g_cues.update({}, GetTickCount());  // forget where the opponent was
    apply_options();
}

// Applies a changed row at once. Sounds are heard at the volume just chosen.
void setting_changed(const MenuRow& row) {
    apply_options();
    if (is_listen_row(row)) {
        static constexpr Cue kOrder[] = {Cue::SideSwitch, Cue::OwnWall, Cue::OtherWall, Cue::High, Cue::Mid, Cue::Low, Cue::Overhead, Cue::Throw, Cue::Unblockable, Cue::Distance, Cue::ArenaObject};
        play_sample(kOrder[row.value - row.first], 60, 1100);  // after the name
    } else if (row.kind == MenuRow::Slider && row.value) {
        play_sample(row.key == L"WallVolume" ? Cue::OwnWall : row.key == L"HitHeightVolume" ? Cue::Mid : row.key == L"DistanceVolume" ? Cue::Distance
                    : row.key == kArenaVolume ? Cue::ArenaObject : Cue::SideSwitch, row.value, 0);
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
bool may_open() { return !g_reader.is_fighting(); }
void refuse_menu() { speech::say("Pause the fight first", true); }

// ---- game structures ------------------------------------------------------

constexpr uintptr_t kElementPath = 0x20, kElementPathLength = 0x28;
constexpr uintptr_t kElementParent = 0x50, kElementParentIndex = 0x58, kElementParentSerial = 0x5C, kScreenMovie = 0x68;
constexpr uintptr_t kMovieName = 0x08;
constexpr uintptr_t kSerials = 0x43EC270;
constexpr uint32_t kSerialCount = 0x1770;

// Where an event happened. The FGFxMovie object stands for the movie.
struct Place { uintptr_t movie = 0; std::string name, path; };

// Same walk as the game's 0x1214530: follow parents while the handle is valid.
bool find_place(uintptr_t element, Place& out) {
    if (static_cast<uint32_t>(read_pointer(element + kElementPathLength)))
        if (!read_string(read_pointer(element + kElementPath), out.path)) return false;
    for (int depth = 0; depth < 32 && element; ++depth) {
        uint32_t handle[2];
        if (!read_bytes(element + kElementParentIndex, handle, sizeof handle)) return false;
        static_assert(kElementParentSerial == kElementParentIndex + 4);
        const uintptr_t parent = read_pointer(element + kElementParent);
        uint32_t serial = 0;
        if (!parent || handle[0] >= kSerialCount || !read_bytes(game_slide() + kSerials + 4 * handle[0], &serial, 4) || serial != handle[1]) {
            out.movie = read_pointer(element + kScreenMovie);
            return out.movie && read_string(read_pointer(out.movie + kMovieName), out.name) && !out.name.empty();
        }
        element = parent;
    }
    return false;
}

// ---- events ---------------------------------------------------------------

// The game repeats some calls every frame; log only what differs per target.
std::map<std::pair<uintptr_t, std::string>, std::string> g_logged;
std::atomic<bool> g_typing = false;  // a name is being entered: nothing of the box goes into the log

bool is_new(uintptr_t movie, const std::string& path, const std::string& value) {
    std::string& last = g_logged[{movie, path}];
    if (last == value && !value.empty()) return false;
    last = value;
    return true;
}

std::set<std::string> g_public;  // texts of ordinary fields

void lost_event(const char* what) {
    static std::atomic<int> count = 0;
    if (++count <= 50) log_write("%s: the clip could not be read", what);
}

void on_text(uintptr_t element, const wchar_t* value) {
    Place at;
    std::wstring text;
    if (!find_place(element, at) || (value && !read_string(value, text))) return lost_event("text");
    const std::string movie = short_movie_name(at.name);
    if (is_typed(at.path)) return;
    std::lock_guard lock(g_mutex);
    // In a fight this line says who paused; in the main menu it is a description.
    const bool paused_by = g_fight.state == 7 && at.path.find("bottomLeftMsg.message") != std::string::npos;
    // One of the profile figures is the name of another player.
    const bool figure = at.path.find("StatTextInterface.Cell_") != std::string::npos && at.path.find("value.ValueText") != std::string::npos;
    const bool guild_entry = is_guild_entry(at.path) || (g_typing && movie == "ui_c_MsgBox");
    const bool account_name = paused_by || figure || is_account_name(at.path) || guild_entry;
    if (account_name) {
        const std::string value = to_utf8(clean_text(text));
        if (value.size() > (guild_entry ? 2 : 0) && !g_public.count(value)) speech::hide_in_log(figure ? ": " + value : value);
    }
    else if (g_public.size() < 20000) g_public.insert(to_utf8(clean_text(text)));  // fighters stand in fields for names too
    if (!account_name && is_new(at.movie, at.path, to_utf8(text))) log_write("text  %s | %s = \"%s\"", movie.c_str(), at.path.c_str(), to_utf8(text).c_str());
    g_reader.text_set(at.movie, at.name, at.path, text, GetTickCount());
}

// The prompt does not tell where the object is, so the sound comes from the middle.
void on_arena_prompt(int side, bool on) {
    if (!g_arena[side].shown(on, GetTickCount()) || side != g_player - 1) return;
    if (!g_fight.view.live || g_fight.view.scene || !g_in_front) return;
    static int logged = 0;
    if (++logged <= 400) log_write("arena object, sound %d%%", g_arena_volume);
    if (g_arena_volume) play_sample(Cue::ArenaObject, g_arena_volume, 0);
}

// The currency is asked for in the pad hook or by a key, but only the thread of the window may call the game's
// function. It also has to be the thread that fills the menus, which is checked rather than assumed.
std::atomic<HWND> g_window = nullptr;
std::atomic<DWORD> g_window_thread = 0;
std::atomic<bool> g_menus_on_window_thread = false;
const UINT kSayCurrency = RegisterWindowMessageW(L"InjusticeAccess.SayCurrency");

void ask_currency() {
    if (g_menu_open || g_reader.is_fighting() || !g_in_front) return;
    if (const HWND window = g_window) PostMessageW(window, kSayCurrency, 0, 0);
}

void say_currency() {
    Wallet wallet;
    const bool known = g_menus_on_window_thread && read_wallet(wallet);
    if (!g_menus_on_window_thread) log_write("currency: the menus are filled by another thread");
    std::lock_guard lock(g_mutex);
    if (known) log_write("currency: %d %d %d %d", wallet.amount[0], wallet.amount[1], wallet.amount[2], wallet.amount[3]);
    speech::say(known ? to_utf8(wallet_text(wallet)) : "No currency to read", true);
}

void on_call(uintptr_t element, const std::string& method, const std::string& argument) {
    Place at;
    if (!find_place(element, at)) return lost_event("call");
    if (GetCurrentThreadId() == g_window_thread) g_menus_on_window_thread = true;
    const std::string movie = short_movie_name(at.name), path = at.path + "." + method;
    if (is_typed(path)) return;
    std::lock_guard lock(g_mutex);
    if (method == "setPlayerNameText") {  // the game's script puts the name into the text itself
        std::wstring account(argument.size(), L'\0');
        account.resize(MultiByteToWideChar(CP_UTF8, 0, argument.data(), (int)argument.size(), account.data(), (int)account.size()));
        speech::hide_in_log(to_utf8(clean_text(account)));
        return g_reader.text_set(at.movie, at.name, at.path + ".playerName", account, GetTickCount());
    }
    // Meters and timers are moved by frame number many times a second.
    const bool frame = !argument.empty() && argument.find_first_not_of("0123456789") == std::string::npos;
    const bool in_fight = movie.compare(0, 5, "ui_i_") == 0;
    if (!(frame && in_fight) && !is_account_name(path) && is_new(at.movie, path, argument)) log_write("call  %s | %s (%s)", movie.c_str(), path.c_str(), argument.c_str());
    if (method == "gotoAndPlay" && (argument == "BuildOn" || argument == "BuildOff"))
        for (int side = 0; side < 2; ++side)
            if (at.path.ends_with(side ? "HUDBase.interactableRight" : "HUDBase.interactableLeft")) on_arena_prompt(side, argument == "BuildOn");
    g_reader.function_called(at.movie, at.name, path, argument, GetTickCount());
}

// Formats a Scaleform argument list. Stops at anything unknown, because the
// size of an unknown argument is unknown too.
std::string format_arguments(const char* format, va_list args) {
    std::string spec, out;
    if (!format || !read_string(format, spec)) return out;
    for (size_t i = 0; i < spec.size(); ++i) {
        if (spec[i] != '%') { out += spec[i]; continue; }
        const std::string rest = spec.substr(i + 1);
        char number[64];
        if (rest.compare(0, 1, "s") == 0 || rest.compare(0, 2, "hs") == 0) {
            std::string value;
            if (read_string(va_arg(args, const char*), value)) out += value;
            i += rest[0] == 'h' ? 2 : 1;
        } else if (rest.compare(0, 2, "ls") == 0) {
            std::wstring value;
            if (read_string(va_arg(args, const wchar_t*), value)) out += to_utf8(value);
            i += 2;
        } else if (!rest.empty() && (rest[0] == 'd' || rest[0] == 'i' || rest[0] == 'u')) {
            std::snprintf(number, sizeof number, "%d", va_arg(args, int));
            out += number;
            i += 1;
        } else if (!rest.empty() && rest[0] == 'f') {
            std::snprintf(number, sizeof number, "%g ", va_arg(args, double));
            out += number;
            i += 1;
        } else {
            return out + "...";
        }
    }
    return out;
}

// ---- hook bodies ----------------------------------------------------------

using Label = uintptr_t (*)(uintptr_t, const char*);
using Number = uintptr_t (*)(uintptr_t, uint32_t);
using WideText = uintptr_t (*)(uintptr_t, const wchar_t*);
using InvokeArgs = uintptr_t (*)(uintptr_t, const char*, const char*, va_list);
using LoadMovie = uintptr_t (*)(uintptr_t, const char*, uintptr_t, uintptr_t, uintptr_t, uintptr_t, uintptr_t, uintptr_t);
using Destroy = uintptr_t (*)(uintptr_t);
using ReplaceTokens = uintptr_t (*)(uintptr_t, uintptr_t);
using Contact = uintptr_t (*)(uintptr_t, float, float, float, uintptr_t, uintptr_t, uintptr_t, uintptr_t, uintptr_t, uintptr_t, uintptr_t, uintptr_t);

Label o_play_label, o_stop_at_label, o_invoke;
Number o_play_frame, o_stop_at_frame, o_set_visible;
WideText o_set_text, o_set_html_text, o_html_or_clear, o_text_or_clear;
InvokeArgs o_invoke_args;
LoadMovie o_load_movie;
Destroy o_destroy_movie;
ReplaceTokens o_replace_tokens;
Contact o_contact;

uintptr_t h_play_label(uintptr_t element, const char* label) {
    std::string name;
    if (read_string(label, name)) on_call(element, "gotoAndPlay", name);
    return o_play_label(element, label);
}
uintptr_t h_stop_at_label(uintptr_t element, const char* label) {
    std::string name;
    if (read_string(label, name)) on_call(element, "gotoAndStop", name);
    return o_stop_at_label(element, label);
}
uintptr_t h_play_frame(uintptr_t element, uint32_t frame) {
    on_call(element, "gotoAndPlay", std::to_string(frame));
    return o_play_frame(element, frame);
}
uintptr_t h_stop_at_frame(uintptr_t element, uint32_t frame) {
    on_call(element, "gotoAndStop", std::to_string(frame));
    return o_stop_at_frame(element, frame);
}
uintptr_t h_invoke(uintptr_t element, const char* name) {
    std::string method;
    if (read_string(name, method)) on_call(element, method, "");
    return o_invoke(element, name);
}
uintptr_t h_invoke_args(uintptr_t element, const char* name, const char* format, va_list args) {
    std::string method;
    if (read_string(name, method)) {
        va_list copy;
        va_copy(copy, args);
        on_call(element, method, format_arguments(format, copy));
        va_end(copy);
    }
    return o_invoke_args(element, name, format, args);
}
uintptr_t h_set_visible(uintptr_t element, uint32_t visible) {
    Place at;
    if (find_place(element, at)) {
        std::lock_guard lock(g_mutex);
        const std::string movie = short_movie_name(at.name);
        if (is_new(at.movie, at.path + " visible", visible ? "1" : "0")) log_write("show  %s | %s %u", movie.c_str(), at.path.c_str(), (unsigned)visible);
        g_reader.visible_set(at.movie, at.name, at.path, visible != 0);
    }
    return o_set_visible(element, visible);
}
uintptr_t h_set_text(uintptr_t element, const wchar_t* value) {
    on_text(element, value);
    return o_set_text(element, value);
}
uintptr_t h_set_html_text(uintptr_t element, const wchar_t* value) {
    on_text(element, value);
    return o_set_html_text(element, value);
}
// These two clear the text themselves when there is none, and use SetHtmlText otherwise.
uintptr_t h_html_or_clear(uintptr_t element, const wchar_t* value) {
    if (!value) on_text(element, nullptr);
    return o_html_or_clear(element, value);
}
uintptr_t h_text_or_clear(uintptr_t element, const wchar_t* value) {
    if (!value) on_text(element, nullptr);
    return o_text_or_clear(element, value);
}

uintptr_t h_load_movie(uintptr_t self, const char* name, uintptr_t a, uintptr_t b, uintptr_t c, uintptr_t d, uintptr_t e, uintptr_t f) {
    std::string movie_name;
    read_string(name, movie_name);
    const uintptr_t movie = o_load_movie(self, name, a, b, c, d, e, f);
    std::lock_guard lock(g_mutex);
    log_write("open  %s%s", movie_name.c_str(), movie ? "" : " failed");
    if (movie) {
        std::erase_if(g_logged, [&](const auto& entry) { return entry.first.first == movie; });
        g_reader.movie_opened(movie, movie_name);
    }
    return movie;
}

uintptr_t h_destroy_movie(uintptr_t movie) {
    std::string name;
    read_string(read_pointer(movie + kMovieName), name);
    {
        std::lock_guard lock(g_mutex);
        log_write("close %s", name.c_str());
        std::erase_if(g_logged, [&](const auto& entry) { return entry.first.first == movie; });
        g_reader.movie_closed(movie);
    }
    return o_destroy_movie(movie);
}

// The game's std::wstring: up to 7 letters inside, more behind a pointer.
bool read_wstring(uintptr_t object, std::wstring& out) {
    uint64_t size = 0, capacity = 0;
    if (!read_bytes(object + 0x10, &size, 8) || !read_bytes(object + 0x18, &capacity, 8) || size > 8192 || capacity < size) return false;
    out.resize(size);
    return !size || read_bytes(capacity >= 8 ? read_pointer(object) : object, out.data(), size * sizeof(wchar_t));
}

// Tokens in "[...]", without those that only make space.
std::vector<std::wstring> tokens_in(const std::wstring& text) {
    std::vector<std::wstring> out;
    for (size_t at = text.find(L'['); at != std::wstring::npos; at = text.find(L'[', at + 1)) {
        const size_t end = text.find(L']', at);
        if (end == std::wstring::npos) break;
        const std::wstring token = text.substr(at + 1, end - at - 1);
        if (!token.empty() && token[0] != L'Q') out.push_back(token);
    }
    return out;
}

// The game writes "[Confirm]" and puts in the button of the device in use here.
uintptr_t h_replace_tokens(uintptr_t self, uintptr_t text) {
    std::wstring before, after;
    const bool read = read_wstring(text, before);
    const uintptr_t result = o_replace_tokens(self, text);
    if (read && before.find(L'[') != std::wstring::npos && read_wstring(text, after)) {
        const auto raw = tokens_in(before), shown = tokens_in(after);
        std::lock_guard lock(g_mutex);
        if (raw.size() != shown.size()) {
            if (is_new(0, to_utf8(before), to_utf8(after))) log_write("buttons \"%s\" became \"%s\", not understood", to_utf8(before).c_str(), to_utf8(after).c_str());
            return result;
        }
        for (size_t i = 0; i < raw.size(); ++i) {
            if (raw[i] == shown[i]) {  // a pad again after the keyboard, where [Y] was the key W
                g_reader.token_learned(raw[i], shown[i]);
                continue;
            }
            if (is_new(0, to_utf8(raw[i]), to_utf8(shown[i]))) log_write("button [%s] is [%s]", to_utf8(raw[i]).c_str(), to_utf8(shown[i]).c_str());
            g_reader.token_learned(raw[i], shown[i]);
        }
    }
    return result;
}

// Every attack that touches a fighter arrives here, blocked ones too, also while nobody can lose health.
// Without an attack (poison, scripts) the kind is 22, which the cues ignore.
uintptr_t h_contact(uintptr_t victim, float scale, float damage, float extra, uintptr_t attacker, uintptr_t blocked, uintptr_t move, uintptr_t kind, uintptr_t hit,
                    uintptr_t flag, uintptr_t a, uintptr_t b) {
    {
        std::lock_guard lock(g_mutex);
        const int player = victim == g_fight.fighter[0] ? 0 : victim == g_fight.fighter[1] ? 1 : -1;
        const uint32_t height = static_cast<uint32_t>(kind);  // only the lower half of a stack place is set
        const bool held = static_cast<uint32_t>(blocked) == 1;
        static int logged = 0;
        if (++logged <= 400) log_write("contact player %d damage %.4f %.4f kind %u blocked %u, %s", player + 1, scale, damage, (unsigned)height, (unsigned)static_cast<uint32_t>(blocked), describe(g_fight).c_str());
        if (player >= 0) g_cues.contact(player, attack_kind_2(height), held, GetTickCount());
        if (player >= 0) g_reader.contact(player, damage, held, GetTickCount());
    }
    return o_contact(victim, scale, damage, extra, attacker, blocked, move, kind, hit, flag, a, b);
}

// Entering a name, see "Text entry" in engine-findings.md. The game's own box keeps this function busy until it
// closes; Steam's keyboard only starts here.
using TextEntry = uintptr_t (*)(uintptr_t, uintptr_t, uintptr_t, uintptr_t, uintptr_t, uintptr_t, uintptr_t, uintptr_t);
TextEntry o_text_entry;
constexpr uintptr_t kNoBigPicture = 0x85175F, kEntryState = 0x43CEE08;  // the jump to the own box; 1: open, 4: refused

// "je" or "jmp" to the same place.
void choose_text_box(bool own) {
    static const uint8_t kAsked[] = {0x0F, 0x84}, kAlways[] = {0x90, 0xE9};
    const uintptr_t address = game_slide() + kNoBigPicture;
    uint8_t now[2] = {};
    DWORD before = 0;
    if (!read_bytes(address, now, 2) || (memcmp(now, kAsked, 2) && memcmp(now, kAlways, 2))) return log_write("text entry: unexpected code, the choice of the box is left alone");
    const uint8_t* const wanted = own ? kAlways : kAsked;
    if (!memcmp(now, wanted, 2) || !VirtualProtect(reinterpret_cast<void*>(address), 2, PAGE_EXECUTE_READWRITE, &before)) return;
    memcpy(reinterpret_cast<void*>(address), wanted, 2);
    VirtualProtect(reinterpret_cast<void*>(address), 2, before, &before);
    FlushInstructionCache(GetCurrentProcess(), reinterpret_cast<void*>(address), 2);
}

uintptr_t h_text_entry(uintptr_t self, uintptr_t length, uintptr_t mode, uintptr_t title, uintptr_t a, uintptr_t text, uintptr_t b, uintptr_t c) {
    std::wstring prompt;
    read_string(read_pointer(title), prompt);
    {
        std::lock_guard lock(g_mutex);
        bool own = false;
        for (const MenuRow& row : g_menu.rows()) if (row.key == L"OwnTextBox") own = row.value;
        choose_text_box(own);
        g_typing = true;
        g_reader.set_typing(true);
        log_write("text entry \"%s\", up to %u letters, own box %s", to_utf8(prompt).c_str(), static_cast<unsigned>(length), own ? "wanted" : "not wanted");
    }
    const uintptr_t result = o_text_entry(self, length, mode, title, a, text, b, c);
    uint32_t state = 0;
    read_bytes(game_slide() + kEntryState, &state, 4);
    std::lock_guard lock(g_mutex);
    g_typing = false;
    g_reader.set_typing(false);
    log_write("text entry returned, state %u", state);
    if (state == 1) speech::say(to_utf8(clean_text(prompt)) + (prompt.empty() ? "" : ", ") + "Steam's keyboard is open. This mod cannot read it.", true);
    return result;
}

using GetPadState = DWORD(WINAPI*)(DWORD, XINPUT_STATE*);
GetPadState o_get_pad_state;
PadRouter g_pads;

// The game still receives the speech button. Only while the settings menu is
// open, and until its last button is let go, the game sees a pad at rest.
DWORD WINAPI h_get_pad_state(DWORD pad, XINPUT_STATE* state) {
    static uint32_t held_pads = 0;  // guarded by g_mutex
    const DWORD result = o_get_pad_state(pad, state);
    if (pad >= XUSER_MAX_COUNT) return result;
    std::lock_guard lock(g_mutex);
    const uint32_t now = GetTickCount();
    bool down = false, chord = false;
    if (result == ERROR_SUCCESS && state) {
        XINPUT_GAMEPAD& real = state->Gamepad;
        down = real.wButtons & XINPUT_GAMEPAD_BACK;
        static bool stick_was_down[XUSER_MAX_COUNT] = {};
        const bool stick_down = real.wButtons & XINPUT_GAMEPAD_LEFT_THUMB;
        if (stick_down && !stick_was_down[pad]) ask_currency();
        stick_was_down[pad] = stick_down;
        static int right_was[XUSER_MAX_COUNT] = {};  // the right stick reads tutorials; the game uses it for nothing there
        static bool right_was_down[XUSER_MAX_COUNT] = {};
        const bool right_down = real.wButtons & XINPUT_GAMEPAD_RIGHT_THUMB;
        const int height = real.sThumbRY, limit = right_was[pad] ? 10000 : 20000;
        const int right = height > limit ? 1 : height < -limit ? -1 : 0;
        if (!g_menu_open) {
            if (right_down && !right_was_down[pad]) g_reader.lesson_command(Reader::LessonMove::All);
            else if (!right_down && right && right != right_was[pad]) g_reader.lesson_command(right > 0 ? Reader::LessonMove::Previous : Reader::LessonMove::Next);
        }
        right_was[pad] = right;
        right_was_down[pad] = right_down;
        PadInput seen = {real.wButtons, real.bLeftTrigger, real.bRightTrigger, real.sThumbLX, real.sThumbLY, real.sThumbRX, real.sThumbRY};
        bool wants_open = false, refused = false;
        const auto command = g_pads.filter(static_cast<int>(pad), seen, now, g_menu_open, may_open(), wants_open, refused, chord);
        if (wants_open) open_menu();
        if (refused) refuse_menu();
        if (command != SettingsMenu::None) menu_command(command);
        real = {seen.buttons, seen.left_trigger, seen.right_trigger, seen.lx, seen.ly, seen.rx, seen.ry};
    }
    if (chord) g_reader.cancel_speech_button();
    const uint32_t before = held_pads;
    held_pads = down ? held_pads | (1u << pad) : held_pads & ~(1u << pad);
    if (held_pads || before) g_reader.speech_button(held_pads != 0, now);
    if (chord) g_reader.cancel_speech_button();
    if (!before && held_pads) log_write("speech button, %s", describe(g_fight).c_str());
    return result;
}

using WindowProc = LRESULT(WINAPI*)(HWND, UINT, WPARAM, LPARAM);
WindowProc o_window_proc;
KeyGate g_keys;

void menu_key(WPARAM key, bool repeated) {
    switch (key) {
        case VK_UP: return menu_command(SettingsMenu::Up);
        case VK_DOWN: return menu_command(SettingsMenu::Down);
        case VK_LEFT: return menu_command(SettingsMenu::Left);
        case VK_RIGHT: return menu_command(SettingsMenu::Right);
    }
    if (repeated) return;
    switch (key) {
        case VK_HOME: return menu_command(SettingsMenu::First);
        case VK_END: return menu_command(SettingsMenu::Last);
        case VK_RETURN: case VK_SPACE: return menu_command(SettingsMenu::Accept);
        case VK_F1: return menu_command(SettingsMenu::Help);
        case VK_DELETE: return menu_command(SettingsMenu::Default);
        case VK_F2: case VK_ESCAPE: return menu_command(SettingsMenu::Back);
    }
}

// This game takes its keys from the ordinary messages, so keeping one back is enough.
LRESULT WINAPI h_window_proc(HWND window, UINT message, WPARAM wide, LPARAM data) {
    g_window = window;
    g_window_thread = GetCurrentThreadId();
    if (message == kSayCurrency && kSayCurrency) { say_currency(); return 0; }
    if (message == WM_ACTIVATEAPP) { g_in_front = wide != 0; log_write("window %s", wide ? "in front" : "in the background"); }
    if (message == WM_CHAR && g_menu_open) return 0;
    if (message == WM_KEYDOWN || message == WM_KEYUP) {
        std::lock_guard lock(g_mutex);
        const bool up = message == WM_KEYUP, repeated = data & (1 << 30), was_open = g_menu_open;
        if (!up) {
            if (was_open) menu_key(wide, repeated);
            else if (wide == VK_F2 && !repeated) may_open() ? open_menu() : refuse_menu();
            else if (wide == VK_F3 && !repeated) g_reader.read_screen();
            else if (wide == VK_F4 && !repeated) ask_currency();
        }
        if (!g_keys.pass(static_cast<unsigned>(wide), up, was_open || wide == VK_F2 || wide == VK_F3 || wide == VK_F4)) return 0;
    }
    return o_window_proc(window, message, wide, data);
}

struct Site {
    const char* name;
    uintptr_t address;
    const char* bytes;  // hex
    void* detour;
    void** original;
    bool optional = false;  // without it only a part is missing
};

const Site kSites[] = {
    {"PlayLabel", 0x1214CF0, "40 57 48 83 EC 30 48 C7 44 24 20 FE FF FF FF 48 89 5C 24 48 48 89 74 24", (void*)h_play_label, (void**)&o_play_label},
    {"PlayFrame", 0x1214DA0, "48 89 5C 24 10 57 48 83 EC 20 83 79 38 00 8B FA 48 8B D9 74 5E B9 28 00", (void*)h_play_frame, (void**)&o_play_frame},
    {"StopAtLabel", 0x1214E40, "40 57 48 83 EC 30 48 C7 44 24 20 FE FF FF FF 48 89 5C 24 48 48 89 74 24", (void*)h_stop_at_label, (void**)&o_stop_at_label},
    {"StopAtFrame", 0x1214EF0, "48 89 5C 24 10 57 48 83 EC 20 83 79 38 00 8B FA 48 8B D9 74 5E B9 28 00", (void*)h_stop_at_frame, (void**)&o_stop_at_frame},
    {"SetText", 0x12175C0, "40 57 48 83 EC 30 48 C7 44 24 20 FE FF FF FF 48 89 5C 24 48 48 89 74 24", (void*)h_set_text, (void**)&o_set_text},
    {"SetHtmlText", 0x12164E0, "40 57 48 83 EC 30 48 C7 44 24 20 FE FF FF FF 48 89 5C 24 48 48 8B FA 48", (void*)h_set_html_text, (void**)&o_set_html_text},
    {"HtmlOrClear", 0x1216550, "40 53 48 83 EC 30 48 C7 44 24 20 FE FF FF FF 48 8B D9 48 85 D2 74 15 48", (void*)h_html_or_clear, (void**)&o_html_or_clear},
    {"TextOrClear", 0x12165E0, "40 53 48 83 EC 30 48 C7 44 24 20 FE FF FF FF 48 8B D9 48 85 D2 74 07 E8", (void*)h_text_or_clear, (void**)&o_text_or_clear},
    {"Invoke", 0x1215030, "40 57 48 83 EC 50 48 C7 44 24 40 FE FF FF FF 48 89 5C 24 68 48 89 74 24", (void*)h_invoke, (void**)&o_invoke},
    {"InvokeArgs", 0x1215150, "48 8B C4 55 41 54 41 55 41 56 41 57 48 8D A8 28 FF FF FF 48 81 EC B0 01", (void*)h_invoke_args, (void**)&o_invoke_args},
    {"SetVisible", 0x12169E0, "48 89 5C 24 10 57 48 83 EC 20 83 79 38 00 8B FA 48 8B D9 74 5E B9 28 00", (void*)h_set_visible, (void**)&o_set_visible},
    {"LoadMovie", 0x1031C80, "48 8B C4 44 89 40 18 48 89 48 08 55 56 57 41 54 41 55 41 56 41 57 48 8D", (void*)h_load_movie, (void**)&o_load_movie},
    {"DestroyMovie", 0x100B440, "40 57 48 83 EC 30 48 C7 44 24 20 FE FF FF FF 48 89 5C 24 48 48 89 6C 24", (void*)h_destroy_movie, (void**)&o_destroy_movie},
    {"ReplaceTokens", 0x5687C0, "48 89 5C 24 08 48 89 74 24 10 57 48 83 EC 20 48 8B DA 48 8B F1 48 8B CB", (void*)h_replace_tokens, (void**)&o_replace_tokens, true},
    {"Contact", 0x941A00, "40 53 56 57 41 54 41 56 48 83 EC 70 0F 29 74 24 60 48 8B F1 0F 29 7C 24", (void*)h_contact, (void**)&o_contact, true},
    {"TextEntry", 0x8515F0, "40 55 56 57 41 54 41 55 41 56 41 57 48 8D AC 24 10 FE FF FF 48 81 EC F0 02 00 00", (void*)h_text_entry, (void**)&o_text_entry, true},
    {"GetPadState", 0x2CBBB2C, "FF 25 8E C5 3F 00 FF 25 90 C5 3F 00 FF 25 92 C5 3F 00", (void*)h_get_pad_state, (void**)&o_get_pad_state, true},
    {"WindowProc", 0x2322FB0, "48 89 5C 24 08 48 89 6C 24 10 48 89 74 24 18 48 89 7C 24 20 41 56 48 83", (void*)h_window_proc, (void**)&o_window_proc, true},
};

bool bytes_match(uintptr_t address, const char* pattern) {
    for (const char* p = pattern; *p; ++address) {
        unsigned expected = 0;
        uint8_t actual = 0;
        if (!read_bytes(address, &actual, 1) || std::sscanf(p, "%2x", &expected) != 1 || expected != actual) return false;
        p += p[2] ? 3 : 2;
    }
    return true;
}

// Many functions begin alike, so the build itself is checked too: link time and size in the header.
bool known_build() {
    constexpr uint32_t kLinkTime = 0x699696AB, kImageSize = 0x4D23000;
    const uintptr_t base = game_slide();
    uint32_t header = 0, time = 0, size = 0;
    if (!read_bytes(base + 0x3C, &header, 4) || !read_bytes(base + header + 8, &time, 4) || !read_bytes(base + header + 0x50, &size, 4)) return false;
    log_write("game: link time %08x, size %08x", (unsigned)time, (unsigned)size);
    return time == kLinkTime && size == kImageSize;
}

// States whenever they change, and positions every few seconds: the evidence
// for what the static analysis could not show.
void log_fight(uint32_t now) {
    static uint32_t state = 0, round = 0, last = 0;
    const bool changed = g_fight.state != state || g_fight.round != round;
    if (!changed && !(g_fight.fighter[1] && now - last > 3000)) return;
    state = g_fight.state;
    round = g_fight.round;
    last = now;
    log_write("fight %s", describe(g_fight).c_str());
}

DWORD WINAPI tick_thread(void*) {
    for (;;) {
        Sleep(15);
        std::lock_guard lock(g_mutex);
        const uint32_t now = GetTickCount();
        g_fight = read_fight();
        find_my_side();
        log_fight(now);
        g_reader.set_health(g_fight.health[0], g_fight.health[1]);
        g_fight.view.scene = g_reader.in_scene();
        // Not in the fights behind the title screen, the benchmark (round -1), the entrances and after the last hit (flag 4 is off).
        if (!g_reader.is_fighting() || g_fight.round == 0xFFFFFFFF || !(g_fight.flags & 4)) g_fight.view.live = false;
        static bool was_paused = false, was_scene = false;
        static uint32_t menus = 0;
        if (menus != g_reader.menus_over_fight() || !g_in_front) g_cues.pause(now);
        menus = g_reader.menus_over_fight();
        g_cues.update(g_fight.view, now);
        const bool quiet = (g_fight.view.scene && !was_scene) || (g_cues.paused() && !was_paused);
        was_scene = g_fight.view.scene;
        was_paused = g_cues.paused();
        if (quiet) audio::stop();
        g_reader.tick(now);
    }
}

}  // namespace

bool install(const std::wstring& settings_file) {
    g_settings_file = settings_file;
    crash_log::start(settings_file.substr(0, settings_file.find_last_of(L"\\/")) + L"\\injustice-access.crash.txt");
    std::vector<MenuRow> rows = settings_rows();
    for (MenuRow& row : rows)
        if (!is_listen_row(row)) row.value = valid_value(row, GetPrivateProfileIntW(row.section.c_str(), row.key.c_str(), row.standard, settings_file.c_str()));
    g_menu.load(rows);
    apply_options();
    g_reader.set_position_source([] { return g_cues.position(); });

    other_mod::warn(settings_file.substr(0, settings_file.find_last_of(L"\\/")));
    if (!known_build()) { log_write("hooks: unknown game build; nothing was hooked"); return false; }
    const uintptr_t base = game_slide();
    for (const Site& site : kSites)
        if (!site.optional && !bytes_match(base + site.address, site.bytes)) { log_write("hooks: %s does not match; nothing was hooked", site.name); return false; }
    if (MH_Initialize() != MH_OK) return false;
    unsigned count = 0;
    for (const Site& site : kSites) {
        const bool match = bytes_match(base + site.address, site.bytes);
        const MH_STATUS status = match ? MH_CreateHook(reinterpret_cast<void*>(base + site.address), site.detour, site.original) : MH_ERROR_UNSUPPORTED_FUNCTION;
        if (status == MH_OK) { ++count; continue; }
        log_write("hooks: %s left out: %s", site.name, MH_StatusToString(status));
        if (site.optional) continue;
        MH_Uninitialize();
        return false;
    }
    const MH_STATUS status = MH_EnableHook(MH_ALL_HOOKS);
    log_write("hooks: %u sites, %s", count, MH_StatusToString(status));
    if (status != MH_OK) { MH_Uninitialize(); return false; }
    CloseHandle(CreateThread(nullptr, 0, tick_thread, nullptr, 0, nullptr));
    return true;
}

}  // namespace hooks
}  // namespace ija
