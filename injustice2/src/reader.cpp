// SPDX-License-Identifier: GPL-3.0-only
#include "reader.h"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cwctype>

#include "paths.h"
#include "screens.h"

namespace ija {
namespace {

// The game sends several calls for one focus change; wait until they stop, but not for ever.
constexpr uint32_t kSettleMs = 60, kMaxWaitMs = 250;
constexpr uint32_t kGroupSettleMs = 200, kGroupMaxWaitMs = 1500;
constexpr uint32_t kComboLostMs = 30000, kHealthSettleMs = 600, kMeterSettleMs = 300, kClashSettleMs = 120, kPowerHeldMs = 1000;
constexpr const char* kFigure = "StatTextInterface.Cell_";
constexpr uint32_t kRepeatMs = 1500, kHoldMs = 450, kHistoryMs = 1000, kBoxClosedMs = 700;
constexpr uint32_t kCountedMs = 700;      // a figure that counted up has stopped

// The game writes many labels twice, as a copy or alone and with their value.
void add_part(std::vector<std::wstring>& parts, const std::wstring& text) {
    for (std::wstring& part : parts) {
        if (!has_letter(text)) break;  // numbers repeat by chance
        if (!has_letter(part)) continue;
        if (part.compare(0, text.size(), text) == 0) return;
        if (text.compare(0, part.size(), part) == 0) { part = text; return; }
    }
    parts.push_back(text);
}

// "Req2" on a list shows its first two lines; the others stay transparent and keep old texts.
// Checked against the movies with tools/label_check.py.
bool beyond_count(const std::map<std::string, std::string>& labels, const std::string& clip) {
    const auto label = labels.find(parent(clip));
    if (label == labels.end()) return false;
    const std::string& l = label->second;
    const std::string name = small(leaf(clip));
    if (name == "chesttext") return l == "rewards4size" || l == "rewards5size";
    if (name == "scoretext") return l == "rewards5size";
    if (name == "scoretextcenter") return l == "rewards3size" || l == "rewards4size";
    // Multiverse objectives (Y): every row has all parts; its label says which one shows.
    if (name == "towergoaltext") return l != "complete" && l != "incomplete";
    if (name == "towerreward") return l != "reward";
    if (name == "towerrewardheader") return l != "header" && l != "rarity4reward";
    if (name == "legendaryreward") return l != "rarity4reward";
    // Multiverse event: the headings REQUIREMENTS, PERFORMANCE REWARDS, COMPLETION REWARDS go with empty lists (frames checked with label_check).
    if (name == "eventheader") return l == "1" || l == "12" || l == "req0" || l == "nodetails" || l == "bonus0" || l == "reward0";
    const size_t digits = name.find_last_not_of("0123456789") + 1;
    if (digits == name.size()) return false;
    const std::string list = name.substr(0, digits);
    int index = std::atoi(name.c_str() + digits);
    if (list == "rewarditem") return ends_with(l, "rewards") && is_digit(l[0]) && index >= std::atoi(l.c_str());  // "3Rewards"
    if (list == "modifier_" && index > 5) --index;  // there is no modifier_5
    struct Count { const char* list; const char* word; };
    for (const Count& count : {Count{"eventline", "req"}, {"eventline", "bonus"}, {"chestreward", "reward"}, {"row", "cols"}, {"header", "cols"}, {"modifier_", "mod"}, {"modifier", "modifier"}, {"quest", "quests"}, {"cell", "cells"}}) {
        const size_t size = std::string(count.word).size();
        if (list == count.list && starts_with(l, count.word) && l.size() > size && is_digit(l[size])) return index >= std::atoi(l.c_str() + size);
    }
    // The tower page goes there by frame number instead: frame 1 is "Req0" or "Bonus0", frame 12 "NoDetails".
    if (list == "eventline" && is_digit(l[0]) && (ends_with(parent(clip), "eventDetails") || ends_with(parent(clip), "bonusBox"))) {
        const int frame = std::atoi(l.c_str());
        return frame > 11 || index >= frame - 1;
    }
    if (list == "goal" && (l == "collapse" || l == "base")) return true;  // the objectives list is closed
    return list == "eventline" && l == "nodetails";
}

// "Bronze" or "Guild_Bronze" as a chest's frame label.
std::wstring chest_name(const std::string& l) {
    const bool guild = starts_with(l, "guild");
    const std::string kind = guild ? l.substr(5) : l;
    for (const char* known : {"bronze", "silver", "gold", "diamond", "platinum"}) {
        if (kind != known) continue;
        std::wstring out(kind.begin(), kind.end());
        out = (guild ? L"guild " : L"") + out + L" chest";
        out[0] = static_cast<wchar_t>(std::towupper(out[0]));
        return out;
    }
    return {};
}

// "in 9 seconds" after "in 10 seconds": the same message, counting down.
bool differs_only_in_numbers(const std::wstring& a, const std::wstring& b) {
    const auto without = [](const std::wstring& text) {
        std::wstring out;
        for (wchar_t c : text) if (c < L'0' || c > L'9') out += c;
        return out;
    };
    return !a.empty() && without(a) == without(b);
}

// Puts "Cell_9" before "Cell_10".
bool natural_less(const std::string& a, const std::string& b) {
    size_t i = 0, j = 0;
    while (i < a.size() && j < b.size()) {
        if (is_digit(a[i]) && is_digit(b[j])) {
            const int x = std::atoi(a.c_str() + i), y = std::atoi(b.c_str() + j);
            if (x != y) return x < y;
            while (i < a.size() && is_digit(a[i])) ++i;
            while (j < b.size() && is_digit(b[j])) ++j;
        } else if (a[i] != b[j]) {
            return a[i] < b[j];
        } else { ++i; ++j; }
    }
    return a.size() - i < b.size() - j;
}

// A level stands on the screen as a bare number.
template <typename Texts>
std::wstring with_meaning(const Texts& texts, const std::string& path, const std::wstring& value) {
    if (has_letter(value)) return value;
    if (ends_with(path, "LevelText.Text") || ends_with(path, "levelText") || ends_with(path, "levelText.Text") || ends_with(path, "playerLevel.centerText.text")) return L"level " + value;
    if (ends_with(path, "charHighlight.info.ItemCountText"))
        if (const auto head = texts.find("charSelectVis.itemHeader.Text"); head != texts.end()) return head->second.value + L" " + value;
    return value;
}

// The part of a field that names its line: "modifiers.modifier_#.modName.Text" gives "modifiers.modifier_#".
std::string line_part(const std::string& field) {
    const size_t at = field.rfind('#');
    return at == std::string::npos ? std::string() : field.substr(0, at + 1);
}
// Pages that are loaded long before they open, with a cursor in them already.
std::string page_of(const std::string& movie) {
    return movie == "ui_s_GearFilter" ? "gearFilterVis" : movie == "ui_s_GearCharacterSelect" ? "charSelectVis" : "";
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
    } else if (m.name == "ui_s_MainMenu") {
        boss_event_ = false;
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
    if (m.name == "ui_i_movelist" && !move_field_shown(m.labels, path)) return false;
    if (m.name == "ui_s_Guilds" && path.find("infoModule.module.") != std::string::npos) {  // its frames switch the two panels by alpha, which no hook sees
        const auto panel = m.labels.find("baseScreen.infoModulePage.infoModule.module");
        const bool message = panel != m.labels.end() && panel->second == "message";
        if (path.find("infoModule.module.messagePanel") != std::string::npos && !message) return false;
        if (path.find("infoModule.module.infoPanel") != std::string::npos && message) return false;
    }
    if (m.name == "ui_s_Brightness" && has_fragment(path, "brightness.Cell_4.sliderAnim.sliderHead")) return false;  // "DEFAULT" is a button; the game writes "0" to its unused slider
    for (std::string clip = path; !clip.empty(); clip = clip == "_root" ? "" : parent(clip).empty() ? "_root" : parent(clip)) {
        if (m.invisible.count(clip) || beyond_count(m.labels, clip)) return false;
        const auto label = m.labels.find(clip);
        const bool tells_nothing = opens_itself(m.name, clip) || (starts_with(leaf(clip), "switchModule_P") && (label == m.labels.end() || label->second == "off"));  // a switch in its "off" place
        if (tells_nothing) ;
        else if (label != m.labels.end() ? is_hidden_label(label->second) : clip.size() > within.size() && starts_hidden(m.name, clip)) return false;
        if (clip == within) return true;
        if (within.empty() && waits_for_parent(m.name, clip) && !m.labels.count(parent(clip).empty() ? "_root" : parent(clip))) return false;
    }
    return true;
}

// The card of a piece of gear: its headings and figures are separate texts, set in another order.
std::vector<std::wstring> Reader::gear_card(const Movie& m, const std::string& card) const {
    std::vector<std::wstring> out;
    const auto value = [&](const std::string& path) {
        const auto text = m.texts.find(card + "." + path);
        return text != m.texts.end() && has_word(text->second.value) && is_shown(m, text->first, card) ? text->second.value : std::wstring();
    };
    const auto add = [&](const std::string& path) { if (const std::wstring text = value(path); !text.empty()) add_part(out, text); };
    const auto off = [&](const char* clip) { const auto l = m.labels.find(card + "." + clip); return l != m.labels.end() && l->second == "disabled"; };
    add("gearName.Text");
    add("characterText.Text");
    if (const std::wstring level = value("level.Text"); !level.empty()) out.push_back(has_letter(level) ? level : L"level " + level);
    add("rarityState.rarityText.Text");
    for (const char* stat : {"strStat", "ablStat", "defStat", "hrtStat"}) {
        const std::string line = std::string("statsLine.") + stat;
        const std::wstring title = value(line + ".titleText.Text"), figure = value(line + ".statState.statText.Text");
        if (!figure.empty() && figure != L"0") out.push_back(title.empty() ? figure : title + L" " + figure);
    }
    if (!off("xStatTitle") && !value("xStatText.Text").empty()) { add("xStatTitle.titleText.Text"); add("xStatText.Text"); }
    // An ability: what the move does, then "Replaces ...". The game keeps both texts of the last ability while it shows other gear.
    const auto page = m.labels.find(card);
    const bool ability = page != m.labels.end() && starts_with(page->second, "ability"), other = page != m.labels.end() && (starts_with(page->second, "expand") || starts_with(page->second, "collaps"));
    if (ability) add("abilityShortText.Text");
    if (!other) add("abilityDetailsAll.Text");
    if (!off("setTitle") && !value("setTitle.gearSetName.Text").empty()) {
        add("setTitle.titleText.Text");
        add("setTitle.gearSetName.Text");
        for (int i = 0; i < 6; ++i) {  // "+20 Strength [1/2]": the bonus and how many pieces of the set it needs
            const std::string bonus = "setBonuses.setBonus" + std::to_string(i);
            const std::wstring detail = value(bonus + ".detailText.Text"), pieces = value(bonus + ".completionText.Text");
            if (!detail.empty()) add_part(out, pieces.empty() ? detail : detail + L" " + pieces);
        }
    }
    add("overflow.Text.Text");
    add("sellPrice.Text");
    return out;
}

// A clip with the texts of a whole card; plain items only have a name and a level.
bool Reader::is_gear_card(const Movie& m, const std::string& card) const {
    const auto stats = m.texts.lower_bound(card + ".statsLine.");
    return m.texts.count(card + ".gearName.Text") && stats != m.texts.end() && starts_with(stats->first, card + ".statsLine.");
}

std::vector<std::wstring> Reader::texts_under(const Movie& m, const std::string& clip) const {
    // Gear inventory: a cell only has a picture and the level; the card beside the grid names the piece under the cursor.
    if (m.name == "ui_s_Inventory" && has_fragment(clip, "gearGrid.cell#.focus") && leaf(clip) == "focus") {
        const std::string card = "inventoryPopup.gearCardScreenBuildOn.gearCardCodeVis.gearCard";
        const auto name = m.texts.find(card + ".gearName.Text"), level = m.texts.find(clip + ".details.levelText.Text");
        const auto kind = m.labels.find(clip + ".details");
        if (kind != m.labels.end() && kind->second == "empty") return {};
        if (name != m.texts.end() && has_word(name->second.value) && is_shown(m, name->first)) {
            std::vector<std::wstring> out = {name->second.value};
            if (level != m.texts.end() && has_word(level->second.value)) out.push_back(L"level " + level->second.value);
            return out;
        }
    }
    if (m.name == "ui_i_EndRound" && has_fragment(clip, "gearVis#"))
        if (const std::string card = clip + ".gearVis.gearCard.module"; is_gear_card(m, card)) return gear_card(m, card);
    if (m.name == "ui_s_LootChestUnlock") {
        const std::string card = ends_with(clip, "gearModule") ? clip : clip + ".cellVis.items.gearModule";
        if (m.texts.count(card + ".gearName.Text")) return is_shown(m, card, clip) ? gear_card(m, card) : std::vector<std::wstring>();
        // "BRONZE" stands twice in the Vault: under "MOTHER BOX" and under "GUILD MOTHER BOX".
        const auto name = m.texts.find(clip + ".details.title.titleText"), count = m.texts.find(clip + ".details.count.countText");
        if (starts_with(clip, "chestSelect.cell") && name != m.texts.end() && has_word(name->second.value)) {
            const auto head = m.texts.find(std::atoi(clip.c_str() + 16) < 5 ? "chestSelect.charHeader.Text" : "chestSelect.charHeader2.Text");
            std::vector<std::wstring> out = {name->second.value + (head != m.texts.end() && has_word(head->second.value) ? L" " + head->second.value : L"")};
            if (count != m.texts.end() && has_word(count->second.value)) out.push_back(count->second.value);
            return out;
        }
    }
    std::vector<std::pair<uint32_t, std::wstring>> found;
    const std::string inside = clip + ".";
    for (auto it = m.texts.lower_bound(inside); it != m.texts.end() && starts_with(it->first, inside); ++it) {
        if (!has_word(it->second.value) || is_title(m.name, it->first) || !is_shown(m, it->first, clip)) continue;
        // A guild's card: "MEMBERS:" and "49" are two fields of one clip, and belong together.
        const bool heading = m.name == "ui_s_Guilds" && leaf(it->first) == "labelText", figure = m.name == "ui_s_Guilds" && leaf(it->first) == "numText";
        const auto other = heading || figure ? m.texts.find(parent(it->first) + (heading ? ".numText" : ".labelText")) : m.texts.end();
        const bool pair = other != m.texts.end() && has_word(other->second.value);
        if (heading && pair) continue;  // said with its figure
        found.push_back({it->second.order, pair ? other->second.value + L" " + it->second.value : with_meaning(m.texts, it->first, it->second.value)});
    }
    std::sort(found.begin(), found.end());
    std::stable_partition(found.begin(), found.end(), [](const auto& part) { return part.second.compare(0, 6, L"level ") != 0; });  // the name first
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
    const bool mother_box = m.name == "ui_s_LootChestUnlock" && starts_with(item, "chestSelect.cell");  // "Locked" there only means none left
    if (m.name == "ui_s_Inventory" && has_fragment(item, "gearGrid.cell#.focus"))  // an empty cell keeps the rarity of its last piece
        if (const auto kind = m.labels.find(item + ".details"); kind != m.labels.end() && kind->second == "empty") return {L"empty"};
    const auto look = [&](const std::string& clip, const std::string& label) {
        if (mother_box && label == "locked") return;
        const std::string name = small(leaf(clip));
        const wchar_t* state = nullptr;
        if ((name == "lockedstate" || name == "lockstate" || name == "locked" || name == "focuselement" || name == "controlicon") && label == "locked") state = L"locked";
        else if (name == "slot") state = label == "openslot" ? L"open slot" : L"closed slot";
        else if (name == "focuselement" && label == "empty") state = L"empty";
        else if (name == "focuselement" && label == "movie") state = L"movie";
        else if (name == "focuselement" && label == "fight") state = L"fight";
        else if (name == "checkmark" && leaf(parent(clip)) == "cellChecks" && label == "complete") state = L"complete";
        else if (name == "icondefeated" && is_shown_label(label)) state = L"defeated";
        else if (name == "controlicon" && label == "controlled") state = L"controlled";
        else if (name == "installstatus" && label == "installing") state = L"installing";
        else if (name == "installstatus" && label == "inqueue") state = L"waiting to install";
        else if (name == "trainingprogress" && label == "complete") state = L"training complete";
        else if (name == "newindicator" && is_shown_label(label) && is_shown(m, parent(clip))) state = L"new";
        else if ((name == "equipped" || name == "equippedvis") && label == "selected") state = L"equipped";
        else if ((name == "raritybacking" || name == "rarity") && is_shown(m, parent(clip))) {
            // The label "Legendary" is the third of four kinds, "EPIC" on the screen; "Rarity4" is legendary gear. Only the filter page uses the real names.
            const bool real_names = m.name == "ui_s_GearFilter";
            if (label == "common") state = L"common";
            else if (label == "rare") state = L"rare";
            else if (label == "epic" || (label == "legendary" && !real_names)) state = L"epic";
            else if (label == "rarity4" || label == "legendary") state = L"legendary";
        }
        else if (m.name == "ui_s_TutorialHub" && name == "icon" && label == "trial") state = L"trial";
        else if (m.name == "ui_s_TutorialHub" && name == "checkmark" && leaf(parent(clip)) == "Icon") state = label == "on" ? L"complete" : L"not complete";
        else if (name == "afkstate" && label == "on") state = L"away";
        else if (name == "sale" && label == "marked") state = L"marked for sale";
        else if ((name == "favstar" || name == "favoritevis") && is_shown_label(label)) state = m.name == "ui_i_movelist" ? L"tagged" : L"favorite";
        if (state && std::find(out.begin(), out.end(), state) == out.end()) out.push_back(state);
    };
    for (auto it = m.labels.lower_bound(inside); it != m.labels.end() && starts_with(it->first, inside); ++it) {
        look(it->first, it->second);
        const std::string name = small(leaf(it->first));
        if (name != "chesttype" && name != "guildchesttype" && name != "rewardsimage") continue;
        // The picture keeps its last chest when the reward is something else.
        const auto kind = m.labels.find(parent(it->first));
        if (kind != m.labels.end() && name != "rewardsimage" && kind->second != "chest" && kind->second != "guildchest") continue;
        if (const std::wstring chest = chest_name(it->second); !chest.empty() && is_shown(m, it->first, item)) out.push_back(chest);
    }
    return out;
}

std::vector<std::wstring> Reader::companions_of(const Movie& m, const std::string& item, bool before) const {
    struct Link { const char* movie; const char* item; const char* other; int shift; bool before; };
    static const Link kLinks[] = {
        // Multiverse: what kind of event the line is, and how long it stays.
        {"ui_s_Towers", "groupSelect.menuNav.menuVis.menuLines.lineItem#", "baseScreen.groupSelect.typeModule.type#", 0, false},
        {"ui_s_Towers", "groupSelect.menuNav.menuVis.menuLines.lineItem#", "baseScreen.groupSelect.timerModule.timer#", 0, false},
        // Button settings: the list of actions stands beside the buttons; its first line is level with the second button.
        {"ui_s_ControllerConfig", "Inputs.Cell_#", "BaseScreen.Elements.Types.Cell_#", -1, true},
        {"ui_s_ControllerConfig", "BaseScreen.Elements.Cell_#", "BaseScreen.Elements.Types.Cell_#", -2, true},
        {"ui_s_ControllerConfig", "BaseScreen.Elements.Cell_#", "BaseScreen.Elements.Types.Help_Cell_#.text", -2, false},
        // Matches of others: frames around the seats.
        {"ui_o_Theater", "PlayerSlotGridSelectElement.Focus_#", "Cell_#", 0, false}};
    std::vector<std::wstring> out;
    const auto shown_text = [&](const std::string& path) {
        const auto text = m.texts.find(path);
        if (text != m.texts.end() && has_word(text->second.value) && is_shown(m, path)) add_part(out, text->second.value);
    };
    // The lines of the Multiverse have no text; the name stands in the details beside them, set together with the cursor.
    if (before && m.name == "ui_s_Towers" && has_fragment(item, "towerSelect.menuNav.menuVis.menuLines.lineItem#")) {
        shown_text("baseScreen.towerSelect.eventDetailsLocation.eventDetails.eventDesc.eventTitle.Text");
        return out;
    }
    if (before && m.name == "ui_s_Towers" && has_fragment(item, "groupSelect.menuNav.menuVis.menuLines.lineItem#")) shown_text("baseScreen.portalDetails.titleModule.titleText.Text");
    if (before && m.name == "ui_s_TowersProgression" && has_fragment(item, "ladderCells.Cell_#") && texts_under(m, item).empty()) {
        shown_text("baseScreen.infoVis.info.iconBox.oppName.Text");
        // Written in the same tick as the name (a "1" before it when the ladder opens); the panel's stats stay hidden, the level shows (logged 2026-12-12).
        const std::string level = "baseScreen.infoVis.info.iconBox.characterModule.charLevel.centerLevelText.levelValue";
        if (const auto value = m.texts.find(level); value != m.texts.end() && has_word(value->second.value) && is_shown(m, level)) out.push_back(L"level " + value->second.value);
        shown_text("baseScreen.infoVis.info.iconBox.oppNum.Text.Text");
        return out;
    }
    std::string place = item;
    while (!place.empty() && !is_digit(place.back())) place = parent(place);  // "lineItem2.menuItem"
    for (const Link& link : kLinks) {
        int number = -1;
        if (link.before != before || m.name != link.movie || find_fragment(place, link.item, &number) != place.size()) continue;
        number = std::atoi(place.c_str() + place.find_last_not_of("0123456789") + 1) + link.shift;
        if (number < 0 || (link.shift == -2 && (number < 8 || number > 11))) continue;
        std::string other = link.other;
        other.replace(other.find('#'), 1, std::to_string(number));
        if (other.compare(0, 5, "Cell_") == 0) other = parent(place) + "." + other;
        if (ends_with(other, ".text")) { shown_text(other); continue; }
        if (!is_shown(m, other)) continue;
        for (const std::wstring& text : texts_under(m, other)) add_part(out, text);
        if (const auto threat = m.labels.find(other + ".threatMeter"); threat != m.labels.end() && starts_with(threat->second, "level") && threat->second.size() == 6)
            out.push_back(std::wstring(L"threat level ") + static_cast<wchar_t>(threat->second[5]));
    }
    return out;
}

// Bare numbers mean nothing without the heading of their column.
std::vector<std::wstring> Reader::leaderboard_row(const Movie& m, const std::string& row) const {
    const auto columns = m.labels.find("leaderboard.headers");
    const int shift = columns != m.labels.end() && columns->second == "guilds" ? 1 : 0;  // there the name has a column without heading
    std::vector<std::wstring> out;
    const auto column = [&](int i) {
        const std::string clip = row + ".focus.row" + std::to_string(i);
        const std::string head = "leaderboard.headers.header" + std::to_string(i - shift);
        const auto title = m.texts.find(head + ".text");
        for (const std::wstring& value : texts_under(m, clip))
            out.push_back(i > shift && title != m.texts.end() && has_word(title->second.value) && is_shown(m, head, head) ? title->second.value + L" " + value : value);
    };
    column(0);
    const std::string inside = row + ".focus.";
    for (auto it = m.texts.lower_bound(inside); it != m.texts.end() && starts_with(it->first, inside); ++it)
        if (it->first.compare(inside.size(), 3, "row") != 0 && has_word(it->second.value) && is_shown(m, it->first, row)) add_part(out, with_meaning(m.texts, it->first, it->second.value));
    for (int i = 1; i < 8; ++i) column(i);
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
    const auto heading = [&](int i) { const auto l = m.labels.find(list + std::to_string(i)); return l != m.labels.end() && l->second == "header"; };
    for (auto it = m.texts.lower_bound(list); it != m.texts.end() && starts_with(it->first, list); ++it)
        if (numbered(it->first) >= 0 && has_word(it->second.value) && is_shown(m, it->first, parent(place)) && !heading(numbered(it->first))) used.insert(numbered(it->first));
    if (used.empty() && text_of_cursor(m.name)) return {};
    for (const char* rows : {"PlayerListGridSelectElement.Cell_#", "RoomListGridSelectElement.Cell_#", "leaderboard.cells.cell#"})
        if (has_fragment(clip, rows)) return {};  // nine or ten rows of a longer list
    if (m.name == "ui_s_Inventory" && has_fragment(clip, "gearGrid.cell#")) return {};  // 54 cells show part of the gear; how the rows scroll is not known
    // Hero card: the cursor stays on the first cell and the list moves under it; how long it is, is not shown.
    if (m.name == "ui_k_KombatKard")
        for (const char* rows : {"BackgroundSelectInterface.Cell_#", "IconSelectInterface.Cell_#", "moduleList.moduleLineItem#"})
            if (has_fragment(clip, rows)) return {};
    std::set<int> closed;
    if (used.empty())  // pictures only: skins, dyes
        for (auto it = m.labels.lower_bound(list); it != m.labels.end() && starts_with(it->first, list); ++it) {
            const size_t end = it->first.find('.', digits);
            if ((end == std::string::npos || it->first.substr(end) == ".menuItem") && is_hidden_label(it->second)) closed.insert(numbered(it->first));
        }
    // Rows in use come first; those that have not been touched yet have no label.
    if (!closed.empty() && *closed.begin() > own) for (int i = 0; i < *closed.begin(); ++i) used.insert(i);
    if (used.empty())
        for (auto it = m.labels.lower_bound(list); it != m.labels.end() && starts_with(it->first, list); ++it)
            if (numbered(it->first) >= 0 && !closed.count(numbered(it->first)) && it->first.find('.', digits) != std::string::npos) used.insert(numbered(it->first));
    if (used.size() < 2 || !used.count(own)) return {};
    int place_in_list = static_cast<int>(std::distance(used.begin(), used.find(own))) + 1, count = static_cast<int>(used.size());
    // Seventeen fighters of 38 fit on the screen. The scroll bar shows which part: its length gives the count, its start the first row.
    const float part = m.scroll.second - m.scroll.first;
    if (m.name == "ui_i_movelist" && has_fragment(place, "MoveListBaseLayer.Elements.GridSelectInterface.Cell_#") && part > 0 && part < 100) {
        const auto bar = m.labels.find("MoveListBaseLayer.Elements.bar");
        if (bar != m.labels.end() && is_shown_label(bar->second)) {  // headings count as rows there
            const int whole = static_cast<int>((*used.rbegin() + 1) * 100 / part + 0.5f);
            return std::to_wstring(own + 1 + static_cast<int>(m.scroll.first * whole / 100 + 0.5f)) + L" of " + std::to_wstring(whole);
        }
    }
    if (m.name == "ui_s_GearCharacterSelect" && part > 0 && part < 100) {
        const int whole = static_cast<int>(count * 100 / part + 0.5f);
        place_in_list += static_cast<int>(m.scroll.first * whole / 100 + 0.5f);
        count = whole;
    }
    return std::to_wstring(place_in_list) + L" of " + std::to_wstring(count);
}

void Reader::focus_changed(uintptr_t id, Movie& m, const std::string& clip, bool gained, uint32_t now) {
    if (starts_with(clip, "baseScreen.eventsAll.")) return;  // Multiverse: the marks follow the cursor of the list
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
    document_text(m, path, raw, now);
    Text& text = m.texts[path];
    // "@[Down][Away]" in some fighters' move highlights: the sign is not part of the move.
    const std::wstring value = clean_text(raw.compare(0, 2, L"@[") == 0 ? raw.substr(1) : raw);
    if (starts_with(m.name, "ui_i_HUD_")) fight_text(m, path, value, now);  // also when nothing changed: two combos can be equal
    practice_hit(m, path, value, now);  // the same: ten cells in a ring, a cell can get the same level again
    if (text.order && text.value == value) return;
    const bool existed = text.order != 0;
    text = {value, existed ? text.order : ++order_};
    lesson_text(m, path, value, now);
    practice_text(m, path, now);
    mark_groups(m, path, false, now);
    if (m.name == "ui_c_LoadScreen" && path == "loadStatsVis.pauseMods.CAPSelectP2.panelHeader.headerText.Text" && has_word(value))  // both fighters are on the picture
        if (const auto first = m.texts.find("loadStatsVis.pauseMods.CAPSelectP1.panelHeader.headerText.Text"); first != m.texts.end() && has_word(first->second.value))
            say(first->second.value + L" versus " + value, false);

    if (pending_.active && pending_.movie == id) { pending_.last = now; return; }
    // A value changing inside the focused item: left or right on an option.
    const bool move_row = m.name == "ui_i_movelist" && has_fragment(path, "MoveListBaseLayer.Elements.GridSelectInterface.Cell_#");  // rows are filled again while scrolling
    if ((!existed && !move_row) || pending_.active || last_focus_movie_ != id) return;
    for (const std::string& clip : m.focus)
        if (starts_with(path, item_of(m, clip) + ".")) {
            // Another player scrolled into the row: all of it is new, not one value.
            // The number of mother boxes left needs its box too.
            if (has_fragment(path, "gamertagText.text") || leaf(path) == "playerName" || ends_with(path, ".count.countText") || has_fragment(path, "charSelectVis.char#.charHighlight.info") ||
                move_row) pending_ = {true, false, id, now, now, {clip}, {}};
            else if (ends_with(path, "AudioToggleInterface.Audio.AudioText.Text")) pending_ = {true, true, id, now, now, {}, path.substr(0, path.size() - 20) + "ToggleElement.Value.ValueText"};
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
    lesson_label(m, clip, label, changed, now);
    document_label(m, clip, label, changed, now);
    practice_label(m, clip, label, now);
    level_label(m, clip, label, now);
    // The event under the cursor in the multiverse: a boss battle is the fight where the timer matters (the boss wins on time).
    if (m.name == "ui_s_Towers" && ends_with(clip, "eventDetails.eventDesc.headerImage")) boss_event_ = label == "boss";
    if (changed && m.name == "ui_i_EndRound" && label == "buildon" && ends_with(clip, ".compareModule.compareSide")) compare_ = {now ? now : 1, parent(parent(clip))};
    // The cursor's labels replace these on the same clip, so they are kept apart.
    if (label == "locked") m.labels[clip + ".locked"] = label;
    else if (label == "base" || label == "unlocked" || label == "show") m.labels.erase(clip + ".locked");
    if (label == "openslot" || label == "closedslot") m.labels[clip + ".slot"] = label;
    if (m.name == "ui_s_Inventory" && has_fragment(clip, "gearGrid.cell#") && leaf(clip).rfind("cell", 0) == 0) sale_label(m, clip, label, changed);
    if (m.name == "ui_k_KombatKard" && leaf(clip) == "CharacterListElements" && (label == "scrollup" || label == "scrolldown")) history_edge_ = {id, now, label == "scrollup" ? 0 : 8};
    if (changed && m.name == "ui_s_EventResults" && clip == "panelPos.panel3" && starts_with(label, "award")) {  // the goals lit up one by one before
        std::vector<std::wstring> reached;
        for (int i = 0; i < 5; ++i) {
            const std::string goal = "panelPos.panel3.goalLineItem" + std::to_string(i);
            const auto lit = m.labels.find(goal);
            const auto reward = m.texts.find(goal + ".LevelText.Text");
            if (lit != m.labels.end() && lit->second == "activate" && reward != m.texts.end() && has_word(reward->second.value)) reached.push_back(reward->second.value);
        }
        if (!reached.empty()) say(L"Goals reached: " + joined(reached), false);
    }
    if (m.name == "ui_s_EventResults" && has_fragment(clip, "panelPos.panel#.chest#")) {  // chests that were won: pictures
        const std::string place = leaf(clip) == "mbIcon" ? parent(clip) : clip;
        const auto icon = m.labels.find(place + ".mbIcon"), shown = m.labels.find(place);
        if (changed && icon != m.labels.end() && shown != m.labels.end() && is_shown_label(shown->second)) say(chest_name(icon->second), false);
    }
    if (m.name == "ui_i_movelist") {
        if (changed && clip == "MoveListBaseLayer" && label == "buildon") move_heading_.clear();
        if (changed && clip == "MoveListBaseLayer.Elements.GridSelectInterface.TaggedTextVis" && label == "off" && last_focus_movie_ == id && !pending_.active) say(L"No tagged moves", false);
        if (changed && !pending_.active && last_focus_movie_ == id && has_fragment(clip, "GridSelectInterface.Cell_#.FocusElement") && leaf(clip) == "FocusElement" &&
            std::find(m.focus.begin(), m.focus.end(), parent(clip)) != m.focus.end()) pending_ = {true, false, id, now, now, {parent(clip)}, {}};
    }
    if (m.name == "ui_i_UniversalUnlock" && clip == "unlockPopUpKrypt" && ends_with(label, "buildon")) mark_groups(m, clip, true, now);
    // "You cannot mark equipped gear for sale": written once, then played with "Trigger" at every try.
    if (m.name == "ui_s_Inventory" && leaf(clip) == "warningMessage" && label == "trigger") mark_groups(m, clip, true, now);
    if (changed && m.name == "ui_s_Towers" && leaf(clip) == "goalVis" && (label == "expand" || label == "expanded")) { mark_groups(m, clip, true, now); m.objectives_opened = now; }  // Y: the objectives  // the same reward can come twice
    if (changed && m.name == "ui_c_MsgBox" && clip == "msgBoxAnim") {  // a box without an answer leads somewhere else
        box_closed_ = 0;
        for (const char* option : {"optionLeft", "optionCenter", "optionRight"})
            if (const auto text = m.texts.find(std::string("msgBoxAnim.navigationGroup.Pos.") + option); label == "genericbuildoff" && text != m.texts.end() && has_word(text->second.value)) box_closed_ = now;
    }
    if (starts_with(m.name, "ui_i_HUD_")) return fight_label(m, clip, label, now);
    if (starts_with(m.name, "ui_i_GM_")) return power_label(m, clip, label, now);
    if (changed && (is_shown_label(label) || starts_with(label, "genericbuildon"))) mark_groups(m, clip, true, now);

    if (changed && m.name == "ui_s_LootChestUnlock" && leaf(clip) == "gearModule") {  // details opened and closed
        if (label == "expand") say(joined(texts_under(m, clip)), true);
        if (label == "collapse")
            for (const std::string& focused : m.focus)  // not the mother box, which keeps its cursor behind this page
                if (starts_with(clip, focused + ".")) pending_ = {true, false, id, now, now, {focused}, {}};
    }
    if (changed && is_shown_label(label) && !page_of(m.name).empty() && clip == page_of(m.name)) { m.opened = now; m.hints.clear(); }
    if (changed && m.name == "ui_s_Guilds" && clip == "baseScreen.infoModulePage" && is_shown_label(label)) m.hints.clear();  // "[A] JOIN" means something new on the guild's page
    // A box closed over the fighters: the cursor is on the fighter again, so say and repeat that one.
    if (changed && m.name == "ui_ps_CharGrid" && label == "buildoff" && (leaf(clip) == "optionBox" || leaf(clip) == "CAPSelect") && parent(clip).find("module") != std::string::npos)
        mark_groups(m, parent(clip) + ".charNameVis", true, now);

    const bool selected = selected_is_focus(m.name, clip);
    if (selected && label != "reward") {  // "TopToSelected", "SelectedTop"; "SelectedToTop", "Top"
        const bool gained = is_focus_label(raw_label) || ends_with(label, "toselected") || (starts_with(label, "selected") && !starts_with(label, "selectedto")) || label == "selectedtop";
        return focus_changed(id, m, clip, gained, now);
    }
    if (is_focus_label(raw_label)) return focus_changed(id, m, clip, true, now);
    if (is_unfocus_label(raw_label)) return focus_changed(id, m, clip, false, now);
    // The graphics page plays some labels again in every frame; waiting for those would delay each line.
    if (changed && pending_.active && pending_.movie == id) pending_.last = now;
}

void Reader::function_called(uintptr_t id, const std::string& name, const std::string& path, const std::string& argument, uint32_t now) {
    const std::string method = leaf(path), clip = parent(path);
    if (method == "gotoAndPlay" || method == "gotoAndStop" || method == "SetHighlightState") return label_played(id, name, clip, argument, now);
    Movie& m = movie(id, name);
    if ((m.name == "ui_s_GearCharacterSelect" && method == "TweenScrollBar") || (starts_with(path, "MoveListBaseLayer.Elements.bar.") && (method == "TweenScrollBar" || method == "SnapScrollBar")) || (starts_with(path, "_root.MoveListBaseLayer.Elements.bar.") && (method == "TweenScrollBar" || method == "SnapScrollBar"))) {
        float from = 0, to = 0;
        const size_t digits = argument.find_first_of("0123456789");
        if (digits != std::string::npos && std::sscanf(argument.c_str() + digits, "%f , %f", &from, &to) == 2) m.scroll = {from, to};
        return;
    }
    if (document_scrolled(m, method, now)) return;
    if (m.name == "ui_i_HUD_Health" && (method == "SetHealth" || method == "SetShield")) { fighting_ = true; return; }
    if (m.name == "ui_i_EndRound" && method == "ExpandModule") { compare_ = {now ? now : 1, canonical(clip)}; return; }
    // A Mother Box opened: the engine says how many items came out. The movie lays out five as six (ArrangeDropCells:
    // "if(param1 == 5) param1 = 6"), and the sixth cell keeps the text of an earlier box, so counting cells can say 6.
    if (m.name == "ui_s_LootChestUnlock" && method == "ArrangeDropCells") {
        if (const size_t digits = argument.find_first_of("0123456789"); digits != std::string::npos) m.labels[canonical(clip)] = "cells" + std::to_string(std::atoi(argument.c_str() + digits));
        return;
    }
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
    if (whole_clip && m.name == "ui_s_LootChestUnlock" && path == "wallet") return;  // comes back after the details; what was added is not new
    const auto& groups = text_groups();
    for (size_t i = 0; i < groups.size(); ++i) {
        if (!movie_matches(groups[i].movie, m.name)) continue;
        bool marked = false;
        if (whole_clip) m.spoken.erase(m.spoken.lower_bound("card:" + path), m.spoken.upper_bound("card:" + path + "/"));
        for (const char* fragment : groups[i].fields) {
            bool hit = !whole_clip && has_fragment(path, fragment);
            if (whole_clip)
                for (auto it = m.texts.lower_bound(path + "."); it != m.texts.end() && starts_with(it->first, path + "."); ++it)
                    if (has_fragment(it->first, fragment)) { m.spoken.erase(it->first); hit = true; }
            if (!hit || marked) continue;
            marked = true;
            Due& due = m.due[i];
            if (!due.since) due.since = now;
            due.last = now;
            // an event, an instruction or the pause menu's move highlights need all their fields again, the reward ticker in a fight does not
            // (log 2026-12-19: the second pause said only "BATMAN", the moves were written again unchanged)
            if (!whole_clip || (m.name != "ui_s_Towers" && m.name != "ui_i_Tutorial" && m.name != "ui_i_movelist")) break;
        }
    }
}

void Reader::tick_groups(uintptr_t id, Movie& m, uint32_t now) {
    const auto& groups = text_groups();
    std::vector<std::string> recheck;
    for (auto it = m.due.begin(); it != m.due.end();) {
        const TextGroup& group = groups[it->first];
        const bool cursor = group.kind == TextGroup::Cursor;
        if (collect_) {
            if (group.kind != TextGroup::Detail) { ++it; continue; }
        } else if (now - it->second.last < (cursor ? kSettleMs : kGroupSettleMs) && now - it->second.since < (cursor ? kMaxWaitMs : kGroupMaxWaitMs)) { ++it; continue; }
        // A description waits for its item.
        if (!collect_ && group.kind == TextGroup::Detail && pending_.active) { ++it; continue; }
        // Online both players choose at once. The other one's cursor waits until it rests.
        if (group.kind == TextGroup::Cursor && online_ && group.side && group.side - 1 != me() && now - it->second.last < kCountedMs) { ++it; continue; }
        if (std::string(group.fields[0]) == "circleGraphics.points.Text") {  // counts up for seconds; only the total matters
            if (now - it->second.last < kCountedMs) { ++it; continue; }
            it = m.due.erase(it);
            const auto points = m.texts.find("panelPos.circleGraphics.points.Text"), head = m.texts.find("panelPos.circleGraphics.header.Text");
            if (points == m.texts.end() || !has_word(points->second.value) || points->second.value == L"0") continue;
            say((head != m.texts.end() ? head->second.value + L" " : L"") + points->second.value, false);
            continue;
        }
        if (std::string(group.fields[0]) == "gearModule.gearName.Text") {
            it = m.due.erase(it);
            say_cards(m, now);
            continue;
        }
        it = m.due.erase(it);

        std::vector<std::wstring> all, fresh;
        std::string state_said;  // one line can have several fields
        // Profile figures: scrolling moves every figure up a line; only what was not there before is news.
        std::set<std::wstring> figures;
        for (const auto& [path, said] : m.spoken) if (path.find(kFigure) != std::string::npos) figures.insert(said);
        for (size_t first = 0; first < group.fields.size();) {
            // Fields of the same numbered line are read line by line, not column by column.
            const std::string line = line_part(group.fields[first]);
            size_t last = first + 1;
            while (!line.empty() && last < group.fields.size() && line_part(group.fields[last]) == line) ++last;
            std::vector<std::pair<size_t, const std::string*>> paths;
            for (size_t f = first; f < last; ++f)
                for (const auto& [path, text] : m.texts) if (has_fragment(path, group.fields[f])) paths.push_back({f, &path});
            const auto line_of = [&line](const std::string& path) { return line.empty() ? std::string() : path.substr(0, find_fragment(path, line.c_str())); };
            std::stable_sort(paths.begin(), paths.end(), [&](const auto& a, const auto& b) {
                const std::string x = line_of(*a.second), y = line_of(*b.second);
                return line.empty() || x == y ? a.first < b.first : natural_less(x, y);
            });
            first = last;
            for (const auto& [field, found] : paths) {
                const std::string& path = *found;
                const Text& text = m.texts.at(path);
                if (!has_word(text.value) || !is_shown(m, path)) { m.spoken.erase(path); continue; }
                if (history_edge_.movie == id && now - history_edge_.since < kHistoryMs && path.find("CharacterHistory_") != std::string::npos &&
                    !ends_with(line_of(path), "_" + std::to_string(history_edge_.row))) { m.spoken[path] = text.value; continue; }
                if (path.find(kFigure) != std::string::npos) {
                    if (!ends_with(path, "value.ValueText")) continue;
                    const auto head = m.texts.find(parent(parent(path)) + ".title.TitleText");
                    const std::wstring figure = (head != m.texts.end() ? head->second.value + L": " : std::wstring()) + text.value;
                    m.spoken[path] = figure;
                    all.push_back(figure);
                    if (!figures.count(figure)) fresh.push_back(figure);
                    continue;
                }
                // Gear inventory while marking: the credits and, in brackets, what the marked gear adds ("45,884 (+2,058)").
                if (m.name == "ui_s_Inventory" && ends_with(path, "walletVis.wallet.color.Text")) {
                    const auto mode = m.labels.find(parent(parent(path)));
                    if (mode == m.labels.end() || mode->second != "positive" || text.value.find(L'(') == std::wstring::npos || m.spoken[path] == text.value) { m.spoken[path] = text.value; continue; }
                    m.spoken[path] = text.value;
                    fresh.push_back(L"Credits " + text.value);
                    continue;
                }
                if (path == button_line(m)) {
                    const bool loadout = !last_clips_.empty() && has_fragment(last_clips_[0], "BaseScreen.loadoutModule.loadout#");
                    if (loadout && collect_) continue;  // comes after what is in the loadout, see say_loadout
                    if (const std::wstring hint = button_hints(m); !hint.empty()) fresh.push_back(hint);
                    continue;
                }
                if (ends_with(path, "Dyes.genMsgVis.message.descText") && is_shown(m, "BaseScreen.customizeMain.Dyes.priceVis")) {  // "X GET MORE SOURCE CRYSTALS"
                    if (m.hint == text.value) continue;
                    m.hint = text.value;
                }
                // The event's AI difficulty is a meter, "level1" to "level5" (logged); the text is only its heading.
                if (m.name == "ui_s_Towers" && ends_with(path, "AIDifficultyMeter.AIDifficultyText.Text")) {
                    const auto meter = m.labels.find(parent(parent(path)) + ".AIMeter");
                    std::wstring line_text = text.value;
                    if (meter != m.labels.end() && starts_with(meter->second, "level") && meter->second.size() == 6 && is_digit(meter->second[5]))
                        line_text += L" " + std::wstring(1, static_cast<wchar_t>(meter->second[5])) + L" of 5";
                    all.push_back(line_text);
                    if (m.spoken[path] != line_text) fresh.push_back(line_text);
                    m.spoken[path] = line_text;
                    continue;
                }
                // Results: "WINS" and "4 x 10,000 pts" are one line; equal figures of other lines must not get lost.
                if (m.name == "ui_s_EventResults" && (ends_with(path, ".statText.Text") || ends_with(path, ".LevelText.Text"))) {
                    const std::string row = parent(parent(path));
                    const auto head = m.texts.find(row + ".statText.Text"), figure = m.texts.find(row + ".LevelText.Text");
                    std::wstring line_text = head != m.texts.end() ? head->second.value : L"";
                    if (figure != m.texts.end() && has_word(figure->second.value)) line_text += (line_text.empty() ? L"" : L": ") + figure->second.value;
                    if (m.spoken[row] != line_text) fresh.push_back(line_text);
                    m.spoken[row] = line_text;
                    continue;
                }
                if (m.name == "ui_s_LootChestUnlock" || m.name == "ui_s_CAPCustomization" || m.name == "ui_c_MsgBox") {
                    if (has_fragment(path, "lootDropCells.cell#")) continue;  // the cursor reads these
                    std::wstring line_text;
                    if (ends_with(path, ".addition.Text")) {
                        const std::string entry = leaf(parent(parent(path)));
                        if (const auto l = m.labels.find(parent(parent(path))); l == m.labels.end() || l->second != "buildonadd") continue;  // not on the screen yet
                        line_text = text.value + (entry == "entryCoins" ? L" CREDITS" : entry == "entryPremium" ? L" SOURCE CRYSTALS" : entry == "entryRerollTokens" ? L" REGEN TOKENS" : L" GUILD CREDITS");
                    } else if (ends_with(path, "priceColor.priceText")) {  // "26,916 / 25,000": what you have, what it costs
                        const auto icon = m.labels.find(parent(parent(path)) + ".currencyIcon");
                        const std::wstring unit = icon == m.labels.end() ? L"" : icon->second == "credits" ? L" CREDITS" : icon->second == "guild" ? L" GUILD CREDITS" : icon->second == "premium" ? L" SOURCE CRYSTALS" : icon->second == "reroll" ? L" REGEN TOKENS" : L"";
                        const auto head = m.texts.find(parent(parent(path)) + ".descText");
                        const size_t slash = text.value.find(L" / ");
                        line_text = head != m.texts.end() && has_word(head->second.value) ? head->second.value + L" " : std::wstring();
                        line_text += slash == std::wstring::npos ? text.value + unit : text.value.substr(slash + 3) + unit + L", you have " + text.value.substr(0, slash);
                    }
                    if (!line_text.empty()) {
                        all.push_back(line_text);
                        if (m.spoken[path] != line_text) fresh.push_back(line_text);
                        m.spoken[path] = line_text;
                        continue;
                    }
                }
                if (m.name == "ui_s_TutorialHub" && ends_with(path, "rewardBox.rewardText.Text")) {
                    const auto claimed = m.labels.find(parent(parent(path)) + ".checkMark");
                    const std::wstring reward = L"Reward: " + text.value + (claimed != m.labels.end() && claimed->second == "on" ? L", claimed" : L"");
                    if (m.spoken[path] != reward) fresh.push_back(reward);
                    m.spoken[path] = reward;
                    continue;
                }
                if (m.name == "ui_s_StoryQTE" && ends_with(path, "PlayerName.Text")) {
                    if (m.spoken[path] != text.value) fresh.push_back((ends_with(path, "leftPlayerName.Text") ? L"Left: " : L"Right: ") + text.value);
                    m.spoken[path] = text.value;
                    continue;
                }
                // "Yes" and its button, which is a text of its own.
                const bool button = ends_with(path, "Button");
                if (m.name == "ui_s_DailyChallengesPopup" && leaf(path) == "progressText") {
                    const auto done = m.labels.find(parent(path) + ".checkMark");
                    const std::wstring progress = text.value + (done != m.labels.end() && is_shown_label(done->second) ? L", complete" : L"");
                    if (m.spoken[path] != progress) fresh.push_back(progress);
                    m.spoken[path] = progress;
                    continue;
                }
                const bool match_option = path.find("matchOptionsLocation.option") != std::string::npos;
                if (match_option && path.find(me() ? "switchModule_P1" : "switchModule_P2") != std::string::npos) continue;  // the opponent's vote
                const auto add = [&](std::vector<std::wstring>& parts) {
                    if (button && !parts.empty()) parts.back() += L": " + text.value; else add_part(parts, text.value);
                };
                add(all);
                std::wstring& before = m.spoken[path];
                if (before == text.value && (!cursor || path.find("titleBox") != std::string::npos)) continue;
                if (!cursor && now - item_spoken_ < kRepeatMs && std::find(item_parts_.begin(), item_parts_.end(), text.value) != item_parts_.end()) { before = text.value; continue; }  // the item said so already
                if (m.name == "ui_c_MsgBox" && !typing_ && differs_only_in_numbers(before, text.value)) { before = text.value; continue; }
                // Times left count down every second: a guild challenge, a Multiverse event, a locked tower. Said with their item, then only F3 reads them.
                const bool countdown = ends_with(path, ".challengeTimeRemaining") || ends_with(path, "guildInfo.timeRemaining.timeRemaining.Text") || ends_with(path, "portalDetails.titleModule.timerText.Text") || ends_with(path, "lockStates.timerState.timerText.Text");
                if (countdown && !before.empty() && fresh.empty()) { before = text.value; continue; }
                before = text.value;
                if (match_option && path.find("switchModule_P") != std::string::npos) {
                    // Each option has its own button instead of a cursor, level with it at the side of the panel.
                    const std::string option = line_of(path);
                    if (const auto name_of = m.texts.find(option + ".optionLine.text"); name_of != m.texts.end()) add_part(fresh, name_of->second.value);
                    add(fresh);
                    const std::string key = parent(option) + (me() ? ".matchOptionsPanelBacking.right.button" : ".matchOptionsPanelBacking.left.button") + option.back() + ".Text";
                    const auto shown = m.texts.find(key);
                    if (shown != m.texts.end() && has_word(shown->second.value)) for (auto* parts : {&all, &fresh}) parts->back() += L": " + shown->second.value;
                } else {
                    add(fresh);
                }
                if (button) continue;
                if (leaf(parent(parent(path))) == "panelHeader")  // a loadout
                    if (const auto lock = m.labels.find(parent(parent(path)) + ".lockState"); lock != m.labels.end() && lock->second == "locked")
                        for (auto* parts : {&all, &fresh}) parts->back() += L", locked";
                // Medals of an event carry a check mark; say it after the score. Only one of the two score fields shows.
                if (const std::string medal = parent(parent(path)); ends_with(path, ".scoreText.Text") || ends_with(path, ".scoreTextCenter.Text"))
                    if (const auto mark = m.labels.find(medal + ".chestType.checkMark"); mark != m.labels.end() && mark->second == "on")
                        for (auto* parts : {&all, &fresh}) if (!parts->empty()) parts->back() += L", complete";
                // "Complete" is the frame of the line or of its parent.
                for (std::string clip = parent(path), end = line_of(path); clip.size() >= end.size() && !line.empty() && state_said != end; clip = parent(clip)) {
                    const auto label = m.labels.find(clip);
                    if (label == m.labels.end() || (label->second != "complete" && label->second != "incomplete" && label->second != "lockedout")) continue;
                    const wchar_t* state = label->second == "complete" ? L"complete" : label->second == "incomplete" ? L"not complete" : L"locked";
                    for (auto* parts : {&all, &fresh}) if (!parts->empty()) parts->back() += std::wstring(L", ") + state;
                    state_said = end;
                    break;
                }
            }
        }
        if (m.name == "ui_i_UniversalUnlock" && fresh.size() > 1)  // "10,000 CREDITS" under the heading "CREDITS"
            fresh.erase(std::remove_if(fresh.begin(), fresh.end(), [&](const std::wstring& part) {
                return std::any_of(fresh.begin(), fresh.end(), [&](const std::wstring& other) { return other.size() > part.size() && other.compare(other.size() - part.size(), part.size(), part) == 0; });
            }), fresh.end());
        if (fresh.empty()) continue;
        // What is left once the item's own words are gone, a bare "1", says nothing.
        if (group.kind == TextGroup::Detail && now - item_spoken_ < kRepeatMs && std::none_of(fresh.begin(), fresh.end(), has_letter)) continue;
        if (group.kind == TextGroup::Fight && (demo_ || !options_.fight_messages)) continue;
        // While a name is typed the box writes it again with every key; the rest of the box has been said.
        const bool echo = typing_ && m.name == "ui_c_MsgBox" && m.spoken.count("typing");
        if (m.name == "ui_c_MsgBox") { if (typing_) m.spoken["typing"] = L"1"; else m.spoken.erase("typing"); }
        std::wstring line = joined(group.whole && !echo ? all : fresh);
        if (m.name == "ui_s_MainMenu" && !online_ && std::string(group.fields[0]) == "bottomLeftMsg.message.text")
            if (const auto root = m.labels.find("_root"); root != m.labels.end() && starts_with(root->second, "pause")) continue;  // who paused: the only player
        if (m.name == "ui_s_MainMenuBanners") {  // the challenges come back with every return to the menu
            if (line == challenges_said_ || fresh.size() < 2) continue;
            challenges_said_ = line;
        }
        if (std::string(group.fields[0]) == "winnerAnim.winnerName.text") line = L"Winner: " + line;
        if (cursor) {
            for (const std::string& clip : m.focus)
                for (const std::wstring& state : states_of(m, clip)) line += L", " + state;
            // Alone, the player chooses for both fighters, and for that moment the game gives them the other side.
            if (side_known_ && group.side - 1 == me() && !m.first_side) m.first_side = group.side;
            const bool for_opponent = side_known_ && !online_ && m.name == "ui_ps_CharGrid" && group.side && m.first_side && m.first_side != group.side;
            const bool alone = side_known_ && m.name == "ui_ps_ArenaSelect" && group.side && panel_text(m, "grid.p" + std::to_string(3 - group.side) + "ArenaName.arenaName.Text").empty();
            if (group.side && group.side != last_cursor_side_ && !alone)
                line = (for_opponent ? L"Opponent" : !side_known_ ? L"Player " + std::to_wstring(group.side) : group.side - 1 == me() ? L"You" : L"Opponent") + L", " + line;
            if (group.side) last_cursor_side_ = group.side;
            if (m.name == "ui_ps_CharGrid" && group.side)
                if (const std::wstring stats = fighter_stats(m, "playerSelectPos.playerSelectGrid.P" + std::to_string(group.side) + "module.charModVis.charModule", StatsPart::WithLevel); !stats.empty()) line += L", " + stats;
            last_focus_movie_ = id;
            item_spoken_ = now;
            item_parts_.clear();
            if (!group.side || group.side - 1 == me())
                if (const std::wstring hint = button_hints(m); !hint.empty()) line += L", " + hint;
            // Price and condition belong to this item, also when the last one had the same.
            if (m.name == "ui_s_CAPCustomization") recheck.insert(recheck.end(), {"BaseScreen.customizeMain.Dyes.genMsgVis", "BaseScreen.customizeMain.Dyes.priceVis"});
        }
        const bool other = group.side && group.side - 1 != me();
        if (other && (group.kind == TextGroup::Fight || (m.name == "ui_i_EndRound" && group.kind == TextGroup::Screen))) line = L"Opponent: " + line;
        if (m.name == "ui_i_pauseLoadouts" && group.side) line = (group.side - 1 == me() ? L"You: " : L"Opponent: ") + line;
        if (m.name == "ui_o_Connecting") line += opponent_found(m);
        for (const char* player : {"1", "2"}) {  // another loadout, other figures
            const bool select = m.name == "ui_ps_CharGrid", pause = m.name == "ui_i_pauseLoadouts";
            if ((!select && !pause) || std::string(group.fields[0]).find(std::string(select ? "P" : "CAPSelectP") + player + (select ? "module.CAPSelect" : ".")) == std::string::npos) continue;
            const std::wstring stats = select ? fighter_stats(m, std::string("playerSelectPos.playerSelectGrid.P") + player + "module.charModVis.charModule", StatsPart::Changed)
                                              : fighter_stats(m, std::string("pauseMods.charModVisP") + player + ".charModule", StatsPart::WithLevel);
            if (!stats.empty()) line += L", " + stats;
            const std::wstring gear = panel_gear(m, select ? std::string("playerSelectPos.playerSelectGrid.P") + player + "module.CAPSelect" : std::string("pauseMods.CAPSelectP") + player);
            if (!gear.empty()) line += L", " + gear;
        }
        // Y on a multiverse opens its objectives: the player asked for them, so they cut off the event's description (user, 2026-12-19).
        bool asked = false;
        if (m.objectives_opened && starts_with(group.fields[0], "goalVis.") && now - m.objectives_opened < 3000) { asked = true; m.objectives_opened = 0; }
        say(line, (cursor && !(online_ && other)) || group.kind == TextGroup::Alert || asked);
    }
    for (const std::string& clip : recheck) mark_groups(m, clip, true, now);
}

// What a place in the list of worn gear is for. The game writes it beside the character, "Head" or "Utility Belt".
std::wstring Reader::gear_slot(const Movie& m, const std::string& item) const {
    const std::string grid = "BaseScreen.customizeMain.Sections.grid.Cell_";
    if (m.name != "ui_s_CAPCustomization" || !starts_with(item, grid) || item.size() != grid.size() + 1) return {};
    if (item.back() == '7') return L"Shader";  // no text there; the cards of these pieces say "BATMAN SHADER"
    const auto text = m.texts.find("calloutVis.callouts.callout_" + item.substr(grid.size()) + ".calloutText.Text");
    return text != m.texts.end() && has_word(text->second.value) ? text->second.value : std::wstring();
}

// Nothing is worn there. Seen in logs: an ability slot called just "Ability", with its description emptied by the game.
// For the other places: a name the game emptied, or only the name of the place and an emptied level. No log has that yet.
bool Reader::gear_slot_empty(const Movie& m, const std::string& item) const {
    const std::wstring slot = gear_slot(m, item);
    const std::string cell = item + ".FocusElement.";
    const bool ability = item.back() == '5' || item.back() == '6';
    if (slot.empty() && !(ability && m.name == "ui_s_CAPCustomization" && starts_with(item, "BaseScreen.customizeMain.Sections.grid.Cell_"))) return false;
    const auto same = [](const std::wstring& a, const std::wstring& b) {
        return std::equal(a.begin(), a.end(), b.begin(), b.end(), [](wchar_t x, wchar_t y) { return std::towlower(x) == std::towlower(y); });
    };
    const auto name = m.texts.find(cell + "gearName.Text"), rest = m.texts.find(cell + (ability ? "moveDesc.Text" : "rarityIcon.levelText"));
    if (name == m.texts.end()) return false;
    if (!has_word(name->second.value)) return true;
    return rest != m.texts.end() && rest->second.value.empty() && same(name->second.value, ability ? L"Ability" : slot);
}

// Cells 0 to 4 are gear, which always has a level, 5 and 6 abilities, 7 the shader; the ninth is the augment.
std::wstring Reader::panel_gear(const Movie& m, const std::string& panel) const {
    if (const auto lock = m.labels.find(panel + ".panelHeader.lockState"); lock != m.labels.end() && lock->second == "locked") return {};
    std::vector<std::wstring> worn;
    for (int i = 0; i < 8; ++i) {
        const std::string cell = panel + ".Cell_" + std::to_string(i);
        const std::wstring name = panel_text(m, cell + ".gearName.Text");
        if (name.empty() || (i < 5 && panel_text(m, cell + ".rarityIcon.levelText").empty()) || ((i == 5 || i == 6) && name == L"Ability")) continue;
        worn.push_back(name);
    }
    return worn.empty() ? std::wstring() : L"Equipped: " + joined(worn);
}

// Choosing a loadout: what is in it, which the page shows beside the list.
void Reader::say_loadout(Movie& m) {
    const std::string grid = "BaseScreen.customizeMain.Sections.grid.Cell_";
    if (m.name != "ui_s_CAPCustomization" || pending_.clips.empty() || !has_fragment(pending_.clips[0], "BaseScreen.loadoutModule.loadout#")) return;
    const std::string loadout = pending_.clips[0].substr(0, pending_.clips[0].find('.', pending_.clips[0].find("loadoutModule.loadout") + 14));
    if (m.labels.count(loadout + ".locked")) return;  // the page still shows the one before
    if (const std::wstring stats = fighter_stats(m, "BaseScreen.selectedCharacter.module.module", StatsPart::Stats); !stats.empty()) say(stats, false);
    std::vector<std::wstring> worn;
    for (int i = 0; i < 8; ++i) {  // the ninth is the augment, which says only when it unlocks
        const std::string cell = grid + std::to_string(i);
        const auto name = m.texts.find(cell + ".FocusElement.gearName.Text");
        if (name != m.texts.end() && has_word(name->second.value) && !gear_slot_empty(m, cell) && is_shown(m, name->first, cell)) worn.push_back(name->second.value);
    }
    if (!worn.empty()) say(L"Equipped: " + joined(worn), false);
    if (const std::wstring hint = button_hints(m); !hint.empty()) say(hint, false);
}

// "MATCH FOUND": who it is, as far as the page tells. Once for each opponent.
std::wstring Reader::opponent_found(Movie& m) const {
    const auto value = [&](const char* path) { const auto text = m.texts.find(path); return text != m.texts.end() && has_word(text->second.value) ? text->second.value : std::wstring(); };
    const auto page = m.labels.find("looking");
    if (page == m.labels.end() || page->second.find("matchfound") == std::string::npos || is_hidden_label(page->second)) return {};
    std::wstring line;
    if (const std::wstring level = value("looking.module.playerLevel.centerText.text"); !level.empty()) line += L", opponent level " + level;
    for (const char* row : {"1", "2", "3"}) {
        const std::string head = std::string("looking.detailHeader") + row + ".Text", data = std::string("looking.detailData") + row;
        std::wstring figure = value((data + ".Text").c_str());
        if (figure.empty()) figure = value((data + ".pingTextWrapper.Text").c_str());
        if (const std::wstring name = value(head.c_str()); !name.empty() && !figure.empty()) line += L", " + name + L" " + figure;
    }
    if (const auto link = m.labels.find("looking.linkType"); link != m.labels.end() && (link->second == "wifi" || link->second == "lan")) line += link->second == "wifi" ? L", Wi-Fi" : L", LAN";
    if (m.spoken["opponent"] == line) return {};
    m.spoken["opponent"] = line;
    return line;
}

// The card with everything about a piece of gear, beside a list or in a message.
void Reader::say_cards(Movie& m, uint32_t now) {
    for (const auto& [path, text] : m.texts) {
        if (!ends_with(path, ".gearName.Text") || (m.name == "ui_s_LootChestUnlock" && has_fragment(path, "lootDropCells.cell#")) || m.name == "ui_i_EndRound") continue;  // the cursor reads those, and tick_compare
        const std::string card = parent(parent(path)), kind = leaf(card), key = "card:" + card;
        if (kind != "gearModule" && kind != "module" && kind != "gearCard") continue;
        if (!has_word(text.value) || !is_shown(m, path)) { m.spoken.erase(key); continue; }
        std::vector<std::wstring> parts = gear_card(m, card);
        const std::wstring line = joined(parts);
        if (m.spoken[key] == line) continue;
        m.spoken[key] = line;
        if (now - item_spoken_ < kRepeatMs)  // the item has said its name and level
            parts.erase(std::remove_if(parts.begin(), parts.end(), [&](const std::wstring& part) {
                return std::any_of(item_parts_.begin(), item_parts_.end(), [&](const std::wstring& said) {
                    return part.size() == said.size() && std::equal(part.begin(), part.end(), said.begin(), [](wchar_t a, wchar_t b) { return std::towlower(a) == std::towlower(b); });
                });
            }), parts.end());
        if (!parts.empty()) say(joined(parts), false);
    }
}

// Item, description and position are one line of speech: the description goes in at `place`, before the position.
// What the game writes later than that still follows as a line of its own.
void Reader::add_details(uintptr_t id, Movie& m, std::vector<std::wstring>& parts, size_t place, uint32_t now) {
    std::vector<std::wstring> details;
    collect_ = &details;
    tick_groups(id, m, now);
    say_loadout(m);
    collect_ = nullptr;
    parts.insert(parts.begin() + static_cast<std::ptrdiff_t>(place), details.begin(), details.end());
}

// Gear inventory: A marks the piece under the cursor for sale, X marks many. Cells play "BuildOnMarked", "Marked",
// "BuildOffMarked" and "UnMarked" (see the movie's labels); the cursor has labels of its own on "cell#.focus".
void Reader::sale_label(Movie& m, const std::string& cell, const std::string& label, bool changed) {
    const bool on = label == "buildonmarked" || label == "marked";
    if (on) m.labels[cell + ".focus.sale"] = "marked";
    else if (label == "unmarked" || label == "buildoffmarked") m.labels.erase(cell + ".focus.sale");
    else return;
    const bool toggled = label == "buildonmarked" || label == "buildoffmarked";
    if (!changed || !toggled || pending_.active || std::find(m.focus.begin(), m.focus.end(), cell + ".focus") == m.focus.end()) return;
    say(on ? L"marked for sale" : L"not marked for sale", true);
}

void Reader::announce(Movie& m, uint32_t now, bool interrupt) {
    std::vector<std::wstring> parts;
    // The gear inventory is loaded with the customize page and hidden; its buttons are news when its grid gets the cursor.
    if (m.name == "ui_s_Inventory" && last_focus_movie_ != pending_.movie) m.hints.clear();
    if (pending_.value) {
        // A piece was put on: its name went to the list behind, which still has its cursor.
        if (m.name == "ui_s_CAPCustomization" && starts_with(pending_.path, "BaseScreen.customizeMain.Sections.grid.")) {
            const auto name = m.texts.find(parent(parent(pending_.path)) + ".gearName.Text");
            const auto own = m.texts.find(parent(pending_.path) + ".gearName.Text");
            const auto text = own != m.texts.end() ? own : name;
            if (text == m.texts.end() || !has_word(text->second.value)) return;
            item_parts_ = {text->second.value};
            item_spoken_ = now;
            const std::wstring stats = fighter_stats(m, "BaseScreen.selectedCharacter.module.module", StatsPart::Changed);
            say(text->second.value + L", equipped" + (stats.empty() ? L"" : L", " + stats), true);
            return;
        }
        if (const auto text = m.texts.find(pending_.path); text != m.texts.end() && has_word(text->second.value)) {
            std::wstring line = text->second.value;
            // An audio preset and what it is meant for.
            const size_t toggle = pending_.path.find("AudioToggleInterface.");
            if (m.name == "ui_s_Options" && toggle != std::string::npos)
                if (const auto about = m.texts.find(pending_.path.substr(0, toggle) + "AudioToggleInterface.Audio.AudioText.Text"); about != m.texts.end() && about != text && has_word(about->second.value))
                    line += L", " + about->second.value;
            say(line + other_settings(m, pending_.path), true);
        }
        return;
    }
    for (const auto& [path, text] : m.texts)
        if (is_title(m.name, path) && has_word(text.value) && is_shown(m, path) && (text.value != m.title || last_focus_movie_ != pending_.movie)) {
            m.title = text.value;
            add_part(parts, text.value);
            break;
        }
    if (m.name == "ui_k_KombatKard") {  // another page: all its figures are new, also those that are equal by chance
        m.spoken.clear();
        mark_groups(m, "BaseElements.StatsPageInterface", true, now);
    }
    bool found = false;
    size_t place = 0;  // of the description
    if (const std::string page = page_of(m.name); !page.empty()) {  // loaded with other pages, cursor and all, but closed
        const auto label = m.labels.find(page);
        if (label == m.labels.end() || is_hidden_label(label->second)) return;
    }
    if (m.name == "ui_i_movelist")  // the kind of moves before the move
        std::stable_partition(pending_.clips.begin(), pending_.clips.end(), [](const std::string& clip) { return clip.find("PageNavLayer") != std::string::npos; });
    for (const std::string& clip : pending_.clips) {
        const std::string item = item_of(m, clip);
        const bool leaderboard = m.name == "ui_o_Leaderboard" && has_fragment(item, "leaderboard.cells.cell#");
        std::vector<std::wstring> line = leaderboard ? leaderboard_row(m, item) : companions_of(m, item, true);
        if (!leaderboard) {
            const auto own = texts_under(m, item), others = companions_of(m, item, false);
            line.insert(line.end(), own.begin(), own.end());
            line.insert(line.end(), others.begin(), others.end());
        }
        const std::vector<std::wstring> context = move_context(m, item);
        line.insert(line.begin(), context.begin(), context.end());
        const auto entry = m.texts.find(item + ".FocusElement.inputField.fieldText");
        const auto kind = m.labels.find(item + ".FocusElement");
        if (entry != m.texts.end() && kind != m.labels.end() && kind->second == "inputon" && !line.empty() && !has_word(entry->second.value)) line.push_back(L"empty");
        const bool nothing_worn = gear_slot_empty(m, item);
        if (const std::wstring slot = gear_slot(m, item); !slot.empty() && (nothing_worn || !line.empty())) line.insert(line.begin(), slot);
        if (nothing_worn) line.push_back(L"empty");
        // Without a text there is only the place; which item it is comes from the card beside it, if any.
        const std::wstring position = position_of(m, item);
        const std::vector<std::wstring> states = states_of(m, item);
        if (line.empty() && position.empty() && (states.empty() || (text_of_cursor(m.name) && states[0] != L"empty"))) continue;
        found = true;
        line.insert(line.end(), states.begin(), states.end());
        for (const std::wstring& part : line) add_part(parts, part);
        place = parts.size();
        if (!position.empty()) add_part(parts, position);
    }
    other_settings(m, {});  // what they are now
    item_parts_ = parts;
    last_clips_ = pending_.clips;
    last_focus_movie_ = pending_.movie;
    // A step of the ladder without its opponent is only the animation after a fight.
    if (!found || (m.name == "ui_s_TowersProgression" && std::none_of(parts.begin(), parts.end(), [](const std::wstring& p) { return has_letter(p) && p.find(L" of ") == std::wstring::npos; }))) return;
    item_spoken_ = now;
    mark_groups(m, button_line(m), false, now);
    if (const std::string& box = pending_.clips[0]; m.name == "ui_s_LootChestUnlock" && starts_with(box, "chestSelect.cell")) {
        mark_groups(m, "chestSelect.priceVis", true, now);
        // The game sells bronze, silver and gold boxes only when none of that kind is left, and does not say so.
        const bool sold = box == "chestSelect.cell0" || box == "chestSelect.cell1" || box == "chestSelect.cell2";
        if (const std::wstring left = panel_text(m, box + ".details.count.countText"); sold && button_hints_ && !left.empty() && left != L"0" && m.hints.insert(L"open first").second)
            parts.insert(parts.begin() + static_cast<std::ptrdiff_t>(place++), L"open these before you can buy more");
    }
    if (m.name == "ui_s_Towers")  // conditions and rewards belong to this event, also when the last one had the same
        mark_groups(m, has_fragment(pending_.clips[0], "towerSelect.menuNav") ? "baseScreen.towerSelect.eventDetailsLocation.eventDetails" : "baseScreen.portalDetails", true, now);
    add_details(pending_.movie, m, parts, place, now);
    say(joined(parts), interrupt);
}

// ---- fight ------------------------------------------------------------------

void Reader::fight_text(Movie& m, const std::string& path, const std::wstring& value, uint32_t now) {
    if (m.name == "ui_i_HUD_Health") {
        const auto known = m.texts.find(path);
        if (ends_with(path, "timerVis.timer.text") && known != m.texts.end() && known->second.order && known->second.value != value) fighting_ = true;
        if (ends_with(path, "timerVis.timer.text")) round_timer(m, path, value);
        return;
    }
    for (int side = 0; side < 2; ++side) {
        // The counter stands on the side of the fighter who is hit.
        if (!starts_with(path, side ? "leftComboCounter." : "rightComboCounter.")) continue;
        Combo& combo = m.combo[side];
        if (path.find("hitAmount") != std::string::npos) combo.hits = value;
        else if (path.find("damageAmount") != std::string::npos) combo.damage = value;
        else return;
        combo.last = now;
    }
}

// The round timer, as the user chose (2026-12-16): half time, 10 seconds, 5 seconds, then 3, 2, 1, nothing else.
// Each HUD movie is one match; its first value is the start (240 in versus and towers, 120 in AI battles, 0 and hidden in practice).
// The timer stops during intros, supers and clashes, so a call is made when a value goes past its mark, once a round.
// Only in fights where the time matters (user, 2026-12-19: "only for that one mode that needed the timer"): boss battles, where the boss wins on time,
// and short limits set by a modifier or the versus option (a first value of 90 or less, or a jump). No normal fight in the logs ran out of time
// (38 timed matches, at most 166 of 240 seconds used).
void Reader::round_timer(Movie& m, const std::string& path, const std::wstring& value) {
    if (value.empty() || !std::all_of(value.begin(), value.end(), [](wchar_t c) { return c >= L'0' && c <= L'9'; })) return;
    const int now_left = std::stoi(value);
    const bool shown_at_all = now_left > 0;
    if (m.timer_last < 0 || (now_left > m.timer_last && (now_left == m.timer_start || m.timer_last == 0))) {  // a new match, or a new round
        if (m.timer_last < 0) m.timer_matters = boss_event_ || (shown_at_all && now_left <= 90);
        m.timer_start = now_left;
        m.timer_last = now_left;
        m.timer_said.clear();
        return;
    }
    const int before = m.timer_last;
    m.timer_last = now_left;
    if (now_left > before || before - now_left >= 5) {  // time added (pickups, modifiers) or cut: the limit is part of the fight
        m.timer_matters = true;
        if (before - now_left >= 5 && before == m.timer_start) { m.timer_start = now_left; m.timer_said.clear(); return; }  // a modifier set a new limit at the start
        for (auto it = m.timer_said.begin(); it != m.timer_said.end();) it = *it < now_left ? m.timer_said.erase(it) : std::next(it);  // marks below the new value can come again
        if (now_left > before && timer_calls_ && !demo_) say(L"Time added, " + std::to_wstring(now_left) + L" seconds", false);
        return;
    }
    if (!m.timer_matters) return;
    const auto shown = m.labels.find(parent(parent(path)));  // "timerVis": "Off" in practice
    if (now_left == before || now_left == 0 || !timer_calls_ || demo_ || in_lesson() || (shown != m.labels.end() && is_hidden_label(shown->second))) return;
    const int half = m.timer_start > 21 ? m.timer_start / 2 : -1;
    int mark = -1;  // the lowest mark passed by this step
    for (int at : {half, 10, 5, 3, 2, 1})
        if (at > 0 && before > at && now_left <= at && !m.timer_said.count(at)) mark = mark < 0 || at < mark ? at : mark;
    if (mark < 0) return;
    for (int at : {half, 10, 5, 3, 2, 1}) if (at >= mark) m.timer_said.insert(at);
    if (mark == half) say(L"Half time, " + std::to_wstring(now_left) + L" seconds", false);
    else if (mark >= 5) say(std::to_wstring(mark) + L" seconds", false);
    else say(std::to_wstring(mark), false);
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
        // Logged order (4 clashes): roles and buttons, then Start, Reveal, Result; "Wager" was never played. So Start asks for the bet.
        const std::string stage = label == "start" ? "wager" : label;
        if (clash_open_ && !(stage == "wager" && clash_stage_ == "wager" && clash_due_)) { clash_stage_ = stage; clash_due_ = now; }
        return;
    }
    for (int side = 0; side < 2; ++side) {
        if (clip != (side ? "leftComboCounter" : "rightComboCounter")) continue;
        Combo& combo = m.combo[side];
        if (label == "start") { combo.open = true; combo.last = now; }
        if (label == "finish") say_combo(combo, side);
        return;
    }
    if (m.name == "ui_i_HUD_Health" && leaf(clip) == "flawlessIndicator" && label == "redon") {  // the first of two life bars is gone
        const int side = clip.find("rightPlayer") != std::string::npos;
        m.last_bar[side] = bar_empty_[side] = true;
        if (options_.fight_messages && !in_lesson()) say(side == me() ? L"Your last life bar" : L"Opponent's last life bar", false);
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
        if (in_lesson()) return;
        const bool mine = (clip.find("rightPlayer") != std::string::npos) == (options_.player == 2);
        say(mine ? L"Clash ready" : L"Opponent clash ready", false);
        return;
    }
    if (is_shown_label(label)) mark_groups(m, clip, true, now);
}

void Reader::power_label(Movie& m, const std::string& clip, const std::string& label, uint32_t now) {
    if (clip == "_root" || clip.empty()) { m.side = label == "right" ? 2 : 1; return; }
    const std::wstring line = m.power.own(m.name, clip, label);  // also when silent: it keeps the state
    if (line.empty() || !is_fighting() || !options_.meter) return;
    // Red Hood's power is a quick move: on and over again within half a second, up to thirty times in a match.
    if (m.name == "ui_i_GM_RedHood" && m.side != options_.player) {
        if (line == L"Power on") { m.power_since = now; return; }
        if (line == L"Power over" && m.power_since) { m.power_since = 0; return; }
    }
    if (m.side == options_.player) say(line, false);
    else if (m.power.switched()) say(L"Opponent: " + line, false);
}

std::wstring Reader::field(const Movie& m, const char* fragment) const {
    for (const auto& [path, text] : m.texts)
        if (has_fragment(path, fragment) && has_word(text.value)) return text.value;
    return {};
}

// The buttons the player may bet with. "buttonsLeft" plays BuildOnN with N = the fighter's full bars and shows buttons 1 to N (logged: meter 0.46 gave
// BuildOn1, 0.73 BuildOn2); without bars it gets no buttons. Returns the buttons; bars gets the count.
std::wstring Reader::clash_buttons(const Movie& m, int* bars) const {
    const std::string side = options_.player == 2 ? "clashVis.buttonsRight" : "clashVis.buttonsLeft";
    int shown = 0;  // a side without bars gets no BuildOn at all (logged twice); after a bet it plays Off
    if (const auto label = m.labels.find(side); label != m.labels.end())
        shown = starts_with(label->second, "buildon") && label->second.size() > 7 && std::isdigit(static_cast<unsigned char>(label->second[7])) ? label->second[7] - '0' : 0;
    if (bars) *bars = shown;
    std::vector<std::wstring> buttons;
    for (int i = 1; i <= 4; ++i) {
        if (i > shown) break;
        const auto text = m.texts.find(side + ".button" + std::to_string(i) + ".button.buttonText");
        if (text != m.texts.end() && has_word(text->second.value)) buttons.push_back(text->second.value);
    }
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

void Reader::say_combo(Combo& combo, int side) {
    const bool open = combo.open;
    combo.open = false;
    if (!open || demo_ || !options_.combos || !has_word(combo.hits)) return;
    std::wstring line = side == me() ? L"" : L"Opponent ";
    line += has_letter(combo.hits) ? combo.hits : combo.hits + (combo.hits == L"1" ? L" hit" : L" hits");
    if (has_word(combo.damage)) line += L", " + (has_letter(combo.damage) ? combo.damage : combo.damage + L" damage");
    say(line, false);
}

void Reader::tick_fight(Movie& m, uint32_t now) {
    for (int side = 0; side < 2; ++side)
        if (m.combo[side].open && now - m.combo[side].last >= kComboLostMs) say_combo(m.combo[side], side);  // the game did not close it; scenes of supers pause for many seconds between hits
    if (!clash_due_ || now - clash_due_ < kClashSettleMs) return;
    clash_due_ = 0;
    if (!options_.clashes) return;
    const char* const own = options_.player == 2 ? "clashVis.iconRight.iconState" : "clashVis.iconLeft.iconState";
    if (clash_stage_ == "wager") {
        const auto role = m.labels.find(own);
        std::wstring line = L"Clash";
        if (role != m.labels.end()) line += role->second == "attacker" ? L", you attack" : role->second == "defender" ? L", you defend" : L"";
        int bars = -1;
        const std::wstring buttons = clash_buttons(m, &bars);
        if (bars == 0) line += L". No bars to bet";
        else if (!buttons.empty()) line += L", " + std::to_wstring(bars) + (bars == 1 ? L" bar" : L" bars") + L". Bet: " + buttons;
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
        if (value.empty()) continue;
        line.push_back((side == me() ? L"You " : L"Opponent ") + value);
        if (hud && hud->last_bar[side] && bar_empty_[side] && health_[side] >= 0 && health_[side] < 0.005f) line.back() = side == me() ? L"Your first bar is empty" : L"Opponent's first bar is empty";
        else if (hud && hud->last_bar[side]) line.back() += L" of the last bar";
    }
    if (const int bars = meter_bars(options_.player); bars >= 0) line.push_back(L"Meter " + std::to_wstring(bars) + (bars == 1 ? L" bar" : L" bars"));
    if (const int bars = meter_bars(3 - options_.player); bars >= 0) line.push_back(L"Opponent " + std::to_wstring(bars));
    for (const auto& [id, m] : movies_)
        if (const std::wstring frames = m.name == "ui_i_PracticeHUD" ? frame_data(m) : L""; !frames.empty()) line.push_back(frames);
    if (const std::wstring time = hud ? field(*hud, "timerVis.timer.text") : L""; !time.empty()) line.push_back(L"Time " + time);
    return joined(line);
}

// ---- timing and the speech button --------------------------------------------

// The damage of a single hit (asked for by a tester, 2026-12-16; off by default). The game's combo counter starts at the
// second hit, so a hit is said when no other unblocked hit on the same fighter follows within 1.4 seconds (logs: the
// second hit of a combo came at most 1.3 seconds after the first). Blocked hits and the hit that ends a life bar
// (the game passes 100 then) are not said.
constexpr uint32_t kComboGapMs = 1400;
void Reader::contact(int victim, float damage, bool blocked, uint32_t now) {
    if (victim < 0 || victim > 1) return;
    last_contact_ = {victim, blocked, now ? now : 1};
    if (blocked) return;
    LoneHit& hit = lone_hit_[victim];
    if (hit.hits && now - hit.last < kComboGapMs) ++hit.hits;
    else hit = {now, now, 1, damage};
    hit.last = now;
}

void Reader::tick(uint32_t now) {
    for (int victim = 0; victim < 2; ++victim) {
        LoneHit& hit = lone_hit_[victim];
        if (!hit.hits || now - hit.last < kComboGapMs) continue;
        const bool lone = hit.hits == 1 && hit.damage > 0 && hit.damage < 1.5f;
        const float damage = hit.damage;
        hit = {};
        if (!lone || !single_hits_ || demo_) continue;
        wchar_t figure[48];
        std::swprintf(figure, 48, L"%.1f percent", damage * 100);
        say((victim == me() ? L"Opponent's hit, " : L"Hit, ") + std::wstring(figure), false);
    }
    if (pending_.active && (now - pending_.last >= kSettleMs || now - pending_.since >= kMaxWaitMs)) {
        const auto m = movies_.find(pending_.movie);
        if (m != movies_.end()) {
            if (fighting_ && !pending_.value) { fighting_ = false; ++menus_over_fight_; }
            announce(m->second, now);
        }
        pending_ = {};
    }
    for (auto& [id, m] : movies_) {
        if (m.power_since && now - m.power_since >= kPowerHeldMs) { m.power_since = 0; if (is_fighting()) say(L"Opponent: Power on", false); }
        if (m.opened && !pending_.active && now - m.opened >= kGroupSettleMs) {  // the cursor of a page that has just opened
            m.opened = 0;
            if (last_focus_movie_ != id) {
                pending_ = {true, false, id, now, now, m.focus, {}};
                announce(m, now, false);
                pending_ = {};
            }
        }
        if (m.name == "ui_i_HUD_General") tick_fight(m, now);
        if (!m.due.empty()) tick_groups(id, m, now);
        if (m.name == "ui_s_TutorialWindows") tick_lesson(m, now);
        if (m.name == "ui_s_LegalDocumentViewer") tick_document(m, now);
        if (m.name == "ui_i_movelist") tick_moves(m, now);
        tick_level(m, now);
        tick_compare(m, now);
        tick_practice(m, now);
    }
    if (box_closed_ && now - box_closed_ >= kBoxClosedMs) {  // back on the line where the box came up, unless it led somewhere else
        const uint32_t closed = box_closed_;
        box_closed_ = 0;
        const auto m = movies_.find(last_focus_movie_);
        if (m != movies_.end() && !fighting_ && !pending_.active && item_spoken_ < closed && !last_clips_.empty() && std::all_of(last_clips_.begin(), last_clips_.end(), [&](const std::string& clip) {
                
                for (std::string around = clip; !around.empty(); around = around == "_root" ? "" : parent(around).empty() ? "_root" : parent(around)) {
                    const auto label = m->second.labels.find(around);
                    if (m->second.invisible.count(around) || (label != m->second.labels.end() && is_hidden_label(label->second))) return false;
                }
                return std::find(m->second.focus.begin(), m->second.focus.end(), clip) != m->second.focus.end(); })) {
            pending_ = {true, false, m->first, now, now, last_clips_, {}};
            announce(m->second, now, false);
            pending_ = {};
        }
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
    if (down) { button_since_ = now; button_used_ = lesson_uses_select(); return; }  // the game shows its demonstration
    if (button_used_) return;
    const std::wstring status = is_fighting() ? fight_status() : L"";
    if (status.empty()) return repeat();
    sink_(status, true);
}

void Reader::read_screen() {
    if (read_document() || (!lesson_parts().empty() && lesson_command(LessonMove::All))) return;
    const auto m = movies_.find(last_focus_movie_);
    if (is_fighting())
        if (const auto moves = tagged_moves(); !moves.empty()) return say(L"Tagged moves: " + joined(moves), true);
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
    if (const std::wstring lesson = lesson_now(); !lesson.empty()) return sink_(spoken_tokens(lesson), true);
    bool first = true;
    for (const std::wstring& line : history_) { sink_(line, first); first = false; }
}

std::wstring Reader::spoken_tokens(const std::wstring& raw) const {
    return replace_tokens(raw, [this](const std::wstring& token) {
        const auto shown = tokens_.find(token);
        if (shown == tokens_.end()) return button_name(token);
        // "Towards" became an arrow for the side the fighter stood on at that moment; the word stays right.
        // "Away" is drawn with the same arrows: it becomes "TowardsRight" on the left side.
        const auto direction = [](const std::wstring& name) { return name.compare(0, 7, L"Towards") == 0 || name.compare(0, 4, L"Away") == 0; };
        return button_name(direction(token) && direction(shown->second) ? token : shown->second);
    });
}

void Reader::say(const std::wstring& raw, bool interrupt) {
    if (collect_) { if (has_word(raw)) collect_->push_back(raw); return; }
    const std::wstring text = spoken_tokens(raw);
    if (!has_word(text)) return;
    if (interrupt) history_.clear();
    if (history_.size() < 8) history_.push_back(text);
    sink_(text, interrupt);
}

}  // namespace ija
