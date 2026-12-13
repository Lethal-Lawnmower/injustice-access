// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <string>
#include <vector>

#include "text.h"

// What is known about the game's individual movies: which fields belong
// together and which clips stand for which item. The evidence for every path
// is in docs/engine-findings.md, "Screens".
namespace ija {

enum class GroupKind { Screen, Fight, Detail };

// A set of texts that is spoken without having focus: messages, results,
// descriptions. Paths are fragments; "#" stands for a number.
struct TextGroup {
    const char* movie;                 // a trailing "*" matches any ending
    const char* gate;                  // clip that must have been built on, "" for none
    GroupKind kind;                    // Detail: belongs to the focused item
    std::vector<const char*> fields;   // in speaking order
    const char* lead = "";             // field spoken first whenever something else is
    bool whole = false;                // speak everything, not just what changed
    bool urgent = false;               // button prompts: no waiting, interrupts
    const wchar_t* side = L"";         // whose half of the fight display it is
    const char* needs = "";            // field that must be filled before anything is spoken
    bool pairs = false;                // two plain fields, then a label and its value in turn
    bool legend = false;               // button help: only what is not plain accept or back
    bool rows = false;                 // numbered rows; scrolling speaks only rows not heard yet
    const char* gate_state = "";       // the gate's frame label must begin with this, in small letters
    bool built = false;                // filled in before it is shown: only below a clip that was built on
    const wchar_t* between = L"";      // joins the texts, " of " for "3 of 8"
};

const std::vector<TextGroup>& text_groups();

// The spelling used in this table, whatever capitals the game used.
std::string known_movie_name(const std::string& movie);
// Shadow copies and off-screen pages that repeat text shown elsewhere.
bool is_duplicate_field(const std::string& path);

}
