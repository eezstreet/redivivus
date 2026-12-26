// The cheat menu (/cheats): a Dear ImGui menu bar along the top of the window with the single-player cheats, in place of one chat
// command each. The renderer starts and draws the ImGui frame (Source/D2GL3/Src/GlImGui.cpp); this file only builds the menu in
// it, through the overlay draw hook of D2gfx. Only the OpenGL renderer has the overlay, so with another renderer the menu is not shown.
#pragma once

#include <cstdint>
#include "Source/D2Headers/d2_platform.h"

namespace D2Client::UI::CheatMenu {

// Flips the menu on or off, and returns whether it is on now. The first call hands the overlay hook to D2gfx.
BOOL __stdcall CHEATMENU_Toggle();

}  // namespace D2Client::UI::CheatMenu
