// SPDX-License-Identifier: GPL-3.0-only
// Tutorials and the fighters' combo lessons: what counts there is the instruction that stands now,
// the buttons in order, and which of them was the one that failed.
#include "reader.h"

#include "paths.h"
#include "screens.h"

namespace ija {
namespace {

constexpr uint32_t kStepsSettleMs = 300;  // the rows are filled one after the other
const std::string kRows = "Screen.Grid.gridPos", kRow = kRows + ".Meter_";

// "[Down],[Towards]": a comma without a space is no pause.
std::wstring spaced(const std::wstring& text) {
    std::wstring out;
    for (size_t i = 0; i < text.size(); ++i) {
        out += text[i];
        if (text[i] == L',' && i + 1 < text.size() && text[i + 1] != L' ' && text[i + 1] != L']') out += L' ';
    }
    return out;
}

bool is_failure(const std::string& label) { return label == "failure"; }

}  // namespace

// Runs before labels and texts are stored, so `before` is what stood there.
void Reader::lesson_label(Movie& m, const std::string& clip, const std::string& label, bool changed, uint32_t now) {
    if (m.name == "ui_s_TutorialWindows") {
        if ((clip == kRows && changed) || (clip == "Screen" && is_shown_label(label))) { lesson_.steps_due = now; if (clip == "Screen") lesson_.steps_said.clear(); }
        return;
    }
    if (m.name == "ui_s_StoryQTE" && clip == "baseScreen.stick.fill" && changed) {  // the stick is pushed towards one of the two fighters
        const char* side = label == "leftgrow" ? "left" : label == "rightgrow" ? "right" : nullptr;
        if (!side) return;
        const std::wstring name = field(m, side[0] == 'l' ? "leftPlayerNameTransitions.leftPlayerName.Text" : "rightPlayerNameTransitions.rightPlayerName.Text");
        if (!name.empty()) say(name, true);
        return;
    }
    // The name that was chosen blinks, the other one fades. Without any input the game takes the left one.
    if (m.name == "ui_s_StoryQTE" && changed && label == "blinkout" && ends_with(clip, "PlayerNameTransitions")) {
        const std::wstring name = field(m, leaf(clip) == "leftPlayerNameTransitions" ? "leftPlayerNameTransitions.leftPlayerName.Text" : "rightPlayerNameTransitions.rightPlayerName.Text");
        if (!name.empty()) say(name + L", chosen", true);
        return;
    }
    if (m.name != "ui_i_Tutorial") return;
    if (clip == "topMessage.successFlare" && label == "trigger") return say(L"Correct", false);  // plays again for every success
    if (!changed) return;
    if (starts_with(clip, "questTracker.questCount.quest") && leaf(clip) == "summary" && label == "complete") {
        const std::string tracker = "questTracker.questCount";
        const auto text = m.texts.find(clip + ".color.Text");
        if (text == m.texts.end() || !has_word(text->second.value) || !is_shown(m, text->first)) return;
        int done = 0, all = 0;
        for (const auto& [path, task] : m.texts) {
            if (!starts_with(path, tracker + ".quest") || !ends_with(path, ".summary.color.Text") || !has_word(task.value) || !is_shown(m, path)) continue;
            const auto state = m.labels.find(parent(parent(path)));
            ++all;
            done += state != m.labels.end() && state->second == "complete";
        }
        return say(text->second.value + L", complete, " + std::to_wstring(done) + L" of " + std::to_wstring(all), false);
    }
    static const std::map<std::string, const wchar_t*> kPointers = {{"hudCallout_Health", L"health bar"}, {"hudCallout_Stamina", L"stamina"}, {"hudCallout_Trait", L"character power"},
                                                                    {"hudCallout_Super", L"super meter"}, {"hudCallout_ClashReady", L"clash symbol"}};
    if (const auto part = kPointers.find(clip); part != kPointers.end() && label == "buildon") say(std::wstring(L"An arrow points to the ") + part->second, false);
}

void Reader::lesson_text(Movie& m, const std::string& path, const std::wstring& value, uint32_t now) {
    if (m.name != "ui_s_TutorialWindows" || !starts_with(path, kRow) || path.size() <= kRow.size()) return;
    const int row = path[kRow.size()] - '0';
    if (row < 0 || row >= kLessonSteps) return;
    if (ends_with(path, ".Button.Text")) lesson_.steps_due = now;
    if (ends_with(path, ".TextStateVis.hitText.Text") && has_word(value)) { lesson_.result = row; lesson_.result_text = value; }
}

std::vector<std::wstring> Reader::lesson_steps(const Movie& m) const {
    static const char* const kCounts[] = {"zero", "one", "two", "three", "four", "five"};
    size_t count = kLessonSteps;
    if (const auto rows = m.labels.find(kRows); rows != m.labels.end())
        for (size_t i = 0; i < std::size(kCounts); ++i) if (rows->second == kCounts[i]) count = i;
    std::vector<std::wstring> out;
    for (size_t i = 0; i < count; ++i) {
        const auto text = m.texts.find(kRow + std::to_string(i) + ".Button.Text");
        if (text == m.texts.end() || !has_word(text->second.value)) break;
        out.push_back(spaced(text->second.value));
    }
    return out;
}

void Reader::tick_lesson(Movie& m, uint32_t now) {
    const auto numbered = [](const std::vector<std::wstring>& steps) {
        std::wstring line = std::to_wstring(steps.size()) + (steps.size() == 1 ? L" step" : L" steps");
        for (size_t i = 0; i < steps.size(); ++i) line += (i ? L". " : L": ") + std::to_wstring(i + 1) + L", " + steps[i];
        return line;
    };
    if (lesson_.steps_due && now - lesson_.steps_due >= kStepsSettleMs) {
        lesson_.steps_due = 0;
        const auto screen = m.labels.find("Screen");
        const std::vector<std::wstring> steps = lesson_steps(m);
        if (screen != m.labels.end() && is_shown_label(screen->second) && !steps.empty())
            if (const std::wstring line = numbered(steps); line != lesson_.steps_said) { lesson_.steps_said = line; say(line, false); }
    }
    if (lesson_.result < 0) return;
    // Several inputs a second: the newest result replaces the one before it.
    const std::string row = kRow + std::to_string(lesson_.result);
    std::wstring line = std::to_wstring(lesson_.result + 1) + L" " + lesson_.result_text;
    const auto state = m.labels.find(row + ".TextStateVis");
    const auto button = m.texts.find(row + ".Button.Text");
    if (state != m.labels.end() && is_failure(state->second) && button != m.texts.end() && has_word(button->second.value)) line += L": " + spaced(button->second.value);
    lesson_.result = -1;
    say(line, true);
}

// Every exercise starts the fight anew: life bars and clash symbols are set again each time, which is no news.
bool Reader::in_lesson() const {
    return std::any_of(movies_.begin(), movies_.end(), [](const auto& entry) { return entry.second.name == "ui_i_Tutorial"; });
}

// The instruction that stands on the screen now, for repeating it after a failed try.
std::wstring Reader::lesson_now() const {
    std::vector<std::wstring> line;
    for (const auto& [id, m] : movies_) {
        if (m.name != "ui_i_Tutorial") continue;
        for (const char* path : {"mainMessage.mainText.text", "mainMessage.promptText.text", "topMessage.title.text", "topMessage.mainText.textScaler.text", "topMessage.counter.counterText.text",
                                 "lowMsg.lowMsgVis.nav.Text"})
            if (const auto text = m.texts.find(path); text != m.texts.end() && has_word(text->second.value) && is_shown(m, path)) line.push_back(text->second.value);
    }
    for (const auto& [id, m] : movies_) {
        if (m.name != "ui_s_TutorialWindows" || !is_shown(m, kRow + "0.Button.Text")) continue;
        const auto steps = lesson_steps(m);
        for (size_t i = 0; i < steps.size(); ++i) line.push_back(std::to_wstring(i + 1) + L", " + steps[i]);
    }
    std::wstring out;
    for (const std::wstring& part : line) out += (out.empty() ? L"" : std::wstring(L".:!?").find(out.back()) != std::wstring::npos ? L" " : L". ") + part;
    return out;
}

}  // namespace ija
