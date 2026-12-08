#include "Source/Bnclient/BnSend.h"
#include "Source/Bnclient/BNGatewayAccess.h"
#include "Source/Bnclient/BnDownload.h"
#include "Source/Bnclient/BnMessQueue.h"
#include "Source/Bnclient/Bnet.h"
#include "Source/Bnclient/Cache.h"
#include "Source/Bnclient/Debug.h"
#include "Source/D2Client/D2BNetGatewayAccessStr.h"
#include "Source/D2Common/D2Common.h"
#include "Source/D2Common/Chat/Ignorelist/IgnoreList.h"
#include "Source/Fog/Fog.h"
#include "Source/globals/globals.h"
#include "Source/Bnclient/Bnclient.globals.h"
#include "Source/D2Headers/d2_platform.h"
#include "Source/Bnclient/BnSend.data.h"
#include "Source/Bnclient/net_sid.data.h"
static_assert(sizeof(void*) != 4 || sizeof(D2BnNewsEntryStrc) == 0x408, "D2BnNewsEntryStrc is 0x408 bytes on x86");

#define DEFAULT_SECURITY_COOKIE 0xBB40E64E


static char * szBnNewsChannelName = (char*)"BNNews-D2DV"; D2_STATIC_GUARD(szBnNewsChannelName, "szBnNewsChannelName");

#ifndef D2_FREE_AT
#define D2_FREE_AT(p, szFile, nLine) Fog::Memory::FreeClientMemory((p), (szFile), (nLine), 0)
#endif

#ifndef D2_ALLOC_AT
#define D2_ALLOC_AT(size, szFile, nLine) Fog::Memory::AllocClientMemory((size), (szFile), (nLine), 0)
#endif

#ifndef RECON_FPTD_fnInterlockedCompareExchange
#define RECON_FPTD_fnInterlockedCompareExchange
typedef LONG (__stdcall *fnInterlockedCompareExchange)(LONG * Destination, LONG Exchange, LONG Comperand);
#endif
#ifndef RECON_FPTD_pfnNewsEntryCallback
#define RECON_FPTD_pfnNewsEntryCallback
typedef void (__fastcall *pfnNewsEntryCallback)(uint32_t dwEntryId, char * szMessage);
#endif
#ifndef RECON_FPTD_pfnVoidNoArgCallback
#define RECON_FPTD_pfnVoidNoArgCallback
typedef void (__stdcall *pfnVoidNoArgCallback)();
#endif

namespace Bnclient::BnSend {

// 1.14d mac: 0005c273
void __fastcall BNNEWS_SetNewsChannel(int bIsClassic) {
    if (g_pfnNewsChannelCallback) {
      Fog::Src::ErrorManager::ERROR_UnrecoverableInternalError_Halt("", Fog::Src::ErrorManager::GetInstructionPointer(), 0x2f);
      exit(-1);
    }

    szBnNewsChannelName = "BNNews-D2DV";
    if (bIsClassic) {
      return;
    }

    szBnNewsChannelName = "BNNews-D2XP";
}

uint32_t __thiscall BNNEWS_RoundToPowerOfTwo(D2BnNewsTableStrc * pNewsTable, uint32_t dwSize) {
    if (dwSize < 8) {
      while (dwSize & dwSize - 1) {
        dwSize &= dwSize - 1;
      }

      if (dwSize < 1) {
        return 1;
      }
    } else {
      pNewsTable->nGrowStep = 8;
      dwSize = 8;
    }

    return dwSize;
}

// @sourcefile .\BNNews.cpp
// Adds one news entry's cache record to *pnSize: its timestamp and its text with the terminator.
// Fails for text of the whole buffer or longer. Expanded inline by BNNEWS_SaveToCache.
static inline BOOL BNNEWS_AddEntrySize(const D2BnNewsEntryStrc * pEntry, int * pnSize) {
    *pnSize += sizeof(uint32_t);
    int nTextLen = strlen(pEntry->szText);
    if (nTextLen >= 0x400) {
      return FALSE;
    }

    *pnSize += nTextLen + 1;
    return TRUE;
}

BOOL __stdcall BNNEWS_SaveToCache() {
    uint32_t nEnd = g_nNewsMaxCacheSize.nCount;
    uint32_t nFirst = g_nFirstUnreadNewsIndex;
    uint32_t nCount = g_nNewsMaxCacheSize.nCount;
    uint32_t nSaved = nCount - nFirst;
    if (nSaved >= 0x100) {
      Fog::Src::ErrorManager::ERROR_UnrecoverableInternalError_Halt("", Fog::Src::ErrorManager::GetInstructionPointer(), 0x13b);
      exit(-1);
    }

    int nBufferSize = 2 * sizeof(uint32_t);
    for (uint32_t nEntry = nFirst; nEntry < nCount; ++nEntry) {
      if (!BNNEWS_AddEntrySize(&g_nNewsMaxCacheSize.pEntries[nEntry], &nBufferSize)) {
        return FALSE;
      }
    }

    char* pBuffer = (char*)D2_ALLOC_AT(nBufferSize, ".\\BNNews.cpp", 0x154);
    if (pBuffer) {
      *(uint32_t*)pBuffer = g_dwNewsTimestamp;
      char* pWrite = pBuffer + sizeof(uint32_t);
      *(uint32_t*)pWrite = nSaved;
      pWrite += sizeof(uint32_t);
      // The copy loop walks with nFirst itself, starting again from the global.
      for (nFirst = g_nFirstUnreadNewsIndex; nFirst < nEnd; ++nFirst) {
        D2BnNewsEntryStrc* pEntry = &g_nNewsMaxCacheSize.pEntries[nFirst];
        *(uint32_t*)pWrite = pEntry->dwTimestamp;
        pWrite += sizeof(uint32_t);
        int nTextLen = strlen(pEntry->szText);
        strcpy(pWrite, pEntry->szText);
        pWrite += nTextLen + 1;
      }

      SYSTEMTIME tSystemTime;
      FILETIME tFileTime;
      GetSystemTime(&tSystemTime);
      SystemTimeToFileTime(&tSystemTime, &tFileTime);
      BOOL bWritten = Cache::CACHE_WriteData(szBnNewsChannelName, pBuffer, nBufferSize, &tFileTime, -1, -1);
      D2_FREE_AT(pBuffer, ".\\BNNews.cpp", 0x17b);
      return bWritten;
    }

    return FALSE;
}

// Calls g_pfnMotdCallback(dwEntryId in ECX, szMessage in EDX) once per unread news entry.
// 1.14d mac: 0005c580
void __stdcall BNNEWS_InvokeCallbacks() {
    if (g_pfnNewsCallback) {
      (*g_pfnNewsCallback)();
    }
    if (!g_pfnMotdCallback) {
      return;
    }

    uint32_t nIndex = g_nNewsMaxCacheSize.nCount;
    if ((int)(nIndex - g_nFirstUnreadNewsIndex) <= 0) {
      return;
    }

    int nUnreadCount = nIndex - g_nFirstUnreadNewsIndex;
    do {
      D2BnNewsEntryStrc* pEntry = &g_nNewsMaxCacheSize.pEntries[nIndex - 1];
      (*g_pfnMotdCallback)(pEntry->dwTimestamp, pEntry->szText);
      nIndex--;
    } while (--nUnreadCount);
}

void __thiscall BNNEWS_ReallocateNewsTable(D2BnNewsTableStrc * pNewsTable, uint32_t dwNewCapacity) {
    D2BnNewsEntryStrc* pBlock = pNewsTable->pEntries;
    pNewsTable->nCapacity = dwNewCapacity;
    D2BnNewsEntryStrc* pFallbackAlloc = (D2BnNewsEntryStrc*)Storm::Source::SMem::SMemReAlloc(&pBlock->dwFlags, dwNewCapacity * sizeof(D2BnNewsEntryStrc), s___AUItem_NewsTable___0072ff8c, -2, 0x10);
    pNewsTable->pEntries = pFallbackAlloc;
    if (pFallbackAlloc) {
      return;
    }

    pFallbackAlloc = (D2BnNewsEntryStrc*)Storm::Source::SMem::SMemAlloc(dwNewCapacity * sizeof(D2BnNewsEntryStrc), s___AUItem_NewsTable___0072ff8c, -2, 0);
    pNewsTable->pEntries = pFallbackAlloc;
    if (!pBlock) {
      return;
    }

    uint32_t nCopyCount = pNewsTable->nCount;
    if (dwNewCapacity < pNewsTable->nCount) {
      nCopyCount = dwNewCapacity;
    }

    for (uint32_t i = 0; i < nCopyCount; i++) {
      D2BnNewsEntryStrc* pSlot = &pNewsTable->pEntries[i];
      if (pSlot) {
        *pSlot = pBlock[i];
      }
    }

    Storm::Source::SMem::SMemFree(pBlock, s___AUItem_NewsTable___0072ff8c, -2, 0);
}

// D2_RoundUp, rounding up to a granularity, as its callers inlined it: the parameter changed and returned.
static inline uint32_t D2_RoundUp(uint32_t n, uint32_t g) {
    if (n % g) {
        n = g - n % g + n;
    }
    return n;
}

// 1.14d mac: 0005c5f4
BOOL __stdcall BNNEWS_Shutdown() {
    g_pfnMotdCallback = 0;
    g_pfnNewsCallback = 0;
    if (g_nNewsMaxCacheSize.pEntries) {
      Storm::Source::SMem::SMemFree(g_nNewsMaxCacheSize.pEntries, s___AUItem_NewsTable___0072ff8c, -2, 0);
    }

    g_nNewsMaxCacheSize.nCapacity = 0;
    g_nNewsMaxCacheSize.nCount = 0;
    g_nNewsMaxCacheSize.pEntries = 0;
    g_pfnNewsChannelCallback = 0;
    return 1;
}

void __thiscall BNNEWS_SetNewsEntryCount(D2BnNewsTableStrc * pNewsTable, uint32_t dwNewCount) {
    uint32_t nAlignedCount;
    if (dwNewCount > pNewsTable->nCount && dwNewCount > pNewsTable->nCapacity) {
      uint32_t nPageSize;
      nPageSize = pNewsTable->nGrowStep;
      if (!nPageSize) {
        nPageSize = BNNEWS_RoundToPowerOfTwo(pNewsTable, dwNewCount);
      }

      nAlignedCount = dwNewCount;
      if (dwNewCount % nPageSize) {
        nAlignedCount = nPageSize - dwNewCount % nPageSize + dwNewCount;
      }

      BNNEWS_ReallocateNewsTable(pNewsTable, nAlignedCount);
    }

    pNewsTable->nCount = dwNewCount;
}

// BATTLE.NET NEWS PARSER (SID_NEWS_INFO 0x46)
// Parses news entries from Battle.net packet containing: count(1), unknown(4), motd_timestamp(4), timestamp(4), then array of entries. Each entry: entry_id(4), message(null-terminated). Maintains sorted cache (up to 256 entries) in gpBNetNewsCache, each 0x408 bytes with entry_id at +4 and message at +8. Special case: entry_id=0 triggers callback g_pfnMotdCallback for MOTD. Sorts by entry_id descending, calculates first unread index (g_nFirstUnreadNewsIndex) based on motd_timestamp, saves to disk cache, and invokes UI callbacks.
// 1.14d mac: 0005c676
BOOL __fastcall NET_SID_CLIENT_Incoming0x46(char * pBytes, uint32_t nSize) {
    int iVar1;
    uint32_t* puVar2;
    int nCacheByteOffset;
    uint32_t dwCachedEntryId;
    int iVar3;
    int nCopyCount;
    uint32_t nInsertIndex;
    uint32_t* pSrcEntry;
    uint32_t* pMessageText;
    char* pDstEntry;
    uint32_t dwEntryId;
    uint32_t nEntryCount;
    nEntryCount = (uint32_t)*pBytes;
    uint32_t dwMotdTimestamp;
    dwMotdTimestamp = *(uint32_t*)(pBytes + 5);
    uint32_t dwNewestNewsTimestamp; // steer-ok: generated form, kept as emitted
    dwNewestNewsTimestamp = *(uint32_t*)(pBytes + 9);
    uint32_t* pEntryData;
    pEntryData = (uint32_t*)(pBytes + 0xd);
    if (nEntryCount > 0x100) {
      Fog::Src::ErrorManager::ERROR_UnrecoverableInternalError_Halt("", Fog::Src::ErrorManager::GetInstructionPointer(), 0x77);
      exit(-1);
    }

    for (; nEntryCount > 0; nEntryCount--) {
      dwEntryId = *pEntryData;
      pMessageText = pEntryData + 1;
      pEntryData = pMessageText;
      do {
        nInsertIndex = *pEntryData;
        pEntryData = (uint32_t*)((char*)pEntryData + 1);
      } while ((char)nInsertIndex != '\0');

      if (dwEntryId) {
        if (g_nNewsMaxCacheSize.nCount) {
          puVar2 = &g_nNewsMaxCacheSize.pEntries[g_nNewsMaxCacheSize.nCount].dwTimestamp;
          nInsertIndex = g_nNewsMaxCacheSize.nCount;
          do {
            dwCachedEntryId = puVar2[-0x102];
            nInsertIndex--;
            if (dwCachedEntryId <= dwEntryId && dwEntryId != dwCachedEntryId) {
              goto insert_news_entry;
            }
            if (dwEntryId == dwCachedEntryId) {
              puVar2[-0x103] = 0;
              strncpy((char*)(puVar2 - 0x101), (char*)pMessageText, 0x400);
              goto next_news_entry;
            }

            puVar2 += -0x102;
          } while (nInsertIndex);
        }

        nInsertIndex = -1;
        insert_news_entry:
        nInsertIndex++;
        BNNEWS_SetNewsEntryCount(&g_nNewsMaxCacheSize, g_nNewsMaxCacheSize.nCount + 1);
        dwCachedEntryId = g_nNewsMaxCacheSize.nCount - 1;
        if (dwCachedEntryId > nInsertIndex) {
          nCacheByteOffset = dwCachedEntryId * 0x408;
          iVar3 = dwCachedEntryId - nInsertIndex;
          do {
            iVar1 = nCacheByteOffset - 8;
            nCacheByteOffset += -0x408;
            iVar3--;
            pSrcEntry = (uint32_t*)(g_nNewsMaxCacheSize.pEntries->szText + iVar1 - 0x408);
            pDstEntry = g_nNewsMaxCacheSize.pEntries->szText + iVar1;
            for (nCopyCount = 0x102; nCopyCount; nCopyCount--) {
              *(uint32_t*)pDstEntry = *pSrcEntry;
              pSrcEntry++;
              pDstEntry += 4;
            }
          } while (iVar3);
        }

        g_nNewsMaxCacheSize.pEntries[nInsertIndex].dwFlags = 0;
        g_nNewsMaxCacheSize.pEntries[nInsertIndex].dwTimestamp = dwEntryId;
        strncpy(g_nNewsMaxCacheSize.pEntries[nInsertIndex].szText, (char*)pMessageText, 0x400);
      } else {
        if (g_pfnMotdCallback) {
          (*g_pfnMotdCallback)(0, (char*)pMessageText);
        }
      }

      next_news_entry:
      ;
    }

    g_nFirstUnreadNewsIndex = 0;
    if (g_nNewsMaxCacheSize.nCount > 0) {
      puVar2 = &g_nNewsMaxCacheSize.pEntries->dwTimestamp;
      do {
        if (*puVar2 >= dwMotdTimestamp) {
          break;
        }

        g_nFirstUnreadNewsIndex++;
        puVar2 += 0x102;
      } while (g_nFirstUnreadNewsIndex < g_nNewsMaxCacheSize.nCount);
    }

    g_dwNewsTimestamp = dwNewestNewsTimestamp;
    BNNEWS_SaveToCache();
    BNNEWS_InvokeCallbacks();
    return 1;
}

// @sourcefile .\BNNews.cpp
BOOL __stdcall BNNEWS_LoadCachedNews() {
    BOOL bLoadSuccess = FALSE;
    uint32_t* pCacheData = NULL;
    DWORD dwCacheDataSize;
    FILETIME ftCacheTime;
    if (Cache::CACHE_ReadData(szBnNewsChannelName, &ftCacheTime, &pCacheData, &dwCacheDataSize)) {
      char* pCursor = (char*)pCacheData;
      g_dwNewsTimestamp = *(uint32_t*)pCursor;
      pCursor += sizeof(uint32_t);
      uint32_t nEntryCount = *(uint32_t*)pCursor;
      pCursor += sizeof(uint32_t);
      if (nEntryCount <= 0x100) {
        BNNEWS_SetNewsEntryCount(&g_nNewsMaxCacheSize, 0);
        if (g_nNewsMaxCacheSize.nCount + nEntryCount > g_nNewsMaxCacheSize.nCapacity) {
          BNNEWS_ReallocateNewsTable(&g_nNewsMaxCacheSize, g_nNewsMaxCacheSize.nCount + nEntryCount);
        }

        g_nFirstUnreadNewsIndex = 0;
        uint32_t dwLastTimestamp = 0;
        uint32_t i;
        for (i = 0; i < nEntryCount; i++) {
          uint32_t nNewCount = g_nNewsMaxCacheSize.nCount + 1;
          if (nNewCount > g_nNewsMaxCacheSize.nCapacity) {
            uint32_t nPageSize = g_nNewsMaxCacheSize.nGrowStep;
            if (!nPageSize) {
              nPageSize = BNNEWS_RoundToPowerOfTwo(&g_nNewsMaxCacheSize, nNewCount);
            }
            nNewCount = D2_RoundUp(nNewCount, nPageSize);
            BNNEWS_ReallocateNewsTable(&g_nNewsMaxCacheSize, nNewCount);
          }

          D2BnNewsEntryStrc* pNewEntry = &g_nNewsMaxCacheSize.pEntries[g_nNewsMaxCacheSize.nCount++];
          pNewEntry->dwFlags = 0;
          pNewEntry->dwTimestamp = *(uint32_t*)pCursor;
          pCursor += sizeof(uint32_t);
          int nStrLen = (int)strlen(pCursor);
          if (nStrLen >= 0x400) {
            goto reset_news_table;
          }

          strcpy(pNewEntry->szText, pCursor);
          pCursor += nStrLen + 1;
          if (dwLastTimestamp > pNewEntry->dwTimestamp) {
            break;
          }
          dwLastTimestamp = pNewEntry->dwTimestamp;
        }

        bLoadSuccess = (i == nEntryCount);
        if (bLoadSuccess) {
          goto free_cache_buffer;
        }
      }
    }

    reset_news_table:
    if (g_nNewsMaxCacheSize.pEntries) {
      Storm::Source::SMem::SMemFree(g_nNewsMaxCacheSize.pEntries, s___AUItem_NewsTable___0072ff8c, -2, 0);
    }
    g_nNewsMaxCacheSize.nCapacity = 0;
    g_nNewsMaxCacheSize.nCount = 0;
    g_nNewsMaxCacheSize.pEntries = 0;
    g_nFirstUnreadNewsIndex = 0;
    g_dwNewsTimestamp = 0;
    free_cache_buffer:
    if (pCacheData) {
      Storm::Source::SMem::SMemFree(pCacheData, ".\\BNNews.cpp", 299, 0);
    }
    return bLoadSuccess;
}

} // namespace Bnclient::BnSend
