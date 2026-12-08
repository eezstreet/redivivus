#include "Source/D2CMP/D2CMPRoot.h"
#include "Source/D2CMP/Src/CelCmp/CELLIST.h"
#include "Source/D2CMP/Src/CelDataHash.h"
#include "Source/D2CMP/Src/LRUCache.h"
#include "Source/D2Common/D2TileLibraryEntryStrc.h"
#include "Source/Fog/Fog.h"
#include "Source/D2CMP/D2CMP.globals.h"
#include "Source/D2Headers/d2_platform.h"
#include "Source/D2CMP/Src/SpriteCache.data.h"

#define DEFAULT_SECURITY_COOKIE 0xBB40E64E

// Set-bit count of a 32-bit value, as a macro: the partial sum is expanded twice, as 0x604940 shows.
#define D2CMP_BITCOUNT_PARTIAL(x) ((x) - (((x) >> 1) & 0x77777777) - (((x) >> 2) & 0x33333333) - (((x) >> 3) & 0x11111111))
#define D2CMP_BITCOUNT(x) (((D2CMP_BITCOUNT_PARTIAL(x) + (D2CMP_BITCOUNT_PARTIAL(x) >> 4)) & 0x0f0f0f0f) % 0xff)


namespace D2CMP {

// 1.14d mac: 00134c52
void __fastcall SPRITECACHE_LRU_FreeEntryCallback(D2LRUCacheNodeStrc * pEntry) {
    D2TileLibraryEntryStrc* pCacheData = (D2TileLibraryEntryStrc*)pEntry->pUserData;
    if (gpfnSpriteCacheFreeEntry) {
      BOOL BVar1;
      BVar1 = IsBadCodePtr((FARPROC)gpfnSpriteCacheFreeEntry);
      if (BVar1) {
        Fog::Src::ErrorManager::ERROR_UnrecoverableInternalError_Halt("", Fog::Src::ErrorManager::GetInstructionPointer(), 0xb4);
        exit(-1);
      }

      (*gpfnSpriteCacheFreeEntry)(pCacheData);
    }

    pCacheData->pSubTiles = 0;
    pCacheData->pLruNode = 0;
}

// 1.14d mac: 00132439
void __fastcall SPRITECACHE_LRU_RemoveCacheEntryCallback(D2LRUCacheNodeStrc * pEntry) {
    D2CelDataHashEntryStrc* pEntry_00 = (D2CelDataHashEntryStrc*)pEntry->pUserData;
    pEntry_00->pData = 0;
    SRC::CelDataHash::GFX_RemoveCacheEntry((D2PoolManagerStrc*)gCelDataCacheLru.pAllocator, &gaCelDataHashTable, pEntry_00);
}

} // namespace D2CMP