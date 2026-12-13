// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <string>

// Writes down where the game or the mod broke. The game's own Injustice2.dmp stays empty under Proton.
namespace ija::crash_log {

// Faults are added to this file. It is only created when there is one.
void start(const std::wstring& file);

}
