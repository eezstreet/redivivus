// Fatal-error reporting (FAULT_*, RegisterExitFunction), the Storm-style handler list behind it and
// its linked-list helpers (LINKEDLIST_*, TSList_*). Formerly the D2Hell module. Hand-written.
#pragma once

#include <cstdint>
#include <cstddef>
#include <cstdio>
#include <cstdarg>
#include "Source/D2Headers/d2_platform.h"
#include "Source/Storm/Storm.h"

struct StormLinkedListStrc;

#ifndef RECON_FPTD_pfnFaultError
#define RECON_FPTD_pfnFaultError
typedef void (__stdcall *pfnFaultError)(LPCSTR szFile, int nLine, LPCSTR szExpression);
#endif
#ifndef RECON_FPTD_pfnStormErrorHandler
#define RECON_FPTD_pfnStormErrorHandler
typedef BOOL (__stdcall *pfnStormErrorHandler)(DWORD dwErrorCode, char * szBuffer, DWORD dwBufferSize);
#endif

struct StormFaultHandlerNode {
    /* 0x00 */ void * pPrevLink; // TSLink prev (Storm list: may hold ~&link)
    /* 0x04 */ struct StormFaultHandlerNode * pNext; // TSLink next; <=0 ends the walk next handler; the walk stops at a non-positive link (Storm list tag)
    /* 0x08 */ BOOL (__stdcall *pfnHandler)(DWORD, char *, DWORD);
};

D2_PACKED_BEGIN struct __attribute__((packed)) StormFaultHandlerNodeStrc {
    /* 0x00 */ StormLinkStrc link;
    /* 0x08 */ BOOL (__stdcall *pfnHandler)(DWORD, char *, DWORD);
}; D2_PACKED_END

extern StormLinkedListStrc gFaultHandlerList;

namespace Fog::Src::Fault {

pfnFaultError __fastcall RegisterExitFunction(pfnFaultError pfnNewCallback);
void __stdcall FAULT_TerminateCurrentProcess();
void __fastcall FAULT_ShowErrorAndTerminate(LPCSTR szText);
int __fastcall FAULT_ShowErrorMessageBox(LPCSTR szText);
void __fastcall FAULT_FormatAndShowError(LPCSTR szFile, int nLine, LPCSTR szExpression);
void __fastcall FAULT_RegisterErrorHandler(pfnStormErrorHandler pfnHandler);
void __fastcall FAULT_LookupErrorString(uint32_t nErrorCode, char * szText, int32_t nMaxLen);
void FAULT_ShowFormattedError(uint32_t nErrorCode, ...);
void FAULT_ShowFormattedErrorAndTerminate(uint32_t nErrorCode, ...);
void FAULT_ShowFormattedErrorWithArgs(uint32_t nErrorCode, ...);

struct StormLinkStrc * __thiscall LINKEDLIST_GetNodePointer(struct StormLinkStrc * pLink, intptr_t nLinkOffset);
void __fastcall TSLink_TMESSAGESOURCE_Unlink(struct StormLinkStrc * pLink);
struct StormLinkStrc * __thiscall LINKEDLIST_GetOffset(struct StormLinkedListStrc * pList, void * pItem);
void __thiscall LINKEDLIST_SetNodeValue(struct StormLinkedListStrc * pNode, int32_t dwValue);
void __thiscall LINKEDLIST_InsertNode(struct StormLinkedListStrc * pList, void * pNewItem, int32_t nInsertMode, void * pRefItem);
intptr_t __thiscall LINKEDLIST_GetNodeAt(int * pList, void * nOffset);
void __thiscall LINKEDLIST_RemoveNode(int * pList, struct StormFaultHandlerNodeStrc * pItem);
intptr_t __thiscall LINKEDLIST_GetNodeLinkAtOffset(int * pList, void * nOffset);
void __fastcall TSList_TMESSAGESOURCE_UnlinkAll(struct StormLinkedListStrc * pList);
void __fastcall TSList_TMESSAGESOURCE_Destructor(struct StormLinkedListStrc * pList);
void * __thiscall LINKEDLIST_AllocAndInsertNode(struct StormLinkedListStrc * pList, int32_t nInsertMode, int32_t nExtraSize, uint32_t dwFlags);
FILE * __thiscall LINKEDLIST_DetachNode(FILE * pFile, uint8_t bFree);
void __fastcall TSList_TMESSAGESOURCE_Destructor_5176d3(struct StormLinkedListStrc * pList);
void __fastcall TSList_TMESSAGESOURCE_Clear(struct StormLinkedListStrc * pListHead);
intptr_t __thiscall LINKEDLIST_FindNode(int * pList, void * pNode);
void AtexitCleanup_FreeLinkedListAndCritSec();
// gFaultHandlerList's terminator is the complement of its own address, so it needs a dynamic
// initializer (the decompiler folds ~0x0072fa18 to a constant and loses the self-reference).
void StaticInit_gFaultHandlerList();
void StaticFini_gFaultHandlerList();

}  // namespace Fog::Src::Fault
