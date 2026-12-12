// SPDX-License-Identifier: GPL-3.0-only
// Draws the settings menu over the finished frame. Draws only; speech and input are elsewhere.
#pragma once
#include <d3d9.h>
#include "settings_menu.h"
namespace ija::overlay {
using GetView = MenuView (*)();          // takes the lock itself
// Hooks Present and Reset of the device's own code. MinHook must be initialised.
bool attach(IDirect3DDevice9* device, GetView get_view);
}
