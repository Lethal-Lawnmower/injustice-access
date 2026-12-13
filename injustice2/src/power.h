// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <cstdint>
#include <map>
#include <string>

// The character power displays, "ui_i_GM_<Fighter>": pictures only, one movie per
// fighter. Their frame labels say what happens. Labels of all 41: docs/screens.md.
namespace ija {

class PowerDisplay {
public:
    // `clip` and `label` as the reader keeps them: canonical path, label in small letters without "_".
    // Returns what to say about the player's own power, or nothing.
    std::wstring own(const std::string& movie, const std::string& clip, const std::string& label);
    // True when the last label switched the power on or ended it; that is what an opponent's display is read for.
    bool switched() const { return switched_; }

private:
    enum State { Unknown, Ready, On, Filling };
    std::map<int, State> state_;                // by number: Harley Quinn has two displays in one
    std::map<std::string, bool> charges_;       // separate charges, such as Batman's batarangs
    std::map<std::string, std::string> kinds_;  // last kind shown by a clip: arrow, stance
    int level_ = 0;
    bool switched_ = false;
};

}
