// Fatal-error reporting (FAULT_*, RegisterExitFunction), the Storm-style handler list behind it, and
// its linked-list helpers (LINKEDLIST_*, TSList_*). Formerly the D2Hell module. Hand-written home; the
// bodies are the recovered ones.

#include "Source/Fog/Src/Fault.h"
#include "Source/Fog/Fog.h"
#include "Source/D2Headers/d2_platform.h"

#ifndef D2_ALLOC_AT
#define D2_ALLOC_AT(size, szFile, nLine) Fog::Memory::AllocClientMemory((size), (szFile), (nLine), 0)
#endif

#ifndef D2_FREE_AT
#define D2_FREE_AT(p, szFile, nLine) Fog::Memory::FreeClientMemory((p), (szFile), (nLine), 0)
#endif

#ifndef D2_NEW_AT
#define D2_NEW_AT(T, szFile, nLine) ((T*)D2_ALLOC_AT(sizeof(T), (szFile), (nLine)))
#endif

static LPCSTR lpCaption_006cc848 = (LPCSTR)(char*)"Diablo 2.EXE"; D2_STATIC_GUARD(lpCaption_006cc848, "lpCaption_006cc848");
static char s___AUTMESSAGESOURCE___0072f9fc[24] = {
    '.',
    '?',
    'A',
    'U',
    'T',
    'M',
    'E',
    'S',
    'S',
    'A',
    'G',
    'E',
    'S',
    'O',
    'U',
    'R',
    'C',
    'E',
    '@',
    '@',
    '\x00',
    '\x00',
    '\x00',
    '\x00'
}; D2_STATIC_GUARD(s___AUTMESSAGESOURCE___0072f9fc, "s___AUTMESSAGESOURCE___0072f9fc");
StormLinkedListStrc gFaultHandlerList = {
    /* .nLinkOffset = */ 0x0,
    /* .head = */ {
        /* .pPrevLink = */ (StormLinkStrc*)&gFaultHandlerList.head.pPrevLink,
        /* .pNext = */ 0x0
    }
}; D2_GLOBAL_GUARD(gFaultHandlerList, "gFaultHandlerList");
static CRITICAL_SECTION gcsErrorHandlerList = {}; D2_STATIC_GUARD(gcsErrorHandlerList, "gcsErrorHandlerList");
static uint32_t gbFaultHandlerListInitialized = 0; D2_STATIC_GUARD(gbFaultHandlerListInitialized, "gbFaultHandlerListInitialized");
static pfnFaultError g_pfnFaultErrorCallback = (pfnFaultError)0; D2_STATIC_GUARD(g_pfnFaultErrorCallback, "g_pfnFaultErrorCallback");

using namespace Fog::Src::MiscUtil;

namespace Fog::Src::Fault {

// 1.14d mac: 002b6f3c
pfnFaultError __fastcall RegisterExitFunction(pfnFaultError pfnNewCallback) {
    pfnFaultError pfnPrevCallback = g_pfnFaultErrorCallback;
    g_pfnFaultErrorCallback = pfnNewCallback;
    return pfnPrevCallback;
}

#if defined(_WIN32) || !D2_MAC_CARBON
void __stdcall FAULT_TerminateCurrentProcess() {
    UINT uExitCode = -1;
    HANDLE hProcess = GetCurrentProcess();
    /* HANDLE hProcess for TerminateProcess */ TerminateProcess(hProcess, uExitCode);
}
#endif

#if defined(_WIN32) || !D2_MAC_CARBON
void __fastcall FAULT_ShowErrorAndTerminate(LPCSTR szText) {
    /* UINT uType for MessageBoxA */ /* LPCSTR lpCaption for MessageBoxA */ /* LPCSTR lpText for MessageBoxA */ /* HWND hWnd for MessageBoxA */ MessageBoxA((HWND)0x0, szText, "Diablo 2.EXE", 0x2010);
    FAULT_TerminateCurrentProcess();
}
#endif

#if defined(_WIN32) || !D2_MAC_CARBON
int __fastcall FAULT_ShowErrorMessageBox(LPCSTR szText) {
    MessageBoxA((HWND)0x0, szText, lpCaption_006cc848, 0x2010);
    return 1;
}
#endif

#if defined(_WIN32) || !D2_MAC_CARBON
void __fastcall FAULT_FormatAndShowError(LPCSTR szFile, int nLine, LPCSTR szExpression) {
    char szBuffer[512];
    if (g_pfnFaultErrorCallback) {
      (*g_pfnFaultErrorCallback)(szFile, nLine, szExpression);
    }

    /* LPCSTR param_2 for wsprintfA */ /* LPSTR param_1 for wsprintfA */ wsprintfA(szBuffer, "An assertion has failed.\n\nFile:\t\t%s\nLine:\t\t%d\nExpression:\t%s\n\nAbort to exit, Retry to break, Ignore to continue", szFile, nLine, szExpression);
    int nMsgBoxResult = MessageBoxA((HWND)0x0, szBuffer, "Diablo 2.EXE", 0x52212);
    if (nMsgBoxResult == 3) {
      FAULT_TerminateCurrentProcess();
    }
}
#endif

StormLinkStrc * __thiscall LINKEDLIST_GetNodePointer(StormLinkStrc * pLink, intptr_t nLinkOffset) {
    StormLinkStrc* pResult;
    intptr_t pNextItem = pLink->pNext;
    if (pNextItem < 0) {
      pResult = (StormLinkStrc*)~pNextItem;
    } else {
      if (nLinkOffset < 0) {
        nLinkOffset = (intptr_t)pLink - pLink->pPrevLink->pNext;
      }

      pResult = (StormLinkStrc*)(pNextItem + nLinkOffset);
    }

    return pResult;
}

// TSLink<TMESSAGESOURCE>::Unlink: removes one link from its list and clears it.
// Named per redivivus issue #35; a TSLink member used by every TSList<TMESSAGESOURCE> operation.
void __fastcall TSLink_TMESSAGESOURCE_Unlink(StormLinkStrc * pLink) {
    StormLinkStrc* pPrevLink = pLink->pPrevLink;
    if (!pPrevLink) {
      return;
    }

    StormLinkStrc* pNextLink = LINKEDLIST_GetNodePointer(pLink, -1);
    pNextLink->pPrevLink = pPrevLink;
    pLink->pPrevLink->pNext = pLink->pNext;
    pLink->pPrevLink = 0;
    pLink->pNext = 0;
}

D2_INLINE StormLinkStrc * __thiscall LINKEDLIST_GetOffset(StormLinkedListStrc * pList, void * pItem) {
    return pItem ? (StormLinkStrc*)(pList->nLinkOffset + (char*)pItem) : &pList->head;
}

void __thiscall LINKEDLIST_SetNodeValue(StormLinkedListStrc * pNode, int32_t dwValue) {
    pNode->nLinkOffset = dwValue;
    StormLinkStrc* pSVar1 = &pNode->head;
    pSVar1->pPrevLink = pSVar1;
    pNode->head.pNext = ~(uintptr_t)pSVar1;
}

void __thiscall LINKEDLIST_InsertNode(StormLinkedListStrc * pList, void * pNewItem, int32_t nInsertMode, void * pRefItem) {
    StormLinkStrc* pAnchorLink;
    StormLinkStrc* pPrevLinkField;
    StormLinkStrc* pNodeLink = LINKEDLIST_GetOffset(pList, pNewItem);
    if (pNodeLink->pPrevLink) {
      TSLink_TMESSAGESOURCE_Unlink(pNodeLink);
    }
    if (pRefItem) {
      pAnchorLink = LINKEDLIST_GetOffset(pList, pRefItem);
    } else {
      pAnchorLink = &pList->head;
    }

    switch (nInsertMode) {
      case 1:
        {
          pNodeLink->pPrevLink = pAnchorLink;
          pNodeLink->pNext = pAnchorLink->pNext;
          pPrevLinkField = LINKEDLIST_GetNodePointer(pAnchorLink, pList->nLinkOffset);
          pPrevLinkField->pPrevLink = pNodeLink;
          pAnchorLink->pNext = (intptr_t)pNewItem;
          break;
        }
      default:
        {
          pPrevLinkField = pAnchorLink->pPrevLink;
          pNodeLink->pPrevLink = pPrevLinkField;
          pNodeLink->pNext = pPrevLinkField->pNext;
          pPrevLinkField->pNext = (intptr_t)pNewItem;
          pAnchorLink->pPrevLink = pNodeLink;
        }
    }
}

intptr_t __thiscall LINKEDLIST_GetNodeAt(int * pList, void * nOffset) {
    StormLinkStrc* pListNode = LINKEDLIST_GetOffset((StormLinkedListStrc*)pList, nOffset);
    intptr_t nNodeValue = pListNode->pNext;
    if (nNodeValue > 0) {
      return nNodeValue;
    }

    nNodeValue = 0;
    return nNodeValue;
}

void __thiscall LINKEDLIST_RemoveNode(int * pList, StormFaultHandlerNodeStrc * pItem) {
    StormLinkStrc* pNodeLink = LINKEDLIST_GetOffset((StormLinkedListStrc*)pList, pItem);
    TSLink_TMESSAGESOURCE_Unlink(pNodeLink);
}

// @wasnamed LINKEDLIST_GetCount - one name on two different functions.
// @evidence Calls LINKEDLIST_GetOffset(nOffset,p) then returns node[+4].
// It counts nothing. 00426a60 is the real count (returns max(pList[+8],0)).
// @caveat no xrefs - an inlined Storm TS-list template instance. Name is body-derived, not recovered.
intptr_t __thiscall LINKEDLIST_GetNodeLinkAtOffset(int * pList, void * nOffset) {
    StormLinkStrc* pListNode = LINKEDLIST_GetOffset((StormLinkedListStrc*)pList, nOffset);
    return pListNode->pNext;
}

// TSList<TMESSAGESOURCE>::UnlinkAll: unlinks every node without freeing it.
// Named per redivivus issue #35; T from gFaultHandlerList, whose nodes are allocated with .?AUTMESSAGESOURCE@@ (0072f9fc).
void __fastcall TSList_TMESSAGESOURCE_UnlinkAll(StormLinkedListStrc * pList) {
    StormFaultHandlerNodeStrc* pItem;
    while (true) {
      pItem = (StormFaultHandlerNodeStrc*)pList->head.pNext;
      if ((intptr_t)pItem <= 0) {
        pItem = 0;
      }

      if (!pItem) {
        break;
      }

      LINKEDLIST_RemoveNode(&pList->nLinkOffset, pItem);
    }
}

// TSList<TMESSAGESOURCE>::~TSList: UnlinkAll, then unlinks the terminator link. No direct callers; byte-identical to 005176d3.
// Named per redivivus issue #35; T from the UnlinkAll it calls.
void __fastcall TSList_TMESSAGESOURCE_Destructor(StormLinkedListStrc * pList) {
    TSList_TMESSAGESOURCE_UnlinkAll(pList);
    TSLink_TMESSAGESOURCE_Unlink(&pList->head);
}

void * __thiscall LINKEDLIST_AllocAndInsertNode(StormLinkedListStrc * pList, int32_t nInsertMode, int32_t nExtraSize, uint32_t dwFlags) {
    uint32_t* pNewNodeNew = (uint32_t*)Storm::Source::SMem::SMemAlloc(nExtraSize + sizeof(StormFaultHandlerNodeStrc), s___AUTMESSAGESOURCE___0072f9fc, -2, dwFlags | 8);
    uint32_t* pNewNode;
    if (pNewNodeNew) {
      *pNewNodeNew = 0;
      pNewNodeNew[1] = 0;
      pNewNode = pNewNodeNew;
    } else {
      pNewNode = 0;
    }
    if (nInsertMode) {
      LINKEDLIST_InsertNode(pList, pNewNode, nInsertMode, nullptr);
    }

    return pNewNode;
}

FILE * __thiscall LINKEDLIST_DetachNode(FILE * pFile, uint8_t bFree) {
    TSLink_TMESSAGESOURCE_Unlink((StormLinkStrc*)pFile);
    if (bFree & 1) {
      Storm::Source::SMem::MISC_OperatorDeleteShim(pFile);
    }

    return pFile;
}

// Second out-of-line copy of TSList<TMESSAGESOURCE>::~TSList, byte-identical to 00517658. No direct callers; the address suffix keeps the two apart.
// Named per redivivus issue #35; T from the UnlinkAll it calls.
void __fastcall TSList_TMESSAGESOURCE_Destructor_5176d3(StormLinkedListStrc * pList) {
    TSList_TMESSAGESOURCE_UnlinkAll(pList);
    TSLink_TMESSAGESOURCE_Unlink(&pList->head);
}

// TSList<TMESSAGESOURCE>::Clear: unlinks and SMemFrees every node.
// Named per redivivus issue #35; T from the delete tag .?AUTMESSAGESOURCE@@ (0072f9fc).
void __fastcall TSList_TMESSAGESOURCE_Clear(StormLinkedListStrc * pListHead) {
    while (true) {
      FILE* pObject = (intptr_t)pListHead->head.pNext > 0 ? (FILE*)pListHead->head.pNext : nullptr;
      if (!pObject) {
        break;
      }

      LINKEDLIST_DetachNode(pObject, 0);
      Storm::Source::SMem::SMemFree(pObject, s___AUTMESSAGESOURCE___0072f9fc, -2, 0);
    }
}

intptr_t __thiscall LINKEDLIST_FindNode(int * pList, void * pNode) {
    intptr_t nNodeValue = LINKEDLIST_GetNodeAt(pList, pNode);
    LINKEDLIST_DetachNode((FILE*)pNode, 0);
    Storm::Source::SMem::SMemFree(pNode, s___AUTMESSAGESOURCE___0072f9fc, -2, 0);
    return nNodeValue;
}

void AtexitCleanup_FreeLinkedListAndCritSec() {
    EnterCriticalSection(&gcsErrorHandlerList);
    TSList_TMESSAGESOURCE_Clear(&gFaultHandlerList);
    LeaveCriticalSection(&gcsErrorHandlerList);
    DeleteCriticalSection(&gcsErrorHandlerList);
    gbFaultHandlerListInitialized = 0;
}

void __fastcall FAULT_RegisterErrorHandler(pfnStormErrorHandler pfnHandler) {
    if (!gbFaultHandlerListInitialized) {
      /* LPCRITICAL_SECTION lpCriticalSection for InitializeCriticalSection */ InitializeCriticalSection(&gcsErrorHandlerList);
      atexit(AtexitCleanup_FreeLinkedListAndCritSec);
      gbFaultHandlerListInitialized = 1;
    }

    /* LPCRITICAL_SECTION lpCriticalSection for EnterCriticalSection */ EnterCriticalSection(&gcsErrorHandlerList);
    StormFaultHandlerNodeStrc* pHandlerNode = (StormFaultHandlerNodeStrc*)LINKEDLIST_AllocAndInsertNode(&gFaultHandlerList, 1, 0, 0);
    /* LPCRITICAL_SECTION lpCriticalSection for LeaveCriticalSection */ pHandlerNode->pfnHandler = pfnHandler;
    LeaveCriticalSection(&gcsErrorHandlerList);
}

// 1.14d mac: 002b6f56
void __fastcall FAULT_LookupErrorString(uint32_t nErrorCode, char * szText, int32_t nMaxLen) {
    if (gbFaultHandlerListInitialized) {
      EnterCriticalSection(&gcsErrorHandlerList);
      for (StormFaultHandlerNode* pErrorHandler = (intptr_t)gFaultHandlerList.head.pNext > 0 ? (StormFaultHandlerNode*)gFaultHandlerList.head.pNext : nullptr; (intptr_t)pErrorHandler > 0; pErrorHandler = (StormFaultHandlerNode*)(pErrorHandler ? (StormLinkStrc*)(gFaultHandlerList.nLinkOffset + (char*)pErrorHandler) : &gFaultHandlerList.head)->pNext) {
        if (pErrorHandler->pfnHandler(nErrorCode, szText, nMaxLen)) {
          LeaveCriticalSection(&gcsErrorHandlerList);
          return;
        }
      }

      LeaveCriticalSection(&gcsErrorHandlerList);
    }

    Storm::Source::SSTR::SStrCopy(szText, "D2Hell Fault.cpp error.", nMaxLen);
}

#if defined(_WIN32) || !D2_MAC_CARBON
void FAULT_ShowFormattedError(uint32_t nErrorCode, ...) {
    va_list __va;
    va_start(__va, nErrorCode);
    char szFormattedMsg[512];
    char szErrorMsg[512];
    FAULT_LookupErrorString(nErrorCode, szErrorMsg, 0x200);
    /* va_list arglist for wvsprintfA */ /* LPCSTR param_2 for wvsprintfA */ /* LPSTR param_1 for wvsprintfA */ wvsprintfA(szFormattedMsg, szErrorMsg, __va);
    int nMsgBoxResult = MessageBoxA((HWND)0x0, szFormattedMsg, "Diablo 2.EXE", 0x2215);
    if (nMsgBoxResult != 4) {
      FAULT_TerminateCurrentProcess();
    }
}
#endif

#if defined(_WIN32) || !D2_MAC_CARBON
void FAULT_ShowFormattedErrorAndTerminate(uint32_t nErrorCode, ...) {
    va_list __va;
    va_start(__va, nErrorCode);
    char szFormattedMsg[512];
    char szErrorMsg[512];
    FAULT_LookupErrorString(nErrorCode, szErrorMsg, 0x200);
    /* va_list arglist for wvsprintfA */ /* LPCSTR param_2 for wvsprintfA */ /* LPSTR param_1 for wvsprintfA */ wvsprintfA(szFormattedMsg, szErrorMsg, __va);
    FAULT_ShowErrorAndTerminate(szFormattedMsg);
}
#endif

// 1.14d mac: 002b7030
void FAULT_ShowFormattedErrorWithArgs(uint32_t nErrorCode, ...) {
    va_list __va;
    va_start(__va, nErrorCode);
    char szFormattedMsg[512];
    char szErrorMsg[512];
    FAULT_LookupErrorString(nErrorCode, szErrorMsg, 0x200);
    #if !defined(_WIN32) && D2_MAC_CARBON
    vsprintf(szFormattedMsg, szErrorMsg, __va);
    // FAULT_ShowErrorMessageBox, which the Mac build has inlined
    MessageBoxA((HWND)0x0, szFormattedMsg, lpCaption_006cc848, 0x2010);
#else
    /* va_list arglist for wvsprintfA */ /* LPCSTR param_2 for wvsprintfA */ /* LPSTR param_1 for wvsprintfA */ wvsprintfA(szFormattedMsg, szErrorMsg, __va);
    FAULT_ShowErrorMessageBox(szFormattedMsg);
#endif
}
// @evidence MOV EAX,0x72fa18 / NOT EAX / MOV [0x72fa1c],EAX - writes the
// end-of-list terminator into gFaultHandlerList.head.pNext. The .data image
// already carries head.pPrevLink = &gFaultHandlerList.head (0x0072fa18); only
// the ~ptr terminator needs a dynamic initializer.
// @caveat the decompiler CONSTANT-FOLDS ~0x0072fa18 into 0xff8d05e7 and loses
// the self-reference. The emitted C++ must read
//   gFaultHandlerList.head.pNext = (void *)~(uintptr_t)&gFaultHandlerList.head;
// A rebuilt image that stores the literal 0xff8d05e7 makes
// LINKEDLIST_GetNodePointer return ~0xff8d05e7 == 0x0072fa18, i.e. a write to
// the ORIGINAL image address. Address-relative, not a constant.
void StaticInit_gFaultHandlerList() {
    gFaultHandlerList.head.pNext = ~(uintptr_t)&gFaultHandlerList.head;
    atexit(StaticFini_gFaultHandlerList);
}

void StaticFini_gFaultHandlerList() {
    TSList_TMESSAGESOURCE_UnlinkAll(&gFaultHandlerList);
    TSLink_TMESSAGESOURCE_Unlink(&gFaultHandlerList.head);
}

} // namespace Fog::Src::Fault
