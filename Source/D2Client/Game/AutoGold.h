#pragma once
#if defined(D2_MODULE_LIBRARIES) && defined(D2_MODULE_STRICT) && !defined(D2_GATE_FROM_ROOT) && !defined(D2_SEES_D2Client)
#error "D2Client header included by a module that may not use D2Client (original DLL import graph; see module-gates.tsv)"
#endif
#if defined(D2_MODULE_LIBRARIES) && defined(D2_MODULE_STRICT) && !defined(D2_GATE_FROM_ROOT) && !defined(D2_MODULE_D2Client) && !defined(D2_LOADS_D2Client)
#error "internal D2Client header included from another module; include D2Client's public header (see module-gates.tsv)"
#endif

#include <cstdint>
#include "Source/D2Headers/d2_platform.h"

// Redivivus: [GAMEPLAY] AUTOGOLD, GOLDPOPUP and GOLDSOUND.
//
// AUTOGOLD picks up gold piles the player stands next to. It does not move anything itself: it sends the
// same "pick up item" request a mouse click sends, so the server still decides whether it succeeds.
// GOLDPOPUP shows "+X Gold" rising from where each pile lay, GOLDSOUND plays a coin sound with each pickup.
// A pickup is a gold pile within reach that vanishes while the player's gold goes up.
namespace D2Client::GAME::AutoGold {

// Call once per client world update. Looks for gold piles in reach, at most five times a second.
void __fastcall Tick();

// Call from the server's gold-set handler with the player's gold before and after the change.
void __fastcall NoteGoldChange(int32_t nOldGold, int32_t nNewGold);

// Call while drawing the in-game UI: draws and expires the "+X Gold" popups.
void __fastcall DrawPopups();

} // namespace D2Client::GAME::AutoGold
