#pragma once
#if defined(D2_MODULE_LIBRARIES) && defined(D2_MODULE_STRICT) && !defined(D2_GATE_FROM_ROOT) && !defined(D2_SEES_D2Common)
#error "D2Common header included by a module that may not use D2Common (original DLL import graph; see module-gates.tsv)"
#endif
#if defined(D2_MODULE_LIBRARIES) && defined(D2_MODULE_STRICT) && !defined(D2_GATE_FROM_ROOT) && !defined(D2_MODULE_D2Common) && !defined(D2_LOADS_D2Common)
#error "internal D2Common header included from another module; include D2Common's public header (see module-gates.tsv)"
#endif

#include <cstdint>
#include <cstddef>
#include <cstdio>
#include <cstdarg>
#include "Source/D2Headers/d2_platform.h"

namespace D2Common::Drlg::Transform {

// Function declarations
void __stdcall CoordsMapToScreen(int32_t * pX, int32_t * pY);
void __stdcall DRLG_MapWorldToScreenCoords(int32_t * pX, int32_t * pY);
void __stdcall CoordsMiniMapToScreen(int32_t * pX, int32_t * pY);
// Converts orthogonal (width, height) to isometric tile coordinates divided by 160 (0xA0). Formula: isoX = (h*2 + w) / 160, isoY = (h*2 - w) / 160. Used by drawing/automap code.
void __stdcall DRLG_OrthToIsoCoordsDiv160(int32_t nX, int32_t nY, int32_t * pX, int32_t * pY);
// Isometric transform with >>5 shift (divide by 32).
// Converts high-precision world coords (16-bit fixed-point) to screen pixels.
// screenX = (worldX - worldY) >> 5, screenY = (worldX + worldY) >> 5.
// Used for tiles, perspective adjust, particle position.
void __stdcall DRLG_ScreenToWorldShift5(int32_t * pX, int32_t * pY);
void __stdcall CoordsRoomToWorld(int32_t * pX, int32_t * pY);
// Module-private: no other module references these
#if !defined(D2_MODULE_LIBRARIES) || defined(D2_MODULE_D2Common)
void __stdcall SizeMiniMapToScreen(int32_t nWidth, int32_t nHeight, int32_t * pX, int32_t * pY);
#endif // D2_MODULE_D2Common

} // namespace D2Common::Drlg::Transform