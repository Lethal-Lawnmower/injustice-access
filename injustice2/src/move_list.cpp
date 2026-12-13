// SPDX-License-Identifier: GPL-3.0-only
// The move list: thirteen rows that are filled again while scrolling, and the properties of the move under the cursor.
#include "reader.h"

#include "paths.h"
#include "screens.h"

namespace ija {
namespace {

constexpr uint32_t kPropertiesMs = 350;  // the game fills them in after the row
const std::string kElements = "MoveListBaseLayer.Elements.", kMoves = kElements + "GridSelectInterface.Cell_", kData = kElements + "FrameDataLayer.";

std::string label_of(const std::map<std::string, std::string>& labels, const std::string& clip) {
    const auto label = labels.find(clip);
    return label == labels.end() ? std::string() : label->second;
}

bool is_sub_row(const std::string& kind) { return kind == "bullet" || kind == "traitbullet"; }

}  // namespace

// A row has five fields. Its label decides which of them are there; the others keep the text of another move.
bool move_field_shown(const std::map<std::string, std::string>& labels, const std::string& path) {
    const size_t field = path.rfind(".FocusText");
    if (field == std::string::npos || !ends_with(path, ".Text") || path.compare(std::max<size_t>(field, 12) - 12, 12, "FocusElement") != 0) return true;
    const std::string kind = label_of(labels, path.substr(0, field));
    const char number = path[field + 10];
    if (kind == "normal" || kind == "trait") return number == '0' || number == '1';
    if (kind == "centered") return number == '2';
    if (is_sub_row(kind)) return number == '3' || number == '4';
    return true;
}

// "AIR ATTACKS" when the cursor came under another heading; the move that a variant belongs to.
std::vector<std::wstring> Reader::move_context(Movie& m, const std::string& item) {
    if (m.name != "ui_i_movelist" || !starts_with(item, kMoves)) return {};
    moves_due_ = true;
    const int own = std::atoi(item.c_str() + kMoves.size());
    const auto kind = [&](int row) { return label_of(m.labels, kMoves + std::to_string(row) + ".FocusElement"); };
    const auto text = [&](int row, int field) {
        const auto found = m.texts.find(kMoves + std::to_string(row) + ".FocusElement.FocusText" + std::to_string(field) + ".Text");
        return found != m.texts.end() && has_word(found->second.value) ? found->second.value : std::wstring();
    };
    std::vector<std::wstring> out;
    for (int row = own - 1; row >= 0; --row)
        if (kind(row) == "centered") {
            if (const std::wstring heading = text(row, 2); !heading.empty() && heading != move_heading_) { move_heading_ = heading; out.push_back(heading); }
            break;
        }
    if (is_sub_row(kind(own)))
        for (int row = own - 1; row >= 0; --row) {
            if (kind(row) == "centered") break;
            if (is_sub_row(kind(row))) continue;
            if (const std::wstring name = text(row, 0); !name.empty()) out.push_back(name);
            break;
        }
    return out;
}

void Reader::tick_moves(const Movie& m, uint32_t now) {
    if (!moves_due_ || pending_.active || now - item_spoken_ < kPropertiesMs) return;
    moves_due_ = false;
    if (last_focus_movie_ == 0 || movies_.find(last_focus_movie_) == movies_.end() || &movies_.find(last_focus_movie_)->second != &m) return;
    std::wstring line;
    const auto add = [&](const std::wstring& part) { if (!part.empty()) line += (line.empty() ? L"" : L", ") + part; };
    for (int i = 0; i < 9; ++i) {
        const std::string cell = kData + "Cell_" + std::to_string(i);
        const auto head = m.texts.find(cell + ".Text0.Text"), value = m.texts.find(cell + ".Text1.Text");
        if (value == m.texts.end() || !has_word(value->second.value) || !is_shown(m, value->first)) continue;
        add((head != m.texts.end() && has_word(head->second.value) ? head->second.value + L" " : std::wstring()) + value->second.value);
    }
    const std::string buff = label_of(m.labels, kData + "statBuff");
    if (buff == "ability" || buff == "strength")
        if (const auto text = m.texts.find(kData + "statBuff." + buff + "Text.Text"); text != m.texts.end() && has_word(text->second.value)) add(text->second.value);
    if (label_of(m.labels, kData + "abilityMove") == "on")
        if (const auto text = m.texts.find(kData + "abilityMove.statBuffText.Text"); text != m.texts.end() && has_word(text->second.value)) add(text->second.value);
    say(line, false);
}

// Moves chosen to stay on the screen in the fight.
std::vector<std::wstring> Reader::tagged_moves() const {
    std::vector<std::wstring> out;
    for (const auto& [id, m] : movies_) {
        if (m.name != "ui_i_HUD_General") continue;
        const std::string side = me() ? "taggedMovesRight" : "taggedMovesLeft", list = side + ".moveFlip";
        if (label_of(m.labels, side) != "on") continue;
        const std::string input = label_of(m.labels, list) == "standingright" ? ".moveInputFlipped" : ".moveInput";
        for (int i = 0; i < 10; ++i) {
            const std::string row = std::to_string(i);
            const auto name = m.texts.find(list + ".moveName" + row + ".vis.text"), keys = m.texts.find(list + input + row + ".vis.text");
            if (name == m.texts.end() || !has_word(name->second.value) || label_of(m.labels, list + ".moveName" + row) == "off") continue;
            out.push_back(name->second.value + (keys != m.texts.end() && has_word(keys->second.value) ? L": " + keys->second.value : std::wstring()));
        }
    }
    return out;
}

}  // namespace ija
