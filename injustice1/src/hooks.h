// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <string>
namespace ija::hooks {
// Checks the game build and installs all hooks. False = nothing was hooked.
bool install(const std::wstring& settings_file);
}
