// SPDX-License-Identifier: GPL-3.0-only
// Feeds a log from a real session through the announcement logic and prints
// what would be spoken, and on stderr when fight scenes start and end.
// Usage: replay_log injustice-access.log
#include "../src/ui_model.h"

#include <cstdio>
#include <fstream>
#include <map>

using namespace ija;

static std::wstring widen(const std::string& s) {  // UTF-8 to wide, up to three bytes
    std::wstring out;
    for (size_t i = 0; i < s.size();) {
        const unsigned char c = s[i];
        const int more = c < 0x80 ? 0 : c < 0xE0 ? 1 : 2;
        wchar_t value = more == 0 ? c : more == 1 ? c & 0x1F : c & 0x0F;
        for (int k = 1; k <= more && i + k < s.size(); ++k) value = (value << 6) | (s[i + k] & 0x3F);
        out += value;
        i += more + 1;
    }
    return out;
}

int main(int argc, char** argv) {
    if (argc != 2) return 2;
    std::ifstream in(argv[1]);
    uint32_t now = 0;
    setlocale(LC_ALL, "C.UTF-8");
    UiModel model([&](const std::wstring& text, bool interrupt) { std::printf("%u %s%ls\n", now, interrupt ? "" : "+ ", speak_tokens(text).c_str()); });
    std::map<std::string, uintptr_t> ids;  // the log has names only; the newest movie of a name is meant
    uintptr_t next = 1;
    bool scene = false;
    for (std::string line; std::getline(in, line);) {
        char kind[8];
        unsigned time = 0;
        int at = 0;
        if (std::sscanf(line.c_str(), "%u %7s %n", &time, kind, &at) != 2) continue;
        while (now && now + 15 < time && time - now < 600000) model.tick(now += 15);
        now = time;
        if (model.in_scene() != scene) { scene = !scene; std::fprintf(stderr, "%u scene %s\n", now, scene ? "starts" : "ends"); }
        const std::string rest = line.substr(at), what = kind;
        if (what == "open") { ids[rest] = next; model.movie_opened(next++, rest); continue; }
        if (what == "close") { model.movie_closed(ids[rest]); continue; }
        const size_t bar = rest.find(" | ");
        if (bar == std::string::npos) continue;
        const uintptr_t id = ids[rest.substr(0, bar)];
        const std::string call = rest.substr(bar + 3);
        if (what == "text") {
            const size_t eq = call.find(" = \"");
            if (eq != std::string::npos) model.text_set(id, call.substr(0, eq), widen(call.substr(eq + 4, call.size() - eq - 5)), now);
        } else if (what == "call") {
            const size_t open = call.find(" (");
            if (open == std::string::npos) continue;
            const std::string path = call.substr(0, open), argument = call.substr(open + 2, call.size() - open - 3);
            const size_t dot = path.rfind('.');
            const std::string method = path.substr(dot + 1);
            if (method == "gotoAndPlay" || method == "gotoAndStop") model.label_played(id, path.substr(0, dot), argument, now);
            else model.function_called(id, path, now);
        }
    }
    for (int i = 0; i < 300; ++i) model.tick(now += 15);
}
