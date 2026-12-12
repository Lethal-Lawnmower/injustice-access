// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <string>
// Speech through Prism only, on its own thread so the game never waits for it.
namespace ija::speech {
void start(const std::wstring& mod_directory);
void say(const std::string& text, bool interrupt);
}
