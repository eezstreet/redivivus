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
#ifndef _WIN32  // provided by the Win32 SDK / CRT on Windows
struct tagPALETTEENTRY;
#endif // _WIN32
#ifndef RECON_FPTD_pfnRGBToPaletteIndex
#define RECON_FPTD_pfnRGBToPaletteIndex
typedef uint8_t (__stdcall *pfnRGBToPaletteIndex)(uint8_t nRed, uint8_t nGreen, uint8_t nBlue);
#endif

// Data types
#if !defined(D2_MODULE_LIBRARIES) || defined(D2_MODULE_D2CMP)
struct D2HSLColorStrc {
    /* 0x00 */ double dHue; // degrees, wrapped at 360
    /* 0x08 */ double dSaturation; // 0..1
    /* 0x10 */ double dLightness; // 0..1
};

#endif // D2_MODULE_D2CMP
#if !defined(D2_MODULE_LIBRARIES) || defined(D2_MODULE_D2CMP)
struct D2PcxRgbStrc {
    /* 0x00 */ uint8_t r;
    /* 0x01 */ uint8_t g;
    /* 0x02 */ uint8_t b;
};

#endif // D2_MODULE_D2CMP
#if !defined(_WIN32) && !D2_BACKEND_POSIX  // the Win32 SDK / CRT on Windows

D2_PACKED_BEGIN struct __attribute__((packed)) tagRGBQUAD {
    tagRGBQUAD() = default;
    tagRGBQUAD(uint32_t v) { *reinterpret_cast<uint32_t*>(this) = v; }
    operator uint32_t() const { return *reinterpret_cast<const uint32_t*>(this); }
    tagRGBQUAD(BYTE a0, BYTE a1, BYTE a2, BYTE a3) : rgbBlue(a0), rgbGreen(a1), rgbRed(a2), rgbReserved(a3) {}

    /* 0x00 */ BYTE rgbBlue;
    /* 0x01 */ BYTE rgbGreen;
    /* 0x02 */ BYTE rgbRed;
    /* 0x03 */ BYTE rgbReserved;
}; D2_PACKED_END

#endif // _WIN32

#if !defined(D2_MODULE_LIBRARIES) || defined(D2_MODULE_D2CMP)
D2_PACKED_BEGIN struct __attribute__((packed)) PcxPaletteTrailer {
    /* 0x00 */ uint8_t nMarker; // 0x0c
    /* 0x01 */ D2PcxRgbStrc rgb[256]; // 256 R,G,B triplets
}; D2_PACKED_END

#endif // D2_MODULE_D2CMP
namespace D2CMP::Draw {

// Function declarations
uint8_t __stdcall D2GFX_FindNearestPaletteIndex(LPPALETTEENTRY pPallete, uint32_t nPaletteSize, int32_t nRed, int32_t nGreen, int32_t nBlue);
// Module-private: no other module references these
#if !defined(D2_MODULE_LIBRARIES) || defined(D2_MODULE_D2CMP)
#endif // D2_MODULE_D2CMP
// 2 internal functions (defined in .cpp)

} // namespace D2CMP::Draw