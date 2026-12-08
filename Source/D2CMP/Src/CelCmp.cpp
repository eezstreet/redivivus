#include "Source/D2CMP/Src/CelCmp.h"
#include "Source/D2CMP/D2GfxCellNodeStrc.h"
#include "Source/D2CMP/Src/CelCmp/CELLIST.h"
#include "Source/D2CMP/Src/CelCmp/TCELENTRY.h"
#include "Source/D2CMP/Src/Codec.h"
#include "Source/D2CMP/Src/FastCmp.h"
#include "Source/D2CMP/Src/SpriteCache.h"
#include "Source/D2Client/D2GfxDataStrc.h"
#include "Source/D2Common/D2UnitStrc.h"
#include "Source/Fog/Fog.h"
#include "Source/D2Win/DC6.h"
#include "Source/D2Win/DC6Block.h"
#include "Source/Fog/Fog.h"
#include "Source/globals/globals.h"
#include "Source/D2Common/D2Common.h"
#include "Source/D2CMP/D2CMP.globals.h"
#include "Source/D2Headers/d2_platform.h"
#include "Source/D2Headers/D2Arch.h"

static_assert(sizeof(void*) != 4 || sizeof(::TCELENTRY) == 0x24, "SMemAlloc(sizeof(TCELENTRY)): the 32-bit layout must be the 0x24 bytes 1.14d allocates");

#define DEFAULT_SECURITY_COOKIE 0xBB40E64E

#ifndef D2_ALLOC_AT
#define D2_ALLOC_AT(size, szFile, nLine) Fog::Memory::AllocClientMemory((size), (szFile), (nLine), 0)
#endif

#ifndef D2_FREE_AT
#define D2_FREE_AT(p, szFile, nLine) Fog::Memory::FreeClientMemory((p), (szFile), (nLine), 0)
#endif


#ifndef RECON_FPTD_pfnTilecmpPixelCallback
#define RECON_FPTD_pfnTilecmpPixelCallback
typedef void (__stdcall *pfnTilecmpPixelCallback)(uint32_t dwPixel);
#endif
#ifndef RECON_FPTD_pfnCelPixelDataFree
#define RECON_FPTD_pfnCelPixelDataFree
typedef void (__fastcall *pfnCelPixelDataFree)(int * pPixelData);
#endif
#ifndef RECON_FPTD_pfnLruFreeEntry
#define RECON_FPTD_pfnLruFreeEntry
typedef void (__fastcall *pfnLruFreeEntry)(void * pEntry);
#endif

static fpCelDrawFrameByFormat gaaCelDrawFuncTable[2] = { &D2CMP::SRC::FastCmp::FASTCMP_DecompressRLEDispatcher, nullptr }; D2_STATIC_GUARD(gaaCelDrawFuncTable, "gaaCelDrawFuncTable");
static uint32_t gaCelCmpDirectionLookupByDirectionAndFrame[512] = {
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x1,
    0x1,
    0x1,
    0x1,
    0x1,
    0x1,
    0x1,
    0x1,
    0x1,
    0x1,
    0x1,
    0x1,
    0x1,
    0x1,
    0x1,
    0x1,
    0x2,
    0x2,
    0x2,
    0x2,
    0x2,
    0x2,
    0x2,
    0x2,
    0x2,
    0x2,
    0x2,
    0x2,
    0x2,
    0x2,
    0x2,
    0x2,
    0x3,
    0x3,
    0x3,
    0x3,
    0x3,
    0x3,
    0x3,
    0x3,
    0x3,
    0x3,
    0x3,
    0x3,
    0x3,
    0x3,
    0x3,
    0x3,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x4,
    0x4,
    0x4,
    0x4,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x5,
    0x5,
    0x5,
    0x5,
    0x5,
    0x5,
    0x5,
    0x5,
    0x1,
    0x1,
    0x1,
    0x1,
    0x1,
    0x1,
    0x1,
    0x1,
    0x6,
    0x6,
    0x6,
    0x6,
    0x6,
    0x6,
    0x6,
    0x6,
    0x2,
    0x2,
    0x2,
    0x2,
    0x2,
    0x2,
    0x2,
    0x2,
    0x7,
    0x7,
    0x7,
    0x7,
    0x7,
    0x7,
    0x7,
    0x7,
    0x3,
    0x3,
    0x3,
    0x3,
    0x3,
    0x3,
    0x3,
    0x3,
    0x4,
    0x4,
    0x4,
    0x4,
    0x4,
    0x4,
    0x8,
    0x8,
    0x8,
    0x8,
    0x0,
    0x0,
    0x0,
    0x0,
    0x9,
    0x9,
    0x9,
    0x9,
    0x5,
    0x5,
    0x5,
    0x5,
    0xa,
    0xa,
    0xa,
    0xa,
    0x1,
    0x1,
    0x1,
    0x1,
    0xb,
    0xb,
    0xb,
    0xb,
    0x6,
    0x6,
    0x6,
    0x6,
    0xc,
    0xc,
    0xc,
    0xc,
    0x2,
    0x2,
    0x2,
    0x2,
    0xd,
    0xd,
    0xd,
    0xd,
    0x7,
    0x7,
    0x7,
    0x7,
    0xe,
    0xe,
    0xe,
    0xe,
    0x3,
    0x3,
    0x3,
    0x3,
    0xf,
    0xf,
    0xf,
    0xf,
    0x4,
    0x4,
    0x4,
    0x10,
    0x10,
    0x8,
    0x8,
    0x11,
    0x11,
    0x0,
    0x0,
    0x12,
    0x12,
    0x9,
    0x9,
    0x13,
    0x13,
    0x5,
    0x5,
    0x14,
    0x14,
    0xa,
    0xa,
    0x15,
    0x15,
    0x1,
    0x1,
    0x16,
    0x16,
    0xb,
    0xb,
    0x17,
    0x17,
    0x6,
    0x6,
    0x18,
    0x18,
    0xc,
    0xc,
    0x19,
    0x19,
    0x2,
    0x2,
    0x1a,
    0x1a,
    0xd,
    0xd,
    0x1b,
    0x1b,
    0x7,
    0x7,
    0x1c,
    0x1c,
    0xe,
    0xe,
    0x1d,
    0x1d,
    0x3,
    0x3,
    0x1e,
    0x1e,
    0xf,
    0xf,
    0x1f,
    0x1f,
    0x4,
    0x4,
    0x20,
    0x10,
    0x21,
    0x8,
    0x22,
    0x11,
    0x23,
    0x0,
    0x24,
    0x12,
    0x25,
    0x9,
    0x26,
    0x13,
    0x27,
    0x5,
    0x28,
    0x14,
    0x29,
    0xa,
    0x2a,
    0x15,
    0x2b,
    0x1,
    0x2c,
    0x16,
    0x2d,
    0xb,
    0x2e,
    0x17,
    0x2f,
    0x6,
    0x30,
    0x18,
    0x31,
    0xc,
    0x32,
    0x19,
    0x33,
    0x2,
    0x34,
    0x1a,
    0x35,
    0xd,
    0x36,
    0x1b,
    0x37,
    0x7,
    0x38,
    0x1c,
    0x39,
    0xe,
    0x3a,
    0x1d,
    0x3b,
    0x3,
    0x3c,
    0x1e,
    0x3d,
    0xf,
    0x3e,
    0x1f,
    0x3f
}; D2_STATIC_GUARD(gaCelCmpDirectionLookupByDirectionAndFrame, "gaCelCmpDirectionLookupByDirectionAndFrame");
static pfnCelPixelDataFree gpCelPixelDataFreeCallback = (pfnCelPixelDataFree)0; D2_STATIC_GUARD(gpCelPixelDataFreeCallback, "gpCelPixelDataFreeCallback");
static LONG lpAddend_008f03e4 = 0; D2_STATIC_GUARD(lpAddend_008f03e4, "lpAddend_008f03e4");

namespace D2CMP::SRC::CelCmp {

uint32_t __stdcall CELCMP_GetDirectionFrameTableIndex(int32_t nFrameIndex, uint32_t dwDirectionMask) {
    int32_t nDirectionIndex = Fog::Src::MiscUtil::D2MEM_FindLowestSetBit(dwDirectionMask);
    return gaCelCmpDirectionLookupByDirectionAndFrame[nDirectionIndex * 0x40 + nFrameIndex];
}

uint32_t __stdcall CELCMP_GetPaletteShiftValue(uint32_t nPaletteIndex, uint32_t nBitsPerPixel, int32_t nSrcBitsPerPixel, int32_t bIsHigherPalette) {
    // Static local variables (originally global data)
    static uint8_t gaCelCmpPaletteShift4To8bppLow[8] = { 0x1, 0x1, 0x3, 0x3, 0x5, 0x5, 0x7, 0x7 }; D2_STATIC_GUARD(gaCelCmpPaletteShift4To8bppLow, "D2CMP::SRC::CelCmp::CELCMP_GetPaletteShiftValue::gaCelCmpPaletteShift4To8bppLow");
    static uint8_t gaCelCmpPaletteShift8To16bppLow[16] = {
    0x0,
    0x0,
    0x2,
    0x2,
    0x4,
    0x4,
    0x6,
    0x6,
    0x8,
    0x8,
    0xa,
    0xa,
    0xc,
    0xc,
    0xe,
    0xe
}; D2_STATIC_GUARD(gaCelCmpPaletteShift8To16bppLow, "D2CMP::SRC::CelCmp::CELCMP_GetPaletteShiftValue::gaCelCmpPaletteShift8To16bppLow");
    static uint8_t gaCelCmpPaletteShift4To8bppHigh[8] = { 0x3, 0x3, 0x5, 0x5, 0x7, 0x7, 0x1, 0x1 }; D2_STATIC_GUARD(gaCelCmpPaletteShift4To8bppHigh, "D2CMP::SRC::CelCmp::CELCMP_GetPaletteShiftValue::gaCelCmpPaletteShift4To8bppHigh");
    static uint8_t gaCelCmpPaletteShift8To16bppHigh[16] = {
    0x2,
    0x2,
    0x4,
    0x4,
    0x6,
    0x6,
    0x8,
    0x8,
    0xa,
    0xa,
    0xc,
    0xc,
    0xe,
    0xe,
    0x0,
    0x0
}; D2_STATIC_GUARD(gaCelCmpPaletteShift8To16bppHigh, "D2CMP::SRC::CelCmp::CELCMP_GetPaletteShiftValue::gaCelCmpPaletteShift8To16bppHigh");

    if (nPaletteIndex >= nBitsPerPixel) {
      Fog::Src::ErrorManager::ERROR_UnrecoverableInternalError_Halt("", Fog::Src::ErrorManager::GetInstructionPointer(), 0x1a0);
      exit(-1);
    }
    if (nBitsPerPixel == 8) {
      if (nSrcBitsPerPixel == 4) {
        if (bIsHigherPalette) {
          return (uint32_t)gaCelCmpPaletteShift4To8bppHigh[nPaletteIndex];
        }

        return (uint32_t)gaCelCmpPaletteShift4To8bppLow[nPaletteIndex];
      }
    } else if (nBitsPerPixel == 0x10 && nSrcBitsPerPixel == 8) {
      if (bIsHigherPalette) {
        return (uint32_t)gaCelCmpPaletteShift8To16bppHigh[nPaletteIndex];
      }

      return (uint32_t)gaCelCmpPaletteShift8To16bppLow[nPaletteIndex];
    }

    return 0;
}

BOOL __stdcall CELCMP_CanConvertFormat(int32_t nSrcFormat, int32_t nDstFormat) {
    if (nSrcFormat != 4 && nSrcFormat == 8 && nDstFormat == 0x10) {
      return 1;
    }

    return 0;
}

uint32_t __stdcall CELCMP_GetFrameDecodeHandlerReverse(uint32_t nGameDirection, uint32_t nLevelOfRotation) {
    // Static local variables (originally global data)
    static uint32_t gdwCelCmpCompressionBuffer[512] = {
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x1,
    0x1,
    0x1,
    0x1,
    0x1,
    0x1,
    0x1,
    0x1,
    0x1,
    0x1,
    0x1,
    0x1,
    0x1,
    0x1,
    0x1,
    0x1,
    0x1,
    0x1,
    0x1,
    0x1,
    0x1,
    0x1,
    0x1,
    0x1,
    0x1,
    0x1,
    0x1,
    0x1,
    0x1,
    0x1,
    0x1,
    0x1,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x1,
    0x1,
    0x1,
    0x1,
    0x1,
    0x1,
    0x1,
    0x1,
    0x1,
    0x1,
    0x1,
    0x1,
    0x1,
    0x1,
    0x1,
    0x1,
    0x2,
    0x2,
    0x2,
    0x2,
    0x2,
    0x2,
    0x2,
    0x2,
    0x2,
    0x2,
    0x2,
    0x2,
    0x2,
    0x2,
    0x2,
    0x2,
    0x3,
    0x3,
    0x3,
    0x3,
    0x3,
    0x3,
    0x3,
    0x3,
    0x3,
    0x3,
    0x3,
    0x3,
    0x3,
    0x3,
    0x3,
    0x3,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x1,
    0x1,
    0x1,
    0x1,
    0x1,
    0x1,
    0x1,
    0x1,
    0x2,
    0x2,
    0x2,
    0x2,
    0x2,
    0x2,
    0x2,
    0x2,
    0x3,
    0x3,
    0x3,
    0x3,
    0x3,
    0x3,
    0x3,
    0x3,
    0x4,
    0x4,
    0x4,
    0x4,
    0x4,
    0x4,
    0x4,
    0x4,
    0x5,
    0x5,
    0x5,
    0x5,
    0x5,
    0x5,
    0x5,
    0x5,
    0x6,
    0x6,
    0x6,
    0x6,
    0x6,
    0x6,
    0x6,
    0x6,
    0x7,
    0x7,
    0x7,
    0x7,
    0x7,
    0x7,
    0x7,
    0x7,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x1,
    0x1,
    0x1,
    0x1,
    0x2,
    0x2,
    0x2,
    0x2,
    0x3,
    0x3,
    0x3,
    0x3,
    0x4,
    0x4,
    0x4,
    0x4,
    0x5,
    0x5,
    0x5,
    0x5,
    0x6,
    0x6,
    0x6,
    0x6,
    0x7,
    0x7,
    0x7,
    0x7,
    0x8,
    0x8,
    0x8,
    0x8,
    0x9,
    0x9,
    0x9,
    0x9,
    0xa,
    0xa,
    0xa,
    0xa,
    0xb,
    0xb,
    0xb,
    0xb,
    0xc,
    0xc,
    0xc,
    0xc,
    0xd,
    0xd,
    0xd,
    0xd,
    0xe,
    0xe,
    0xe,
    0xe,
    0xf,
    0xf,
    0xf,
    0xf,
    0x0,
    0x0,
    0x0,
    0x1,
    0x1,
    0x2,
    0x2,
    0x3,
    0x3,
    0x4,
    0x4,
    0x5,
    0x5,
    0x6,
    0x6,
    0x7,
    0x7,
    0x8,
    0x8,
    0x9,
    0x9,
    0xa,
    0xa,
    0xb,
    0xb,
    0xc,
    0xc,
    0xd,
    0xd,
    0xe,
    0xe,
    0xf,
    0xf,
    0x10,
    0x10,
    0x11,
    0x11,
    0x12,
    0x12,
    0x13,
    0x13,
    0x14,
    0x14,
    0x15,
    0x15,
    0x16,
    0x16,
    0x17,
    0x17,
    0x18,
    0x18,
    0x19,
    0x19,
    0x1a,
    0x1a,
    0x1b,
    0x1b,
    0x1c,
    0x1c,
    0x1d,
    0x1d,
    0x1e,
    0x1e,
    0x1f,
    0x1f,
    0x0,
    0x0,
    0x1,
    0x2,
    0x3,
    0x4,
    0x5,
    0x6,
    0x7,
    0x8,
    0x9,
    0xa,
    0xb,
    0xc,
    0xd,
    0xe,
    0xf,
    0x10,
    0x11,
    0x12,
    0x13,
    0x14,
    0x15,
    0x16,
    0x17,
    0x18,
    0x19,
    0x1a,
    0x1b,
    0x1c,
    0x1d,
    0x1e,
    0x1f,
    0x20,
    0x21,
    0x22,
    0x23,
    0x24,
    0x25,
    0x26,
    0x27,
    0x28,
    0x29,
    0x2a,
    0x2b,
    0x2c,
    0x2d,
    0x2e,
    0x2f,
    0x30,
    0x31,
    0x32,
    0x33,
    0x34,
    0x35,
    0x36,
    0x37,
    0x38,
    0x39,
    0x3a,
    0x3b,
    0x3c,
    0x3d,
    0x3e,
    0x3f
}; D2_STATIC_GUARD(gdwCelCmpCompressionBuffer, "D2CMP::SRC::CelCmp::CELCMP_GetFrameDecodeHandlerReverse::gdwCelCmpCompressionBuffer");

    int32_t nErrorLine;
    if (!(nGameDirection < 0x40)) {
      Fog::Src::ErrorManager::ERROR_UnrecoverableInternalError_Halt("", Fog::Src::ErrorManager::GetInstructionPointer(), 0x1ec);
      exit(-1);
    }

    {
      uint32_t nDirLowestBit;
      nDirLowestBit = Fog::Src::MiscUtil::D2MEM_FindLowestSetBit(nLevelOfRotation);
      if (!(nDirLowestBit < 8)) {
        Fog::Src::ErrorManager::ERROR_UnrecoverableInternalError_Halt("", Fog::Src::ErrorManager::GetInstructionPointer(), 0x1ed);
        exit(-1);
      }

      uint32_t nDirLowestBit2 = nLevelOfRotation >> 3 & 0x11111111;
      if (((nLevelOfRotation - (nLevelOfRotation >> 1 & 0x77777777) - (nLevelOfRotation >> 2 & 0x33333333) - nDirLowestBit2 >> 4) - (nLevelOfRotation >> 1 & 0x77777777) - (nLevelOfRotation >> 2 & 0x33333333) - nDirLowestBit2 + nLevelOfRotation & 0xf0f0f0f) % 0xff != 1) {
        Fog::Src::ErrorManager::ERROR_UnrecoverableInternalError_Halt("", Fog::Src::ErrorManager::GetInstructionPointer(), 0x1ee);
        exit(-1);
      }

      nErrorLine = Fog::Src::MiscUtil::D2MEM_FindLowestSetBit(nLevelOfRotation);
      return gdwCelCmpCompressionBuffer[nErrorLine * 0x40 + nGameDirection];
    }
}

// A DC6 file is a 0x18-byte header, nDirections * nFrames 32-bit file offsets of the frame blocks,
// and per frame a 0x20-byte block header, nLength bytes of RLE data and a 3-byte terminator. The
// 32-bit build relocates the offsets in place and keeps each frame's renderer record in the block's
// +0x18 field. On 64-bit the offset table, that field and the header's nTerm/pRawData slot are
// pointer-sized, so the image is copied into a native one.
#if D2_ARCH_X86
static_assert(sizeof(DC6Block) == 0x20, "DC6Block: DC6 frame blocks are used in place, so the header must be the 0x20 bytes on disk");
static_assert(sizeof(DC6) == 0x18, "DC6: the header is used in place, so it must be the 0x18 bytes on disk");
#elif D2_ARCH_X64 || D2_ARCH_ARM64
#define DC6_FILE_HEADER_SIZE 0x18      // nVersion .. nFrames
#define DC6_FILE_NTERM 0x0c            // char nTerm[4]; the native header widens this slot to hold pRawData
#define DC6_FILE_NDIRECTIONS 0x10      // int nDirections
#define DC6_FILE_NFRAMES 0x14          // int nFrames
#define DC6_FILE_BLOCK_NLENGTH 0x1c    // int nLength in a file block header
#define DC6_FILE_BLOCK_DATA 0x20       // RLE data after the file block header
#define DC6_FILE_BLOCK_TERMINATOR 3    // bytes after each frame's RLE data
static_assert(offsetof(DC6, nTerm) == DC6_FILE_NTERM, "DC6: the fields before nTerm keep their on-disk offsets");
static_assert(offsetof(DC6Block, nNextBlock) == 0x18, "DC6Block: the fields before nNextBlock keep their on-disk offsets");

// Copies the DC6 file image pFile into one native allocation (header, pointer table, native blocks)
// and frees the image. Each block's nNextBlock starts 0.
static DC6 * CELCMP_WidenDC6(DC6 * pFile) {
    const uint8_t* pImage = (const uint8_t*)pFile;
    const int32_t* pFileOffsets = (const int32_t*)(pImage + DC6_FILE_HEADER_SIZE);
    int32_t nDirections = *(const int32_t*)(pImage + DC6_FILE_NDIRECTIONS);
    int32_t nFrames = *(const int32_t*)(pImage + DC6_FILE_NFRAMES);
    uint32_t nBlocks = (uint32_t)(nDirections * nFrames);
    size_t nAllocSize = sizeof(DC6) + (size_t)nBlocks * sizeof(DC6Block*);
    for (uint32_t i = 0; i < nBlocks; i++) {
      int32_t nLength = *(const int32_t*)(pImage + pFileOffsets[i] + DC6_FILE_BLOCK_NLENGTH);
      nAllocSize += sizeof(DC6Block) + (size_t)nLength + DC6_FILE_BLOCK_TERMINATOR;
    }

    DC6* pNative = (DC6*)D2_ALLOC_AT(nAllocSize, ".\\SRC\\CelCmp.cpp", __LINE__);
    if (!pNative) {
      Fog::Src::ErrorManager::ERROR_UnrecoverableInternalError_Halt("", Fog::Src::ErrorManager::GetInstructionPointer(), __LINE__);
      exit(-1);
    }

    pNative->nVersion = pFile->nVersion;
    pNative->nFlags = pFile->nFlags;
    pNative->nFormat = pFile->nFormat;
    pNative->pRawData = nullptr;
    memcpy(pNative->nTerm, pImage + DC6_FILE_NTERM, sizeof(pNative->nTerm));
    pNative->nDirections = nDirections;
    pNative->nFrames = nFrames;
    uint8_t* pCursor = (uint8_t*)&pNative->pBlocks[nBlocks];
    for (uint32_t i = 0; i < nBlocks; i++) {
      const uint8_t* pSrc = pImage + pFileOffsets[i];
      DC6Block* pBlock = (DC6Block*)pCursor;
      int32_t nLength = *(const int32_t*)(pSrc + DC6_FILE_BLOCK_NLENGTH);
      memcpy(pBlock, pSrc, offsetof(DC6Block, nNextBlock));
      pBlock->nNextBlock = 0;
      pBlock->nLength = nLength;
      memcpy(pBlock->data, pSrc + DC6_FILE_BLOCK_DATA, (size_t)nLength + DC6_FILE_BLOCK_TERMINATOR);
      pNative->pBlocks[i] = pBlock;
      pCursor += sizeof(DC6Block) + (size_t)nLength + DC6_FILE_BLOCK_TERMINATOR;
    }

    D2_FREE_AT(pFile, ".\\SRC\\CelCmp.cpp", __LINE__);
    return pNative;
}
#endif

void __stdcall CELCMP_FixupPointersAndPrepare(DC6 * pDC6, DC6 * * ppDC6Out, char * szFile, int32_t nLine, int32_t nExpectedFormat, char * szName) {
    void* nErrorAddr;
    if (!pDC6) {
      return;
    }

    uint32_t nFrameIndex = pDC6->nFlags;
    if (!(nFrameIndex & 1)) {
      Fog::Src::ErrorManager::ERROR_UnrecoverableInternalError_Halt("", Fog::Src::ErrorManager::GetInstructionPointer(), 0x396);
      exit(-1);
    }
    if (nExpectedFormat == -1) {
      if (pDC6->nVersion != 6) {
        Fog::Src::ErrorManager::ERROR_UnrecoverableInternalError_Halt("", Fog::Src::ErrorManager::GetInstructionPointer(), 0x399);
        exit(-1);
      }
    } else if (pDC6->nVersion != nExpectedFormat) {
      Fog::Src::ErrorManager::ERROR_UnrecoverableInternalError_Halt("", Fog::Src::ErrorManager::GetInstructionPointer(), 0x39b);
      exit(-1);
    }
    if (nFrameIndex & 2) {
      return;
    }

#if D2_ARCH_X64 || D2_ARCH_ARM64
    pDC6 = CELCMP_WidenDC6(pDC6);
#endif
    size_t nAllocSize = pDC6->nDirections * pDC6->nFrames * sizeof(D2GfxCellNodeStrc);
    pDC6->nFlags = nFrameIndex | 2;
    nErrorAddr = D2_ALLOC_AT(nAllocSize, ".\\SRC\\CelCmp.cpp", 0x3a6);
    memset(nErrorAddr, 0, nAllocSize);
    nFrameIndex = 0;
#if D2_ARCH_X86
    if ((uint32_t)(pDC6->nDirections * pDC6->nFrames) > 0) {
      // The frame table holds 32-bit file offsets from the header; relocate them in place.
      DC6* pFrameIter;
      D2GfxCellNodeStrc* pBlock = (D2GfxCellNodeStrc*)nErrorAddr;
      pFrameIter = pDC6 + 1;
      do {
        pFrameIter->nVersion = (int)(pDC6->nTerm + (pFrameIter->nVersion - 0xc));
        ((DC6Block*)pFrameIter->nVersion)->nNextBlock = (intptr_t)pBlock;
        nFrameIndex++;
        pBlock++;
        pFrameIter = (DC6*)&pFrameIter->nFlags;
      } while (nFrameIndex < (uint32_t)(pDC6->nDirections * pDC6->nFrames));
    }
#elif D2_ARCH_X64 || D2_ARCH_ARM64
    for (; nFrameIndex < (uint32_t)(pDC6->nDirections * pDC6->nFrames); nFrameIndex++) {
      pDC6->pBlocks[nFrameIndex]->nNextBlock = (intptr_t)((D2GfxCellNodeStrc*)nErrorAddr + nFrameIndex);
    }
#endif

    *ppDC6Out = pDC6;
}

void __stdcall CELCMP_DrawCelFrame(D2GfxDataStrc * pGfxData, int32_t nDrawX, int32_t nDrawY, int32_t nClipLeft, int32_t nClipRight, BYTE * pDstBits, int32_t nDstHeight, uint32_t nDstPitch, BYTE * pRenderArg1, BYTE * pRenderArg2, BYTE * pPalette) {
    DC6* pDC6 = pGfxData->pDC6;
    if (pDC6) {
      if (pDC6->nVersion != 6) {
        Fog::Src::ErrorManager::ERROR_UnrecoverableInternalError_Halt("", Fog::Src::ErrorManager::GetInstructionPointer(), 0x452);
        exit(-1);
      }
      if (pDC6->nFlags & 4) {
        Fog::Src::ErrorManager::ERROR_UnrecoverableInternalError_Halt("", Fog::Src::ErrorManager::GetInstructionPointer(), 0x453);
        exit(-1);
      }
    }
    if (!pDstBits) {
      Fog::Src::ErrorManager::ERROR_UnrecoverableInternalError_Halt("", Fog::Src::ErrorManager::GetInstructionPointer(), 0x456);
      exit(-1);
    }

    DC6Block* pBlock = pGfxData->pDC6Block;
    if (!pBlock) {
      Fog::Src::ErrorManager::ERROR_UnrecoverableInternalError_Halt("", Fog::Src::ErrorManager::GetInstructionPointer(), 0x459);
      exit(-1);
    }

    nDrawY += pBlock->nOffsetY;
    nDrawX += pBlock->nOffsetX;
    int nHeight = pBlock->nHeight;
    int nSkippedRows = 0;
    if (nDrawY - nHeight < 0) {
      nHeight = nDrawY + 1;
    }
    if (nHeight <= 0) {
      return;
    }
    if (nDrawY >= nDstHeight) {
      nSkippedRows = nDrawY - nDstHeight + 1;
      nHeight -= nSkippedRows;
      if (nHeight <= 0) {
        return;
      }

      nDrawY = nDstHeight - 1;
    }
    if (!nClipLeft && !nClipRight && (nDrawX < 0 || nDrawY < 0)) {
      return;
    }

    BYTE* pDst = pDstBits + (int32_t)(nDrawY * nDstPitch + nDrawX);
    int nFormat = 0;
    if (pDC6) {
      nFormat = pDC6->nFormat;
    }
    fpCelDrawFrameByFormat pfnDraw = gaaCelDrawFuncTable[nFormat];
    if (!pfnDraw) {
      Fog::Src::ErrorManager::ERROR_UnrecoverableInternalError_Halt("", Fog::Src::ErrorManager::GetInstructionPointer(), 0x481);
      exit(-1);
    }

    pfnDraw((uint8_t*)pBlock, pDst, nDrawX, nClipLeft, nClipRight, nDstPitch, nSkippedRows, nHeight, pRenderArg1, pRenderArg2, pPalette);
}

void __stdcall CELCMP_DrawCelFrameFromGfxData(D2GfxDataStrc * pGfxData, int32_t nDrawX, int32_t nDrawY, int32_t nClipLeft, int32_t nClipRight, BYTE * pDstBits, int32_t nViewportHeight, uint32_t nDstPitch, uint8_t * pLookupTable1, uint8_t * pBlendTable, int32_t nClipTop, int32_t nClipBottom, uint8_t * pLookupTable2) {
    DC6* pDC6 = pGfxData->pDC6;
    if (pDC6) {
      if (pDC6->nVersion != 6) {
        Fog::Src::ErrorManager::ERROR_UnrecoverableInternalError_Halt("", Fog::Src::ErrorManager::GetInstructionPointer(), 0x4c6);
        exit(-1);
      }
      if (pDC6->nFlags & 4) {
        Fog::Src::ErrorManager::ERROR_UnrecoverableInternalError_Halt("", Fog::Src::ErrorManager::GetInstructionPointer(), 0x4c7);
        exit(-1);
      }
    }
    if (!pDstBits) {
      Fog::Src::ErrorManager::ERROR_UnrecoverableInternalError_Halt("", Fog::Src::ErrorManager::GetInstructionPointer(), 0x4ca);
      exit(-1);
    }

    DC6Block* pBlock = pGfxData->pDC6Block;
    if (!pBlock) {
      Fog::Src::ErrorManager::ERROR_UnrecoverableInternalError_Halt("", Fog::Src::ErrorManager::GetInstructionPointer(), 0x4cd);
      exit(-1);
    }

    nDrawY += pBlock->nOffsetY;
    int nClampedBottom = nDrawY - nClipTop;
    nDrawX += pBlock->nOffsetX;
    int nClampedTop = nClampedBottom - nClipBottom;
    if (nClampedBottom < 0 || nClampedTop >= nViewportHeight) {
      return;
    }
    if (nClampedTop < 0) {
      nClampedTop = 0;
    }
    if (nClampedBottom >= nViewportHeight) {
      nClampedBottom = nViewportHeight - 1;
    }
    int nHeight = nClampedBottom - nClampedTop;
    if (!nHeight) {
      return;
    }

    fpCelDrawFrameByFormat pfnDraw = gaaCelDrawFuncTable[pDC6->nFormat];
    if (!pfnDraw) {
      Fog::Src::ErrorManager::ERROR_UnrecoverableInternalError_Halt("", Fog::Src::ErrorManager::GetInstructionPointer(), 0x4e9);
      exit(-1);
    }

    pfnDraw((uint8_t*)pBlock, pDstBits + (nClampedBottom * nDstPitch + nDrawX), nDrawX, nClipLeft, nClipRight, nDstPitch, nDrawY - nClampedBottom, nHeight, pLookupTable1, pBlendTable, pLookupTable2);
}

void __stdcall CELCMP_DrawCelFrameCentered(D2GfxDataStrc * pGfxData, int32_t nDrawX, int32_t nDrawY, int32_t nClipLeft, int32_t nClipRight, BYTE * pDstBits, int32_t nDstHeight, int32_t nDstPitch, BYTE * pBlendTable, uint8_t byBlendColor) {
    int nClipRows;
    uint32_t nRowsToRender;
    DC6Block* pFrameBlock;
    DC6* pDVar1 = pGfxData->pDC6;
    if (pDVar1) {
      if (pDVar1->nVersion != 6) {
        Fog::Src::ErrorManager::ERROR_UnrecoverableInternalError_Halt("", Fog::Src::ErrorManager::GetInstructionPointer(), 0x50d);
        exit(-1);
      }
      if (pDVar1->nFlags & 4) {
        Fog::Src::ErrorManager::ERROR_UnrecoverableInternalError_Halt("", Fog::Src::ErrorManager::GetInstructionPointer(), 0x50e);
        exit(-1);
      }
    }
    if (!pDstBits) {
      Fog::Src::ErrorManager::ERROR_UnrecoverableInternalError_Halt("", Fog::Src::ErrorManager::GetInstructionPointer(), 0x511);
      exit(-1);
    } else {
      int nCenteredY;
      pFrameBlock = pGfxData->pDC6Block;
      if (!pFrameBlock) {
        Fog::Src::ErrorManager::ERROR_UnrecoverableInternalError_Halt("", Fog::Src::ErrorManager::GetInstructionPointer(), 0x514);
        exit(-1);
      }

      nCenteredY = pFrameBlock->nOffsetY / 2;
      nDrawX += pFrameBlock->nOffsetX + nCenteredY;
      nDrawY += nCenteredY;
      nRowsToRender = (uint32_t)pFrameBlock->nHeight >> 1;
      nClipRows = 0;
      if (nDrawY - pFrameBlock->nHeight / 2 < 0) {
        nRowsToRender = nDrawY + 1;
      }
      if ((int)nRowsToRender <= 0) {
        return;
      }
      if (nDrawY >= nDstHeight) {
        nClipRows = nDrawY - nDstHeight + 1;
        nRowsToRender -= nClipRows;
        if ((int)nRowsToRender <= 0) {
          return;
        }

        nDrawY = nDstHeight - 1;
      }

      nDrawX -= nClipRows;
      FastCmp::FASTCMP_DecompressRLEWithAlpha(pFrameBlock, pDstBits + (int32_t)(nDrawY * nDstPitch + nDrawX), nDrawX, nClipLeft, nClipRight, nDstPitch, nClipRows, nRowsToRender, pBlendTable, byBlendColor);
      return;
    }
}

D2_INLINE uint32_t __stdcall CELCMP_ValidateGfxDataIndexInRange(D2GfxDataStrc * pGfxData) {
    DC6* pDC6 = pGfxData->pDC6;
    if (!pDC6) {
      return 0;
    }

    if (pDC6->nVersion != 6) {
      return 0;
    }

    if ((uint32_t)pGfxData->nDirection >= 0x40) {
      return 0;
    }

    if ((uint32_t)pGfxData->nFrameNumber > (uint32_t)pDC6->nFrames) {
      return 0;
    }

    return 1;
}

DC6Block * __stdcall CELCMP_GetDC6BlockFromGfxData(D2GfxDataStrc * pGfxData) {
    if (!pGfxData) {
      Fog::Src::ErrorManager::ERROR_UnrecoverableInternalError_Halt("", Fog::Src::ErrorManager::GetInstructionPointer(), 0x566);
      exit(-1);
    }

    if (!CELCMP_ValidateGfxDataIndexInRange(pGfxData)) {
      Fog::Src::ErrorManager::ERROR_UnrecoverableInternalError_Halt("", Fog::Src::ErrorManager::GetInstructionPointer(), 0x567);
      exit(-1);
    }

    DC6* pDC6 = pGfxData->pDC6;
    uint32_t nDirection = pGfxData->nDirection;
    uint32_t nDirections = pDC6->nDirections;
    int nDirectionIndex = gaCelCmpDirectionLookupByDirectionAndFrame[Fog::Src::MiscUtil::D2MEM_FindLowestSetBit(nDirections) * 0x40 + nDirection];
    return pDC6->pBlocks[nDirectionIndex * pDC6->nFrames + pGfxData->nFrameNumber];
}

int32_t __stdcall GetDC6Width(DC6Block * pDC6Block) {
    if (!pDC6Block) {
      Fog::Src::ErrorManager::ERROR_UnrecoverableInternalError_Halt("", Fog::Src::ErrorManager::GetInstructionPointer(), 0x57b);
      exit(-1);
    }

    return pDC6Block->nWidth;
}

int32_t __stdcall GetDC6Height(DC6Block * pDC6Block) {
    if (!pDC6Block) {
      Fog::Src::ErrorManager::ERROR_UnrecoverableInternalError_Halt("", Fog::Src::ErrorManager::GetInstructionPointer(), 0x589);
      exit(-1);
    }

    return pDC6Block->nHeight;
}

int32_t __stdcall GetDC6OffsetX(DC6Block * pDC6Block) {
    if (!pDC6Block) {
      Fog::Src::ErrorManager::ERROR_UnrecoverableInternalError_Halt("", Fog::Src::ErrorManager::GetInstructionPointer(), 0x597);
      exit(-1);
    }

    return pDC6Block->nOffsetX;
}

int32_t __stdcall GetDC6OffsetY(DC6Block * pDC6Block) {
    if (!pDC6Block) {
      Fog::Src::ErrorManager::ERROR_UnrecoverableInternalError_Halt("", Fog::Src::ErrorManager::GetInstructionPointer(), 0x5a5);
      exit(-1);
    }

    return pDC6Block->nOffsetY;
}

int32_t __stdcall IMAGE_GetFramesCount(DC6 * pDC6) {
    if (pDC6->nVersion != 6) {
      Fog::Src::ErrorManager::ERROR_UnrecoverableInternalError_Halt("", Fog::Src::ErrorManager::GetInstructionPointer(), 0x5d1);
      exit(-1);
    }

    return pDC6->nFrames;
}

void __stdcall CELCMP_SetPixelDataFreeCallback(pfnCelPixelDataFree pfnFreeCallback) {
    gpCelPixelDataFreeCallback = pfnFreeCallback;
}

pfnCelPixelDataFree __stdcall CELCMP_GetPixelDataFreeCallback() {
    return gpCelPixelDataFreeCallback;
}

BOOL __stdcall DeleteCellFile(DC6 * pDC6) {
    if (!pDC6) {
      return FALSE;
    }
    if (pDC6->nVersion != 6) {
      Fog::Src::ErrorManager::ERROR_UnrecoverableInternalError_Halt("", Fog::Src::ErrorManager::GetInstructionPointer(), 0x5f1);
      exit(-1);
    }

    void* pBackingPixels = reinterpret_cast<void*>(pDC6->pBlocks[0]->nNextBlock);
    DC6Block** ppBlock = pDC6->pBlocks;
    if (!pBackingPixels) {
      Fog::Src::ErrorManager::ERROR_UnrecoverableInternalError_Halt("", Fog::Src::ErrorManager::GetInstructionPointer(), 0x5f5);
      exit(-1);
    }

    uint32_t nFrameIndex = 0;
    if ((uint32_t)(pDC6->nFrames * pDC6->nDirections) > 0) {
      pfnCelPixelDataFree pfnFreeCallback = gpCelPixelDataFreeCallback;
      do {
        if (*ppBlock) {
          int* pPixelData = reinterpret_cast<int*>((*ppBlock)->nNextBlock);
          if (pPixelData) {
            if (pfnFreeCallback) {
              (*pfnFreeCallback)(pPixelData);
              pfnFreeCallback = gpCelPixelDataFreeCallback;
            }

            (*ppBlock)->nNextBlock = 0;
          }
        }

        nFrameIndex++;
        ++ppBlock;
      } while (nFrameIndex < (uint32_t)(pDC6->nFrames * pDC6->nDirections));
    }

    D2_FREE_AT(pBackingPixels, ".\\SRC\\CelCmp.cpp", 0x61d);
    return TRUE;
}

uint8_t * __stdcall CELCMP_GetDC6BlockPixelData(DC6Block * pDC6Block) {
    if (!pDC6Block) {
      Fog::Src::ErrorManager::ERROR_UnrecoverableInternalError_Halt("", Fog::Src::ErrorManager::GetInstructionPointer(), 0x62a);
      exit(-1);
    }

    return (uint8_t*)pDC6Block->nNextBlock;
}

void __stdcall GFX_SetSpriteCacheFreeCallback(pfnLruFreeEntry pfnFreeEntry) {
    SpriteCache::SPRITECACHE_SetFreeEntryCallback(pfnFreeEntry);
}

static void __stdcall BITSTREAM_InitWriter(uint32_t * pBitStream, int32_t nByteSize, D2CodecBitStateStrc * pBitState) {
    pBitState->pStreamStart = pBitStream;
    pBitState->pCurWord = pBitStream;
    pBitState->nReserved08 = nByteSize * 8;
    pBitState->nBitOffset = 0;
}

static void __fastcall BITSTREAM_CopyState(D2CodecBitStateStrc * dest, D2CodecBitStateStrc * src) {
    dest->pStreamStart = src->pStreamStart;
    dest->pCurWord = src->pCurWord;
    dest->nReserved08 = src->nReserved08;
    dest->nBitOffset = src->nBitOffset;
}

void __stdcall GFX_InitGlobalCriticalSection() {
    LONG nTmp = InterlockedIncrement(&lpAddend_008f03e4);
    if (nTmp != 1) {
      return;
    }

    /* LPCRITICAL_SECTION lpCriticalSection for InitializeCriticalSection */ InitializeCriticalSection(&lpCriticalSection_008f03cc);
}

void __stdcall GFX_DestroyGlobalCriticalSection() {
    LONG nTmp = InterlockedDecrement(&lpAddend_008f03e4);
    if (nTmp) {
      return;
    }

    /* LPCRITICAL_SECTION lpCriticalSection for DeleteCriticalSection */ DeleteCriticalSection(&lpCriticalSection_008f03cc);
}

// compiler-generated C++ EH handler; its frame is never registered with the OS
_EXCEPTION_DISPOSITION __GSHandlerCheck_EH_6ca286(EHExceptionRecord * pExceptionRecord, EHRegistrationNode * pRegistrationNode, _CONTEXT * pContext, void * pDispatcherContext) {
    return ExceptionContinueSearch;
}

void StaticInit_gCelCmpCacheHandler() {
    gCelCmpCacheHandler.TSHashTableReuse<::CELLIST, HASHKEY_NONE, 0>::Constructor();
    gCelCmpCacheHandler.nSequence = ~(uint32_t)(uintptr_t)&gCelCmpCacheHandler & 0xfffffff;
    gCelCmpCacheHandler.bWrapped = 0;
    gCelCmpCacheHandler.pVtable = (TSHashTable<::CELLIST, HASHKEY_NONE>::Vtable*)(void*)TSExportTableSync<::CELLIST, HCELLIST__*, HLOCKEDCELLIST__*, CCritSect, 0>::vftable;
    InitializeCriticalSection(&gCelCmpCacheHandler.tSync.m_critsect);
    atexit(StaticFini_gCelCmpCacheHandler);
}

void StaticFini_gCelCmpCacheHandler() {
    DeleteCriticalSection(&gCelCmpCacheHandler.tSync.m_critsect);
    gCelCmpCacheHandler.TSHashTableReuse<::CELLIST, HASHKEY_NONE, 0>::Destructor();
}

static void * keep_0060b140 = (0 ? (BITSTREAM_InitWriter(*(uint32_t * *)0, *(int32_t *)0, *(D2CodecBitStateStrc * *)0), (void *)0) : (void *)0);
static void * keep_0060b160 = (0 ? (BITSTREAM_CopyState(*(D2CodecBitStateStrc * *)0, *(D2CodecBitStateStrc * *)0), (void *)0) : (void *)0);

} // namespace D2CMP::SRC::CelCmp