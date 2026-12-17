// SPDX-License-Identifier: GPL-3.0-only
// The line at the bottom of a page that says what the buttons do: "[Y] EQUIP CURRENT GEAR PIECE   [A] SHOW DETAILS   [B] BACK".
#include <map>

#include "paths.h"
#include "reader.h"

namespace ija {
namespace {

// Where the line is in each movie. Pages with a group for it in screens.cpp are not listed.
const std::map<std::string, std::string>& lines() {
    static const std::map<std::string, std::string> kLines = {
        {"ui_s_LootChestUnlock", "buttons.navText.Text"},
        {"ui_s_CAPCustomization", "BaseScreen.navVis.navText.Text"},
        {"ui_s_Inventory", "inventoryPopup.navTextVis.navText.Text"},
        {"ui_s_GearFilter", "gearFilterVis.gearFilter.navText.Text"},
        {"ui_ps_ArenaSelect", "grid.navButtons.Text"},
        {"ui_s_Guilds", "baseScreen.navText.navText.Text"},
        {"ui_s_Towers", "navTextAnim.navText.text"},
        {"ui_s_TowersProgression", "baseScreen.navVis.navText.Text"},
        {"ui_s_AIF_SelectOpponent", "BaseGridSelect.Elements.GridSelectInterface.PromptTextVis.Text"},
        {"ui_s_AIF_BattleLog", "BaseGridSelect.TextVis.ScreenTextVis.PromptTextVis.PromptText.Text"},
        {"ui_o_Leaderboard", "leaderboard.NavButtonsElement.ButtonText.Text"},
        {"ui_k_KombatKard", "BaseElements.NavButtonsElement.ButtonText.Text"},
        {"ui_s_Options", "BaseOptionsScreen.Elements.GridSelectInterface.navButtons.buttonText.Text"},
        {"ui_s_Brightness", "BaseBrightnessInterface.backing.navButtons.buttonText.Text"},
    };
    return kLines;
}

struct Piece { std::wstring button, text; };  // "[LTRIG][RTRIG]", "[LTRIG][RTRIG] PAGE UP/DOWN"

std::vector<Piece> pieces_of(const std::wstring& line) {
    std::vector<Piece> out;
    for (size_t at = line.find(L'['); at != std::wstring::npos;) {
        size_t end = at;  // after the last of several buttons in a row
        while (end < line.size() && line[end] == L'[') {
            const size_t close = line.find(L']', end);
            if (close == std::wstring::npos) return out;
            end = close + 1;
        }
        const size_t next = line.find(L'[', end);
        std::wstring text = line.substr(at, next == std::wstring::npos ? next : next - at);
        while (!text.empty() && (text.back() == L' ' || text.back() == L'\n')) text.pop_back();
        if (text.size() > end - at) out.push_back({line.substr(at, end - at), text});
        at = next;
    }
    return out;
}

}  // namespace

std::string Reader::button_line(const Movie& m) const {
    if (m.name == "ui_i_PracticeOptions") {  // three pages in one movie, see practice_label
        for (const char* page : {"aiOptions", "practiceOptions", "recordOptions"})
            if (!m.invisible.count(page)) return std::string(page) + ".navText.text";
        return {};
    }
    const auto line = lines().find(m.name);
    return line == lines().end() ? std::string() : line->second;
}

// What is new in the line. Most buttons are said once for each visit of the page. In the Vault the Y button depends on the
// item (equip this piece, buy this box), so it is said with every item that has it.
std::wstring Reader::button_hints(Movie& m) {
    const std::string path = button_line(m);
    if (!button_hints_ || path.empty()) return {};
    const std::wstring line = panel_text(m, path);
    const bool vault = m.name == "ui_s_LootChestUnlock";
    std::wstring out;
    for (const Piece& piece : pieces_of(line)) {
        // B always goes back; the right stick only turns and zooms the picture. In the practice options B throws the changes away,
        // in the gear inventory it takes all marks away.
        if ((piece.button == L"[B]" && m.name != "ui_i_PracticeOptions" && m.name != "ui_s_Inventory") || piece.button == L"[Cancel]" || piece.button.compare(0, 7, L"[RThumb") == 0) continue;
        if (vault && piece.button == L"[Y]") {
            if (item_hint_ == item_spoken_) continue;  // this item has had it
            item_hint_ = item_spoken_;
        } else if (!m.hints.insert(piece.text).second) {
            continue;
        }
        out += (out.empty() ? L"" : L", ") + piece.text;
    }
    return out;
}

}  // namespace ija
