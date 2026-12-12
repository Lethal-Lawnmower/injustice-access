// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <string>
#include <vector>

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
};

const std::vector<TextGroup>& text_groups();

bool movie_matches(const char* pattern, const std::string& movie);
// The spelling used in this table, whatever capitals the game used.
std::string known_movie_name(const std::string& movie);
// Position after the first match of the fragment, or npos. `number` receives
// the first number matched by "#".
size_t find_fragment(const std::string& path, const char* fragment, int* number = nullptr);

// Paths without the "_root." the game sometimes writes in front.
std::string canonical(const std::string& path);
// Shadow copies and off-screen pages that repeat text shown elsewhere.
bool is_duplicate_field(const std::string& path);

}
