#pragma once
#if defined(D2_MODULE_LIBRARIES) && defined(D2_MODULE_STRICT) && !defined(D2_GATE_FROM_ROOT) && !defined(D2_SEES_D2Client)
#error "D2Client header included by a module that may not use D2Client (original DLL import graph; see module-gates.tsv)"
#endif
#if defined(D2_MODULE_LIBRARIES) && defined(D2_MODULE_STRICT) && !defined(D2_GATE_FROM_ROOT) && !defined(D2_MODULE_D2Client) && !defined(D2_LOADS_D2Client)
#error "internal D2Client header included from another module; include D2Client's public header (see module-gates.tsv)"
#endif

#include <cstdint>
#include "Source/D2Headers/d2_platform.h"

struct D2UnitStrc;

// Redivivus: [VIDEO] UNLOCKFPS and FRAMEINTERP.
//
// The game simulation (and the server in single player) runs at 25 Hz and the client only drew once
// per tick. With UNLOCKFPS the draw is paced at 60 Hz instead and the simulation is left alone. With
// FRAMEINTERP the camera and the player are drawn part of the way between their last two tick
// positions, so the extra frames show movement instead of repeats of the same picture.
namespace D2Client::GAME::UnlockFps {

// [VIDEO] UNLOCKFPS.
BOOL __fastcall IsActive();

// UNLOCKFPS and FRAMEINTERP both on.
BOOL __fastcall IsInterpActive();

// Whether this pass of the game loop should draw. Presents on a 16 ms grid; a pass that is far
// behind presents once and starts a new grid instead of drawing the missed frames.
BOOL __fastcall ShouldPresent();

// Call after each paced draw: starts a new frame for the render offsets below.
void __fastcall NotePresent();

// Call after each client world update, before the draw: records the player's tick position.
void __fastcall NoteClientTick();

// Milliseconds the message pump may sleep before the next present, or 0 for its normal sleep.
int32_t __fastcall GetIdleSleepMs();

// Draw-time offset of the player from the position at the last tick, in screen units (top down view).
// Zero unless FRAMEINTERP is on and there are two tick positions.
BOOL __fastcall GetPlayerRenderOffset(int32_t * pnX, int32_t * pnY);

// The same offset in 16.16 precision units, for the perspective view.
BOOL __fastcall GetPlayerRenderOffsetOrigin(int32_t * pnX, int32_t * pnY);

// Adds pUnit's draw-time offset from its position at the last tick to (*pnX, *pnY), in screen units
// (top down view). The camera follows the local player's offset, so the player's own offset is what
// keeps it where the camera is; every other player, monster and missile takes its own, so it moves
// smoothly against the camera. Objects, items and warps do not move and are left alone.
void __fastcall AddUnitRenderOffset(D2UnitStrc * pUnit, int32_t * pnX, int32_t * pnY);

// The same for the perspective view, on 16.16 precision positions. For the local player this is the
// origin offset the view glides with, so it is projected from the same origin.
void __fastcall AddUnitRenderOffsetOrigin(D2UnitStrc * pUnit, int32_t * pnPrecisionX, int32_t * pnPrecisionY);

} // namespace D2Client::GAME::UnlockFps
