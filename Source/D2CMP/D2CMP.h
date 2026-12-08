// Public interface of D2CMP: what other modules of the tree use from it - the functions
// and globals they reference and the types they reach. Ours, not original: the original
// public headers are not in the evidence.

#pragma once
#if defined(D2_MODULE_LIBRARIES) && defined(D2_MODULE_STRICT) && !defined(D2_GATE_FROM_ROOT) && !defined(D2_SEES_D2CMP)
#error "D2CMP header included by a module that may not use D2CMP (original DLL import graph; see module-gates.tsv)"
#endif

#include <cstdint>
#include <cstddef>
#include "Source/D2Headers/d2_platform.h"
#include "Source/D2CMP/D2GfxCellNodeStrc.h"

// Forward declarations
struct D2AsyncData_Line0x128;
struct D2CelCacheBlockStrc;
struct D2CelDecodeStateStrc;
struct D2GfxDataStrc;
struct D2LRUCacheNodeStrc;
struct D2PoolManagerStrc;
struct D2SpriteCacheEntryStrc;
struct D2TileCmpTileNodeStrc;
struct D2TileLibraryEntryStrc;
struct D2TileLibraryHashNodeStrc;
struct D2TileLibraryHashRefStrc;
struct D2TileLibraryHashStrc;
struct D2TileLibraryHeaderStrc;
struct DC6;
struct DC6Block;

#ifndef RECON_FPTD_pfnCelPixelDataFree
#define RECON_FPTD_pfnCelPixelDataFree
typedef void (__fastcall *pfnCelPixelDataFree)(int * pPixelData);
#endif
#ifndef RECON_FPTD_pfnLruFreeEntry
#define RECON_FPTD_pfnLruFreeEntry
typedef void (__fastcall *pfnLruFreeEntry)(void * pEntry);
#endif

// Data types
#include "Source/D2CMP/Src/SpriteCache.h"
#include "Source/D2CMP/Src/GfxHash.h"
#include "Source/D2CMP/Src/SpriteCache.h"
#include "Source/D2CMP/Src/Codec.h"
#include "Source/D2CMP/Src/Codec.h"
#include "Source/D2CMP/Src/Codec.h"
#include "Source/D2CMP/Src/GfxHash.h"
#include "Source/D2CMP/Src/SubTile.h"
#include "Source/D2CMP/Src/LRUCache.h"
#include "Source/D2CMP/Src/LRUCache.h"
#include "Source/D2CMP/Src/Tilecmp.h"
#include "Source/D2CMP/Src/SpriteCache.h"
#include "Source/D2CMP/Src/SpriteCache.h"
#include "Source/D2CMP/Src/Tilecmp.h"
#include "Source/D2CMP/Src/Tilecmp.h"
#include "Source/D2CMP/Src/FindTiles.h"
#include "Source/D2CMP/Src/FindTiles.h"
#include "Source/D2CMP/Src/TileProjects.h"
#include "Source/D2CMP/Src/TileProjects.h"
#include "Source/D2CMP/Src/TileProjects.h"

// Functions
namespace D2CMP::Draw {
uint8_t __stdcall D2GFX_FindNearestPaletteIndex(LPPALETTEENTRY pPallete, uint32_t nPaletteSize, int32_t nRed, int32_t nGreen, int32_t nBlue);
} // namespace D2CMP::Draw
namespace D2CMP::DUNGEON::Dungeon {
// Tail-calls TileProjects::Alloc (already int* returning) and passes its result straight through unmodified to RET.
int * __stdcall TILEPROJECT_AllocSlot(void * pTileProject, char * szFilename);
uint32_t __stdcall TILEPROJECT_LookupTilesInAllProjects(void * * ppProjects, int32_t nTileType, int32_t nTileSubType, int32_t nSubIndex, struct D2TileLibraryEntryStrc * * pnFoundTiles, uint32_t nMaxTiles);
int32_t __stdcall GetOrientation(struct D2TileLibraryEntryStrc * pTileLibraryEntry);
int32_t __stdcall GetIndex(struct D2TileLibraryEntryStrc * pTileLibraryEntry);
uint32_t __stdcall TILEPROJECT_GetTileCount(struct D2TileLibraryEntryStrc * pTileEntry);
int __stdcall TILEPROJECT_GetAnimatedTileDataPtr(struct D2TileLibraryEntryStrc * pTileLibraryEntry);
int32_t __stdcall GetSubIndex(struct D2TileLibraryEntryStrc * pTileLibraryEntry);
int __stdcall TILEPROJECT_GetRoofHeightIndex(struct D2TileLibraryEntryStrc * pTileLibraryEntry);
BYTE * __stdcall TILE_GetTileFlags(struct D2TileLibraryEntryStrc * pTileLibraryEntry);
} // namespace D2CMP::DUNGEON::Dungeon
namespace D2CMP::Pallete {
void __stdcall PALETTE_InitItemPalettes();
void __stdcall PALETTE_SetAct(int32_t nAct);
uint8_t * __stdcall PALETTE_GetItemPalette(int32_t nPaletteSet, int32_t nRow);
} // namespace D2CMP::Pallete
namespace D2CMP::SRC::CelCmp {
uint32_t __stdcall CELCMP_GetPaletteShiftValue(uint32_t nPaletteIndex, uint32_t nBitsPerPixel, int32_t nSrcBitsPerPixel, int32_t bIsHigherPalette);
uint32_t __stdcall CELCMP_GetFrameDecodeHandlerReverse(uint32_t nGameDirection, uint32_t nLevelOfRotation);
void __stdcall CELCMP_FixupPointersAndPrepare(struct DC6 * pDC6, struct DC6 * * ppDC6Out, char * szFile, int32_t nLine, int32_t nExpectedFormat, char * szName);
void __stdcall CELCMP_DrawCelFrame(struct D2GfxDataStrc * pGfxData, int32_t nDrawX, int32_t nDrawY, int32_t nClipLeft, int32_t nClipRight, BYTE * pDstBits, int32_t nDstHeight, uint32_t nDstPitch, BYTE * pRenderArg1, BYTE * pRenderArg2, BYTE * pPalette);
void __stdcall CELCMP_DrawCelFrameFromGfxData(struct D2GfxDataStrc * pGfxData, int32_t nDrawX, int32_t nDrawY, int32_t nClipLeft, int32_t nClipRight, BYTE * pDstBits, int32_t nViewportHeight, uint32_t nDstPitch, uint8_t * pLookupTable1, uint8_t * pBlendTable, int32_t nClipTop, int32_t nClipBottom, uint8_t * pLookupTable2);
void __stdcall CELCMP_DrawCelFrameCentered(struct D2GfxDataStrc * pGfxData, int32_t nDrawX, int32_t nDrawY, int32_t nClipLeft, int32_t nClipRight, BYTE * pDstBits, int32_t nDstHeight, int32_t nDstPitch, BYTE * pBlendTable, uint8_t byBlendColor);
// D2CMP exports with C linkage: under /EHsc VC8 then knows they cannot throw, so the spinner
// constructor (004bc340) gives its spilled DC6 pointer the EH this slot, as 1.14d does.
extern "C" struct DC6Block * __stdcall CELCMP_GetDC6BlockFromGfxData(struct D2GfxDataStrc * pGfxData);
extern "C" int32_t __stdcall GetDC6Width(struct DC6Block * pDC6Block);
extern "C" int32_t __stdcall GetDC6Height(struct DC6Block * pDC6Block);
int32_t __stdcall GetDC6OffsetX(struct DC6Block * pDC6Block);
int32_t __stdcall GetDC6OffsetY(struct DC6Block * pDC6Block);
int32_t __stdcall IMAGE_GetFramesCount(struct DC6 * pDC6);
void __stdcall CELCMP_SetPixelDataFreeCallback(pfnCelPixelDataFree pfnFreeCallback);
BOOL __stdcall DeleteCellFile(struct DC6 * pDC6);
uint8_t * __stdcall CELCMP_GetDC6BlockPixelData(struct DC6Block * pDC6Block);
void __stdcall GFX_SetSpriteCacheFreeCallback(pfnLruFreeEntry pfnFreeEntry);
} // namespace D2CMP::SRC::CelCmp
namespace D2CMP::SRC::FastCmp {
void __stdcall DRAW_DebugFillRect(uint8_t * nRowStart, int32_t nRowStride);
} // namespace D2CMP::SRC::FastCmp
namespace D2CMP::SRC::SpriteCache {
void __stdcall SPRITECACHE_Init(BOOL bFreeAll);
BOOL __stdcall SPRITECACHE_AllocEntry(struct D2TileLibraryEntryStrc * pTile, uint32_t dwFlags, uint32_t dwReserved);
void __stdcall SPRITECACHE_GetStats(size_t * pnSize, int * phHandle, ULONG_PTR * pnHitCount, uint32_t * pnUsedPercent);
void __stdcall SPRITECACHE_Lock();
void __stdcall SPRITECACHE_Unlock();
void __stdcall GFX_InitLRUCache(struct D2PoolManagerStrc * pMemory, uint32_t pPoolManager);
char * __stdcall IMAGE_ReturnImageExtension(int32_t bUseDcc);
void __stdcall SetCompressedDataGlobalAndSaveItToRegistry(BOOL bUseCompressedData);
uint32_t __stdcall SPRITECACHE_GetMemUsage();
uint32_t __stdcall SPRITECACHE_GetCacheSize();
int __stdcall CELDATACACHE_GetMemUsage();
uint32_t __stdcall CELDATACACHE_GetMemLimit();
// Counts the LRU cache blocks whose async load has not completed (ASYNCDATA_IsComplete == 0); halts on a block with no pAsyncData.
// It frees nothing, it only counts (returns nPendingCount).
uint32_t __stdcall SPRITECACHE_CountPendingLoads();
// TRUE when an LRU cache block keyed (eUnitType, nMode, nClassId) is still loading (ASYNCDATA_IsComplete == 0).
// It compares the block key at +0/+4/+8 and polls.
BOOL __stdcall SPRITECACHE_IsLoadPending(eD2UnitType eUnitType, int32_t nMode, int32_t nClassId);
// Frees the async request of every LRU cache block whose load is still pending and clears tDecode.pAsyncData.
// Completed blocks are left untouched.
void __stdcall SPRITECACHE_CancelPendingLoads();
// Initialises the sprite/CEL data cache. All four parameters are stack scalars, none a pointer: dwCacheBytes (0x800000) and dwUnitCacheBytes (0x7d000) are byte counts, the latter forwarded as a size to 00609020. dwAvailMemOverride, when 0, makes the function query system memory and apply SUB EAX,0xb00000 / CMP EAX,0x4000000. Typed as pointers, the 0x800000 byte count was emitted as a pointer into whatever object happened to contain that address.
void __stdcall GFX_InitCelDataCache(struct D2PoolManagerStrc * nFlags, uint32_t dwCacheBytes, uint32_t dwUnitCacheBytes, uint32_t dwAvailMemOverride);
void __stdcall SPRITECACHE_Shutdown(int32_t bReleaseMemory);
int __stdcall SPRITECACHE_GetOrLoadSprite(struct D2GfxDataStrc * pGfxData, int32_t bCheckOnly, int32_t bLoadAsCel);
// Server sprite precache sync. GuardStack tail confirms BOOL return: GuardStack(1) on two early-out success paths, GuardStack(nLoadResult) on the cache-and-load path, GuardStack(0) on failure.
BOOL __stdcall SPRITECACHE_PrecacheSpriteSync(struct D2GfxDataStrc * pGfxData);
} // namespace D2CMP::SRC::SpriteCache
namespace D2CMP::SRC::TileProjects {
// @sourcefile .\SRC\TileProjects.cpp
struct D2TileLibraryHeaderStrc * __stdcall Alloc(struct D2TileLibraryHashStrc * * ppHash, char * szFilename);
} // namespace D2CMP::SRC::TileProjects
