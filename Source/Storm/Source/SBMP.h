#pragma once
#if defined(D2_MODULE_LIBRARIES) && defined(D2_MODULE_STRICT) && !defined(D2_GATE_FROM_ROOT) && !defined(D2_SEES_Storm)
#error "Storm header included by a module that may not use Storm (original DLL import graph; see module-gates.tsv)"
#endif
#if defined(D2_MODULE_LIBRARIES) && defined(D2_MODULE_STRICT) && !defined(D2_GATE_FROM_ROOT) && !defined(D2_MODULE_Storm) && !defined(D2_LOADS_Storm)
#error "internal Storm header included from another module; include Storm's public header (see module-gates.tsv)"
#endif

#include <cstdint>
#include <cstddef>
#include <cstdio>
#include <cstdarg>
#include "Source/D2Headers/d2_platform.h"

// Forward declarations
struct D2MPQFileStrc;
#ifndef RECON_FPTD_pfnSBmpAllocCallback
#define RECON_FPTD_pfnSBmpAllocCallback
typedef void * (__stdcall *pfnSBmpAllocCallback)(uint32_t nSize);
#endif

// Data types
#ifndef _WIN32  // provided by the Win32 SDK / CRT on Windows

struct BITMAPFILEHEADER {
    /* 0x00 */ WORD bfType;
    /* 0x02 */ DWORD bfSize;
    /* 0x06 */ WORD bfReserved1;
    /* 0x08 */ WORD bfReserved2;
    /* 0x0A */ DWORD bfOffBits;
};

#endif // _WIN32

#if !defined(D2_MODULE_LIBRARIES) || defined(D2_MODULE_Storm)
struct D2GifLzwEncoderStrc {
    /* 0x00 */ int32_t nCodeSize;
    /* 0x04 */ int32_t nMaxCode;
    /* 0x08 */ int32_t nInitCodeSize;
    /* 0x0C */ int32_t nBitAccum;
    /* 0x10 */ int32_t nBitCount;
    /* 0x14 */ int32_t nLastCode;
    /* 0x18 */ BOOL bFirst;
    /* 0x1C */ int32_t nClearCode;
    /* 0x20 */ int32_t nEOFCode;
    /* 0x24 */ int32_t nNextCode;
    /* 0x28 */ int32_t * pHashTable; // 0x4e2c bytes cleared by ClearBlock
    /* 0x2C */ uint32_t * pCodeTable;
    /* 0x30 */ int32_t nBlockLen;
    /* 0x34 */ uint8_t abBlock[256]; // [0]=length byte, data from [1]
};

#endif // D2_MODULE_Storm
#include "Source/Storm/Source/SBMPPcx.h"
#if !defined(D2_MODULE_LIBRARIES) || defined(D2_MODULE_Storm)
D2_PACKED_BEGIN struct __attribute__((packed)) D2TgaHeaderStrc {
    /* 0x00 */ uint8_t byIdLength;
    /* 0x01 */ uint8_t byColorMapType;
    /* 0x02 */ uint8_t byImageType; // >=9 means RLE (unsigned JC)
    /* 0x03 */ uint16_t wColorMapFirst;
    /* 0x05 */ uint16_t wColorMapLength;
    /* 0x07 */ uint8_t byColorMapEntrySize;
    /* 0x08 */ uint16_t wXOrigin;
    /* 0x0A */ uint16_t wYOrigin;
    /* 0x0C */ uint16_t wWidth;
    /* 0x0E */ uint16_t wHeight;
    /* 0x10 */ uint8_t byPixelDepth;
    /* 0x11 */ uint8_t nAttributeBits : 4; // alpha bits per pixel (8 for 32bpp)
    /* 0x11 */ uint8_t bRightToLeft : 1;
    /* 0x11 */ uint8_t bTopToBottom : 1;
    /* 0x11 */ uint8_t nInterleave : 2;
}; D2_PACKED_END

#endif // D2_MODULE_Storm
#if !defined(D2_MODULE_LIBRARIES) || defined(D2_MODULE_Storm)
D2_PACKED_BEGIN struct __attribute__((packed)) TGAHeaderStrc {
    /* 0x00 */ uint8_t nIdLength;
    /* 0x01 */ uint8_t nColorMapType;
    /* 0x02 */ uint8_t nImageType;
    /* 0x03 */ uint16_t nCMapFirst;
    /* 0x05 */ uint16_t nCMapLength;
    /* 0x07 */ uint8_t nCMapEntrySize;
    /* 0x08 */ uint16_t nXOrigin;
    /* 0x0A */ uint16_t nYOrigin;
    /* 0x0C */ uint16_t nWidth;
    /* 0x0E */ uint16_t nHeight;
    /* 0x10 */ uint8_t nPixelDepth;
    /* 0x11 */ uint8_t nDescriptor;
}; D2_PACKED_END

#endif // D2_MODULE_Storm
namespace Storm::Source::SBMP {

// Function declarations
// Decodes an image already held in memory. With nFormat 0 it sniffs the first two bytes via SBMP_DetectFormat, then dispatches to SBMP_LoadBMPFromMemory / SBMP_LoadGIFFromMemory / SBMP_LoadFromMemory (TGA).
// @oracle SBmpDecodeImage
// @oracle-source Storm export vector SBmpDecodeImage @100cbc64 -> code 10004d00 = the traceback-named function .SBmpDecodeImage, in Mac PPC 1.10b Storm
// @rename-basis Behaviour. The only SBmp entry point that touches no file at all: it takes a source pointer and a byte count instead of a path, and it is the only one with an explicit format-selector argument. SBmpAllocLoadImage 006c6e70 calls it twice - once with a NULL destination to probe the dimensions, once to decode - which is what a decode-from-memory primitive is for.
// @former-name SBMP_LoadImageFromMemory
// Returns BOOL. Selectors 1, 2 and 3 dispatch to the BMP, PCX and TGA memory decoders. The selector-2 branch calls SBMP_DecodePcxMem at 006c6990.
BOOL __stdcall SBmpDecodeImage(int nFormat, void * pData, uint32_t nDataSize, void * pPalette, uint8_t * pbPixels, int nPixelBufSize, uint32_t * pnWidth, uint32_t * pnHeight, uint32_t * pnBpp);
// Module-private: no other module references these
#if !defined(D2_MODULE_LIBRARIES) || defined(D2_MODULE_Storm)
#endif // D2_MODULE_Storm
// 21 internal functions (defined in .cpp)

} // namespace Storm::Source::SBMP
