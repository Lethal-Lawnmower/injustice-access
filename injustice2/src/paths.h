// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <algorithm>
#include <cwctype>
#include <string>
#include <vector>

// Names of clips, "a.b.c", and what their frame labels mean.
namespace ija {

inline bool starts_with(const std::string& s, const std::string& prefix) { return s.compare(0, prefix.size(), prefix) == 0; }
inline bool ends_with(const std::string& s, const std::string& end) { return s.size() >= end.size() && s.compare(s.size() - end.size(), end.size(), end) == 0; }
inline bool is_digit(char c) { return c >= '0' && c <= '9'; }
inline std::string leaf(const std::string& path) { return path.substr(path.rfind('.') + 1); }
inline std::string parent(const std::string& path) {
    const size_t dot = path.rfind('.');
    return dot == std::string::npos ? std::string() : path.substr(0, dot);
}
inline std::string small(const std::string& label) {
    std::string out;
    for (char c : label) if (c != '_') out += c >= 'A' && c <= 'Z' ? char(c + 32) : c;
    return out;
}
inline bool has_word(const std::wstring& s) { return std::any_of(s.begin(), s.end(), [](wchar_t c) { return std::iswalnum(c); }); }
inline bool has_letter(const std::wstring& s) { return std::any_of(s.begin(), s.end(), [](wchar_t c) { return std::iswalpha(c); }); }
// Parts of one spoken line.
inline std::wstring joined(const std::vector<std::wstring>& parts) {
    std::wstring line;
    for (const std::wstring& part : parts) {
        if (part.empty()) continue;
        if (!line.empty()) line += std::wstring(L".:!?").find(line.back()) != std::wstring::npos ? L" " : L", ";
        line += part;
    }
    return line;
}

// Frame labels after which a clip no longer shows what is in it.
inline bool is_hidden_label(const std::string& l) {
    // These take away a part only: the online menu stays when "BuildOffMatchPref" closes its preferences.
    for (const char* part : {"buildoffmatchpref", "buildoffmarked", "buildoffadd", "buildoffactive", "buildoffinfo", "buildoffconfirm", "buildoffcustomizehighlight", "buildoff_mini"})
        if (l == part) return false;
    return l == "off" || l == "snapoff" || l == "hide" || l == "hidden" || l == "titleoff" || starts_with(l, "buildoff");
}
inline bool is_shown_label(const std::string& l) { return l == "on" || l == "show" || l == "snapon" || starts_with(l, "buildon"); }

}  // namespace ija
