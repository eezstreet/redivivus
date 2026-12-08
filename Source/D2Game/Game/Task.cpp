#include "Source/D2Game/Game/Task.h"
#include "Source/D2Client/D2ClientStrc.h"
#include "Source/D2Client/Game/Game/SGAMEDATA.h"
#include "Source/D2Game/Game/Clients.h"
#include "Source/D2Game/Game/Server.h"
#include "Source/D2Game/Game/Server/ServerCmd.h"
#include "Source/Fog/Fog.h"
#include "Source/D2Headers/d2_platform.h"
#include "Source/D2Game/Game/Task.data.h"

#define DEFAULT_SECURITY_COOKIE 0xBB40E64E

#ifndef D2_FREE_AT
#define D2_FREE_AT(p, szFile, nLine) Fog::Memory::FreeClientMemory((p), (szFile), (nLine), 0)
#endif

#ifndef D2_FREE_POOL_AT
#define D2_FREE_POOL_AT(pPool, p, szFile, nLine) Fog::Memory::FreeServerMemory((pPool), (p), (szFile), (nLine), 0)
#endif

#ifndef D2_ALLOC_POOL_AT
#define D2_ALLOC_POOL_AT(pPool, size, szFile, nLine) Fog::Memory::AllocServerMemory((pPool), (size), (szFile), (nLine), 0)
#endif

#ifndef D2_NEW_POOL_AT
#define D2_NEW_POOL_AT(pPool, T, szFile, nLine) ((T*)D2_ALLOC_POOL_AT((pPool), sizeof(T), (szFile), (nLine)))
#endif

static_assert(sizeof(void*) != 4 || sizeof(::D2TaskQueueSlotStrc) == 0x18, "D2_NEW_AT(D2TaskQueueSlotStrc): the 32-bit layout must be the 0x18 bytes 1.14d allocates");
static_assert(sizeof(void*) != 4 || offsetof(::D2TaskNodeStrc, sLink) == 0xc, "the task list links D2TaskNodeStrc at +0xc");


// also labelled: gpTaskQueueListHead, gppTaskQueueHead
static D2LinkNodeStrc gsTaskQueueListHead = {}; D2_STATIC_GUARD(gsTaskQueueListHead, "gsTaskQueueListHead");
// also labelled: lpFrequency_0088c790
LARGE_INTEGER gnPerformanceFrequency = {}; D2_GLOBAL_GUARD(gnPerformanceFrequency, "gnPerformanceFrequency");
static uint32_t gnTaskQueueSlotCounter = 0; D2_STATIC_GUARD(gnTaskQueueSlotCounter, "gnTaskQueueSlotCounter");
static uint32_t gnTaskQueueTailIndex = 0; D2_STATIC_GUARD(gnTaskQueueTailIndex, "gnTaskQueueTailIndex");
uint32_t gbPerformanceCounterAvailable = 0; D2_GLOBAL_GUARD(gbPerformanceCounterAvailable, "gbPerformanceCounterAvailable");
CRITICAL_SECTION aTaskQueueCriticalSections[32] = {}; D2_GLOBAL_GUARD(aTaskQueueCriticalSections, "aTaskQueueCriticalSections");
static _RTL_CRITICAL_SECTION lpCriticalSection_0088caa8 = {}; D2_STATIC_GUARD(lpCriticalSection_0088caa8, "lpCriticalSection_0088caa8");

namespace D2Game::GAME::Task {

// Returns the node before pHead (the list's last node), or NULL when the list is empty.
// Unreferenced out-of-line copy at 005641f0; the queue readers expand it.
D2_INLINE D2LinkNodeStrc * __fastcall LINKLIST_GetLast(D2LinkNodeStrc * pHead) {
    D2LinkNodeStrc* pLast = pHead->pPrev;
    return pLast != pHead ? pLast : nullptr;
}

// Returns the node after pHead (the list's first node), or NULL when the list is empty.
// Unreferenced out-of-line copy at 00564200.
D2_INLINE D2LinkNodeStrc * __fastcall LINKLIST_GetFirst(D2LinkNodeStrc * pHead) {
    if (pHead->pPrev == pHead) {
      return nullptr;
    }

    return pHead->pNext;
}

// Appends pLink to the circular {next, prev} list pList (inserted in front of the head): link.next = pList, link.prev = pList.prev, then both neighbours point at it. Halts (Linklist.h lines 119 ptList / 120 ptLink) on NULL.
// Provenance: asm 00564278..00564282, same body as LINKLIST_InsertBefore (lines 108/109); docs/data/win-assert-oracle.tsv.
void __fastcall TASK_LinkTaskToList(D2LinkNodeStrc * pList, D2LinkNodeStrc * pLink) {
    if (!pList) {
      Fog::Src::ErrorManager::ERROR_UnrecoverableInternalError_Halt("", Fog::Src::ErrorManager::GetInstructionPointer(), 0x77);
      exit(-1);
    } else {
      D2LinkNodeStrc* pPrevNode;
      if (!pLink) {
        Fog::Src::ErrorManager::ERROR_UnrecoverableInternalError_Halt("", Fog::Src::ErrorManager::GetInstructionPointer(), 0x78);
        exit(-1);
      }

      pLink->pNext = pList;
      pPrevNode = pList->pPrev;
      pLink->pPrev = pPrevNode;
      pPrevNode->pNext = pLink;
      pList->pPrev = pLink;
      return;
    }
}

D2LinkNodeStrc * __fastcall TASK_UnlinkTaskFromList(D2LinkNodeStrc * pLink) {
    if (!pLink) {
      Fog::Src::ErrorManager::ERROR_UnrecoverableInternalError_Halt("", Fog::Src::ErrorManager::GetInstructionPointer(), 0x87);
      exit(-1);
    }

    pLink->pNext->pPrev = pLink->pPrev;
    pLink->pPrev->pNext = pLink->pNext;
    return pLink;
}

// Returns the current millisecond tick used to timestamp tasks. Wraps GetTickCount; the return is 32 bits in EAX only - EDX is never written before RET, and the sole caller stores four bytes.
uint32_t __stdcall TASK_GetTimestamp() {
    LARGE_INTEGER perfCount;
    if (gbPerformanceCounterAvailable) {
      QueryPerformanceCounter(&perfCount);
      return (uint32_t)(perfCount.QuadPart * 1000 / gnPerformanceFrequency.QuadPart);
    }

    return GetTickCount();
}

// nSlotToken in EAX: enters aTaskQueueCriticalSections[nSlotToken & 0x1f] and returns gaTaskQueueHeadArray[nSlotToken & 0x1f]; when that slot is NULL it leaves the section again, so a non-NULL result is returned with the section held (release with TASK_LeaveQueueCriticalSection).
// Provenance: asm 00564390..005643be (RET); unreferenced in 1.14d, aligned entry after INT3 padding.
static D2_INLINE D2TaskQueueSlotStrc * __stdcall TASK_EnterQueueCriticalSection(uint32_t nSlotToken) {
    const int nSlot = nSlotToken & 0x1f;
    EnterCriticalSection(&aTaskQueueCriticalSections[nSlot]);
    D2TaskQueueSlotStrc* pSlot = gaTaskQueueHeadArray[nSlot];
    if (!pSlot) {
      LeaveCriticalSection(&aTaskQueueCriticalSections[nSlot]);
    }

    return pSlot;
}

// pSlot in EAX: when non-NULL, calls LeaveCriticalSection(&aTaskQueueCriticalSections[pSlot->nSlotIndex]);
// halts (line 151) when the index is >= 32. Counterpart of TASK_EnterQueueCriticalSection (00564390).
// Unreferenced in 1.14d (entry: aligned start after padding); lines from docs/data/win-assert-oracle.tsv.
static D2_INLINE void __stdcall TASK_LeaveQueueCriticalSection(D2TaskQueueSlotStrc * pSlot) {
    if (!pSlot) {
      return;
    }
    if (pSlot->nSlotIndex >= 0x20) {
      Fog::Src::ErrorManager::ERROR_UnrecoverableInternalError_Halt("", Fog::Src::ErrorManager::GetInstructionPointer(), 0x97);
      exit(-1);
    }

    LeaveCriticalSection(&aTaskQueueCriticalSections[pSlot->nSlotIndex]);
}

// Inserts pTaskNode into pSlot->sTaskList in timestamp order. Register call: pSlot@ECX, pTaskNode@EDX, nDelay@EAX. Adds nDelay to the node's timestamp (+0), walks sTaskList along its +0 links past entries whose timestamp is later (signed difference > 0), and links the node's list link (pTaskNode+0xc) in before the first entry that is not later. Halts at line 0x6c if the walk ends on NULL, 0x6d if the node link is NULL.
// Provenance: asm 00564400..00564459.
static void TASK_InsertTaskAtTimestamp(D2TaskQueueSlotStrc * pSlot, D2TaskNodeStrc * pTaskNode, int32_t nDelay) {
    D2LinkNodeStrc* pDVar1;
    D2LinkNodeStrc* pInsertPos;
    pTaskNode->dwTimestamp += nDelay;
    pInsertPos = pSlot->sTaskList.pNext;
    while (pInsertPos != &pSlot->sTaskList && (int32_t)(((D2TaskNodeStrc*)((char*)pInsertPos - offsetof(D2TaskNodeStrc, sLink)))->dwTimestamp - pTaskNode->dwTimestamp) > 0) {
      pInsertPos = pInsertPos->pNext;
    }

    pDVar1 = &pTaskNode->sLink;
    if (!pInsertPos) {
      Fog::Src::ErrorManager::ERROR_UnrecoverableInternalError_Halt("", Fog::Src::ErrorManager::GetInstructionPointer(), 0x6c);
      exit(-1);
    } else {
      D2LinkNodeStrc* pDVar2;
      if (!pDVar1) {
        Fog::Src::ErrorManager::ERROR_UnrecoverableInternalError_Halt("", Fog::Src::ErrorManager::GetInstructionPointer(), 0x6d);
        exit(-1);
      }

      pDVar1->pNext = pInsertPos;
      pDVar2 = pInsertPos->pPrev;
      pDVar1->pPrev = pDVar2;
      pDVar2->pNext = pDVar1;
      pInsertPos->pPrev = pDVar1;
      return;
    }
}

// Scheduled-task callback that drives one game's server tick. Looks up+locks the game by token (pTaskNode->dwUserData), runs ServerGameLoop and FlushAllClientPackets, then either reschedules itself in the per-bucket task queue (nParam&0x1f) for the next tick, or — if the game is empty/expired (idle >300s or frame in the shutdown window) — disconnects all clients (0xB0 ConnectionTerminated + cleanup), destroys the game by token, and unlinks/frees its task node. Uses the task-queue critical sections; halts via Fog ErrorManager on queue-invariant violations.
// @sourcefile .\GAME\Task.cpp
void __stdcall TASK_GameTickCallback(uint32_t nParam, D2TaskNodeStrc * pTaskNode) {
    D2TaskQueueSlotStrc* pDVar1;
    D2TaskQueueSlotStrc* pFirstSlot;
    PD2TaskNodeLink pFreeNode;
    D2ClientStrc* pNextClient;
    uint32_t nToken;
    nToken = pTaskNode->dwUserData;
    ::SGAMEDATA* pGame;
    pGame = Server::QSERVER_FindAndLockGame(nToken);
    if (!pGame) {
      return;
    }

    Server::ServerGameLoop(pGame);
    Server::FlushAllClientPackets(pGame);
    uint32_t nHighResTime;
    nHighResTime = Fog::Src::LogManager::LOGMGR_GetHighResolutionTime();
    if (pGame->dwLastActivityTime != 1 && nHighResTime - pGame->dwLastActivityTime <= 0x708) {
      DWORD DVar2;
      DVar2 = GetTickCount();
      if (!pGame->nClientsCount) {
        if (!pGame->dwLastUpdateTick) {
          pGame->dwLastUpdateTick = DVar2;
        }
        if (DVar2 - pGame->dwLastUpdateTick > 300000 || pGame->dwGameFrame > 0x5dc && pGame->dwGameFrame < 0x1d4c) {
          goto destroy_game;
        }
      } else {
        pGame->dwLastUpdateTick = 0;
      }

      Server::Unlock(pGame);
      /* LPCRITICAL_SECTION lpCriticalSection for EnterCriticalSection */ EnterCriticalSection(aTaskQueueCriticalSections + (nParam & 0x1f));
      pDVar1 = gaTaskQueueHeadArray[nParam & 0x1f];
      if (!pDVar1) {
        /* LPCRITICAL_SECTION lpCriticalSection for LeaveCriticalSection */ LeaveCriticalSection(aTaskQueueCriticalSections + (nParam & 0x1f));
        return;
      }

      TASK_InsertTaskAtTimestamp(pDVar1, pTaskNode, 0x28);
      if (!(pDVar1->nSlotIndex < 0x20)) {
        Fog::Src::ErrorManager::ERROR_UnrecoverableInternalError_Halt("", Fog::Src::ErrorManager::GetInstructionPointer(), 0x97);
        exit(-1);
      }

      /* LPCRITICAL_SECTION lpCriticalSection for LeaveCriticalSection */ LeaveCriticalSection(aTaskQueueCriticalSections + pDVar1->nSlotIndex);
      return;
    }

    D2ClientStrc* pClient;
    pClient = pGame->pClient;
    while (pClient) {
      pNextClient = pClient->pNext;
      Server::ServerCmd::NET_D2GS_SERVER_Send_0xB0_ConnectionTerminated(pClient->nClientNo);
      Server::ServerCmd::SERVERCMD_SendSingleBytePacket(pClient->nClientNo);
      Clients::CleanUpClient(pGame, pClient->nClientNo, 0);
      pClient = pNextClient;
    }

    destroy_game:
    Server::Unlock(pGame);
    Server::QSERVER_DestroyGameByToken(nToken);
    /* LPCRITICAL_SECTION lpCriticalSection for EnterCriticalSection */ EnterCriticalSection(&lpCriticalSection_0088caa8);
    PD2TaskQueueSlotLink pSlotLink = gsTaskQueueListHead.pNext;
    pDVar1 = gaTaskQueueHeadArray[nParam & 0x1f];
    if (pDVar1) {
      if (!LINKLIST_GetFirst(&gsTaskQueueListHead)) {
        Fog::Src::ErrorManager::ERROR_UnrecoverableInternalError_Halt("", Fog::Src::ErrorManager::GetInstructionPointer(), 0x2ec);
        exit(-1);
      }

      pFirstSlot = ((D2TaskQueueSlotStrc*)((char*)gsTaskQueueListHead.pNext - offsetof(D2TaskQueueSlotStrc, sSlotLink)));
      if (((D2TaskQueueSlotStrc*)((char*)gsTaskQueueListHead.pNext - offsetof(D2TaskQueueSlotStrc, sSlotLink)))->nTaskCount == pDVar1->nTaskCount + 1) {
        /* LPCRITICAL_SECTION lpCriticalSection for EnterCriticalSection */ EnterCriticalSection(aTaskQueueCriticalSections + pFirstSlot->nSlotIndex);
        pFreeNode = LINKLIST_GetFirst(&((D2TaskQueueSlotStrc*)((char*)pSlotLink - offsetof(D2TaskQueueSlotStrc, sSlotLink)))->sTaskList);
        if (!pFreeNode) {
          Fog::Src::ErrorManager::ERROR_UnrecoverableInternalError_Halt("", Fog::Src::ErrorManager::GetInstructionPointer(), 0x2f5);
          exit(-1);
        }

        TASK_UnlinkTaskFromList(pFreeNode);
        /* LPCRITICAL_SECTION lpCriticalSection for LeaveCriticalSection */ LeaveCriticalSection(aTaskQueueCriticalSections + pFirstSlot->nSlotIndex);
        /* LPCRITICAL_SECTION lpCriticalSection for EnterCriticalSection */ EnterCriticalSection(aTaskQueueCriticalSections + pDVar1->nSlotIndex);
        TASK_InsertTaskAtTimestamp(pDVar1, (D2TaskNodeStrc*)((char*)pFreeNode - offsetof(D2TaskNodeStrc, sLink)), 0);
        /* LPCRITICAL_SECTION lpCriticalSection for LeaveCriticalSection */ LeaveCriticalSection(aTaskQueueCriticalSections + pDVar1->nSlotIndex);
        ((D2TaskQueueSlotStrc*)((char*)pSlotLink - offsetof(D2TaskQueueSlotStrc, sSlotLink)))->nTaskCount = ((D2TaskQueueSlotStrc*)((char*)pSlotLink - offsetof(D2TaskQueueSlotStrc, sSlotLink)))->nTaskCount - 1;
      } else {
        pDVar1->nTaskCount--;
        pSlotLink = &pDVar1->sSlotLink;
      }

      TASK_UnlinkTaskFromList(pSlotLink);
      TASK_LinkTaskToList(&gsTaskQueueListHead, pSlotLink);
      D2_FREE_AT(pTaskNode, ".\\GAME\\Task.cpp", 0x309);
    }

    gnTaskQueueTailIndex--;
    /* LPCRITICAL_SECTION lpCriticalSection for LeaveCriticalSection */ LeaveCriticalSection(&lpCriticalSection_0088caa8);
}

// @sourcefile .\GAME\Task.cpp
// 1.14d mac: 001b4c2b
void __stdcall TASK_FreeAllSlots() {
    D2LinkNodeStrc* pSlotLink;
    /* LPCRITICAL_SECTION lpCriticalSection for EnterCriticalSection */ EnterCriticalSection(&lpCriticalSection_0088caa8);
    CRITICAL_SECTION* lpCriticalSection = aTaskQueueCriticalSections;
    uint32_t nSlotOffset = 0;
    do {
      D2TaskQueueSlotStrc* pSlot;
      /* LPCRITICAL_SECTION lpCriticalSection for EnterCriticalSection */ EnterCriticalSection(lpCriticalSection);
      pSlot = gaTaskQueueHeadArray[nSlotOffset];
      if (pSlot) {
        pSlotLink = &pSlot->sSlotLink;
        if (!pSlotLink) {
          Fog::Src::ErrorManager::ERROR_UnrecoverableInternalError_Halt("", Fog::Src::ErrorManager::GetInstructionPointer(), 0x87);
          exit(-1);
        }

        pSlotLink->pNext->pPrev = pSlotLink->pPrev;
        pSlotLink->pPrev->pNext = pSlotLink->pNext;
        D2_FREE_POOL_AT(nullptr, (void*)gaTaskQueueHeadArray[nSlotOffset], ".\\GAME\\Task.cpp", 0x330);
        gaTaskQueueHeadArray[nSlotOffset] = nullptr;
      }

      /* LPCRITICAL_SECTION lpCriticalSection for LeaveCriticalSection */ LeaveCriticalSection(lpCriticalSection);
      nSlotOffset++;
      lpCriticalSection++;
    } while (nSlotOffset < 32);

    /* LPCRITICAL_SECTION lpCriticalSection for LeaveCriticalSection */ gnTaskQueueSlotCounter = 0;
    gnTaskQueueTailIndex = 0;
    LeaveCriticalSection(&lpCriticalSection_0088caa8);
}

// Enqueues a game task: stamps pTaskNode->dwTimestamp with TASK_GetTimestamp(), stores dwCallbackId and dwUserData, then, under lpCriticalSection_0088caa8, links pTaskNode->sLink at the tail of the last slot in the gsTaskQueueListHead ring, under that slot's critical section, bumps the slot's nTaskCount and gnTaskQueueTailIndex, and moves the slot link to the ring tail. Returns 1 when queued, 0 when the ring was uninitialised (it only self-links the head) or empty. Halts on NULL links (lines 0x77, 0x78, 0x6c).
// Provenance: asm 00564a00..00564b1b, EDI is the result (00564a49, 00564b15); RET 4.
// 1.14d mac: 001b4d2b
BOOL __fastcall TASK_EnqueueGameTask(D2TaskNodeStrc * pTaskNode, uint32_t dwCallbackId, uint32_t dwUserData) {
    BOOL bSuccess = 0;
    pTaskNode->dwTimestamp = TASK_GetTimestamp();
    pTaskNode->dwCallbackId = dwCallbackId;
    pTaskNode->dwUserData = dwUserData;
    /* LPCRITICAL_SECTION lpCriticalSection for EnterCriticalSection */ EnterCriticalSection(&lpCriticalSection_0088caa8);
    if (!gsTaskQueueListHead.pNext) {
      gsTaskQueueListHead.pNext = &gsTaskQueueListHead;
      gsTaskQueueListHead.pPrev = &gsTaskQueueListHead;
    } else if (gsTaskQueueListHead.pPrev != &gsTaskQueueListHead && gsTaskQueueListHead.pPrev) {
      D2LinkNodeStrc* pSlotLink = gsTaskQueueListHead.pPrev;
      D2TaskQueueSlotStrc* pSlot = ((D2TaskQueueSlotStrc*)((char*)pSlotLink - offsetof(D2TaskQueueSlotStrc, sSlotLink)));
      /* LPCRITICAL_SECTION lpCriticalSection for EnterCriticalSection */ EnterCriticalSection(&aTaskQueueCriticalSections[pSlot->nSlotIndex]);
      D2LinkNodeStrc* pNewLink = &pTaskNode->sLink;
      D2LinkNodeStrc* pTaskList = &pSlot->sTaskList;
      if (!pTaskList) {
        Fog::Src::ErrorManager::ERROR_UnrecoverableInternalError_Halt("", Fog::Src::ErrorManager::GetInstructionPointer(), 0x77);
        exit(-1);
      }
      if (!pNewLink) {
        Fog::Src::ErrorManager::ERROR_UnrecoverableInternalError_Halt("", Fog::Src::ErrorManager::GetInstructionPointer(), 0x78);
        exit(-1);
      }

      pNewLink->pNext = pTaskList;
      D2LinkNodeStrc* pTail = pTaskList->pPrev;
      pNewLink->pPrev = pTail;
      pTail->pNext = pNewLink;
      pTaskList->pPrev = pNewLink;
      /* LPCRITICAL_SECTION lpCriticalSection for LeaveCriticalSection */ LeaveCriticalSection(&aTaskQueueCriticalSections[pSlot->nSlotIndex]);
      pSlot->nTaskCount++;
      gnTaskQueueTailIndex++;
      pSlotLink->pNext->pPrev = pSlotLink->pPrev;
      pSlotLink->pPrev->pNext = pSlotLink->pNext;
      D2LinkNodeStrc* pHead = gsTaskQueueListHead.pNext;
      if (!pHead) {
        Fog::Src::ErrorManager::ERROR_UnrecoverableInternalError_Halt("", Fog::Src::ErrorManager::GetInstructionPointer(), 0x6c);
        exit(-1);
      }

      pSlotLink->pNext = pHead;
      pTail = pHead->pPrev;
      pSlotLink->pPrev = pTail;
      pTail->pNext = pSlotLink;
      pHead->pPrev = pSlotLink;
      bSuccess = 1;
    }

    /* LPCRITICAL_SECTION lpCriticalSection for LeaveCriticalSection */ LeaveCriticalSection(&lpCriticalSection_0088caa8);
    return bSuccess;
}

void __fastcall TASK_Dispatch(uint32_t nParam, D2TaskNodeStrc * pTaskNode) {
    if (pTaskNode->dwCallbackId) {
      Fog::Src::ErrorManager::ERROR_UnrecoverableInternalError_Halt("", Fog::Src::ErrorManager::GetInstructionPointer(), 0x463);
      exit(-1);
    }

    TASK_GameTickCallback(nParam, pTaskNode);
}

// 1.14d mac: 00002e3e
BOOL __fastcall TASK_ReturnTrue(D2UnitStrc * pItem) {
    return 1;
}

// Registers: pItem (ECX) is passed by the callers but not read.
// 1.14d mac: 00002e48
void __fastcall TASK_Nop(D2UnitStrc * pItem) {

}

void StaticInit_CriticalSection_0088caa8() {
    InitializeCriticalSection(&lpCriticalSection_0088caa8);
    atexit(StaticFini_CriticalSection_0088caa8);
}

// Constructs the 32 task-queue critical sections in aTaskQueueCriticalSections through the compiler's array iterator, InitCriticalSection per element; THREADING_DeleteCriticalSection_Thunk is the matching destructor.
void StaticInit_aTaskQueueCriticalSections() {
    _eh_vector_constructor_iterator_(aTaskQueueCriticalSections, sizeof(CRITICAL_SECTION), 0x20, (void (__fastcall *)(void*))Fog::Src::LogManager::InitCriticalSection, Fog::THREADING_DeleteCriticalSection_Thunk);
    atexit(StaticFini_aTaskQueueCriticalSections);
}

void StaticFini_CriticalSection_0088caa8() {
    DeleteCriticalSection(&lpCriticalSection_0088caa8);
}

void StaticFini_aTaskQueueCriticalSections() {
    _eh_vector_destructor_iterator_(aTaskQueueCriticalSections, sizeof(CRITICAL_SECTION), 0x20, Fog::THREADING_DeleteCriticalSection_Thunk);
}

static void * keep_005641f0 = (0 ? (LINKLIST_GetLast(*(D2LinkNodeStrc * *)0), (void *)0) : (void *)0);
static void * keep_00564200 = (0 ? (LINKLIST_GetFirst(*(D2LinkNodeStrc * *)0), (void *)0) : (void *)0);
static void * keep_00564390 = (0 ? (TASK_EnterQueueCriticalSection(*(uint32_t *)0), (void *)0) : (void *)0);
static void * keep_005643c0 = (0 ? (TASK_LeaveQueueCriticalSection(*(D2TaskQueueSlotStrc * *)0), (void *)0) : (void *)0);

} // namespace D2Game::GAME::Task

// =============================================================================
// Co-located global data definitions
// =============================================================================

namespace D2Game::GAME::Task {

// Initialized data

D2TaskQueueSlotStrc * gaTaskQueueHeadArray[32] = {}; D2_GLOBAL_GUARD(gaTaskQueueHeadArray, "D2Game::GAME::Task::gaTaskQueueHeadArray");

} // namespace D2Game::GAME::Task
