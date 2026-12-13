// SPDX-License-Identifier: GPL-3.0-only
#include "ui_model.h"

#include <algorithm>
#include <cstdlib>
#include <cwctype>
#include <set>

#include "labels.h"
#include "screens.h"

namespace ija {
namespace {

// The game sends several calls for one focus change; wait until they stop.
constexpr uint32_t kSettleMs = 60;
// Never hold an announcement back longer than this.
constexpr uint32_t kMaxWaitMs = 250;
// Messages are filled in over several frames, so they get more time.
constexpr uint32_t kGroupSettleMs = 200;
constexpr uint32_t kGroupMaxWaitMs = 3000;
constexpr uint32_t kUrgentSettleMs = 30;
// A combo counts as finished when its counter has been still for this long.
constexpr uint32_t kSceneClockMs = 1500;   // a clock step this long after a scene began means it is over
constexpr uint32_t kHealthSettleMs = 600;  // health in words waits for the combo to end
constexpr uint32_t kComboSettleMs = 1000;
// A description arriving within this time belongs to the item just spoken.
constexpr uint32_t kDetailFollowsMs = 700;
// A screen that opens right after a message must not cut that message off.
constexpr uint32_t kMessageGraceMs = 4000;

std::string lower(std::string s) {
    for (char& c : s) if (c >= 'A' && c <= 'Z') c += 32;
    return s;
}

bool starts_with(const std::string& s, const std::string& prefix) { return s.compare(0, prefix.size(), prefix) == 0; }

// "optionLeftButton" and similar fields hold a glyph of the button font, which
// is a picture of a controller button, not readable text.
bool is_button_glyph(const std::string& path) {
    const std::string p = lower(path);
    return p.find("button.text") != std::string::npos || p.find("optionleftbutton") != std::string::npos ||
           p.find("optionrightbutton") != std::string::npos;
}

// Texts that are the message of a screen without any focus.
bool is_screen_message(const std::string& movie, const std::string& path) {
    return (movie == "ui_s_SplashScreen" && path.find("pressStart") != std::string::npos) ||
           (movie == "ui_s_legal" && path.find("saveWarning") != std::string::npos) ||
           (movie == "ui_s_controllerSelect" && path.find("controllerPrompt0.promptLabel") != std::string::npos);
}

// The same path with numbers removed: equal for items of one list.
std::string shape(const std::string& path) {
    std::string out;
    for (char c : path) if (c < '0' || c > '9') out += c;
    return out;
}

bool is_number(const std::string& s) {
    return !s.empty() && s.size() < 6 && s.find_first_not_of("0123456789") == std::string::npos;
}

// Adds a text unless it repeats one already there. The game shows many labels
// twice (shadow copies), or once alone and once with the value appended.
void add_part(std::vector<std::wstring>& parts, const std::wstring& text) {
    // Numbers repeat by chance: 6 losses next to 68 % are no copies.
    const bool words = std::any_of(text.begin(), text.end(), [](wchar_t c) { return std::iswalpha(c); });
    for (std::wstring& part : parts) {
        if (!words) break;
        if (part.compare(0, text.size(), text) == 0) return;
        if (text.compare(0, part.size(), part) == 0) { part = text; return; }
    }
    parts.push_back(text);
}

bool has_letter_or_digit(const std::wstring& s) {
    return std::any_of(s.begin(), s.end(), [](wchar_t c) { return std::iswalnum(c); });
}

bool ends_with(const std::string& s, const std::string& end) {
    return s.size() >= end.size() && s.compare(s.size() - end.size(), end.size(), end) == 0;
}

std::string leaf(const std::string& path) { return path.substr(path.rfind('.') + 1); }
std::string parent(const std::string& path) {
    const size_t dot = path.rfind('.');
    return dot == std::string::npos ? std::string() : path.substr(0, dot);
}

// Frames where "built on" is how this clip shows focus, not a screen opening.
bool is_build_focus_clip(const std::string& movie, const std::string& clip) {
    return (movie == "ui_s_ScenarioMode" && ends_with(clip, ".HighlightState")) ||
           (movie == "ui_o_onlinelist" && find_fragment(clip, "focusGroup.focus#") == clip.size()) ||
           (movie == "ui_o_koth" && find_fragment(clip, "playerContainer.focus_#") == clip.size());
}

void replace_part(std::string& s, const std::string& from, const std::string& to) {
    const size_t at = s.find(from);
    if (at != std::string::npos) s.replace(at, from.size(), to);
}

// The clips holding the texts of the item that a focus clip stands for. Most
// items contain their own texts; some screens keep the cursor separately.
std::vector<std::string> item_clips(const std::string& movie, const std::map<std::string, std::string>& labels, const std::string& focus) {
    std::string item = focus;
    const size_t pip = item.find(".PlayerPip");
    if (pip != std::string::npos) return {item.substr(0, pip)};
    if (movie == "ui_h_herocard") {
        replace_part(item, "charList.chars.cell_", "charList.chars.char_");
        replace_part(item, "playerList.players.cell_", "playerList.players.player_");
    } else if (movie == "ui_o_koth") {
        replace_part(item, "playerContainer.focus_", "playerContainer.slots.slot_");
    } else if (movie == "ui_o_onlinelist") {
        if (leaf(item) == "playerBG") return {parent(item)};
        int row = -1;
        if (find_fragment(item, "focusGroup.focus#", &row) == std::string::npos) return {item};
        // The cursor is shared by all lists; the row belongs to the visible one.
        for (const char* list : {"playerList", "leaderboard", "leaderboard_XP", "leaderboard_Arcade", "leaderboard_Themed", "roomList", "koth"}) {
            const auto state = labels.find(list);
            if (state != labels.end() && is_shown_label(state->second)) return {std::string(list) + ".item_" + std::to_string(row)};
        }
        return {};
    } else if (movie == "ui_ps_ArenaSelect" && item.find("OptionSet_") != std::string::npos) {
        const bool left = leaf(item).compare(0, 4, "Left") == 0;
        return {parent(item) + (left ? ".LeftOptionText" : ".RightOptionText"), item};
    } else if (movie == "ui_s_ScenarioMode" && leaf(item) == "HighlightState") {
        return {parent(item)};
    } else if (movie == "ui_s_WBID") {
        // Only the label; what was typed there is private.
        const std::string field = leaf(item), page = parent(item);
        if (field == "email" || field == "password") return {item + "Backing.label"};
        if (field == "passwordConfirm") return {page + ".confirmPasswordBacking.label"};
    }
    return {item};
}

// "3 of 7" for menu bars and questions, whose unused places hold "".
template <typename Texts>
std::wstring menu_position(const Texts& texts, const std::string& focus) {
    size_t digits = std::string::npos;
    for (const std::string marker : {"MenuItemNav", "dialogPopup.option", "LadderLines.LineItem_"})
        if (const size_t at = focus.find(marker); at != std::string::npos) digits = at + marker.size();
    if (digits == std::string::npos) return {};
    const std::string bar = focus.substr(0, digits);
    const int own = std::atoi(focus.c_str() + digits);
    std::set<int> used;
    for (auto it = texts.lower_bound(bar); it != texts.end() && starts_with(it->first, bar); ++it)
        if ((it->first.find(".MenuItem.Text") != std::string::npos || it->first.find(".LeftText.Text") != std::string::npos) && has_letter_or_digit(it->second.value))
            used.insert(std::atoi(it->first.c_str() + bar.size()));
    if (used.size() < 2 || !used.count(own)) return {};
    return std::to_wstring(std::distance(used.begin(), used.find(own)) + 1) + L" of " + std::to_wstring(used.size());
}

// Move data: "HIT ADVANTAGE" is "HIT", "3.00" is "3", and the minus is a word
// because screen readers tend to skip the sign.
std::wstring short_label(std::wstring label) {
    for (const wchar_t* end : {L" ADVANTAGE", L" FRAMES"})
        if (const size_t at = label.find(end); at != std::wstring::npos && at) label.resize(at);
    return label;
}

std::wstring spoken_number(std::wstring value) {
    if (value.compare(0, 2, L"\u00B7 ") == 0) value.erase(0, 2);  // a bullet before a note
    if (value.empty() || value.find_first_not_of(L"-.0123456789") != std::wstring::npos) return value;
    if (value.find(L'.') != std::wstring::npos) {
        while (value.back() == L'0') value.pop_back();
        if (value.back() == L'.') value.pop_back();
    }
    return value.size() > 1 && value[0] == L'-' ? L"minus " + value.substr(1) : value;
}

// Splits "[X] AUTO CONFIG [A] ACCEPT [B] BACK" and leaves out accept and back,
// which work the same everywhere.
std::vector<std::wstring> special_actions(const std::wstring& legend) {
    std::vector<std::wstring> out;
    for (size_t at = legend.find(L'['); at != std::wstring::npos && at < legend.size();) {
        size_t name = at;  // several tokens can stand for one action
        while (name < legend.size() && legend[name] == L'[') {
            const size_t close = legend.find(L']', name);
            if (close == std::wstring::npos) return out;
            name = close + 1;
            if (name + 1 < legend.size() && legend[name] == L' ' && legend[name + 1] == L'[') break;
        }
        const size_t next = std::min(legend.find(L'[', name), legend.size());
        std::wstring action = legend.substr(at, next - at), what = legend.substr(name, next - name);
        while (!action.empty() && action.back() == L' ') action.pop_back();
        while (!what.empty() && what.back() == L' ') what.pop_back();
        const std::wstring button = action.substr(0, 3);
        if (button != L"[A]" && button != L"[B]" && what != L" ACCEPT" && what != L" BACK" && has_letter_or_digit(what)) out.push_back(action);
        at = next;
    }
    return out;
}

// "8 of 28" in the archive grids: the game gives every used cell a lock state.
std::wstring grid_position(const std::map<std::string, std::string>& labels, const std::string& focus) {
    const std::string marker = ".Cell_Item_";
    const size_t at = focus.find(marker);
    if (at == std::string::npos) return {};
    const std::string grid = focus.substr(0, at + marker.size());
    int count = 0;
    for (auto it = labels.lower_bound(grid); it != labels.end() && starts_with(it->first, grid); ++it)
        if (ends_with(it->first, ".lockState")) ++count;
    const int own = std::atoi(focus.c_str() + grid.size());
    return count && own <= count ? std::to_wstring(own) + L" of " + std::to_wstring(count) : std::wstring();
}

// Costume, difficulty and control lists in fighter select: the panel clip.
std::string side_panel(const std::string& focus) {
    const size_t at = focus.find(".LineItem_");
    if (at == std::string::npos) return {};
    const std::string panel = focus.substr(0, at);
    return leaf(panel) == "Options_Left" || leaf(panel) == "Options_Right" ? panel : std::string();
}

// "2 of 7": the panels have eleven places and turn unused ones "off".
std::wstring panel_position(const std::map<std::string, std::string>& labels, const std::string& focus) {
    const std::string places = side_panel(focus) + ".LineItem_";
    std::set<int> used;
    for (auto it = labels.lower_bound(places); it != labels.end() && starts_with(it->first, places); ++it)
        if (parent(it->first) + ".LineItem_" == places && normalized(it->second) != "off") used.insert(std::atoi(it->first.c_str() + places.size()));
    const auto own = used.find(std::atoi(focus.c_str() + places.size()));
    if (own == used.end() || used.size() < 2) return {};
    return std::to_wstring(std::distance(used.begin(), own) + 1) + L" of " + std::to_wstring(used.size());
}

// The choice shown by an option with several choices: the one with the cursor,
// or the first place, which holds the value while the option is closed.
template <typename Texts>
std::string choice_path(const Texts& texts, const std::map<std::string, std::string>& labels, const std::string& option) {
    const std::string list = option + ".optionsToggle.option_";
    for (int i = 1; i <= 6; ++i) {
        const auto label = labels.find(list + std::to_string(i));
        if (label != labels.end() && is_focus_label(label->second)) return label->first;
    }
    return texts.count(list + "1.DescriptionText.Spacer.Text") ? list + "1" : std::string();
}

// Rows of a table whose column names stand above it: "BATMAN, WINS 13".
template <typename Texts>
std::vector<std::wstring> table_row(const std::string& movie, const Texts& texts, const std::string& item) {
    std::vector<std::wstring> out;
    size_t at = std::string::npos;
    if (movie == "ui_h_herocard") at = item.find(".chars.char_");
    else if (movie == "ui_o_onlinelist") at = item.find(".item_");
    if (at == std::string::npos) return out;
    const std::string table = item.substr(0, at);
    std::vector<std::pair<uint32_t, std::wstring>> cells;
    bool headed = false;
    for (auto it = texts.lower_bound(item + "."); it != texts.end() && starts_with(it->first, item + "."); ++it) {
        if (!has_letter_or_digit(it->second.value)) continue;
        std::string column = it->first.substr(item.size() + 1);
        column = column.substr(0, column.find('.'));
        std::string header = table + ".header." + column + ".text";
        if (starts_with(column, "col_")) header = table + ".titles.col" + column.substr(4) + ".text";
        const auto title = texts.find(header);
        std::wstring cell = it->second.value;
        headed = headed || title != texts.end();
        if (title != texts.end() && has_letter_or_digit(title->second.value) && !std::iswalpha(cell[0])) cell = title->second.value + L" " + cell;
        cells.push_back({it->second.order, cell});
    }
    if (!headed) return out;
    std::sort(cells.begin(), cells.end());
    for (auto& cell : cells) out.push_back(cell.second);
    return out;
}

// States the game shows with small pictures inside an item.
std::vector<std::wstring> states_of(const std::map<std::string, std::string>& labels, const std::string& item) {
    std::vector<std::wstring> out;
    const auto add = [&](const wchar_t* state) { if (std::find(out.begin(), out.end(), state) == out.end()) out.push_back(state); };
    for (auto it = labels.lower_bound(item); it != labels.end() && starts_with(it->first, item); ++it) {
        if (it->first.size() > item.size() && it->first[item.size()] != '.') continue;
        const std::string state = normalized(it->second), clip = lower(leaf(it->first));
        if ((clip == "lockstate" || clip == "screencontents") && state == "locked") add(L"locked");
        else if (it->first.find("NEW_tag") != std::string::npos && state == "on") add(L"new");
        else if (clip == "fav_star" && is_shown_label(state)) add(L"starred");
        else if (clip == "checkbox" && state == "check") add(L"checked");
        else if (clip == "checkbox" && (state == "empty" || state == "uncheck" || state == "off")) add(L"not checked");
        else if (clip == "stars" && state == "onestar") add(L"1 star");
        else if (clip == "stars" && state == "twostar") add(L"2 stars");
        else if (clip == "stars" && state == "threestar") add(L"3 stars");
    }
    return out;
}

std::wstring joined(const std::vector<std::wstring>& parts) {
    std::wstring line;
    for (const std::wstring& part : parts) {
        if (!line.empty()) line += line.back() == L'.' || line.back() == L':' || line.back() == L'!' || line.back() == L'?' ? L" " : L", ";
        line += part;
    }
    return line;
}

// Options whose value is a slider. The game moves a slider for every option,
// but only these rows of the settings movie contain one.
bool has_slider(const std::string& option) {
    int row = 0;
    if (find_fragment(option, "video.contents.option#", &row) != std::string::npos) return row >= 6 && row <= 11;
    if (find_fragment(option, "audio.contents.option#", &row) != std::string::npos) return row >= 2 && row <= 7;
    return false;
}

template <typename Texts>
bool has_value_text(const Texts& texts, const std::string& option) {
    for (const char* field : {".text.contents.dtText", ".text.contents.dtText.text"})
        if (const auto it = texts.find(option + field); it != texts.end() && has_letter_or_digit(it->second.value)) return true;
    return false;
}

bool is_gate(const std::string& clip, const TextGroup& group) {
    return *group.gate && (clip == group.gate || ends_with(clip, std::string(".") + group.gate));
}

// The clip whose frame label says how many buttons a story button sequence shows.
bool is_sequence_clip(const std::string& clip) {
    return leaf(clip) == "ButtonSequence" || (leaf(clip) == "backing" && leaf(parent(clip)) == "ButtonSequence");
}

bool in_group(const std::string& movie, const std::string& path) {
    for (const TextGroup& group : text_groups())
        if (movie_matches(group.movie, movie))
            for (const char* field : group.fields)
                if (find_fragment(path, field) != std::string::npos) return true;
    return false;
}

}  // namespace

bool is_private_field(const std::string& path) {
    const std::string p = lower(path);
    // What is typed into the game's text entry box, which can be a password.
    if (p.find("dynamic_text") != std::string::npos) return true;
    const bool field = p.find("password") != std::string::npos || p.find("email") != std::string::npos;
    return field && p.find(".label.") == std::string::npos;
}

bool is_focus_label(const std::string& label) {
    static const char* const kLabels[] = {"gainfocus", "gainfocus2", "focused", "focus", "focusfromparent",
        "buildfocusfromleft", "buildfocusfromright", "selectbuildon", "textboxselectbuildon",
        "togglefocus", "sliderfocus", "singlefocus", "highlighton", "buildfocus",
        "uphighlight", "downhighlight", "statichighlight"};
    const std::string n = normalized(label);
    return std::any_of(std::begin(kLabels), std::end(kLabels), [&](const char* l) { return n == l; });
}

bool is_unfocus_label(const std::string& label) {
    static const char* const kLabels[] = {"losefocus", "losefocus2", "unfocused", "unfocused2", "unfocus", "off",
        "losefocustoleft", "losefocustoright", "selectbuildoff", "textboxselectbuildoff", "nofocus",
        "toggleunfocus", "sliderunfocus", "singleunfocus", "highlightoff", "buildoff", "snapfocusoff"};
    const std::string n = normalized(label);
    return std::any_of(std::begin(kLabels), std::end(kLabels), [&](const char* l) { return n == l; });
}

// The game writes buttons as tokens such as "[D][L][X]" and its movies replace
// them by pictures. The names follow the picture each token stands for; a token
// not listed is spoken as the game writes it.
std::wstring speak_tokens(const std::wstring& text) {
    static const std::map<std::wstring, std::wstring> kNames = {
        {L"U", L"Up"}, {L"D", L"Down"}, {L"L", L"Left"}, {L"R", L"Right"},
        {L"Up", L"Up"}, {L"Down", L"Down"}, {L"Towards", L"Toward"}, {L"Away", L"Away"},
        {L"TowardsUp", L"Toward Up"}, {L"TowardsDown", L"Toward Down"}, {L"AwayUp", L"Away Up"}, {L"AwayDown", L"Away Down"},
        {L"LSH", L"Left Shoulder"}, {L"RSH", L"Right Shoulder"}, {L"LTRIG", L"Left Trigger"}, {L"RTRIG", L"Right Trigger"},
        {L"LThumb", L"Left Stick"}, {L"RThumb", L"Right Stick"}, {L"+", L"plus"}, {L",", L","}, {L"-", L"minus"},
        {L"Key_ArUp", L"Up Arrow"}, {L"Key_ArDwn", L"Down Arrow"}, {L"Key_ArLft", L"Left Arrow"}, {L"Key_ArRht", L"Right Arrow"},
        {L"Key_LShft", L"Left Shift"}, {L"Key_RShft", L"Right Shift"}, {L"Key_LCtrl", L"Left Control"}, {L"Key_RCtrl", L"Right Control"},
        {L"Key_LAlt", L"Left Alt"}, {L"Key_RAlt", L"Right Alt"}, {L"Key_PgUp", L"Page Up"}, {L"Key_PgDn", L"Page Down"},
        {L"Key_Ent", L"Enter"}, {L"Key_Esc", L"Escape"}, {L"Key_Bksp", L"Backspace"}, {L"Key_Del", L"Delete"}, {L"Key_Ins", L"Insert"},
        {L"Key_Caps", L"Caps Lock"}, {L"Key_Nav", L"Arrow Keys"}, {L"Key_Nav_UD", L"Up and Down Arrows"}, {L"Key_Nav_LR", L"Left and Right Arrows"},
        {L"Key_NM_Ent", L"Numpad Enter"}, {L"Key_NM_*", L"Numpad Star"}, {L"Key_NM_/", L"Numpad Slash"}, {L"Key_NM_.", L"Numpad Period"},
        {L"Key_NM_-", L"Numpad Minus"}, {L"Key_NM_+", L"Numpad Plus"},
        {L"Key_/", L"Slash"}, {L"Key_\\", L"Backslash"}, {L"Key_~", L"Tilde"}, {L"Key_[", L"Left Bracket"}, {L"Key_]", L"Right Bracket"},
        {L"Key_'", L"Apostrophe"}, {L"Key_=", L"Equals"}, {L"Key_;", L"Semicolon"}, {L"Key_.", L"Period"}, {L"Key_-", L"Minus"}, {L"Key_,", L"Comma"}};
    return replace_tokens(text, [](const std::wstring& token) {
        const auto name = kNames.find(token);
        if (name != kNames.end()) return name->second;
        if (token.compare(0, 7, L"Key_NM_") == 0) return L"Numpad " + token.substr(7);
        return token.compare(0, 4, L"Key_") == 0 ? token.substr(4) : token;
    });
}

namespace {
std::wstring health_text(int first, int last) {
    return (first ? L"first bar " + std::to_wstring(first) : L"last bar " + std::to_wstring(last)) + L" percent";
}
}  // namespace

void UiModel::movie_opened(uintptr_t id, const std::string& opened) {
    const std::string name = known_movie_name(opened);
    movies_[id] = {};
    movies_[id].name = name;
    if (name == "ui_s_SplashScreen") title_ = true;
    if (name == "ui_i_HealthHUD") { meters_.clear(); fighting_ = false; fight_ = id; demo_ = title_; health_[0] = health_[1] = {}; scene_ = true; scene_since_ = 0; }
    if (name == "ui_s_MainMenu") menu_over_fight();
    else if (starts_with(name, "ui_i_SM_")) meters_.push_back(id);
    if (name == "ui_ps_vs") last_player_ = 0;
    if (pending_.movie == id) pending_ = {};
    if (last_focus_movie_ == id) last_focus_movie_ = 0;
}

// What the fight still had to say must not follow the menu's first item.
void UiModel::menu_over_fight() {
    ++menus_over_fight_;
    const auto fight = movies_.find(fight_);
    if (fight == movies_.end()) return;
    fight->second.combos.clear();
    health_[0].waiting = health_[1].waiting = false;
    for (auto it = fight->second.due.begin(); it != fight->second.due.end();)
        it = text_groups()[it->first].kind == GroupKind::Fight ? fight->second.due.erase(it) : std::next(it);
}

void UiModel::movie_closed(uintptr_t id) {
    movies_.erase(id);
    if (pending_.movie == id) pending_ = {};
    if (last_focus_movie_ == id) last_focus_movie_ = 0;
}

std::string UiModel::movie_name(uintptr_t id) const {
    const auto it = movies_.find(id);
    return it == movies_.end() ? std::string() : it->second.name;
}

void UiModel::text_set(uintptr_t id, const std::string& raw_path, const std::wstring& raw, uint32_t now) {
    const std::string path = canonical(raw_path);
    if (is_duplicate_field(path)) return;
    Movie& movie = movies_[id];
    terms_text(movie, path, raw, now);
    Text& text = movie.texts[path];
    const std::wstring value = clean_text(raw);
    // Before the check for changes: two combos can have the same numbers.
    if (movie.name == "ui_i_HealthHUD") combo_text(movie, path, value, now);
    if (text.order && text.value == value) return;
    const bool existed = text.order != 0;
    text = {value, now, text.order ? text.order : ++order_};
    if (existed && movie.name == "ui_i_HealthHUD" && path == "info.timer.timeText.text") {
        fighting_ = true;
        // The clock stands still in scenes. So the fight is on, even if its display was never shown.
        if (id == fight_ && now - scene_since_ > kSceneClockMs) scene_ = false;
    }
    if (ends_with(path, ".percent")) text.order |= 0x80000000;  // after the name of the option

    if (is_screen_message(movie.name, path)) {
        // The save warning replaces the legal text before it, which takes a minute to read.
        if (has_letter_or_digit(value)) say_(value, movie.name == "ui_s_legal");
        return;
    }

    widget_text(movie, path, value);
    group_text_changed(movie, path, now);

    if (pending_.movie == id && pending_.kind != Pending::Kind::None) {
        pending_.last = now;
        return;
    }
    // A value changing inside the focused item, for example left/right on an option.
    if (!existed || pending_.kind != Pending::Kind::None || last_focus_movie_ != id || movie.focus.empty() || in_group(movie.name, path)) return;
    const std::vector<std::string> items = item_clips(movie.name, movie.labels, movie.focus);
    if (std::any_of(items.begin(), items.end(), [&](const std::string& item) { return starts_with(path, item + "."); }))
        pending_ = {Pending::Kind::Value, id, now, now, path};
}

// Character and arena select: cells are "panels.slot_N", the cursors
// "focuses.focus_slot_N.number_P" with P the player.
bool UiModel::grid_label(uintptr_t id, Movie& movie, const std::string& clip, const std::string& label, uint32_t now) {
    if (movie.name != "ui_ps_vs" && movie.name != "ui_ps_ArenaSelect") return false;
    const size_t at = clip.find(".focuses.focus_slot_");
    if (at == std::string::npos) return clip.find(".panels.slot_") != std::string::npos;
    const size_t number = clip.find(".number_", at);
    if (number == std::string::npos) return true;
    const std::string state = normalized(label);
    if (state != "focused" && state != "selected") return true;
    // A choice by player 1 moves the cursor to player 2 in the same moment:
    // speak the choice before its state is replaced.
    if (pending_.kind == Pending::Kind::Grid && pending_.movie == id && movie.chosen) tick(now + kMaxWaitMs);
    const size_t slot = at + std::string(".focuses.focus_slot_").size();
    movie.focus = clip.substr(0, at) + ".panels.slot_" + clip.substr(slot, number - slot);
    movie.player = std::atoi(clip.c_str() + number + 8);
    movie.chosen = state == "selected";
    if (pending_.kind != Pending::Kind::Popup) {
        pending_ = {Pending::Kind::Grid, id, now, now, {}};
    }
    return true;
}

void UiModel::announce_grid(Movie& movie) {
    std::wstring name;
    if (movie.name == "ui_ps_vs") {
        const auto it = movie.texts.find(std::string("screenWrapper.") + (movie.player == 2 ? "rightName" : "leftName") + ".text");
        if (it != movie.texts.end()) name = it->second.value;
    } else {
        // Arenas have one area name per player.
        Movie own = movie;
        const std::string other = movie.player == 2 ? ".arenaZoneNameP1." : ".arenaZoneNameP2.";
        std::erase_if(own.texts, [&](const auto& entry) { return entry.first.find(other) != std::string::npos; });
        name = joined(texts_under(own, movie.focus));
    }
    if (name.empty()) return;
    if (movie.chosen) name += L", selected";
    else if (movie.player != last_player_ && (movie.player == 2 || (last_player_ && movie.name == "ui_ps_vs"))) name = L"Player " + std::to_wstring(movie.player) + L", " + name;
    last_player_ = movie.player;
    // "Selected" must not be cut off by the next player's starting position.
    say_(name, !after_choice_);
    after_choice_ = movie.chosen;
}

void UiModel::label_played(uintptr_t id, const std::string& raw_clip, const std::string& label, uint32_t now) {
    const std::string clip = canonical(raw_clip);
    if (is_duplicate_field(clip)) return;
    Movie& movie = movies_[id];
    if (!is_number(label)) {
        // A check mark, lock or star of the focused item can change under the cursor.
        const bool live = last_focus_movie_ == id && !movie.focus.empty() && pending_.kind == Pending::Kind::None;
        const auto focused_states = [&] {
            std::vector<std::wstring> all;
            for (const std::string& item : item_clips(movie.name, movie.labels, movie.focus))
                for (const std::wstring& state : states_of(movie.labels, item)) all.push_back(state);
            return all;
        };
        const std::vector<std::wstring> before = live ? focused_states() : std::vector<std::wstring>();
        std::string& last = movie.labels[clip];
        const bool changed = last != label;
        last = label;
        if (live && changed) {
            const std::vector<std::wstring> after = focused_states();
            if (after != before && !after.empty()) say_(joined(after), true);
        }
        sequence_label(movie, clip, label);
        widget_label(movie, clip, label, now);
        group_label_played(movie, clip, label, changed, now);
    }
    if (clip == movie.panel && is_shown_label(label)) movie.panel.clear();  // opened again
    // The fight display leaves at the end; results follow.
    if (movie.name == "ui_i_HealthHUD" && (clip.empty() || clip == "_root") && label == "BuildOff") fighting_ = false;
    if (is_number(label)) bar_frame(id, movie, clip, std::stoi(label));
    scene_label(id, movie, clip, label, now);
    if (starts_with(movie.name, "ui_i_SM_")) meter_label(id, clip, label);
    if (movie.name == "ui_i_HealthHUD") clash_label(movie, clip, label, now);
    if (card_label(movie, clip, label)) return;
    if (grid_label(id, movie, clip, label, now)) return;
    // Question boxes that are part of a screen, such as "exit the fight?".
    if (leaf(clip) == "dialogPopup") {
        if (normalized(label) == "buildon") pending_ = {Pending::Kind::Popup, id, now, now, clip + "."};
        else if (is_hidden_label(label) && starts_with(movie.focus, clip + ".")) movie.focus.clear();
        return;
    }
    // The sliders in the settings have 101 frames and empty like the health bars:
    // frame 1 is 100 %, as the saved values in the game's options.ini show.
    if (movie.name == "ui_s_Options" && leaf(clip) == "slider" && is_number(label)) {
        const std::string option = clip.substr(0, clip.find(".sliderBar"));
        if (has_slider(option) && !has_value_text(movie.texts, option))
            text_set(id, clip + ".percent", std::to_wstring(std::clamp(101 - std::atoi(label.c_str()), 0, 100)) + L"%", now);
        return;
    }
    // The page dots below the mission grid use focus labels but are no items.
    if (movie.name == "ui_s_ScenarioMode" && leaf(clip) != "HighlightState") return;
    const bool build_focus = normalized(label) == "buildon" && is_build_focus_clip(movie.name, clip);
    if (build_focus) {
        const bool same = pending_.kind == Pending::Kind::Focus && pending_.movie == id;
        movie.focus = clip;
        if (pending_.kind == Pending::Kind::Popup && pending_.movie != id) return;
        pending_ = {Pending::Kind::Focus, id, same ? pending_.since : now, now, {}};
        return;
    }
    // The category tabs of the archive change together with the cursor below them.
    if (movie.name == "ui_s_ArchivesDLC" && starts_with(clip, "Category_Select.")) {
        if (!is_focus_label(label)) return;
        movie.context = joined(texts_under(movie, clip));
        if (pending_.kind == Pending::Kind::None && !movie.focus.empty()) pending_ = {Pending::Kind::Focus, id, now, now, {}};
        return;
    }
    // Moving through the choices of an option that has several.
    if (const size_t at = clip.find(".optionsToggle.option_"); at != std::string::npos && clip.substr(0, at) == movie.focus) {
        if (is_focus_label(label) && pending_.kind == Pending::Kind::None && last_focus_movie_ == id && joined(texts_under(movie, clip)) != movie.choice)
            pending_ = {Pending::Kind::Value, id, now, now, clip};
        return;
    }
    if (is_focus_label(label)) {
        // Parts of the focused item (slider bar, value) also play focus labels.
        const bool part = !movie.focus.empty() && starts_with(clip, movie.focus + ".");
        const bool same = pending_.kind == Pending::Kind::Focus && pending_.movie == id;
        if (part && pending_.kind == Pending::Kind::None) return;  // e.g. a player marker animating
        if (!part) movie.focus = clip;
        // The menu behind the move list marks its category just after the first move.
        if (pending_.kind == Pending::Kind::Focus && movie.name == "ui_s_MainMenu" && movie_name(pending_.movie) == "ui_i_movelist") return;
        // A question being spoken names its focused answer itself.
        if (pending_.kind == Pending::Kind::Popup && (pending_.movie != id || starts_with(clip, pending_.path))) return;
        pending_ = {Pending::Kind::Focus, id, same ? pending_.since : now, now, {}};
    } else if (is_unfocus_label(label) && movie.focus == clip) {
        movie.focus.clear();
        if (pending_.kind == Pending::Kind::Focus && pending_.movie == id) pending_ = {};
    }
}

void UiModel::function_called(uintptr_t id, const std::string& path, uint32_t now) {
    const size_t dot = path.rfind('.');
    const std::string method = path.substr(dot == std::string::npos ? 0 : dot + 1);
    if (const auto movie = movies_.find(id); movie != movies_.end() && terms_scrolled(movie->second, method, now)) return;
    if (method == "PlayBuildOnGeneric")
        pending_ = {Pending::Kind::Popup, id, now, now, {}};
}

std::vector<std::wstring> UiModel::texts_under(const Movie& movie, const std::string& clip) const {
    std::vector<const std::pair<const std::string, Text>*> found;
    for (const auto& entry : movie.texts)
        if (starts_with(entry.first, clip + ".") && !is_button_glyph(entry.first) &&
            !(ends_with(entry.first, ".percent") && has_value_text(movie.texts, clip)) &&
            has_letter_or_digit(entry.second.value))
            found.push_back(&entry);
    std::sort(found.begin(), found.end(), [](auto* a, auto* b) { return a->second.order < b->second.order; });
    std::vector<std::wstring> out;
    for (auto* entry : found)
        add_part(out, entry->second.value);
    return out;
}

// The move list is one long scrolling list with section names as rows of their
// own, which the cursor skips. Returns the section if the cursor entered it.
std::wstring UiModel::new_section(Movie& movie) const {
    const std::string rows = "MovesListNav.MovesList_Main.LineItem";
    if (movie.name != "ui_i_movelist" || !starts_with(movie.focus, rows)) return {};
    const int cursor = std::atoi(movie.focus.c_str() + rows.size());
    std::wstring above, below;
    for (int i = 0; i < 20; ++i) {
        const std::string row = rows + (i < 10 ? "0" : "") + std::to_string(i);
        const auto label = movie.labels.find(row);
        const auto text = movie.texts.find(row + ".Header.Text");
        if (label == movie.labels.end() || normalized(label->second) != "header" || text == movie.texts.end() || !has_letter_or_digit(text->second.value)) continue;
        if (std::find(movie.sections.begin(), movie.sections.end(), text->second.value) == movie.sections.end()) movie.sections.push_back(text->second.value);
        if (i < cursor) above = text->second.value;
        else if (below.empty()) below = text->second.value;
    }
    std::wstring section = above;
    // Scrolled up past the name of this section: it is the one before the next.
    if (section.empty() && !below.empty())
        if (const auto next = std::find(movie.sections.begin(), movie.sections.end(), below); next != movie.sections.begin()) section = *(next - 1);
    if (section.empty() || section == movie.section) return {};
    return movie.section = section;
}

void UiModel::announce_focus(Movie& movie, uint32_t since, uint32_t now) {
    if (movie.focus.empty()) return;
    title_ = false;
    std::vector<std::wstring> titles, parts, states;
    const std::vector<std::string> items = item_clips(movie.name, movie.labels, movie.focus);
    for (const std::string& item : items) {
        const std::vector<std::wstring> row = table_row(movie.name, movie.texts, item);
        if (!row.empty()) parts.insert(parts.end(), row.begin(), row.end());
        else if (const std::string choice = choice_path(movie.texts, movie.labels, item); !choice.empty()) {
            for (const std::wstring& text : texts_under(movie, item + ".NameText")) add_part(parts, text);
            movie.choice = joined(texts_under(movie, choice));
            if (!movie.choice.empty()) add_part(parts, movie.choice);
        } else for (const std::wstring& text : texts_under(movie, item)) add_part(parts, text);
        for (const std::wstring& state : states_of(movie.labels, item)) states.push_back(state);
    }
    const bool has_text = !parts.empty();
    const std::string panel = side_panel(movie.focus);
    if (!panel.empty() && panel != movie.panel) movie.context = joined(texts_under(movie, panel + ".Title"));
    movie.panel = panel;
    std::wstring position = panel.empty() ? menu_position(movie.texts, movie.focus) : panel_position(movie.labels, movie.focus);
    const std::wstring cell_position = grid_position(movie.labels, movie.focus);
    if (!position.empty() && has_text) {
        parts.insert(parts.end(), states.begin(), states.end());
        states.clear();
    } else {
        position.clear();
    }

    // Text elsewhere on the screen that this focus change updated, such as a
    // description or a character name.
    std::vector<const std::pair<const std::string, Text>*> changed;
    std::vector<std::string> shapes;
    for (const std::string& item : items) shapes.push_back(shape(item) + ".");
    for (const auto& entry : movie.texts) {
        const std::string own = shape(entry.first);
        if (entry.second.changed >= since && has_letter_or_digit(entry.second.value) && !is_button_glyph(entry.first) &&
            lower(entry.first).find("legend") == std::string::npos && lower(entry.first).find("nav.text") == std::string::npos &&
            lower(entry.first).find("navtext") == std::string::npos &&
            // The bread crumb names the first main menu item even inside "Settings".
            entry.first.find("BreadCrumb") == std::string::npos &&
            // Other menu bars, refilled while the game changes between menus.
            entry.first.find("MenuItemNav") == std::string::npos &&
            std::none_of(shapes.begin(), shapes.end(), [&](const std::string& item) { return starts_with(own, item); }) &&
            !in_group(movie.name, entry.first))
            changed.push_back(&entry);
    }
    const auto is_title = [](const std::string& path) {
        const std::string p = lower(path);
        return p.find("title") != std::string::npos;
    };
    // Many at once means the whole screen was just filled in, not a description.
    if (changed.size() > 3) std::erase_if(changed, [&](auto* entry) { return !is_title(entry->first); });
    std::sort(changed.begin(), changed.end(), [](auto* a, auto* b) { return a->second.order < b->second.order; });
    if (!panel.empty()) std::erase_if(changed, [&](auto* entry) { return starts_with(entry->first, panel + ".Title"); });
    for (auto* entry : changed) add_part(is_title(entry->first) ? titles : parts, entry->second.value);

    const std::vector<TextGroup>& groups = text_groups();
    for (size_t i = 0; i < groups.size(); ++i)
        if (groups[i].kind == GroupKind::Detail && movie_matches(groups[i].movie, movie.name)) {
            movie.due.erase(i);
            std::vector<std::wstring> detail = take_group(movie, i, has_text);
            if (detail.empty() && !has_text && parts.empty()) {
                // A picture without text: its description is all there is to
                // say, even if the previous picture had the same one.
                for (const char* field : groups[i].fields)
                    std::erase_if(movie.spoken, [&](const auto& entry) { return find_fragment(entry.first, field) != std::string::npos; });
                detail = take_group(movie, i);
            }
            // The mission text names the number itself.
            if (movie.name == "ui_s_ScenarioMode" && has_text && detail.size() > 2) { parts.clear(); position.clear(); }
            for (const std::wstring& text : detail) add_part(parts, text);
        }
    // Pictures: "locked" is left out where the text says it too.
    const bool says_locked = std::any_of(parts.begin(), parts.end(), [](const std::wstring& part) { return part.compare(0, 6, L"LOCKED") == 0; });
    if (says_locked) std::erase(states, std::wstring(L"locked"));
    parts.insert(has_text ? parts.begin() + 1 : parts.begin(), states.begin(), states.end());
    // One line of speech: item, description, position.
    if (!parts.empty() && !position.empty()) parts.push_back(position);
    if (!parts.empty() && !cell_position.empty()) parts.push_back(cell_position);
    if (const std::wstring section = new_section(movie); !section.empty()) titles.insert(titles.begin(), section);
    // A panel that just opened: its title comes before the item.
    if (!movie.context.empty()) titles.insert(titles.begin(), std::move(movie.context));
    movie.context.clear();
    parts.insert(parts.begin(), titles.begin(), titles.end());
    if (parts.empty()) return;
    if (!titles.empty()) movie.heading = joined(titles);
    item_spoken_ = now;
    const bool entering = last_focus_movie_ != entered_from_;
    say_(joined(parts), !(entering && group_spoken_ && int32_t(since - group_spoken_) < int32_t(kMessageGraceMs)));
    item_is_last_ = true;
}

void UiModel::announce_popup(Movie& movie, const std::string& part) {
    std::vector<const std::pair<const std::string, Text>*> texts;
    for (const auto& entry : movie.texts)
        if (starts_with(entry.first, part) && !is_button_glyph(entry.first) &&
            has_letter_or_digit(entry.second.value))
            texts.push_back(&entry);
    // A box without a title keeps the field for it.
    for (const auto& [clip, label] : movie.labels)
        if (ends_with(clip, "FrameTop.Pos") && normalized(label) == "titleoff")
            std::erase_if(texts, [&](auto* entry) { return starts_with(entry->first, clip + "."); });
    // Title, message, then the answers.
    auto rank = [](const std::string& path) {
        return lower(path).find("option") != std::string::npos ? 1 : path.find("FrameTop.Pos.title") != std::string::npos ? -1 : 0;
    };
    std::sort(texts.begin(), texts.end(), [&](auto* a, auto* b) {
        const int ra = rank(a->first), rb = rank(b->first);
        return ra != rb ? ra < rb : a->second.order < b->second.order;
    });
    // With a cursor on the answers only the focused one is spoken, like in a menu.
    const bool cursor = !part.empty() && starts_with(movie.focus, part) && !texts_under(movie, movie.focus).empty();
    if (cursor) std::erase_if(texts, [&](auto* entry) { return rank(entry->first) == 1 && !starts_with(entry->first, movie.focus + "."); });
    std::wstring line;
    for (auto* entry : texts) {
        if (!line.empty()) line += std::iswpunct(line.back()) ? L" " : L". ";
        line += entry->second.value;
        // Boxes answered directly with a button name that button.
        const auto button = movie.texts.find(entry->first + "Button");
        if (button != movie.texts.end() && button->second.value.find(L'[') != std::wstring::npos) line += L", " + button->second.value;
    }
    const std::wstring position = cursor ? menu_position(movie.texts, movie.focus) : std::wstring();
    if (!position.empty()) line += L", " + position;
    if (!line.empty()) say_(line, true);
}

void UiModel::group_text_changed(Movie& movie, const std::string& path, uint32_t now) {
    const std::vector<TextGroup>& groups = text_groups();
    for (size_t i = 0; i < groups.size(); ++i) {
        if (!movie_matches(groups[i].movie, movie.name)) continue;
        for (const char* field : groups[i].fields)
            if (find_fragment(path, field) != std::string::npos) {
                movie.due.try_emplace(i, Due{now, now}).first->second.last = now;
                break;
            }
    }
}

// A clip that is built on shows its texts anew, even unchanged ones.
void UiModel::group_label_played(Movie& movie, const std::string& clip, const std::string& label, bool changed, uint32_t now) {
    if (!is_shown_label(label) || (!changed && !starts_with(normalized(label), "buildon"))) return;
    const std::vector<TextGroup>& groups = text_groups();
    for (size_t i = 0; i < groups.size(); ++i) {
        if (!movie_matches(groups[i].movie, movie.name)) continue;
        if (groups[i].kind == GroupKind::Detail && !is_gate(clip, groups[i])) continue;
        for (auto it = movie.texts.lower_bound(clip + "."); it != movie.texts.end() && starts_with(it->first, clip + "."); ++it)
            for (const char* field : groups[i].fields)
                if (has_letter_or_digit(it->second.value) && find_fragment(it->first, field) != std::string::npos) {
                    movie.spoken.erase(it->first);
                    if (groups[i].rows) movie.rows_heard.clear();
                    movie.due.try_emplace(i, Due{now, now}).first->second.last = now;
                }
    }
}

// The texts of a group that are visible and not spoken yet, in speaking order.
std::vector<std::wstring> UiModel::take_group(Movie& movie, size_t index, bool new_item) {
    const TextGroup& group = text_groups()[index];
    if (*group.gate) {
        const bool open = std::any_of(movie.labels.begin(), movie.labels.end(), [&](const auto& entry) {
            return is_gate(entry.first, group) && !is_hidden_label(entry.second) && starts_with(normalized(entry.second), group.gate_state); });
        if (!open) return {};
    }
    const auto visible = [&](const std::string& path) {
        bool built = !group.built;
        for (std::string clip = parent(path); !clip.empty(); clip = parent(clip)) {
            const auto label = movie.labels.find(clip);
            if (label == movie.labels.end()) continue;
            if (is_hidden_label(label->second)) return false;
            built = built || is_shown_label(label->second);
        }
        return built;
    };
    if (*group.needs && std::none_of(movie.texts.begin(), movie.texts.end(), [&](const auto& entry) {
            return find_fragment(entry.first, group.needs) != std::string::npos && has_letter_or_digit(entry.second.value); }))
        return {};
    struct Found { size_t rank; int number; size_t field; uint32_t order; const std::string* path; const std::wstring* value; };
    std::vector<Found> found;
    bool news = false;
    for (const auto& [path, text] : movie.texts) {
        for (size_t rank = 0; rank < group.fields.size(); ++rank) {
            int number = -1;
            if (find_fragment(path, group.fields[rank], &number) == std::string::npos) continue;
            if (!has_letter_or_digit(text.value) && text.value.find(L'[') == std::wstring::npos) { movie.spoken.erase(path); break; }
            if (!visible(path)) break;
            // Numbered rows stay together even when they have several fields.
            found.push_back({number >= 0 && rank && std::string(group.fields[rank]).compare(0, 4, "Line") == 0 ? 2 : rank, number, number >= 0 ? rank : 0, text.order, &path, &text.value});
            const auto spoken = movie.spoken.find(path);
            news = news || spoken == movie.spoken.end() || spoken->second != text.value;
            break;
        }
    }
    // Two moves can have the same data.
    if (!news && !(group.pairs && new_item)) return {};
    std::sort(found.begin(), found.end(), [](const Found& a, const Found& b) {
        if (a.rank != b.rank) return a.rank < b.rank;
        if (a.number != b.number) return a.number < b.number;
        return a.field != b.field ? a.field < b.field : a.order < b.order;
    });
    // A button sequence shows only as many buttons as its frame is wide.
    for (const auto& [clip, label] : movie.labels)
        if (is_sequence_clip(clip) && starts_with(normalized(label), "buttons") && !found.empty() && found[0].path->find("Button_Group") != std::string::npos)
            if (const size_t count = std::atoi(normalized(label).c_str() + 7); count && count < found.size()) found.resize(count);
    std::vector<std::wstring> out;
    if (group.legend) {
        for (const Found& entry : found) {
            std::wstring& spoken = movie.spoken[*entry.path];
            if (spoken == *entry.value) continue;
            spoken = *entry.value;
            for (const std::wstring& action : special_actions(*entry.value)) add_part(out, action);
        }
        return out;
    }
    if (group.pairs) {
        std::wstring label;
        for (const Found& entry : found) {
            movie.spoken[*entry.path] = *entry.value;
            if (entry.rank >= 2 && entry.rank % 2 == 0) { label = short_label(*entry.value); continue; }
            if (*entry.value != L"N/A") out.push_back((label.empty() ? L"" : label + L" ") + spoken_number(*entry.value));
            label.clear();
        }
        return out;
    }
    if (group.rows) {
        std::map<int, std::wstring> rows;
        for (const Found& entry : found) {
            movie.spoken[*entry.path] = *entry.value;
            std::wstring& row = rows[entry.number];
            row += (row.empty() ? L"" : L" ") + *entry.value;
        }
        for (const auto& [number, row] : rows)
            if (movie.rows_heard.insert(row).second) out.push_back(row);
        return out;
    }
    for (const Found& entry : found) {
        std::wstring& spoken = movie.spoken[*entry.path];
        if (!group.whole && spoken == *entry.value) continue;
        spoken = *entry.value;
        std::wstring value = *entry.value;
        while (!value.empty() && (value.back() == L'-' || value.back() == L' ')) value.pop_back();
        // Finished objectives carry a check mark or star.
        for (std::string clip = parent(*entry.path); !clip.empty(); clip = parent(clip)) {
            const auto label = movie.labels.find(clip);
            const std::string state = label == movie.labels.end() ? "" : normalized(label->second);
            if (starts_with(state, "completed") || state == "taskcomplete") { value += L", completed"; break; }
        }
        out.push_back(value);
    }
    if (*group.between && !out.empty()) {
        std::wstring line = out[0];
        for (size_t i = 1; i < out.size(); ++i) line += group.between + out[i];
        out = {line};
    }
    if (*group.lead && !out.empty())
        for (const auto& [path, text] : movie.texts)
            if (find_fragment(path, group.lead) == path.size() && has_letter_or_digit(text.value)) { out.insert(out.begin(), text.value); break; }
    return out;
}

void UiModel::tick_groups(uintptr_t id, Movie& movie, uint32_t now) {
    const std::vector<TextGroup>& groups = text_groups();
    for (auto it = movie.due.begin(); it != movie.due.end();) {
        const TextGroup& group = groups[it->first];
        const uint32_t settle = group.urgent ? kUrgentSettleMs : kGroupSettleMs;
        if (now - it->second.last < settle && now - it->second.since < kGroupMaxWaitMs) { ++it; continue; }
        // The focused item is spoken first and takes its description along.
        if (!group.urgent && pending_.kind != Pending::Kind::None && pending_.movie == id) { ++it; continue; }
        const size_t index = it->first;
        it = movie.due.erase(it);
        const std::vector<std::wstring> parts = take_group(movie, index);
        if (parts.empty() || (group.kind == GroupKind::Fight && (!options_.fight_messages || demo_))) continue;
        // A tied clash is shown on one half, without a description, but belongs to nobody.
        const bool tied_clash = group.kind == GroupKind::Fight && *group.gate && parts.size() < group.fields.size();
        const std::wstring side = tied_clash ? L"" : group.side;
        // A description replaces the previous one, but not the item it follows.
        const bool next_detail = group.kind == GroupKind::Detail && now - item_spoken_ > kDetailFollowsMs;
        say_((side.empty() ? L"" : side + L", ") + joined(parts), group.urgent || next_detail);
        if (group.kind == GroupKind::Screen && !group.legend) group_spoken_ = now;
    }
}

// Story button sequences. Each round sets its width ("Buttons_2") and then the
// buttons, which can be the same ones as in the round before: forget those.
void UiModel::sequence_label(Movie& movie, const std::string& clip, const std::string& label) {
    if (!starts_with(movie.name, "ui_i_StoryWidgets")) return;
    const std::string state = normalized(label);
    if (is_sequence_clip(clip) && starts_with(state, "buttons")) {
        const std::string group = (leaf(clip) == "backing" ? parent(clip) : clip) + ".Button_Group.";
        const auto in_round = [&](const auto& entry) { return starts_with(entry.first, group); };
        std::erase_if(movie.texts, in_round);
        std::erase_if(movie.spoken, in_round);
        movie.missed = false;
    }
    // A wrong or late press marks all the buttons of the round.
    if (state == "btnflashincorrect" && clip.find("Button_Group.") != std::string::npos && !movie.missed) {
        movie.missed = true;
        say_(L"Missed", false);
    }
    if (state == "losedot" && starts_with(leaf(clip), "Dot_")) say_(L"Life lost", false);
}

// The buttons of the Joker's cards from one card to the end of the row.
std::vector<std::wstring> UiModel::card_row(const Movie& movie, int first) {
    std::map<int, std::wstring> row;
    for (const auto& [clip, label] : movie.labels) {
        int number = -1;
        if (find_fragment(clip, "CardRow.Card_#", &number) != clip.size() || number < first) continue;
        const std::string state = normalized(label);
        if (state != "buildon" && state != "on" && state != "buildready" && state != "ready") continue;
        const auto button = movie.labels.find(clip + ".Card_Color.Card_All");
        if (button == movie.labels.end()) continue;
        const std::string& name = button->second;  // "Xbox_X" or "[Key_A]"
        const size_t at = name[0] == '[' ? std::string::npos : name.find('_');
        const std::string shown = at == std::string::npos ? name : name.substr(at + 1);
        row[number] = std::wstring(shown.begin(), shown.end());
    }
    std::vector<std::wstring> out;
    for (const auto& [number, button] : row) out.push_back(button);
    return out;
}

// The Joker's card game. The row is on screen before the first card is raised and is
// entered from left to right. A right button colors its card green, a wrong one red;
// the same card is then raised again.
bool UiModel::card_label(Movie& movie, const std::string& clip, const std::string& label) {
    if (movie.name != "ui_i_StoryWidgetsJK") return false;
    int number = -1;
    const std::string state = normalized(label);
    if (find_fragment(clip, "CardRow.Card_#", &number) == clip.size()) {
        if (state == "buildready")
            if (const auto row = card_row(movie, number); !row.empty()) say_(joined(row), true);
        return true;
    }
    if (find_fragment(clip, "CardRow.Card_#.Card_Color", &number) == clip.size()) {
        if (state == "green") {
            if (const auto row = card_row(movie, number + 1); !row.empty()) say_(joined(row), true);
        } else if (state == "red") {
            say_(L"Missed", true);
        }
        return true;
    }
    return false;
}

void UiModel::combo_text(Movie& movie, const std::string& path, const std::wstring& value, uint32_t now) {
    if (path.find("ComboNotifier") == std::string::npos) return;
    if (value.empty()) return;
    Combo& combo = movie.combos[path.substr(0, path.find('.'))];
    const std::string field = leaf(parent(path));
    if (field == "CurrentCount" || field == "NextCount") combo.hits = value;
    else if (field == "PercentCount") combo.damage = value;
    else return;
    combo.last = now;
}

// The four segments of the super meter flash when they are full.
void UiModel::meter_label(uintptr_t id, const std::string& clip, const std::string& label) {
    const auto at = std::find(meters_.begin(), meters_.end(), id);
    if (!options_.meter || demo_ || at == meters_.end() || meters_.size() != 2) return;
    const bool own = at - meters_.begin() + 1 == options_.player;
    const std::string state = normalized(label);
    int segment = -1;
    if (leaf(clip) == "logoAnim" && state == "superactivate") say_(own ? L"Super ready" : L"Opponent super ready", false);
    else if (own && state == "flash" && find_fragment(clip, "meter.seg#.fillAmount.flash", &segment) == clip.size())
        say_(L"Meter " + std::to_wstring(segment + 1), false);
}

void UiModel::clash_label(Movie& movie, const std::string& clip, const std::string& label, uint32_t now) {
    if (!options_.clashes || demo_) return;
    const std::string state = normalized(label), own = options_.player == 2 ? "right" : "left";
    if (clip == "info.leftClash" || clip == "info.rightClash") {
        if (state == "buildon") say_(clip == "info." + own + "Clash" ? L"First bar lost, clash available" : L"Opponent lost first bar, can clash", false);
        return;
    }
    if (clip != "clash" && !starts_with(clip, "clash.")) return;
    // Frame numbers and repeated labels arrive all the time; waiting for a pause in them kept "Bet placed" silent.
    Clash& clash = movie.clash;
    if (clash.ask && !is_number(label)) clash.last = now;
    if (clip == "clash") {
        clash = {};
        clash.last = now;
        clash.open = clash.ask = state == "buildon";
    } else if (clash.open && state == "buttonhit") {
        const bool mine = clip == "clash." + own + "Buttons";
        bool& hit = mine ? clash.own_hit : clash.other_hit;
        if (hit) return;
        hit = true;
        (mine ? clash.own_bet : clash.other_bet) = true;
        clash.last = now;
    }
}

// There are about three seconds to bet, so the buttons come first. Each of the
// four buttons bets one bar more than the one before; those beyond the
// player's full bars are inactive.
void UiModel::tick_clash(Movie& movie, uint32_t now) {
    Clash& clash = movie.clash;
    if (!clash.open || now - clash.last < kUrgentSettleMs) return;
    const std::string own = options_.player == 2 ? "clash.rightButtons" : "clash.leftButtons";
    const std::string other = options_.player == 2 ? "clash.leftButtons" : "clash.rightButtons";
    const auto state = [&](const std::string& clip) {
        const auto label = movie.labels.find(clip);
        return label == movie.labels.end() ? std::string() : normalized(label->second);
    };
    if (clash.ask) {
        clash.ask = false;
        std::wstring line = L"Clash! ";
        int bars = 0, other_bars = 0;
        for (int i = 0; i < 4; ++i) {
            const std::string button = ".buttons.button" + std::to_string(i);
            if (state(other + button) == "active") other_bars = i + 1;
            const auto name = movie.texts.find(own + button + ".buttonSide.button.text");
            if (state(own + button) != "active" || name == movie.texts.end()) continue;
            line += (bars ? L", " : L"") + name->second.value + L" " + std::to_wstring(i + 1);
            bars = i + 1;
        }
        if (!bars) line += L"No meter";
        const std::string role = state(own + ".icon");
        if (role == "attack") line += L". Attacking";
        if (role == "defend") line += L". Defending";
        line += L". Opponent has " + std::to_wstring(other_bars);
        say_(line, true);
    }
    if (clash.own_bet) say_(L"Bet placed", true);
    if (clash.other_bet) say_(L"Opponent bet", false);
    clash.own_bet = clash.other_bet = false;
}

void UiModel::tick_combos(Movie& movie, uint32_t now) {
    for (auto it = movie.combos.begin(); it != movie.combos.end();) {
        if (now - it->second.last < kComboSettleMs) { ++it; continue; }
        const Combo& combo = it->second;
        if (options_.combos && !demo_ && !combo.hits.empty() && !combo.damage.empty()) say_((it->first == "ComboNotifierRight" ? L"Player 2, " : L"Player 1, ") + combo.hits + L" hits, " + combo.damage, false);
        it = movie.combos.erase(it);
    }
}

void UiModel::say_(const std::wstring& text, bool interrupt) {
    constexpr size_t kKept = 4;
    if (interrupt) history_.clear();
    history_.push_back(text);
    if (history_.size() > kKept) history_.erase(history_.begin());
    item_is_last_ = false;
    sink_(text, interrupt);
}

void UiModel::repeat() {
    if (history_.empty()) return;
    std::wstring line;
    const auto movie = movies_.find(last_focus_movie_);
    if (item_is_last_ && movie != movies_.end() && history_.back().find(movie->second.heading) == std::wstring::npos)
        line = movie->second.heading + L", ";
    for (size_t i = 0; i < history_.size(); ++i) line += (i ? L". " : L"") + history_[i];
    sink_(line, true);
}

// The game shows the health left as frame 101 - percent, and the whole super
// meter as frame 1 + 199 * fill, the same for all four segments.
void UiModel::bar_frame(uintptr_t id, Movie& movie, const std::string& clip, int frame) {
    const bool health = movie.name == "ui_i_HealthHUD" && (clip == "leftShield.bar" || clip == "rightShield.bar" || clip == "leftHealth.bar" || clip == "rightHealth.bar");
    const bool meter = std::find(meters_.begin(), meters_.end(), id) != meters_.end() && ends_with(clip, "meter.seg0.fillAmount");
    if (!health && !meter) return;
    const auto [entry, first] = movie.frames.try_emplace(health ? clip : "meter", frame);
    if (!first && entry->second != frame) fighting_ = true;
    entry->second = frame;
}

// A bar that was never moved stands on its first frame: full.
UiModel::Bars UiModel::bars(const Movie& fight, int player) const {
    const std::string side = player == 1 ? "left" : "right";
    const auto percent = [&](const std::string& bar) {
        const auto frame = fight.frames.find(side + bar + ".bar");
        return frame == fight.frames.end() ? 100 : std::clamp(101 - frame->second, 0, 100);
    };
    return {percent("Shield"), percent("Health")};
}

// The game takes the super meters off the screen for a super move, and the whole
// fight display after a clash and after the win pose. Both return with the control.
void UiModel::scene_label(uintptr_t id, const Movie& movie, const std::string& clip, const std::string& label, uint32_t now) {
    const bool on = label == "BuildOn", off = label == "BuildOff";
    if (!on && !off) return;
    const bool display = (id == fight_ && (clip.empty() || clip == "_root")) ||
                         (clip == "showAnim" && std::find(meters_.begin(), meters_.end(), id) != meters_.end());
    const bool starts = (display && off) || (on && ((id == fight_ && clip == "clash") || (movie.name == "ui_i_Stats" && clip == "WinAnim")));
    if (starts) {
        if (!scene_) scene_since_ = now;
        scene_ = true;
    } else if (display) {
        scene_ = false;
    }
}

bool UiModel::in_scene() const {
    if (scene_) return true;
    const auto fight = movies_.find(fight_);
    if (fight == movies_.end()) return false;
    for (const int player : {1, 2}) {
        const Bars left = bars(fight->second, player);
        if (!left.first && !left.last) return true;
    }
    return false;
}

// Says the health left when a quarter of a bar is gone, after the combo.
void UiModel::tick_health(uint32_t now) {
    const auto fight = movies_.find(fight_);
    if (fight == movies_.end()) return;
    for (const int player : {options_.player, 3 - options_.player}) {
        Health& health = health_[player - 1];
        const Bars left = bars(fight->second, player);
        const int quarter = left.first ? 4 + (left.first + 24) / 25 : (left.last + 24) / 25;
        if (quarter > health.quarter) health.waiting = false;  // a new round
        if (quarter < health.quarter) { health.waiting = true; health.since = now; }
        health.quarter = quarter;
        if (!health.waiting || now - health.since < kHealthSettleMs || in_scene()) continue;
        health.waiting = false;
        if (!options_.health_steps || demo_ || !fighting_ || quarter == 0) continue;
        say_((player == options_.player ? L"You: " : L"Opponent: ") + health_text(left.first, left.last), false);
    }
}

std::wstring UiModel::fight_status() const {
    const auto current = movies_.find(fight_);
    if (current == movies_.end()) return {};
    const Movie* fight = &current->second;
    std::wstring line = options_.position && position_ ? position_() : L"";
    if (!line.empty()) line += L". ";
    for (const int player : {options_.player, 3 - options_.player}) {
        const Bars left = bars(*fight, player);
        line += (player == options_.player ? L"You: " : L". Opponent: ") + health_text(left.first, left.last);
        if (meters_.size() != 2) continue;
        const auto movie = movies_.find(meters_[player - 1]);
        if (movie == movies_.end() || !movie->second.frames.count("meter")) continue;
        int halves = 0;
        while (halves < 8 && movie->second.frames.at("meter") - 1 >= 199 * (halves + 1) / 8) ++halves;
        line += L", meter " + std::to_wstring(halves / 2) + (halves % 2 ? L".5" : L"");
    }
    const auto time = fight->texts.find("info.timer.timeText.text");
    if (time != fight->texts.end() && has_letter_or_digit(time->second.value)) line += L". Time " + time->second.value;
    return line;
}

std::string UiModel::bar_frames() const {
    std::string out = fighting_ ? "fight" : "menu";
    for (const auto& [id, movie] : movies_)
        for (const auto& [clip, frame] : movie.frames)
            if (id == fight_ || std::find(meters_.begin(), meters_.end(), id) != meters_.end()) out += " " + (clip == "meter" ? movie.name : clip) + "=" + std::to_string(frame);
    return out;
}

void UiModel::speech_button(bool down, uint32_t now) {
    constexpr uint32_t kHoldMs = 500;
    if (down && !button_down_) { button_since_ = now; button_used_ = false; }
    const bool held = now - button_since_ >= kHoldMs, released = !down && button_down_;
    button_down_ = down;
    if (button_used_ || (!released && !(down && held))) return;
    button_used_ = true;
    const std::wstring status = fighting_ && !held ? fight_status() : std::wstring();
    if (status.empty() && read_terms()) return;
    if (status.empty()) repeat();
    else sink_(status, true);
}

void UiModel::tick(uint32_t now) {
    tick_health(now);
    for (auto& [id, movie] : movies_) {
        tick_groups(id, movie, now);
        tick_widgets(movie, now);
        tick_clash(movie, now);
        tick_combos(movie, now);
    }
    if (pending_.kind == Pending::Kind::None) return;
    if (now - pending_.last < kSettleMs && now - pending_.since < kMaxWaitMs) return;
    const Pending done = pending_;
    pending_ = {};
    const auto it = movies_.find(done.movie);
    if (it == movies_.end()) return;
    switch (done.kind) {
        case Pending::Kind::Focus:
            fighting_ = false;
            ++menus_over_fight_;
            entered_from_ = last_focus_movie_;
            last_focus_movie_ = done.movie;
            announce_focus(it->second, done.since, now);
            break;
        case Pending::Kind::Grid:
            fighting_ = false;
            ++menus_over_fight_;
            last_focus_movie_ = done.movie;
            announce_grid(it->second);
            break;
        case Pending::Kind::Value: {
            Movie& movie = it->second;
            std::wstring value;
            // A list that scrolled under the cursor: several fields of the row
            // changed at once, so this is a new item and not a new value.
            int fields = 0;
            if (movie.texts.count(done.path) && done.path.find(".optionsToggle.") == std::string::npos)
                for (const std::string& item : item_clips(movie.name, movie.labels, movie.focus))
                    for (auto t = movie.texts.lower_bound(item + "."); t != movie.texts.end() && starts_with(t->first, item + "."); ++t)
                        fields += t->second.changed >= done.since && has_letter_or_digit(t->second.value);
            if (fields > 1) { announce_focus(movie, done.since, now); break; }
            if (movie.texts.count(done.path)) {
                value = movie.texts[done.path].value;
                // Closing a list of choices moves the chosen one to the first place.
                if (done.path.find(".optionsToggle.option_") != std::string::npos) {
                    if (value == movie.choice) break;
                    movie.choice = value;
                }
            } else {
                value = movie.choice = joined(texts_under(movie, done.path));
            }
            if (has_letter_or_digit(value)) say_(value, true);
            break;
        }
        case Pending::Kind::Popup:
            fighting_ = false;
            ++menus_over_fight_;
            announce_popup(it->second, done.path);
            break;
        case Pending::Kind::None:
            break;
    }
}

}  // namespace ija
