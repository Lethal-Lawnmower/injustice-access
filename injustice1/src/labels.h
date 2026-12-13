// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <string>

// What the frame labels of the game's movies mean.
namespace ija {

// Small letters, without underscores: "Build_On" and "BuildOn" are the same.
inline std::string normalized(const std::string& label) {
    std::string out;
    for (const char c : label)
        if (c != '_') out += (c >= 'A' && c <= 'Z') ? char(c + 32) : c;
    return out;
}

// Labels after which a clip no longer shows its contents.
inline bool is_hidden_label(const std::string& label) {
    const std::string n = normalized(label);
    return n == "off" || n == "snapoff" || n == "fadeaway" || n.starts_with("buildoff");
}

inline bool is_shown_label(const std::string& label) {
    const std::string n = normalized(label);
    return n.starts_with("buildon") || n == "on" || n == "trigger" || n == "show";
}

}  // namespace ija
