#pragma once
#if defined(D2_MODULE_LIBRARIES) && defined(D2_MODULE_STRICT) && !defined(D2_GATE_FROM_ROOT) && !defined(D2_SEES_D2CMP)
#error "D2CMP header included by a module that may not use D2CMP (original DLL import graph; see module-gates.tsv)"
#endif
#if defined(D2_MODULE_LIBRARIES) && defined(D2_MODULE_STRICT) && !defined(D2_GATE_FROM_ROOT) && !defined(D2_MODULE_D2CMP) && !defined(D2_LOADS_D2CMP)
#error "internal D2CMP header included from another module; include D2CMP's public header (see module-gates.tsv)"
#endif

#include <cstdint>
#include <cstddef>
#include <cstdio>
#include <cstdarg>
#include "Source/D2Headers/d2_platform.h"

// Forward declarations
struct D2TileLibraryEntryStrc;
struct D2TileLibraryHeaderStrc;
#ifndef RECON_FPTD_pfnTileEntryEnum
#define RECON_FPTD_pfnTileEntryEnum
typedef void (__fastcall *pfnTileEntryEnum)(struct D2TileLibraryEntryStrc * pTileEntry, void * pContext);
#endif

namespace D2CMP::Pallete {

// Function declarations
void __stdcall PALETTE_InitItemPalettes();
void __stdcall PALETTE_SetAct(int32_t nAct);
uint8_t * __stdcall PALETTE_GetItemPalette(int32_t nPaletteSet, int32_t nRow);
// Module-private: no other module references these
#if !defined(D2_MODULE_LIBRARIES) || defined(D2_MODULE_D2CMP)
void __fastcall PALETTE_LoadFromFile(char * szPaletteName, int32_t nPaletteSet);
#endif // D2_MODULE_D2CMP

} // namespace D2CMP::Pallete