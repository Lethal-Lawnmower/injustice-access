// SPDX-License-Identifier: GPL-3.0-only
#include "reader.h"

#include <algorithm>
#include <cstdlib>
#include <cwctype>

#include "screens.h"

namespace ija {
namespace {

// The game sends several calls for one focus change; wait until they stop, but not for ever.
constexpr uint32_t kSettleMs = 60, kMaxWaitMs = 250;
constexpr uint32_t kGroupSettleMs = 200, kGroupMaxWaitMs = 1500;
constexpr uint32_t kComboSettleMs = 1000, kHealthSettleMs = 600, kMeterSettleMs = 300, kClashSettleMs = 120;
constexpr uint32_t kHoldMs = 450;

bool starts_with(const std::string& s, const std::string& prefix) { return s.compare(0, prefix.size(), prefix) == 0; }
bool ends_with(const std::string& s, const std::string& end) { return s.size() >= end.size() && s.compare(s.size() - end.size(), end.size(), end) == 0; }
bool is_digit(char c) { return c >= '0' && c <= '9'; }
std::string leaf(const std::string& path) { return path.substr(path.rfind('.') + 1); }
std::string parent(const std::string& path) {
    const size_t dot = path.rfind('.');
    return dot == std::string::npos ? std::string() : path.substr(0, dot);
}
std::string small(const std::string& label) {
    std::string out;
    for (char c : label) if (c != '_') out += c >= 'A' && c <= 'Z' ? char(c + 32) : c;
    return out;
}
bool has_word(const std::wstring& s) { return std::any_of(s.begin(), s.end(), [](wchar_t c) { return std::iswalnum(c); }); }
bool has_letter(const std::wstring& s) { return std::any_of(s.begin(), s.end(), [](wchar_t c) { return std::iswalpha(c); }); }

// Frame labels after which a clip no longer shows what is in it.
bool is_hidden_label(const std::string& l) { return l == "off" || l == "snapoff" || l == "hide" || l == "hidden" || starts_with(l, "buildoff"); }
bool is_shown_label(const std::string& l) { return l == "on" || l == "show" || l == "snapon" || starts_with(l, "buildon"); }

// The game writes many labels twice, as a copy or alone and with their value.
void add_part(std::vector<std::wstring>& parts, const std::wstring& text) {
    for (std::wstring& part : parts) {
        if (!has_letter(text)) break;  // numbers repeat by chance
        if (part.compare(0, text.size(), text) == 0) return;
        if (text.compare(0, part.size(), part) == 0) { part = text; return; }
    }
    parts.push_back(text);
}

std::wstring joined(const std::vector<std::wstring>& parts) {
    std::wstring line;
    for (const std::wstring& part : parts) {
        if (part.empty()) continue;
        if (!line.empty()) line += std::wstring(L".:!?").find(line.back()) != std::wstring::npos ? L" " : L", ";
        line += part;
    }
    return line;
}

// Screens whose item under the cursor has its name somewhere else.
bool text_of_cursor(const std::string& movie) {
    for (const TextGroup& group : text_groups())
        if (group.kind == TextGroup::Cursor && movie_matches(group.movie, movie)) return true;
    return false;
}

std::wstring percent(float part) { return std::to_wstring(static_cast<int>(part * 100 + 0.5f)) + L" percent"; }

}  // namespace

bool is_focus_label(const std::string& label) {
    const std::string l = small(label);
    return starts_with(l, "gainfocus") || l == "snaptogainfocus" || l == "focused" || l == "focus" || l == "infocus" || l == "selectedtofocus";
}
bool is_unfocus_label(const std::string& label) {
    const std::string l = small(label);
    return starts_with(l, "losefocus") || l == "snaptolosefocus" || l == "snaplosefocus" || l == "unfocused" || is_hidden_label(l);
}

Reader::Movie& Reader::movie(uintptr_t id, const std::string& name) {
    Movie& m = movies_[id];
    if (m.name.empty()) m.name = short_movie_name(name);
    return m;
}

void Reader::movie_opened(uintptr_t id, const std::string& opened) {
    movies_[id] = {};
    Movie& m = movie(id, opened);
    if (pending_.movie == id) pending_ = {};
    if (last_focus_movie_ == id) last_focus_movie_ = 0;
    if (m.name == "ui_i_HUD_SuperMeter") {
        // Player 1's comes first; the second one turns itself to the right.
        int known = 0;
        for (const auto& [other, value] : movies_) known += other != id && value.name == m.name && value.side == 1;
        m.side = known ? 2 : 1;
    } else if (starts_with(m.name, "ui_i_GM_")) {
        m.side = 1;  // the right one says so
    } else if (m.name == "ui_i_HUD_Health") {
        fighting_ = clash_open_ = false;
        bars_spoken_ = -1;
        quarter_[0] = quarter_[1] = 4;
    } else if (m.name == "ui_ps_CharGrid" || m.name == "ui_ps_ArenaSelect") {
        last_cursor_side_ = 0;
    }
}

void Reader::movie_closed(uintptr_t id) {
    if (const auto closed = movies_.find(id); closed != movies_.end() && closed->second.name == "ui_i_HUD_General") demo_ = false;
    if (const auto closed = movies_.find(id); closed != movies_.end() && closed->second.name == "ui_i_HUD_Health") fighting_ = clash_open_ = false;
    movies_.erase(id);
    if (pending_.movie == id) pending_ = {};
    if (last_focus_movie_ == id) last_focus_movie_ = 0;
}

// Hidden by SetVisible, by the last label of the clip itself or of one around it,
// or because the clip has not left its "Off" frame yet.
bool Reader::is_shown(const Movie& m, const std::string& path, const std::string& within) const {
    for (std::string clip = path; !clip.empty(); clip = clip == "_root" ? "" : parent(clip).empty() ? "_root" : parent(clip)) {
        if (m.invisible.count(clip)) return false;
        const auto label = m.labels.find(clip);
        if (label != m.labels.end() ? is_hidden_label(label->second) : clip.size() > within.size() && starts_hidden(m.name, clip)) return false;
        if (clip == within) return true;
    }
    return true;
}

std::vector<std::wstring> Reader::texts_under(const Movie& m, const std::string& clip) const {
    std::vector<std::pair<uint32_t, std::wstring>> found;
    const std::string inside = clip + ".";
    for (auto it = m.texts.lower_bound(inside); it != m.texts.end() && starts_with(it->first, inside); ++it)
        if (has_word(it->second.value) && !is_title(m.name, it->first) && is_shown(m, it->first, clip)) found.push_back({it->second.order, it->second.value});
    std::sort(found.begin(), found.end());
    std::vector<std::wstring> out;
    for (const auto& part : found) add_part(out, part.second);
    return out;
}

// The focus often sits on a frame inside the item, "Cell_3.Cell.highlightP1";
// the item is the nearest clip around it that has texts and a number.
std::string Reader::item_of(const Movie& m, const std::string& clip) const {
    std::string item = clip;
    for (int up = 0; up < 3 && !item.empty(); ++up) {
        if (!texts_under(m, item).empty()) return item;
        if (is_digit(item.back()) && !starts_with(leaf(item), "highlightP")) break;  // never read the neighbours
        item = parent(item);
    }
    return clip;
}

std::vector<std::wstring> Reader::states_of(const Movie& m, const std::string& item) const {
    std::vector<std::wstring> out;
    const std::string inside = item + ".";
    const auto look = [&](const std::string& clip, const std::string& label) {
        const std::string name = small(leaf(clip));
        const wchar_t* state = nullptr;
        if ((name == "lockedstate" || name == "lockstate" || clip == item) && label == "locked") state = L"locked";
        else if (name == "installstatus" && label == "installing") state = L"installing";
        else if (name == "installstatus" && label == "inqueue") state = L"waiting to install";
        else if (name == "trainingprogress" && label == "complete") state = L"training complete";
        else if (name == "newindicator" && is_shown_label(label) && is_shown(m, parent(clip))) state = L"new";
        else if ((name == "equipped" || name == "equippedvis") && label == "selected") state = L"equipped";
        else if (name == "afkstate" && label == "on") state = L"away";
        else if (name == "favstar" && is_shown_label(label)) state = L"favorite";
        if (state && std::find(out.begin(), out.end(), state) == out.end()) out.push_back(state);
    };
    if (const auto own = m.labels.find(item); own != m.labels.end()) look(item, own->second);
    for (auto it = m.labels.lower_bound(inside); it != m.labels.end() && starts_with(it->first, inside); ++it) look(it->first, it->second);
    return out;
}

// "3 of 7". The game says how many places a list uses ("Lines7", "Cells12");
// otherwise the places that hold a text are counted.
std::wstring Reader::position_of(const Movie& m, const std::string& clip) const {
    std::string place = clip;
    while (!place.empty() && !is_digit(place.back())) place = parent(place);
    if (place.empty()) return {};
    size_t digits = place.size();
    while (digits && is_digit(place[digits - 1])) --digits;
    const std::string list = place.substr(0, digits);
    const std::string kind = small(leaf(list + "x"));  // "lineitemx", "cellx"
    if (starts_with(kind, "highlightp") || starts_with(kind, "focuselement")) return {};
    const int own = std::atoi(place.c_str() + digits);
    const auto numbered = [&](const std::string& path) { return path.size() > digits && is_digit(path[digits]) ? std::atoi(path.c_str() + digits) : -1; };
    if (const auto label = m.labels.find(parent(place)); label != m.labels.end()) {
        for (const char* word : {"lines", "cells"}) {
            const size_t size = std::string(word).size();
            if (!starts_with(label->second, word) || label->second.size() == size || !is_digit(label->second[size])) continue;
            const int count = std::atoi(label->second.c_str() + size);
            return own < count && count > 1 ? std::to_wstring(own + 1) + L" of " + std::to_wstring(count) : std::wstring();
        }
    }
    std::set<int> used;
    for (auto it = m.texts.lower_bound(list); it != m.texts.end() && starts_with(it->first, list); ++it)
        if (numbered(it->first) >= 0 && has_word(it->second.value) && is_shown(m, it->first, parent(place))) used.insert(numbered(it->first));
    if (used.empty() && text_of_cursor(m.name)) return {};
    for (const char* rows : {"PlayerListGridSelectElement.Cell_#", "RoomListGridSelectElement.Cell_#"})
        if (has_fragment(clip, rows)) return {};  // nine or ten rows of a longer list
    if (used.empty())  // pictures only: skins, dyes
        for (auto it = m.labels.lower_bound(list); it != m.labels.end() && starts_with(it->first, list); ++it)
            if (numbered(it->first) >= 0 && it->first.find('.', digits) != std::string::npos) used.insert(numbered(it->first));
    if (used.size() < 2 || !used.count(own)) return {};
    return std::to_wstring(std::distance(used.begin(), used.find(own)) + 1) + L" of " + std::to_wstring(used.size());
}

void Reader::focus_changed(uintptr_t id, Movie& m, const std::string& clip, bool gained, uint32_t now) {
    const auto inside = [](const std::string& a, const std::string& b) { return a == b || starts_with(a, b + "."); };
    if (!gained) {
        m.focus.erase(std::remove(m.focus.begin(), m.focus.end(), clip), m.focus.end());
        if (pending_.movie == id && !pending_.value) {
            pending_.clips.erase(std::remove(pending_.clips.begin(), pending_.clips.end(), clip), pending_.clips.end());
            if (pending_.clips.empty()) pending_ = {};
        }
        return;
    }
    // Frames inside a focused item play the same label; the item counts once.
    for (const std::string& known : m.focus)
        if (known != clip && inside(clip, known)) return;
    m.focus.erase(std::remove_if(m.focus.begin(), m.focus.end(), [&](const std::string& known) { return inside(known, clip); }), m.focus.end());
    m.focus.push_back(clip);
    if (!pending_.active || pending_.movie != id || pending_.value) pending_ = {true, false, id, now, now, {}, {}};
    auto& clips = pending_.clips;
    clips.erase(std::remove_if(clips.begin(), clips.end(), [&](const std::string& known) { return inside(known, clip); }), clips.end());
    clips.push_back(clip);
    pending_.last = now;
}

void Reader::text_set(uintptr_t id, const std::string& name, const std::string& raw_path, const std::wstring& raw, uint32_t now) {
    Movie& m = movie(id, name);
    const std::string path = canonical(raw_path);
    if (is_ignored(m.name, path)) return;
    Text& text = m.texts[path];
    const std::wstring value = clean_text(raw);
    if (starts_with(m.name, "ui_i_HUD_")) fight_text(m, path, value, now);  // also when nothing changed: two combos can be equal
    if (text.order && text.value == value) return;
    const bool existed = text.order != 0;
    text = {value, existed ? text.order : ++order_};
    mark_groups(m, path, false, now);

    if (pending_.active && pending_.movie == id) { pending_.last = now; return; }
    // A value changing inside the focused item: left or right on an option.
    if (!existed || pending_.active || last_focus_movie_ != id) return;
    for (const std::string& clip : m.focus)
        if (starts_with(path, item_of(m, clip) + ".")) {
            // Another player scrolled into the row: all of it is new, not one value.
            if (has_fragment(path, "gamertagText.text") || leaf(path) == "playerName") pending_ = {true, false, id, now, now, {clip}, {}};
            else pending_ = {true, true, id, now, now, {}, path};
            return;
        }
}

void Reader::label_played(uintptr_t id, const std::string& name, const std::string& raw_clip, const std::string& raw_label, uint32_t now) {
    Movie& m = movie(id, name);
    const std::string clip = canonical(raw_clip), label = small(raw_label);
    if (is_ignored(m.name, clip + ".")) return;
    std::string& known = m.labels[clip];
    const bool changed = known != label;
    known = label;
    if (starts_with(m.name, "ui_i_HUD_")) return fight_label(m, clip, label, now);
    if (starts_with(m.name, "ui_i_GM_")) return power_label(m, clip, label);
    if (changed && (is_shown_label(label) || starts_with(label, "genericbuildon"))) mark_groups(m, clip, true, now);

    const bool selected = selected_is_focus(m.name, clip);
    if (selected && label != "reward") {  // "TopToSelected", "SelectedTop"; "SelectedToTop", "Top"
        const bool gained = ends_with(label, "toselected") || (starts_with(label, "selected") && !starts_with(label, "selectedto")) || label == "selectedtop";
        return focus_changed(id, m, clip, gained, now);
    }
    if (is_focus_label(raw_label)) return focus_changed(id, m, clip, true, now);
    if (is_unfocus_label(raw_label)) return focus_changed(id, m, clip, false, now);
    if (pending_.active && pending_.movie == id) pending_.last = now;
}

void Reader::function_called(uintptr_t id, const std::string& name, const std::string& path, const std::string& argument, uint32_t now) {
    const std::string method = leaf(path), clip = parent(path);
    if (method == "gotoAndPlay" || method == "gotoAndStop" || method == "SetHighlightState") return label_played(id, name, clip, argument, now);
    Movie& m = movie(id, name);
    if (m.name == "ui_i_HUD_Health" && (method == "SetHealth" || method == "SetShield")) { fighting_ = true; return; }
    if (method == "PlayBuildOnGeneric") return label_played(id, name, "msgBoxAnim", "genericBuildOn", now);
    if (method == "PlayBuildOffGeneric") return label_played(id, name, "msgBoxAnim", "genericBuildOff", now);
    for (const char* side : {"Left", "Center", "Right"}) {
        const std::string option = std::string("msgBoxAnim.navigationGroup.Pos.option") + side;
        if (method == std::string("HideOption") + side) { m.invisible.insert(option); m.invisible.insert(option + "Button"); }
        if (method == std::string("ShowOption") + side) { m.invisible.erase(option); m.invisible.erase(option + "Button"); }
    }
}

void Reader::visible_set(uintptr_t id, const std::string& name, const std::string& raw_clip, bool visible) {
    Movie& m = movie(id, name);
    if (visible) m.invisible.erase(canonical(raw_clip)); else m.invisible.insert(canonical(raw_clip));
}

// Notes that a group has something new. A clip that appears brings all its fields.
void Reader::mark_groups(Movie& m, const std::string& path, bool whole_clip, uint32_t now) {
    const auto& groups = text_groups();
    for (size_t i = 0; i < groups.size(); ++i) {
        if (!movie_matches(groups[i].movie, m.name)) continue;
        for (const char* fragment : groups[i].fields) {
            bool hit = !whole_clip && has_fragment(path, fragment);
            if (whole_clip)
                for (auto it = m.texts.lower_bound(path + "."); !hit && it != m.texts.end() && starts_with(it->first, path + "."); ++it)
                    if (has_fragment(it->first, fragment)) { m.spoken.erase(it->first); hit = true; }
            if (!hit) continue;
            Due& due = m.due[i];
            if (!due.since) due.since = now;
            due.last = now;
            break;
        }
    }
}

void Reader::tick_groups(uintptr_t id, Movie& m, uint32_t now) {
    const auto& groups = text_groups();
    for (auto it = m.due.begin(); it != m.due.end();) {
        const TextGroup& group = groups[it->first];
        const bool cursor = group.kind == TextGroup::Cursor;
        if (now - it->second.last < (cursor ? kSettleMs : kGroupSettleMs) && now - it->second.since < (cursor ? kMaxWaitMs : kGroupMaxWaitMs)) { ++it; continue; }
        // A description waits for its item.
        if (group.kind == TextGroup::Detail && pending_.active) { ++it; continue; }
        it = m.due.erase(it);

        std::vector<std::wstring> all, fresh;
        for (const char* fragment : group.fields) {
            for (const auto& [path, text] : m.texts) {
                if (!has_fragment(path, fragment)) continue;
                if (!has_word(text.value) || !is_shown(m, path)) { m.spoken.erase(path); continue; }
                // "Yes" and its button, which is a text of its own.
                const bool button = ends_with(path, "Button");
                const auto add = [&](std::vector<std::wstring>& parts) {
                    if (button && !parts.empty()) parts.back() += L": " + text.value; else add_part(parts, text.value);
                };
                add(all);
                std::wstring& before = m.spoken[path];
                if (before == text.value && !cursor) continue;
                before = text.value;
                add(fresh);
            }
        }
        if (fresh.empty()) continue;
        if (group.kind == TextGroup::Fight && (demo_ || !options_.fight_messages)) continue;
        std::wstring line = joined(group.whole ? all : fresh);
        if (cursor) {
            if (group.side && group.side != last_cursor_side_) line = L"Player " + std::to_wstring(group.side) + L", " + line;
            if (group.side) last_cursor_side_ = group.side;
            last_focus_movie_ = id;
            item_spoken_ = now;
        }
        if (group.kind == TextGroup::Fight && group.side && group.side - 1 != me()) line = L"Opponent: " + line;
        say(line, cursor || group.kind == TextGroup::Alert);
    }
}

void Reader::announce(Movie& m, uint32_t now) {
    std::vector<std::wstring> parts;
    if (pending_.value) {
        if (const auto text = m.texts.find(pending_.path); text != m.texts.end() && has_word(text->second.value)) say(text->second.value, true);
        return;
    }
    for (const auto& [path, text] : m.texts)
        if (is_title(m.name, path) && has_word(text.value) && is_shown(m, path) && (text.value != m.title || last_focus_movie_ != pending_.movie)) {
            m.title = text.value;
            add_part(parts, text.value);
            break;
        }
    bool found = false;
    for (const std::string& clip : pending_.clips) {
        const std::string item = item_of(m, clip);
        std::vector<std::wstring> line = texts_under(m, item);
        // Without a text there is only the place; which item it is comes from the card beside it, if any.
        const std::wstring position = position_of(m, item);
        if (line.empty() && position.empty()) continue;
        found = true;
        for (const std::wstring& state : states_of(m, item)) line.push_back(state);
        if (!position.empty()) line.push_back(position);
        for (const std::wstring& part : line) add_part(parts, part);
    }
    last_focus_movie_ = pending_.movie;
    if (!found) return;
    item_spoken_ = now;
    say(joined(parts), true);
}

// ---- fight ------------------------------------------------------------------

void Reader::fight_text(Movie& m, const std::string& path, const std::wstring& value, uint32_t now) {
    if (m.name == "ui_i_HUD_Health") {
        const auto known = m.texts.find(path);
        if (ends_with(path, "timerVis.timer.text") && known != m.texts.end() && known->second.order && known->second.value != value) fighting_ = true;
        return;
    }
    for (int side = 0; side < 2; ++side) {
        if (!starts_with(path, side ? "rightComboCounter." : "leftComboCounter.")) continue;
        Combo& combo = m.combo[side];
        if (path.find("hitAmount") != std::string::npos) combo.hits = value;
        else if (path.find("damageAmount") != std::string::npos) combo.damage = value;
        else return;
        combo.last = now;
        combo.open = true;
    }
}

void Reader::fight_label(Movie& m, const std::string& clip, const std::string& label, uint32_t now) {
    if (m.name == "ui_i_HUD_SuperMeter") {
        if (clip == "_root" || clip.empty()) m.side = label == "right" ? 2 : label == "left" ? 1 : m.side;
        if (clip.find("overlay") != std::string::npos && m.side == options_.player) bars_due_ = now;
        return;
    }
    if (clip == "attractLogo") { demo_ = !is_hidden_label(label); return; }
    if (demo_) return;
    if (m.name == "ui_i_HUD_General" && clip == "clashVis") {
        clash_open_ = label == "start" || label == "wager" || label == "reveal" || label == "result";
        if (clash_open_ && label != "start") { clash_stage_ = label; clash_due_ = now; }
        return;
    }
    for (int side = 0; side < 2; ++side) {
        if (side == me() && starts_with(clip, side ? "HUDBase.interactableRight" : "HUDBase.interactableLeft") && leaf(clip) == "transitionIconVis" && label == "on") {
            const std::string base = side ? "HUDBase.interactableRight." : "HUDBase.interactableLeft.";
            for (const char* button : {"buildOnButton.button.text", "freeRunButton.button.text"})
                if (const auto text = m.texts.find(base + button); text != m.texts.end() && has_word(text->second.value)) { say(L"Interact, " + text->second.value, false); return; }
            say(L"Interact", false);
            return;
        }
    }
    if (m.name == "ui_i_HUD_Health" && leaf(clip) == "clashNotification" && is_shown_label(label) && options_.clashes) {
        const bool mine = (clip.find("rightPlayer") != std::string::npos) == (options_.player == 2);
        say(mine ? L"Clash ready" : L"Opponent clash ready", false);
        return;
    }
    if (is_shown_label(label)) mark_groups(m, clip, true, now);
}

void Reader::power_label(Movie& m, const std::string& clip, const std::string& label) {
    if (clip == "_root" || clip.empty()) { m.side = label == "right" ? 2 : 1; return; }
    const std::wstring line = m.power.own(m.name, clip, label);  // also when silent: it keeps the state
    if (line.empty() || !is_fighting() || !options_.meter) return;
    if (m.side == options_.player) say(line, false);
    else if (m.power.switched()) say(L"Opponent: " + line, false);
}

std::wstring Reader::field(const Movie& m, const char* fragment) const {
    for (const auto& [path, text] : m.texts)
        if (has_fragment(path, fragment) && has_word(text.value)) return text.value;
    return {};
}

std::wstring Reader::clash_buttons(const Movie& m) const {
    std::vector<std::wstring> buttons;
    for (const auto& [path, text] : m.texts)
        if (has_fragment(path, options_.player == 2 ? "clashVis.buttonsRight.button#.button.buttonText" : "clashVis.buttonsLeft.button#.button.buttonText") && has_word(text.value))
            buttons.push_back(text.value);
    return joined(buttons);
}

int Reader::meter_bars(int player) const {
    for (const auto& [id, m] : movies_) {
        if (m.name != "ui_i_HUD_SuperMeter" || m.side != player) continue;
        int bars = 0, known = 0;
        for (const auto& [clip, label] : m.labels)
            if (starts_with(leaf(clip), "overlay")) { ++known; bars += label == "fill"; }
        if (known) return bars;
    }
    return -1;
}

void Reader::tick_fight(Movie& m, uint32_t now) {
    for (int side = 0; side < 2; ++side) {
        Combo& combo = m.combo[side];
        if (!combo.open || now - combo.last < kComboSettleMs) continue;
        combo.open = false;
        if (demo_ || !options_.combos || !has_word(combo.hits)) continue;
        std::wstring line = side == me() ? L"" : L"Opponent ";
        line += has_letter(combo.hits) ? combo.hits : combo.hits + (combo.hits == L"1" ? L" hit" : L" hits");
        if (has_word(combo.damage)) line += L", " + (has_letter(combo.damage) ? combo.damage : combo.damage + L" damage");
        say(line, false);
    }
    if (!clash_due_ || now - clash_due_ < kClashSettleMs) return;
    clash_due_ = 0;
    if (!options_.clashes) return;
    const char* const own = options_.player == 2 ? "clashVis.iconRight.iconState" : "clashVis.iconLeft.iconState";
    if (clash_stage_ == "wager") {
        const auto role = m.labels.find(own);
        std::wstring line = L"Clash";
        if (role != m.labels.end()) line += role->second == "attacker" ? L", you attack" : role->second == "defender" ? L", you defend" : L"";
        if (const std::wstring buttons = clash_buttons(m); !buttons.empty()) line += L". Bet: " + buttons;
        say(line, true);
    } else if (clash_stage_ == "reveal") {
        const char* const sides[2] = {"clashVis.revealLeft.countText", "clashVis.revealRight.countText"};
        const std::wstring mine = field(m, sides[me()]), other = field(m, sides[1 - me()]);
        if (!mine.empty() && !other.empty()) say(L"You bet " + mine + L", opponent " + other, true);
    } else {
        std::vector<std::wstring> line;
        for (const char* part : {"clashVis.successMessage.text", "clashVis.bonusMessage.text"})
            if (const std::wstring text = field(m, part); !text.empty()) line.push_back(text);
        if (!line.empty()) say(joined(line), false);
    }
}

std::wstring Reader::fight_status() const {
    std::vector<std::wstring> line;
    if (options_.position && position_) if (const std::wstring where = position_(); !where.empty()) line.push_back(where + L".");
    const Movie* hud = nullptr;
    for (const auto& [id, m] : movies_) if (m.name == "ui_i_HUD_Health") hud = &m;
    const std::wstring shown[2] = {hud ? field(*hud, "top.leftPlayer.healthHP.hpLeft.text") : L"", hud ? field(*hud, "top.rightPlayer.healthHP.hpRight.text") : L""};
    for (const int side : {me(), 1 - me()}) {
        const std::wstring value = health_[side] >= 0 ? percent(health_[side]) : shown[side];
        if (!value.empty()) line.push_back((side == me() ? L"You " : L"Opponent ") + value);
    }
    if (const int bars = meter_bars(options_.player); bars >= 0) line.push_back(L"Meter " + std::to_wstring(bars) + (bars == 1 ? L" bar" : L" bars"));
    if (const int bars = meter_bars(3 - options_.player); bars >= 0) line.push_back(L"Opponent " + std::to_wstring(bars));
    if (const std::wstring time = hud ? field(*hud, "timerVis.timer.text") : L""; !time.empty()) line.push_back(L"Time " + time);
    return joined(line);
}

// ---- timing and the speech button --------------------------------------------

void Reader::tick(uint32_t now) {
    if (pending_.active && (now - pending_.last >= kSettleMs || now - pending_.since >= kMaxWaitMs)) {
        const auto m = movies_.find(pending_.movie);
        if (m != movies_.end()) {
            if (fighting_ && !pending_.value) { fighting_ = false; ++menus_over_fight_; }
            announce(m->second, now);
        }
        pending_ = {};
    }
    for (auto& [id, m] : movies_) {
        if (m.name == "ui_i_HUD_General") tick_fight(m, now);
        if (!m.due.empty()) tick_groups(id, m, now);
    }
    if (bars_due_ && now - bars_due_ >= kMeterSettleMs) {
        bars_due_ = 0;
        const int bars = meter_bars(options_.player);
        if (bars > bars_spoken_ && bars > 0 && is_fighting() && options_.meter) say(std::to_wstring(bars) + (bars == 1 ? L" bar" : L" bars"), false);
        bars_spoken_ = bars;
    }
    for (int side = 0; side < 2; ++side) {
        if (health_[side] < 0 || !is_fighting()) { quarter_[side] = 4; quarter_since_[side] = 0; continue; }
        const int quarter = std::min(4, static_cast<int>(health_[side] * 4 + 0.999f));
        if (quarter >= quarter_[side]) { if (!quarter_since_[side]) quarter_[side] = quarter; continue; }
        if (!quarter_since_[side]) quarter_since_[side] = now;
        if (now - quarter_since_[side] < kHealthSettleMs) continue;
        quarter_[side] = quarter;
        quarter_since_[side] = 0;
        if (options_.health_steps) say((side == me() ? L"You " : L"Opponent ") + percent(health_[side]), false);
    }
    if (button_down_ && !button_used_ && now - button_since_ >= kHoldMs) { button_used_ = true; repeat(); }
}

void Reader::speech_button(bool down, uint32_t now) {
    if (down == button_down_) return;
    button_down_ = down;
    if (down) { button_since_ = now; button_used_ = false; return; }
    if (button_used_) return;
    const std::wstring status = is_fighting() ? fight_status() : L"";
    if (status.empty()) return repeat();
    sink_(status, true);
}

void Reader::read_screen() {
    const auto m = movies_.find(last_focus_movie_);
    std::vector<std::wstring> all;
    const auto collect = [&](const Movie& movie) {
        std::vector<std::pair<uint32_t, std::wstring>> found;
        for (const auto& [path, text] : movie.texts)
            if (has_word(text.value) && is_shown(movie, path)) found.push_back({text.order, text.value});
        std::sort(found.begin(), found.end());
        for (const auto& part : found) add_part(all, part.second);
    };
    if (m != movies_.end()) collect(m->second);
    else
        for (const auto& [id, movie] : movies_)
            if (!starts_with(movie.name, "ui_i_HUD_")) collect(movie);
    all.empty() ? sink_(L"Nothing to read", true) : say(joined(all), true);
}

void Reader::repeat() {
    bool first = true;
    for (const std::wstring& line : history_) { sink_(line, first); first = false; }
}

void Reader::say(const std::wstring& raw, bool interrupt) {
    const std::wstring text = replace_tokens(raw, [this](const std::wstring& token) {
        const auto shown = tokens_.find(token);
        return button_name(shown == tokens_.end() ? token : shown->second);
    });
    if (!has_word(text)) return;
    if (interrupt) history_.clear();
    if (history_.size() < 8) history_.push_back(text);
    sink_(text, interrupt);
}

}  // namespace ija
