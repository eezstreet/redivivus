#include "Source/Storm/Source/SEVT.h"
#include "Source/Storm/H/stpl.h"
#include "Source/Storm/Source/SMem.h"
#include "Source/D2Headers/d2_platform.h"
#include "Source/Storm/Source/SEVT.data.h"
#include "Source/Storm/Source/SMem.inline.h"
static_assert(sizeof(void*) != 4 || sizeof(D2SevtHandlerNodeStrc) == 0x10, "SMemAlloc(sizeof(D2SevtHandlerNodeStrc)): the 32-bit layout must be the 0x10 bytes 1.14d allocates");
static_assert(sizeof(void*) != 4 || sizeof(D2SevtHandlerTableStrc) == 0x10, "SMemAlloc(sizeof(D2SevtHandlerTableStrc)): the 32-bit layout must be the 0x10 bytes 1.14d allocates");
static_assert(sizeof(void*) != 4 || sizeof(D2SevtTypeEntryStrc) == 0x14, "SMemAlloc(sizeof(D2SevtTypeEntryStrc)): the 32-bit layout must be the 0x14 bytes 1.14d allocates");
static_assert(sizeof(void*) != 4 || sizeof(StormBreakCmdStrc) == 0xc, "SMemAlloc(sizeof(StormBreakCmdStrc)): the 32-bit layout must be the 0xc bytes 1.14d allocates");

#ifndef RECON_FPTD_pfnSEvtHandler
#define RECON_FPTD_pfnSEvtHandler
typedef void (__stdcall *pfnSEvtHandler)(void * pData);
#endif

static char s___AUBREAKCMD___007088d8[16] = {
    '.',
    '?',
    'A',
    'U',
    'B',
    'R',
    'E',
    'A',
    'K',
    'C',
    'M',
    'D',
    '@',
    '@',
    '\x00',
    '\x00'
}; D2_STATIC_GUARD(s___AUBREAKCMD___007088d8, "s___AUBREAKCMD___007088d8");
StormLinkedListStrc gpSevtBreakCmdListHead = {
    /* .nLinkOffset = */ 0x0,
    /* .head = */ {
        /* .pPrevLink = */ (StormLinkStrc*)&gpSevtBreakCmdListHead.head.pPrevLink,
        /* .pNext = */ 0x0
    }
}; D2_GLOBAL_GUARD(gpSevtBreakCmdListHead, "gpSevtBreakCmdListHead");
static uint32_t gnSevtSnapshotActive = 0; D2_STATIC_GUARD(gnSevtSnapshotActive, "gnSevtSnapshotActive");
static D2SevtTypeEntryStrc * * gpEventHashBuckets = 0; D2_STATIC_GUARD(gpEventHashBuckets, "gpEventHashBuckets");
static uint32_t gaEventRegistryHead = 0; D2_STATIC_GUARD(gaEventRegistryHead, "gaEventRegistryHead");
static uint32_t gnSevtRegisteredEventCount = 0; D2_STATIC_GUARD(gnSevtRegisteredEventCount, "gnSevtRegisteredEventCount");
static _RTL_CRITICAL_SECTION lpCriticalSection_0077930c = {}; D2_STATIC_GUARD(lpCriticalSection_0077930c, "lpCriticalSection_0077930c");

namespace Storm::Source::SEVT {

// Calculates the next power of 2 greater than or equal to a given value passed in ECX. Used for sizing hash tables and event handler arrays. Returns the smallest power of 2 that can contain the input value times 2 plus 2.
uint32_t __fastcall SEVT_NextPowerOf2(uint32_t nValue) {
    uint32_t nPowerOf2 = 1;
    while (nPowerOf2 <= nValue * 2 + 2) {
      nPowerOf2 *= 2;
    }

    return nPowerOf2;
}

// @sourcefile .\SOURCE\SEVT.CPP
// @blizzard CopyIdHashTable (SEVT.CPP)
void __stdcall SEVT_CopyIdHashTable(D2SevtHandlerTableStrc * pDstTable, D2SevtHandlerTableStrc * pSrcTable) {
    pDstTable->nBucketCount = pSrcTable->nBucketCount;
    pDstTable->nHandlerCount = pSrcTable->nHandlerCount;
    pDstTable->pBuckets = (D2SevtHandlerNodeStrc**)SMem::SMemAlloc(pDstTable->nBucketCount * sizeof(D2SevtHandlerNodeStrc*), ".\\SOURCE\\SEVT.CPP", 0x3e, 0);
    for (uint32_t nBucket = 0; nBucket < pSrcTable->nBucketCount; ++nBucket) {
      D2SevtHandlerNodeStrc* pSrcHandler = pSrcTable->pBuckets[nBucket];
      D2SevtHandlerNodeStrc** ppDstCursor = pDstTable->pBuckets + nBucket;
      while (pSrcHandler) {
        *ppDstCursor = (D2SevtHandlerNodeStrc*)SMem::SMemAlloc(sizeof(D2SevtHandlerNodeStrc), ".\\SOURCE\\SEVT.CPP", 0x45, 0);
        SMem::SMemCopy(*ppDstCursor, pSrcHandler, sizeof(D2SevtHandlerNodeStrc));
        pSrcHandler = pSrcHandler->pNext;
        ppDstCursor = &(*ppDstCursor)->pNext;
      }
      *ppDstCursor = 0;
    }
}

// @sourcefile .\SOURCE\SEVT.CPP
// @blizzard DeleteIdHashTable (SEVT.CPP)
static void SEVT_DeleteIdHashTable(D2SevtHandlerTableStrc * pTable) {
    D2SevtHandlerNodeStrc** pBuckets;
    uint32_t nBucket = 0;
    if (pTable->nBucketCount > 0) {
      D2SevtHandlerNodeStrc* pObject;
      pBuckets = pTable->pBuckets;
      do {
        pObject = pBuckets[nBucket];
        while (pObject) {
          pBuckets[nBucket] = pObject->pNext;
          SMem::SMemFree(pObject, "delete", -1, 0);
          pBuckets = pTable->pBuckets;
          pObject = pBuckets[nBucket];
        }

        nBucket++;
      } while (nBucket < pTable->nBucketCount);
    }

    SMem::SMemFree(pTable->pBuckets, ".\\SOURCE\\SEVT.CPP", 0x58, 0);
    SMem::SMemFree(pTable, "delete", -1, 0);
}

// @blizzard FindTypeHashEntry (SEVT.CPP)
static D2SevtTypeEntryStrc * SEVT_FindTypeHashEntry(uint32_t nEventId, uintptr_t nSubId) {
    if (!(gpEventHashBuckets && gaEventRegistryHead)) {
      return nullptr;
    }

    D2SevtTypeEntryStrc* pEntry = gpEventHashBuckets[(nEventId ^ nSubId) & (gaEventRegistryHead - 1)];
    while (pEntry && (pEntry->dwType != nEventId || pEntry->dwSubType != nSubId)) {
      pEntry = pEntry->pNext;
    }
    return pEntry;
}

// Pushes a saved copy of an event type's handler table. Finds the (eventId, subId) event, allocates a new 0x10-byte table, duplicates the current one into it with SEVT_CopyEventHandlerTable, links the old table as its predecessor at [3], and installs the copy as the event's current table.
// @oracle SEvtPushState
// @oracle-source PEF traceback-table function name .SEvtPushState @10017ab0 in Mac PPC 1.10b Storm. Internal (not in the 337-name export table), but a first-party compiler-emitted symbol.
// @rename-basis Behaviour. It is the push half of a per-event handler-table stack: allocate, copy, chain the previous table, install. SEvtPopState 004269c0 is the exact inverse and is the only other user of that [3] predecessor link. The PPC SEvt module has exactly these two state functions and no other save/restore pair.
// @former-name SEVT_SnapshotEventHandlers
// @sourcefile .\SOURCE\SEVT.CPP
BOOL __stdcall SEvtPushState(uint32_t nEventId, uintptr_t nSubId) {
    BOOL bSuccess = FALSE;
    EnterCriticalSection(&lpCriticalSection_0077930c);
    do {
      D2SevtTypeEntryStrc* pTypeEntry;
      if (!(gpEventHashBuckets && gaEventRegistryHead)) {
        pTypeEntry = nullptr;
      } else {
        D2SevtTypeEntryStrc* pEntry = gpEventHashBuckets[(nEventId ^ nSubId) & (gaEventRegistryHead - 1)];
        while (pEntry && (pEntry->dwType != nEventId || pEntry->dwSubType != nSubId)) {
          pEntry = pEntry->pNext;
        }
        pTypeEntry = pEntry;
      }
      if (!pTypeEntry) {
        break;
      }

      D2SevtHandlerTableStrc* pNewTable = (D2SevtHandlerTableStrc*)SMem::SMemAlloc(sizeof(D2SevtHandlerTableStrc), ".\\SOURCE\\SEVT.CPP", 0x11c, 0);
      SEVT_CopyIdHashTable(pNewTable, pTypeEntry->pHandlerTable);
      pNewTable->pPrevState = pTypeEntry->pHandlerTable;
      pTypeEntry->pHandlerTable = pNewTable;
      gnSevtSnapshotActive = 1;
      bSuccess = TRUE;
    } while (false);
    LeaveCriticalSection(&lpCriticalSection_0077930c);
    return bSuccess;
}

// The smallest power of two above twice the current count plus one.
static inline uint32_t SEVT_ComputeNewTableSize(uint32_t nCurrent) {
    uint32_t nNewSize = 1;
    while (nNewSize <= (nCurrent + 1) << 1) {
      nNewSize <<= 1;
    }

    return nNewSize;
}

// Registers an event handler: allocates a handler node keyed by dwKey and links it into the handler table for (dwEventId, dwSubId); pfnHandler must be non-NULL and dwReserved zero. SEvtDispatch matches its key argument against the stored key.
// Storm export SEvtRegisterHandler (export name list and Mac PPC 1.10b traceback).
int __stdcall SEvtRegisterHandler(uint32_t dwEventId, uintptr_t dwSubId, uint32_t dwKey, int dwReserved, pfnSEvtHandler pfnHandler) {
    D2_CHECKS_BEGIN;
    D2_CHECK(pfnHandler);
    D2_CHECK(!dwReserved);
    D2_CHECKS_END(SErr::SErrSetLastError(0x57), 0);
    EnterCriticalSection(&lpCriticalSection_0077930c);
    D2SevtTypeEntryStrc* pEvent = SEVT_FindTypeHashEntry(dwEventId, dwSubId);
    if (!pEvent) {
      // Grow the type hash table when it is half full.
      if (gnSevtRegisteredEventCount >= gaEventRegistryHead >> 1) {
        uint32_t nNewSize = SEVT_ComputeNewTableSize(gnSevtRegisteredEventCount);
        D2SevtTypeEntryStrc** pNewBuckets = (D2SevtTypeEntryStrc**)SMem::SMemAlloc(nNewSize * sizeof(D2SevtTypeEntryStrc*), ".\\SOURCE\\SEVT.CPP", 0x143, 8);
        if (gpEventHashBuckets && gaEventRegistryHead) {
          for (uint32_t nBucket = 0; nBucket < gaEventRegistryHead; ++nBucket) {
            D2SevtTypeEntryStrc* pNext;
            for (D2SevtTypeEntryStrc* pEntry = gpEventHashBuckets[nBucket]; pEntry; pEntry = pNext) {
              uint32_t nSlot = (pEntry->dwSubType ^ pEntry->dwType) & (nNewSize - 1);
              pNext = pEntry->pNext;
              pEntry->pNext = pNewBuckets[nSlot];
              pNewBuckets[nSlot] = pEntry;
            }
          }
        }
        if (gpEventHashBuckets) {
          SMem::SMemFree(gpEventHashBuckets, ".\\SOURCE\\SEVT.CPP", 0x154, 0);
        }

        gpEventHashBuckets = pNewBuckets;
        gaEventRegistryHead = nNewSize;
      }

      uint32_t nSlot = (dwEventId ^ dwSubId) & (gaEventRegistryHead - 1);
      pEvent = (D2SevtTypeEntryStrc*)SMem::SMemAlloc(sizeof(D2SevtTypeEntryStrc), ".\\SOURCE\\SEVT.CPP", 0x15d, 8);
      pEvent->dwType = dwEventId;
      pEvent->dwSubType = dwSubId;
      pEvent->pHandlerTable = (D2SevtHandlerTableStrc*)SMem::SMemAlloc(sizeof(D2SevtHandlerTableStrc), ".\\SOURCE\\SEVT.CPP", 0x160, 8);
      ++gnSevtRegisteredEventCount;
      pEvent->pNext = gpEventHashBuckets[nSlot];
      gpEventHashBuckets[nSlot] = pEvent;
    }

    // Grow the event's handler table when it is half full; rehashing keeps each chain's order.
    if (pEvent->pHandlerTable->nHandlerCount >= pEvent->pHandlerTable->nBucketCount >> 1) {
      uint32_t nNewSize = SEVT_ComputeNewTableSize(pEvent->pHandlerTable->nBucketCount);
      D2SevtHandlerNodeStrc** pNewBuckets = (D2SevtHandlerNodeStrc**)SMem::SMemAlloc(nNewSize * sizeof(D2SevtHandlerNodeStrc*), ".\\SOURCE\\SEVT.CPP", 0x16e, 8);
      D2SevtHandlerNodeStrc*** pNewTails = (D2SevtHandlerNodeStrc***)SMem::SMemAlloc(nNewSize * sizeof(D2SevtHandlerNodeStrc**), ".\\SOURCE\\SEVT.CPP", 0x16f, 8);
      for (uint32_t nBucket = 0; nBucket < nNewSize; ++nBucket) {
        pNewTails[nBucket] = &pNewBuckets[nBucket];
      }
      if (pEvent->pHandlerTable->pBuckets && pEvent->pHandlerTable->nBucketCount) {
        for (uint32_t nBucket = 0; nBucket < pEvent->pHandlerTable->nBucketCount; ++nBucket) {
          D2SevtHandlerNodeStrc* pNext;
          for (D2SevtHandlerNodeStrc* pNode = pEvent->pHandlerTable->pBuckets[nBucket]; pNode; pNode = pNext) {
            uint32_t nSlot = pNode->dwKey & (nNewSize - 1);
            pNext = pNode->pNext;
            pNode->pNext = nullptr;
            *pNewTails[nSlot] = pNode;
            pNewTails[nSlot] = &pNode->pNext;
          }
        }
      }

      SMem::SMemFree(pNewTails, ".\\SOURCE\\SEVT.CPP", 0x182, 0);
      if (pEvent->pHandlerTable->pBuckets) {
        SMem::SMemFree(pEvent->pHandlerTable->pBuckets, ".\\SOURCE\\SEVT.CPP", 0x184, 0);
      }

      pEvent->pHandlerTable->pBuckets = pNewBuckets;
      pEvent->pHandlerTable->nBucketCount = nNewSize;
    }

    uint32_t nSlot = (pEvent->pHandlerTable->nBucketCount - 1) & dwKey;
    D2SevtHandlerNodeStrc* pNode = (D2SevtHandlerNodeStrc*)SMem::SMemAlloc(sizeof(D2SevtHandlerNodeStrc), ".\\SOURCE\\SEVT.CPP", 0x18d, 8);
    pNode->dwKey = dwKey;
    pNode->nPriority = ++pEvent->dwSequence;
    pNode->pfnHandler = pfnHandler;
    pNode->pNext = pEvent->pHandlerTable->pBuckets[nSlot];
    pEvent->pHandlerTable->pBuckets[nSlot] = pNode;
    ++pEvent->pHandlerTable->nHandlerCount;
    gnSevtSnapshotActive = 1;
    LeaveCriticalSection(&lpCriticalSection_0077930c);
    return 1;
}

// Removes one registered handler from an event type.
// @oracle SEvtUnregisterHandler
// @oracle-source Storm export name list, and the PEF traceback-named body .SEvtUnregisterHandler @10017460 in Mac PPC 1.10b Storm
// @rename-basis Behaviour plus argument count, both confirmed against the PPC. Four arguments here, and .SEvtUnregisterHandler reads exactly r3..r6. It finds the (eventId, subId) event, indexes its HANDLER table by arg3 and unlinks the handler nodes whose node[0] equals arg3 and whose node[2] - the callback stored by SEvtRegisterHandler - equals arg4, decrementing the per-event handler count at pEvent[3]+8. The event record itself survives. SEvtUnregisterType 00426810 takes only two arguments (and .SEvtUnregisterType reads only r3, r4), frees every handler table and deletes the event record.
// @former-name SEVT_RemoveEventCallback (invented)
// @note Ghidra types node[0]/node[2]/node[3] through a bogus FILE* (_ptr/_base/_flag); the record is {key, priority, pfnHandler, next}.
BOOL __stdcall SEvtUnregisterHandler(uint32_t nEventId, uintptr_t nSubId, uint32_t dwKey, pfnSEvtHandler pfnHandler) {
    BOOL bSuccess = FALSE;
    EnterCriticalSection(&lpCriticalSection_0077930c);
    do {
      D2SevtTypeEntryStrc* pTypeEntry;
      if (!(gpEventHashBuckets && gaEventRegistryHead)) {
        pTypeEntry = nullptr;
      } else {
        D2SevtTypeEntryStrc* pEntry = gpEventHashBuckets[(nEventId ^ nSubId) & (gaEventRegistryHead - 1)];
        while (pEntry && (pEntry->dwType != nEventId || pEntry->dwSubType != nSubId)) {
          pEntry = pEntry->pNext;
        }
        pTypeEntry = pEntry;
      }
      if (!pTypeEntry) {
        break;
      }

      if (!(pTypeEntry->pHandlerTable->pBuckets && pTypeEntry->pHandlerTable->nBucketCount)) {
        break;
      }
      D2SevtHandlerNodeStrc** ppNext = pTypeEntry->pHandlerTable->pBuckets + (dwKey & (pTypeEntry->pHandlerTable->nBucketCount - 1));
      while (*ppNext) {
        if ((*ppNext)->dwKey == dwKey && (!pfnHandler || (*ppNext)->pfnHandler == pfnHandler)) {
          D2SevtHandlerNodeStrc* pCur = *ppNext;
          *ppNext = pCur->pNext;
          SMem::MISC_OperatorDeleteShim(pCur);
          gnSevtSnapshotActive = 1;
          bSuccess = TRUE;
          --pTypeEntry->pHandlerTable->nHandlerCount;
        } else {
          ppNext = &(*ppNext)->pNext;
        }
      }
    } while (false);
    LeaveCriticalSection(&lpCriticalSection_0077930c);
    return bSuccess;
}

// Removes an entire event type and all of its handlers.
// @oracle SEvtUnregisterType
// @oracle-source Storm export name list, and the PEF traceback-named body .SEvtUnregisterType @10017290 in Mac PPC 1.10b Storm
// @rename-basis Behaviour plus argument count, both confirmed against the PPC. Two arguments here, and .SEvtUnregisterType reads only r3 and r4 and then computes "xor r28, r26, r27" - the same eventId ^ subId bucket hash this function uses. With two arguments it cannot name a handler. It walks the event's whole stack of handler tables freeing each with SEVT_FreeEventHandlerTable, then unlinks and frees the event record from its hash bucket and decrements gnSevtRegisteredEventCount. Removing the (eventId, subId) entry itself is what "type" means here.
// @former-name SEVT_UnregisterEvent (invented)
BOOL __stdcall SEvtUnregisterType(uint32_t nEventId, uintptr_t nSubId) {
    BOOL bSuccess = FALSE;
    EnterCriticalSection(&lpCriticalSection_0077930c);
    do {
      D2SevtTypeEntryStrc* pTypeEntry;
      if (!(gpEventHashBuckets && gaEventRegistryHead)) {
        pTypeEntry = nullptr;
      } else {
        D2SevtTypeEntryStrc* pEntry = gpEventHashBuckets[(nEventId ^ nSubId) & (gaEventRegistryHead - 1)];
        while (pEntry && (pEntry->dwType != nEventId || pEntry->dwSubType != nSubId)) {
          pEntry = pEntry->pNext;
        }
        pTypeEntry = pEntry;
      }
      if (!pTypeEntry) {
        break;
      }

      D2SevtHandlerTableStrc* pCurTable;
      while ((pCurTable = pTypeEntry->pHandlerTable) != nullptr) {
        pTypeEntry->pHandlerTable = pCurTable->pPrevState;
        SEVT_DeleteIdHashTable(pCurTable);
      }

      D2SevtTypeEntryStrc** ppNext = gpEventHashBuckets + ((nEventId ^ nSubId) & (gaEventRegistryHead - 1));
      while (*ppNext) {
        if (*ppNext == pTypeEntry) {
          D2SevtTypeEntryStrc* pCur = *ppNext;
          *ppNext = pCur->pNext;
          SMem::MISC_OperatorDeleteShim(pCur);
          --gnSevtRegisteredEventCount;
        } else {
          ppNext = &(*ppNext)->pNext;
        }
      }

      gnSevtSnapshotActive = 1;
      bSuccess = TRUE;
    } while (false);
    LeaveCriticalSection(&lpCriticalSection_0077930c);
    return bSuccess;
}

// Pops the handler table most recently pushed for an event type. Finds the (eventId, subId) event, frees its current handler table and reinstates the predecessor stored at table[3]; when there is no predecessor it calls SEvtUnregisterType to remove the event entirely.
// @oracle SEvtPopState
// @oracle-source PEF traceback-table function name .SEvtPopState @10017bd0 in Mac PPC 1.10b Storm. Internal (not in the 337-name export table), but a first-party compiler-emitted symbol.
// @rename-basis Behaviour. The exact inverse of SEvtPushState 00426370: it consumes the [3] predecessor link that only PushState writes. Two arguments (eventId, subId), so it names no handler. Not SEvtUnregisterType - it delegates to it in the no-predecessor case, so it cannot be it.
// @former-name SEVT_UndoLastRegistration
BOOL __stdcall SEvtPopState(uint32_t nEventId, uintptr_t nSubId) {
    BOOL bSuccess = FALSE;
    EnterCriticalSection(&lpCriticalSection_0077930c);
    do {
      D2SevtTypeEntryStrc* pTypeEntry;
      if (!(gpEventHashBuckets && gaEventRegistryHead)) {
        pTypeEntry = nullptr;
      } else {
        D2SevtTypeEntryStrc* pEntry = gpEventHashBuckets[(nEventId ^ nSubId) & (gaEventRegistryHead - 1)];
        while (pEntry && (pEntry->dwType != nEventId || pEntry->dwSubType != nSubId)) {
          pEntry = pEntry->pNext;
        }
        pTypeEntry = pEntry;
      }
      if (!pTypeEntry) {
        break;
      }

      if (!pTypeEntry->pHandlerTable->pPrevState) {
        bSuccess = SEvtUnregisterType(nEventId, nSubId);
        break;
      }

      D2SevtHandlerTableStrc* pNext = pTypeEntry->pHandlerTable->pPrevState;
      SEVT_DeleteIdHashTable(pTypeEntry->pHandlerTable);
      pTypeEntry->pHandlerTable = pNext;
    } while (false);
    gnSevtSnapshotActive = 1;
    LeaveCriticalSection(&lpCriticalSection_0077930c);
    return bSuccess;
}

// Gets the value stored at a specific index within a linked list. Returns the value field at offset+4 from the node pointer. Handles NULL input by defaulting to the list head at this+8.
intptr_t __thiscall LINKEDLIST_GetValueAtIndex(StormLinkedListStrc * pListHead, StormLinkStrc * nNode) {
    if (nNode) {
      return nNode->pNext;
    }

    return pListHead->head.pNext;
}

} // namespace Storm::Source::SEVT

template<> __attribute__((noinline)) inline void TSList<BREAKCMD, TSGetLink<BREAKCMD>>::UnlinkAll() {
    TSLink<BREAKCMD>** pLinkSlot;
    TSLink<BREAKCMD>* pNode;
    while (true) {
      TSLink<BREAKCMD>* nPrevLink;
      pNode = (intptr_t)(TSLink<BREAKCMD>*)this->m_terminator.m_next > 0 ? (TSLink<BREAKCMD>*)this->m_terminator.m_next : 0;
      if (!pNode) {
        break;
      }

      nPrevLink = pNode->m_prevlink;
      if (nPrevLink) {
        pLinkSlot = (TSLink<BREAKCMD>**)D2_StormNextLink(pNode, -1);
        *pLinkSlot = nPrevLink;
        pNode->m_prevlink->m_next = pNode->m_next;
        pNode->m_prevlink = 0;
        pNode->m_next = 0;
      }
    }
}

namespace Storm::Source::SEVT {

// Requests that the handler chain currently being dispatched for a given pData be abandoned. Under SEvt's critical section it allocates a 0xc-byte node tagged __AUBREAKCMD__, links it into the break-command list and stores the caller's pData at node[2].
// @oracle SEvtBreakHandlerChain
// @oracle-source PEF traceback-table function name .SEvtBreakHandlerChain @10018360 in Mac PPC 1.10b Storm. Internal (not in the 337-name export table), but a first-party compiler-emitted symbol.
// @rename-basis Behaviour, and the two halves are in this binary. This is the only producer of the break-command queue that SEvtDispatch 00426f90 consumes: SEvtDispatch scans that same list for an entry whose node[2] equals its own pData argument and, on a hit, unlinks it and stops walking the handler chain. Both sides take the same lock, lpCriticalSection_0077930c, which is SEvt's - not the input or window system's.
// @former-name INPUT_AllocAndEnqueueCommand (invented, and in the wrong module - it has nothing to do with input)
// @namespace-fix moved Global -> Storm::Source::SEVT
// @todo the list head it writes is still labelled gnUnnamedMessageBoxType; it is the SEvt break-command list head at 007088e8.
int __stdcall SEvtBreakHandlerChain(void * pUnderMouse) {
    StormBreakCmdStrc* pNewNode;
    /* LPCRITICAL_SECTION lpCriticalSection for EnterCriticalSection */ EnterCriticalSection(&lpCriticalSection_0077930c);
    StormBreakCmdStrc* pNode = (StormBreakCmdStrc*)SMem::SMemAlloc(sizeof(StormBreakCmdStrc), s___AUBREAKCMD___007088d8, -2, 8);
    if (pNode) {
      pNode->link.pPrevLink = 0;
      pNode->link.pNext = 0;
      pNewNode = pNode;
    } else {
      pNewNode = 0;
      pNode = (StormBreakCmdStrc*)&gpSevtBreakCmdListHead.head;
    }

    StormLinkStrc* nNextNode = pNode->link.pPrevLink;
    if (nNextNode) {
      StormLinkStrc** pLinkSlot;
      pLinkSlot = (StormLinkStrc**)D2_StormNextLink(pNode, -1);
      *pLinkSlot = nNextNode;
      pNode->link.pPrevLink->pNext = pNode->link.pNext;
      pNode->link.pPrevLink = 0;
      pNode->link.pNext = 0;
    }

    pNode->link.pPrevLink = gpSevtBreakCmdListHead.head.pPrevLink;
    pNode->link.pNext = pNode->link.pPrevLink->pNext;
    pNode->link.pPrevLink->pNext = (intptr_t)pNewNode;
    gpSevtBreakCmdListHead.head.pPrevLink = &pNode->link;
    /* LPCRITICAL_SECTION lpCriticalSection for LeaveCriticalSection */ pNewNode->pData = pUnderMouse;
    LeaveCriticalSection(&lpCriticalSection_0077930c);
    return 1;
}

// Unlinks a node from the list, frees its memory, and returns the masked count value. Combines unlinking logic with memory cleanup and count extraction. Always deallocates via SMemFree after unlinking.
// 1.14d mac: 00011dc6
BREAKCMD * __thiscall LINKEDLIST_UnlinkFreeAndGetCount(StormLinkedListStrc * pListHead, StormLinkStrc * pNode) {
    StormLinkStrc* pLink = pNode ? pNode : &pListHead->head;

    BREAKCMD* pNextCmd = (BREAKCMD*)(pLink->pNext <= 0 ? 0 : pLink->pNext);
    StormLinkStrc* pPrev = pNode->pPrevLink;
    if (pPrev) {
      StormLinkStrc** pLinkSlot;
      pLinkSlot = (StormLinkStrc**)D2_StormNextLink(pNode, -1);
      *pLinkSlot = pPrev;
      pNode->pPrevLink->pNext = pNode->pNext;
      pNode->pPrevLink = 0;
      pNode->pNext = 0;
    }

    SMem::SMemFree(pNode, s___AUBREAKCMD___007088d8, -2, 0);
    return pNextCmd;
}

// TSList<T>::Head(): the first node, or NULL when the next link is the terminator.
static inline void* STORMLIST_Head(const StormLinkedListStrc* pList) {
    return pList->head.pNext > 0 ? (void*)pList->head.pNext : nullptr;
}

// Dispatches an event: looks the (eventId, subId) pair up in the hash table and invokes every handler whose key matches arg3, walking the chain in descending registration-counter (priority) order. Locks SEvt's critical section and drains the break-command queue that SEvtBreakHandlerChain 00426e80 feeds.
// @oracle SEvtDispatch
// @oracle-source Storm export name list, and the PEF traceback-named body .SEvtDispatch @10017d50 in Mac PPC 1.10b Storm
// @rename-basis Behaviour. The only function in SEVT that invokes registered handler callbacks: SEVT_LookupEvent(arg1, arg2), then walks the event's handler table selecting nodes whose node[0] equals arg3 with a strictly decreasing node[1] priority, calling node[2] with arg4 as its single argument, and returning whether any handler ran. Nothing in the body is Windows-message specific - the old name's uMsg is the handler key that SEvtRegisterHandler stores at node[0], and the callback receives only arg4.
// @former-name SEVT_DispatchWindowMessage (invented. Its caller WND_DispatchWindowMessage 00420b00 is the Windows-message layer; this is not.)
// Redivivus: lets the client wrap each handler call (it sets the HUD region a UI panel's handlers read the mouse in).
static pfnSEvtCallHook gpfnSEvtCallHook = nullptr;

void SEvtSetCallHook(pfnSEvtCallHook pfnHook) {
    gpfnSEvtCallHook = pfnHook;
}

BOOL __stdcall SEvtDispatch(uint32_t dwEventId, uintptr_t dwSubId, uint32_t dwKey, void * pData) {
    // Static local variables (originally global data)
    static LONG lpAddend_007792fc; D2_STATIC_GUARD_BSS(lpAddend_007792fc, "Storm::Source::SEVT::SEvtDispatch::lpAddend_007792fc");

    D2SevtHandlerTableStrc* pDVar1;
    BREAKCMD* pBreakCmd;
    D2SevtTypeEntryStrc* pEventEntry;
    StormLinkStrc** pLinkSlot;
    pfnSEvtHandler pfnHandler;
    StormLinkStrc* nNextNode;
    /* LONG * lpAddend for InterlockedIncrement */ InterlockedIncrement(&lpAddend_007792fc);
    D2SevtHandlerNodeStrc* pHandlerNode;
    pHandlerNode = 0;
    BOOL bResult;
    bResult = 0;
    uint32_t uLastPriority;
    uLastPriority = -1;
    do {
      /* LPCRITICAL_SECTION lpCriticalSection for EnterCriticalSection */ EnterCriticalSection(&lpCriticalSection_0077930c);
      BREAKCMD* iterate_delete;
      for (pBreakCmd = (BREAKCMD*)STORMLIST_Head(&gpSevtBreakCmdListHead), iterate_delete = nullptr;
           (intptr_t)pBreakCmd > 0;
           iterate_delete ? (pBreakCmd = nullptr, iterate_delete = nullptr, pBreakCmd) : pBreakCmd = (BREAKCMD*)pBreakCmd->m_link.pNext) {
        if (pBreakCmd->pData == pData) {
          nNextNode = pBreakCmd->m_link.pPrevLink;
          if (nNextNode) {
            pLinkSlot = (StormLinkStrc**)D2_StormNextLink(pBreakCmd, -1);
            *pLinkSlot = nNextNode;
            pBreakCmd->m_link.pPrevLink->pNext = pBreakCmd->m_link.pNext;
            pBreakCmd->m_link.pPrevLink = nullptr;
            pBreakCmd->m_link.pNext = 0;
          }

          SMem::SMemFree(pBreakCmd, s___AUBREAKCMD___007088d8, -2, 0);
          goto stop_dispatch;
        }
      }

      if (false) {
        stop_dispatch:
        /* LPCRITICAL_SECTION lpCriticalSection for LeaveCriticalSection */ LeaveCriticalSection(&lpCriticalSection_0077930c);
        break;
      }
      if (!pHandlerNode || gnSevtSnapshotActive) {
        pHandlerNode = 0;
        pEventEntry = SEVT_FindTypeHashEntry(dwEventId, dwSubId);
        if (pEventEntry) {
          pDVar1 = pEventEntry->pHandlerTable;
          if (pDVar1->pBuckets && pDVar1->nBucketCount) {
            for (pHandlerNode = pDVar1->pBuckets[pDVar1->nBucketCount - 1 & dwKey]; pHandlerNode && (pHandlerNode->dwKey != dwKey || pHandlerNode->nPriority >= uLastPriority); pHandlerNode = pHandlerNode->pNext) {}

            if (lpAddend_007792fc == 1) {
              gnSevtSnapshotActive = 0;
            }
          }
        }
      }

      pfnHandler = 0;
      if (pHandlerNode) {
        uLastPriority = pHandlerNode->nPriority;
        pfnHandler = pHandlerNode->pfnHandler;
        do {
          pHandlerNode = pHandlerNode->pNext;
          if (!pHandlerNode) {
            break;
          }
        } while (pHandlerNode->dwKey != dwKey);
      }

      /* LPCRITICAL_SECTION lpCriticalSection for LeaveCriticalSection */ LeaveCriticalSection(&lpCriticalSection_0077930c);
      if (pfnHandler) {
        bResult = 1;
        if (gpfnSEvtCallHook) {
          gpfnSEvtCallHook(pfnHandler, pData);
        } else {
          (*pfnHandler)(pData);
        }
      }
    } while (pHandlerNode);

    /* LONG * lpAddend for InterlockedDecrement */ InterlockedDecrement(&lpAddend_007792fc);
    if (gpSevtBreakCmdListHead.head.pNext > 0) {
      BREAKCMD* nNode;
      /* LPCRITICAL_SECTION lpCriticalSection for EnterCriticalSection */ EnterCriticalSection(&lpCriticalSection_0077930c);
      BREAKCMD* iterate_delete;
      for (nNode = (BREAKCMD*)STORMLIST_Head(&gpSevtBreakCmdListHead), iterate_delete = nullptr;
           (intptr_t)nNode > 0;
           iterate_delete ? (nNode = LINKEDLIST_UnlinkFreeAndGetCount(&gpSevtBreakCmdListHead, &nNode->m_link), iterate_delete = nullptr, nNode) : nNode = (BREAKCMD*)LINKEDLIST_GetValueAtIndex(&gpSevtBreakCmdListHead, &nNode->m_link)) {
        if (nNode->pData == pData) {
          iterate_delete = nNode;
        }
      }

      /* LPCRITICAL_SECTION lpCriticalSection for LeaveCriticalSection */ LeaveCriticalSection(&lpCriticalSection_0077930c);
    }

    return bResult;
}

void StaticInit_gSevtBreakCmdList() {
    gpSevtBreakCmdListHead.head.pNext = ~(uintptr_t)&gpSevtBreakCmdListHead.head;
    atexit(StaticFini_gSevtBreakCmdList);
}

void StaticInit_CriticalSection_0077930c() {
    InitializeCriticalSection(&lpCriticalSection_0077930c);
    atexit(StaticFini_CriticalSection_0077930c);
}

void StaticFini_CriticalSection_0077930c() {
    DeleteCriticalSection(&lpCriticalSection_0077930c);
}

// Runs at exit: removes every element from the SEvt break command list, then unlinks the list head itself.
void StaticFini_gSevtBreakCmdList() {
    StormLinkStrc** pBackLink;
    ((TSList<BREAKCMD, TSGetLink<BREAKCMD>>*)&gpSevtBreakCmdListHead)->UnlinkAll();
    if (!gpSevtBreakCmdListHead.head.pPrevLink) {
      return;
    }

    pBackLink = (StormLinkStrc**)D2_StormNextLink(&gpSevtBreakCmdListHead.head, -1);
    *pBackLink = gpSevtBreakCmdListHead.head.pPrevLink;
    gpSevtBreakCmdListHead.head.pPrevLink->pNext = gpSevtBreakCmdListHead.head.pNext;
    gpSevtBreakCmdListHead.head.pPrevLink = 0;
    gpSevtBreakCmdListHead.head.pNext = 0;
}

} // namespace Storm::Source::SEVT
