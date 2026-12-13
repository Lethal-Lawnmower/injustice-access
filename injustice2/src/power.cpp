// SPDX-License-Identifier: GPL-3.0-only
#include "power.h"

#include <algorithm>
#include <cstdlib>
#include <vector>

namespace ija {
namespace {

bool starts_with(const std::string& s, const char* prefix) { return s.rfind(prefix, 0) == 0; }
bool is_one_of(const std::string& s, const std::vector<const char*>& list) { return std::any_of(list.begin(), list.end(), [&](const char* item) { return s == item; }); }

std::string leaf(const std::string& path) {
    std::string out = path.substr(path.rfind('.') + 1);
    for (char& c : out) if (c >= 'A' && c <= 'Z') c += 32;
    return out;
}

// "icon2" is 2, "vial1anims" is 1, "icon" is 0.
int number_in(const std::string& name) {
    const size_t at = name.find_first_of("0123456789");
    return at == std::string::npos ? 0 : std::atoi(name.c_str() + at);
}

std::wstring capital(const std::string& word) {
    std::wstring out(word.begin(), word.end());
    if (!out.empty() && out[0] >= 'a' && out[0] <= 'z') out[0] -= 32;
    return out;
}

bool is_on(const std::string& l) {
    return (starts_with(l, "readyto") && l.find("active") != std::string::npos) || starts_with(l, "triggeractive") || l == "activate" || l == "active" || l == "availablenexttoactive";
}
bool is_over(const std::string& l) {
    return is_one_of(l, {"activetofilling", "activetofilling0", "activetofilling1", "activetofilling2", "activetoinactive", "activetoready", "activetounavailable",
        "activeoutofrangetounavailable", "activetodeactive", "completetofilling", "defensetofilling", "deactivate", "availabletounavailable", "interrupt"});
}
bool is_ready(const std::string& l) {
    return is_one_of(l, {"ready", "fillingtoready", "triggerfillready", "triggerready", "unavailabletoavailable", "inactivetoready", "becomeavailable", "deactivetoready", "disabledtoready"});
}

}  // namespace

std::wstring PowerDisplay::own(const std::string& movie, const std::string& clip, const std::string& l) {
    switched_ = false;
    const std::string name = leaf(clip);

    // Separate charges. The batarang pictures repeat Batman's meters; Firestorm's nodes repeat his chunks.
    if (name == "fillstate") {
        bool& charge = charges_[clip];
        const bool before = charge;
        if (is_one_of(l, {"becomeavailable", "available", "usetoavailable"})) charge = true;
        else if (is_one_of(l, {"empty", "usetoempty", "availabletounavailable"})) charge = false;
        else return {};
        if (!charge || before) return {};
        if (charges_.size() < 3) return L"Charge ready";  // not all have been heard of, so no total
        const auto full = std::count_if(charges_.begin(), charges_.end(), [](const auto& known) { return known.second; });
        return std::to_wstring(full) + L" of " + std::to_wstring(charges_.size()) + L" charges";
    }
    if (starts_with(name, "batarang") || starts_with(name, "nodeindicator")) return {};

    // Power that grows in steps.
    if (movie == "ui_i_GM_BlackCanary") {
        const int level = l == "unavailabletolow" ? 1 : l == "lowtomed" ? 2 : l == "medtohigh" ? 3 : 0;
        if (name != "visualisermaster" || !level) return {};
        return level == 1 ? L"Power low" : level == 2 ? L"Power medium" : L"Power high";
    }
    if (name == "catwomanmaster" || name == "catwoman_master" || (name == "rage" && movie == "ui_i_GM_Raphael")) {
        if (starts_with(l, "buildoff")) { level_ = 0; return {}; }
        const int level = number_in(l);
        if (level <= level_) { level_ = level; return {}; }
        level_ = level;
        return L"Power " + std::to_wstring(level) + L" of 5";
    }

    // Which of several powers it is. The label itself is the name.
    if (movie == "ui_i_GM_GreenArrow") {
        if (!starts_with(name, "arrow") || !is_one_of(l, {"default", "fire", "ice", "lightning", "glove", "bola", "smoke", "tech"})) return {};
        std::string& kind = kinds_[name];
        if (kind == l) return {};
        kind = l;
        return l == "default" ? std::wstring() : capital(l) + L" arrow";
    }
    if (movie == "ui_i_GM_WonderWoman" || movie == "ui_i_GM_Hellboy") {
        static const std::vector<const char*> kKinds = {"hermes", "athena", "hestia", "artemis", "demeter", "offense", "defense", "regen", "resurrect"};
        if (starts_with(name, "icon") && name != "icontype") {
            // The same one can stand on two icons, which change together: say it once.
            if (is_one_of(l, kKinds)) {
                state_[number_in(name)] = On;
                if (std::string& active = kinds_[l]; active == "on") return {}; else active = "on";
                switched_ = true;
                return capital(l) + L" on";
            }
            for (const char* kind : kKinds)
                if (l == std::string(kind) + "out") {
                    state_[number_in(name)] = Filling;
                    if (std::string& active = kinds_[kind]; active == "over") return {}; else active = "over";
                    switched_ = true;
                    return capital(kind) + L" over";
                }
        }
    }
    if ((movie == "ui_i_GM_SubZero" && name == "icon") || (movie == "ui_i_GM_DamianWayne" && is_one_of(l, {"switchsword", "switchstaff"}))) {
        const std::string kind = starts_with(l, "switch") ? l.substr(6) : l;
        std::string& known = kinds_[clip];
        if (known == kind || !is_one_of(kind, {"clone", "armor", "sword", "staff"})) return {};
        known = kind;
        return capital(kind);
    }

    // Everyone else: a meter that refills and an icon that shows the power at work.
    const bool meter = starts_with(name, "meter");
    if (!meter && name != "gimmick" && name != "activeindicator" && name != "iconguts" && !starts_with(name, "vial") && name.find("icon") == std::string::npos &&
        !(movie == "ui_i_GM_SubZero" && (name == "armor" || name == "clone"))) return {};
    if (name == "iconstate" || name == "metertype" || name == "meterstate" || name == "icontype" || name == "blessingicon") return {};
    if (movie == "ui_i_GM_Joker" && !meter) return {};  // six letters of his laugh, no state
    if (name == "gimmick" && movie != "ui_i_GM_Raphael") return {};

    const bool trinket = name == "trinketicon" || name == "shrinkicon";  // the Atom
    const int number = trinket ? (name[0] == 't' ? 1 : 2) : number_in(name);
    State& state = state_[number];
    std::wstring who = L"Power";
    if (trinket) who = name[0] == 't' ? L"Trinket" : L"Shrink";
    else if (name == "armor" || name == "clone") who = capital(name);
    else if (number) who += L" " + std::to_wstring(number);

    if (is_on(l)) {
        if (state == On) return {};
        state = On;
        switched_ = true;
        const std::string kind = starts_with(l, "triggeractive") ? l.substr(13) : "";
        return is_one_of(kind, {"fire", "explosive", "poison"}) ? capital(kind) + L" on" : who + L" on";
    }
    if (is_over(l) || (!meter && l == "triggerbeginfill")) {
        const bool was_on = state == On;
        state = Filling;
        switched_ = was_on;
        return was_on ? who + L" over" : std::wstring();
    }
    if (l == "triggerbeginfill" || l == "filling" || l == "disable" || l == "unavailable") {
        if (state != On) state = Filling;
        return {};
    }
    if (l == "triggerfull") return who + L" full";
    if (is_ready(l)) {
        const bool silent = state == Ready || l == "ready";  // "Ready" alone sets the picture up
        if (state == On && meter) return {};                 // the icon tells when it is over
        state = Ready;
        return silent ? std::wstring() : who + L" ready";
    }
    return {};
}

}  // namespace ija
