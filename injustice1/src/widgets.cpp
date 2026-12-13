// SPDX-License-Identifier: GPL-3.0-only
// Displays that say something by their state and not only by text: the widgets of the tutorial and of the
// S.T.A.R. Labs missions, hit data in practice mode, the challenge on the King of the Hill screen, and the
// terms of the Warner Bros. account. Evidence: docs/coverage.md.
#include <algorithm>
#include <cstdlib>
#include <cwctype>

#include "labels.h"
#include "ui_model.h"

namespace ija {
namespace {

constexpr uint32_t kWidgetSettleMs = 200;  // name, number and state of a widget arrive in several calls
constexpr uint32_t kResultMs = 900;        // the stars came half a second after the result
constexpr uint32_t kTermsOpenMs = 400;     // after the button help
constexpr uint32_t kHitsSettleMs = 1000;   // like combos

const std::string kWidgets = "ui_i_ScenarioWidgets", kPractice = "ui_i_practiceHUD", kHill = "ui_o_koth", kAccount = "ui_s_WBID";

std::wstring text_at(const auto& texts, const std::string& path) {
    const auto it = texts.find(path);
    return it == texts.end() ? std::wstring() : it->second.value;
}

std::string label_at(const std::map<std::string, std::string>& labels, const std::string& clip) {
    const auto it = labels.find(clip);
    return it == labels.end() ? std::string() : normalized(it->second);
}

// "75" or "1:15", otherwise -1.
int seconds(const std::wstring& text) {
    if (text.empty() || text.find_first_not_of(L"0123456789:") != std::wstring::npos || text.size() > 6) return -1;
    int minutes = 0, value = 0;
    for (const wchar_t c : text) {
        if (c == L':') { minutes = minutes * 60 + value; value = 0; }
        else value = value * 10 + (c - L'0');
    }
    return minutes * 60 + value;
}

// "5.00%" is "5%".
std::wstring short_percent(std::wstring value) {
    if (const size_t at = value.find(L".00%"); at != std::wstring::npos) value.erase(at, 3);
    return value;
}

}  // namespace

// The clock of a mission is set every second. It is spoken when it appears and shortly before its end.
void UiModel::widget_text(Movie& movie, const std::string& path, const std::wstring& value) {
    const bool mission = movie.name == kWidgets && path == "Timer.TimerAnim.TimeGroup.Time.text";
    if (!mission && !(movie.name == kHill && path == "bettingAnim.timer.text")) return;
    const int left = seconds(value), before = movie.widgets.seconds;
    movie.widgets.seconds = left;
    if (left < 0 || before <= left || movie.widgets.timer_due || !is_shown_label(label_at(movie.labels, mission ? "Timer.TimerAnim" : "bettingAnim"))) return;
    if (left == 30 || left == 10 || left == 5) say_(std::to_wstring(left) + L" seconds", false);
}

void UiModel::widget_label(Movie& movie, const std::string& clip, const std::string& label, uint32_t now) {
    Widgets& widgets = movie.widgets;
    const std::string state = normalized(label);
    int number = -1;
    if (movie.name == kWidgets) {
        if (clip == "Timer.TimerAnim") widgets.timer_due = state == "buildon" ? now | 1 : 0;
        else if (clip.compare(0, 9, "LifeDots_") == 0) widgets.lives_due = now | 1;
        else if (clip == "results" && (state == "successbuildon" || state == "completedbuildon")) widgets.result_due = now | 1;
        else if (clip == "moveHelper" && state == "success") say_(L"Correct", false);
        else if (state == "rewardstar" && clip.ends_with("messageContainer.Star")) say_(L"Star earned", false);
        else if (clip == "WiggleStick.Stick" && state == "buildon") say_(L"Move the stick left and right", true);
        else if (clip == "WiggleKeys.Stick" && state == "buildon") {
            const std::wstring left = text_at(movie.texts, "WiggleKeys.Stick.Text_Key_L.KeyText"), right = text_at(movie.texts, "WiggleKeys.Stick.Text_Key_R.KeyText");
            say_(left.empty() || right.empty() ? L"Press left and right in turn" : L"Press in turn: " + left + L", " + right, true);
        } else if (state == "activate" && find_fragment(clip, "ButtonZones.Zone_#.Button", &number) == clip.size()) {
            if (const std::wstring button = text_at(movie.texts, clip + ".DimButton.Btn.text"); !button.empty()) say_(button, true);
        }
    } else if (movie.name == kPractice) {
        if (state != "trigger" || find_fragment(clip, "damageText.damageText.damageText#", &number) != clip.size()) return;
        const std::wstring kind = text_at(movie.texts, clip + ".description.text"), damage = short_percent(text_at(movie.texts, clip + ".percent.text"));
        if (kind.empty() && damage.empty()) return;
        widgets.hits.push_back(kind + (kind.empty() || damage.empty() ? L"" : L" ") + damage);
        widgets.hits_due = now | 1;
    } else if (movie.name == kHill) {
        if (clip == "screenWrapper.challenge" && state == "challengecomplete") say_(L"Challenge complete", false);
        else if (state == "on" && find_fragment(clip, "screenWrapper.survivor.check_#", &number) == clip.size()) {
            const std::wstring line = text_at(movie.texts, "screenWrapper.survivor.survivalText_" + std::to_string(number) + ".txt_challengeTitle.text");
            say_((line.empty() ? L"Challenge " + std::to_wstring(number + 1) : line) + L", completed", false);
        }
    } else if (movie.name == kAccount && clip == "legal") {
        widgets.terms.restart();
        widgets.terms_due = state == "buildon" ? now | 1 : 0;
    }
}

// "<name>, 2 lives": the dots that are on the screen and not lost.
void UiModel::tick_lives(Movie& movie) {
    for (const int side : {0, 1}) {
        const std::string clip = "LifeDots_" + std::to_string(side + 1);
        int& spoken = movie.widgets.lives[side];
        if (!is_shown_label(label_at(movie.labels, clip))) { spoken = -1; continue; }
        const int places = std::atoi(label_at(movie.labels, clip + ".Lives").c_str());  // "3dots"
        int left = places;
        for (int i = 0; i < places; ++i) left -= label_at(movie.labels, clip + ".Lives.Dot_" + std::to_string(i)) == "losedot";
        if (!places || left == spoken) continue;
        spoken = left;
        const std::wstring name = text_at(movie.texts, clip + ".Lives.Text.txt");
        say_((name.empty() ? L"" : name + L", ") + (left ? std::to_wstring(left) : L"no") + (left == 1 ? L" life left" : L" lives left"), false);
    }
}

void UiModel::tick_widgets(Movie& movie, uint32_t now) {
    Widgets& widgets = movie.widgets;
    const auto due = [&](uint32_t& since, uint32_t wait) {
        if (!since || int32_t(now - since) < int32_t(wait)) return false;
        since = 0;
        return true;
    };
    if (due(widgets.timer_due, kWidgetSettleMs) && widgets.seconds >= 0) say_(L"Time " + text_at(movie.texts, "Timer.TimerAnim.TimeGroup.Time.text"), false);
    if (due(widgets.lives_due, kWidgetSettleMs)) tick_lives(movie);
    if (due(widgets.result_due, kResultMs)) {
        // The result itself is a picture.
        const std::string stars = label_at(movie.labels, "results.success.Star_Rating");
        const int count = stars.compare(0, 5, "stars") == 0 ? std::atoi(stars.c_str() + 5) : 0;
        std::wstring line = label_at(movie.labels, "results") == "completedbuildon" ? L"Mission completed" : L"Mission successful";
        if (count) line += L", " + std::to_wstring(count) + (count == 1 ? L" star" : L" stars");
        say_(line, false);
    }
    if (due(widgets.hits_due, kHitsSettleMs)) {
        std::wstring line;
        for (const std::wstring& hit : widgets.hits) line += (line.empty() ? L"" : L", ") + hit;
        widgets.hits.clear();
        const std::string display = label_at(movie.labels, "damageText");
        if (options_.combos && display != "off") say_(line, false);
    }
    // Loaded in the background at every start, long before anybody opens it.
    if (widgets.terms_due && !widgets.terms.empty() && due(widgets.terms_due, kTermsOpenMs)) say_(widgets.terms.part(), false);
}

void UiModel::terms_text(Movie& movie, const std::string& path, const std::wstring& raw, uint32_t now) {
    if (movie.name != kAccount || path != "legal.mainText.text" || !movie.widgets.terms.set(raw)) return;
    if (is_shown_label(label_at(movie.labels, "legal"))) movie.widgets.terms_due = now | 1;
}

bool UiModel::terms_scrolled(Movie& movie, const std::string& method, uint32_t now) {
    const bool down = method == "ScrollLegalDown";
    if (movie.name != kAccount || (!down && method != "ScrollLegalUp")) return false;
    if (const std::wstring part = movie.widgets.terms.scrolled(down, now); !part.empty()) {
        movie.widgets.terms_due = 0;
        say_(part, true);
    }
    return true;
}

// The speech button reads on from the current part; any other speech stops it.
bool UiModel::read_terms() {
    for (const auto& [id, movie] : movies_) {
        if (movie.name != kAccount || movie.widgets.terms.empty() || !is_shown_label(label_at(movie.labels, "legal"))) continue;
        bool first = true;
        for (const std::wstring& part : movie.widgets.terms.rest()) { sink_(part, first); first = false; }
        return true;
    }
    return false;
}

}  // namespace ija
