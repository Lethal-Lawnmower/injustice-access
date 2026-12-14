// SPDX-License-Identifier: GPL-3.0-only
// The panel with a fighter's level and figures. The game attaches the same one to several screens;
// evidence: "Fighter panel" in docs/engine-findings.md.
#include "reader.h"

#include <algorithm>
#include <cstdlib>

#include "paths.h"

namespace ija {
namespace {

constexpr uint32_t kLevelSettleMs = 250;
constexpr const char* kStats[] = {"strStat", "ablStat", "defStat", "hrtStat"};

// The panel only has room for "STR"; the gear card spells the same figures out. Other languages stay as they are.
std::wstring full_name(const std::wstring& name) {
    if (name == L"STR") return L"STRENGTH";
    if (name == L"ABL") return L"ABILITY";
    if (name == L"DEF") return L"DEFENSE";
    if (name == L"HP") return L"HEALTH";
    return name;
}

int number(const std::wstring& text) { return static_cast<int>(std::wcstol(text.c_str(), nullptr, 10)); }

}  // namespace

std::wstring Reader::panel_text(const Movie& m, const std::string& path) const {
    const auto text = m.texts.find(path);
    return text != m.texts.end() && has_word(text->second.value) && is_shown(m, path) ? text->second.value : std::wstring();
}

// "level 7, STRENGTH 1255, ABILITY 1406, DEFENSE 1057, HEALTH 1129". Nothing while the panel is hidden or has no figures.
std::wstring Reader::fighter_stats(Movie& m, const std::string& panel, StatsPart part) {
    std::wstring line;
    for (const char* stat : kStats) {
        const std::string clip = panel + ".stats." + stat;
        const std::wstring name = panel_text(m, clip + ".centerText.statName"), value = panel_text(m, clip + ".valueCompare.centerText.statValue");
        if (name.empty() || value.empty()) continue;
        std::wstring& said = m.spoken["stats:" + clip];
        if (part == StatsPart::Changed && said == value) continue;
        said = value;
        line += (line.empty() ? L"" : L", ") + full_name(name) + L" " + value;
    }
    if (part != StatsPart::WithLevel || line.empty()) return line;
    const std::wstring level = panel_text(m, panel + ".charLevel.centerLevelText.levelValue");
    return level.empty() ? line : L"level " + level + L", " + line;
}

// After a fight the panel counts the experience up; at a new level it flashes, then gets the new figures.
void Reader::level_label(Movie& m, const std::string& clip, const std::string& label, uint32_t now) {
    const std::string panel = std::string("characterModuleBase.module") + (me() ? "Right" : "Left") + ".module.module";
    if (m.name != "ui_i_EndRound" || label != "flash" || clip != panel + ".levelUp") return;
    if (!level_.due)
        for (int i = 0; i < 4; ++i) level_.before[i] = panel_text(m, panel + ".stats." + kStats[i] + ".valueCompare.centerText.statValue");
    level_.due = now ? now : 1;
    level_.panel = panel;
}

void Reader::tick_level(Movie& m, uint32_t now) {
    if (m.name != "ui_i_EndRound" || !level_.due || now - level_.due < kLevelSettleMs) return;
    level_.due = 0;
    std::wstring line = panel_text(m, level_.panel + ".CharacterNameVis.CharacterName.Text");
    line += line.empty() ? L"New level" : L", new level";
    if (const std::wstring level = panel_text(m, level_.panel + ".charLevel.centerLevelText.levelValue"); !level.empty()) line += L" " + level;
    for (int i = 0; i < 4; ++i) {
        const std::string clip = level_.panel + ".stats." + kStats[i];
        const std::wstring name = panel_text(m, clip + ".centerText.statName"), value = panel_text(m, clip + ".valueCompare.centerText.statValue");
        if (name.empty() || value.empty()) continue;
        line += L", " + full_name(name) + L" " + value;
        if (const int more = level_.before[i].empty() ? 0 : number(value) - number(level_.before[i]); more > 0) line += L" (+" + std::to_wstring(more) + L")";
    }
    say(line, false);
}

// New gear after a fight, opened on its own or beside what is worn in its place: the new piece first.
void Reader::tick_compare(Movie& m, uint32_t now) {
    if (m.name != "ui_i_EndRound" || !compare_.due || now - compare_.due < kLevelSettleMs) return;
    compare_.due = 0;
    const auto focused = std::find_if(m.focus.begin(), m.focus.end(), [&](const std::string& clip) { return starts_with(clip, compare_.side + ".gearVis"); });
    if (focused == m.focus.end()) return;
    const std::string fresh = *focused + ".gearVis.gearCard.module", beside = compare_.side + ".compareModule.compareSide";
    std::wstring line = joined(gear_card(m, fresh));
    const auto open = m.labels.find(beside);
    if (open != m.labels.end() && open->second == "buildon") {
        const std::wstring worn = joined(gear_card(m, beside + ".gearCard.module"));
        line = (line.empty() ? L"" : L"New: " + line + L". ") + (worn.empty() ? L"" : L"Equipped: " + worn);
    }
    if (!line.empty()) say(line, true);
}

}  // namespace ija
