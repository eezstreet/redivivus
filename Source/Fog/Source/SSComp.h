#pragma once
#if defined(D2_MODULE_LIBRARIES) && defined(D2_MODULE_STRICT) && !defined(D2_GATE_FROM_ROOT) && !defined(D2_SEES_Fog)
#error "Fog header included by a module that may not use Fog (original DLL import graph; see module-gates.tsv)"
#endif
#if defined(D2_MODULE_LIBRARIES) && defined(D2_MODULE_STRICT) && !defined(D2_GATE_FROM_ROOT) && !defined(D2_MODULE_Fog) && !defined(D2_LOADS_Fog)
#error "internal Fog header included from another module; include Fog's public header (see module-gates.tsv)"
#endif

#include <cstdint>
#include <cstddef>
#include <cstdio>
#include <cstdarg>
#include "Source/D2Headers/d2_platform.h"

// Forward declarations
struct deflate_state;
#ifndef RECON_FPTD_pfnDeflateBlockFunc
#define RECON_FPTD_pfnDeflateBlockFunc
typedef int32_t (__fastcall *pfnDeflateBlockFunc)(deflate_state * pDeflateState, int32_t nFlush);
#endif

// Data types
#if !defined(D2_MODULE_LIBRARIES) || defined(D2_MODULE_Fog)
union COMPRESS_BuildHuffmanDecodeTable_Slotm20c {
    operator uint32_t() const { return *reinterpret_cast<const uint32_t*>(this); }

    /* 0x00 */ uint32_t nSymbolCode;
    /* 0x00 */ uint8_t * pSymbolPtr;
};

#endif // D2_MODULE_Fog
#include "Source/Fog/Fog.h"
namespace Fog::Source::SSComp {

// Function declarations
BOOL __fastcall COMPRESS_BuildHuffmanDecodeTable(uint8_t * pCodeLengths);
// Module-private: no other module references these
#if !defined(D2_MODULE_LIBRARIES) || defined(D2_MODULE_Fog)
#endif // D2_MODULE_Fog

} // namespace Fog::Source::SSComp