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
#include "Source/Storm/Source/SFile.h"

// Forward declarations
struct StormLinkedListStrc;
#ifndef RECON_FPTD_pfnSEvtHandler
#define RECON_FPTD_pfnSEvtHandler
typedef void (__stdcall *pfnSEvtHandler)(void * pData);
#endif

// Data types
#ifndef D2_DEFINED_BREAKCMD
#define D2_DEFINED_BREAKCMD
D2_PACKED_BEGIN struct __attribute__((packed)) BREAKCMD {
    /* 0x00 */ StormLinkStrc m_link;
    /* 0x08 */ void * pData;
}; D2_PACKED_END

#endif // D2_DEFINED_BREAKCMD
#ifndef D2_DEFINED_D2SevtHandlerNodeStrc
#define D2_DEFINED_D2SevtHandlerNodeStrc
struct D2SevtHandlerNodeStrc {
    /* 0x00 */ uint32_t dwKey; // handler key matched against SEvtDispatch arg3
    /* 0x04 */ uint32_t nPriority; // registration counter; chain is walked in descending order
    /* 0x08 */ void (__stdcall *pfnHandler)(void *); // callback invoked with SEvtDispatch arg4
    /* 0x0C */ struct D2SevtHandlerNodeStrc * pNext; // next node in the hash bucket chain
};

#endif // D2_DEFINED_D2SevtHandlerNodeStrc
#ifndef D2_DEFINED_D2SevtHandlerTableStrc
#define D2_DEFINED_D2SevtHandlerTableStrc
struct D2SevtHandlerTableStrc {
    /* 0x00 */ struct D2SevtHandlerNodeStrc * * pBuckets; // bucket heads, nBucketCount entries
    /* 0x04 */ uint32_t nBucketCount; // power of two; bucket = key & (nBucketCount - 1)
    /* 0x08 */ uint32_t nHandlerCount; // decremented by SEvtUnregisterHandler
    /* 0x0C */ struct D2SevtHandlerTableStrc * pPrevState; // table saved by SEvtPushState, restored by SEvtPopState
};

#endif // D2_DEFINED_D2SevtHandlerTableStrc
#ifndef D2_DEFINED_D2SevtTypeEntryStrc
#define D2_DEFINED_D2SevtTypeEntryStrc
struct D2SevtTypeEntryStrc {
    /* 0x00 */ uint32_t dwType;
    /* 0x04 */ uintptr_t dwSubType;
    /* 0x08 */ uint32_t dwSequence;
    /* 0x0C */ struct D2SevtHandlerTableStrc * pHandlerTable;
    /* 0x10 */ struct D2SevtTypeEntryStrc * pNext;
};

#endif // D2_DEFINED_D2SevtTypeEntryStrc
#if !defined(D2_MODULE_LIBRARIES) || defined(D2_MODULE_Storm)
D2_PACKED_BEGIN struct __attribute__((packed)) StormBreakCmdStrc {
    /* 0x00 */ StormLinkStrc link;
    /* 0x08 */ void * pData;
}; D2_PACKED_END

#endif // D2_MODULE_Storm
namespace Storm::Source::SEVT {

// Function declarations
// Module-private: no other module references these
#if !defined(D2_MODULE_LIBRARIES) || defined(D2_MODULE_Storm)
// Calculates the next power of 2 greater than or equal to a given value passed in ECX. Used for sizing hash tables and event handler arrays. Returns the smallest power of 2 that can contain the input value times 2 plus 2.
uint32_t __fastcall SEVT_NextPowerOf2(uint32_t nValue);
// @sourcefile .\SOURCE\SEVT.CPP
// @blizzard CopyIdHashTable (SEVT.CPP)
void __stdcall SEVT_CopyIdHashTable(struct D2SevtHandlerTableStrc * pDstTable, struct D2SevtHandlerTableStrc * pSrcTable);
// Pushes a saved copy of an event type's handler table. Finds the (eventId, subId) event, allocates a new 0x10-byte table, duplicates the current one into it with SEVT_CopyEventHandlerTable, links the old table as its predecessor at [3], and installs the copy as the event's current table.
// @oracle SEvtPushState
// @oracle-source PEF traceback-table function name .SEvtPushState @10017ab0 in Mac PPC 1.10b Storm. Internal (not in the 337-name export table), but a first-party compiler-emitted symbol.
// @rename-basis Behaviour. It is the push half of a per-event handler-table stack: allocate, copy, chain the previous table, install. SEvtPopState 004269c0 is the exact inverse and is the only other user of that [3] predecessor link. The PPC SEvt module has exactly these two state functions and no other save/restore pair.
// @former-name SEVT_SnapshotEventHandlers
// @sourcefile .\SOURCE\SEVT.CPP
BOOL __stdcall SEvtPushState(uint32_t nEventId, uintptr_t nSubId);
// Registers an event handler: allocates a handler node keyed by dwKey and links it into the handler table for (dwEventId, dwSubId); pfnHandler must be non-NULL and dwReserved zero. SEvtDispatch matches its key argument against the stored key.
// Storm export SEvtRegisterHandler (export name list and Mac PPC 1.10b traceback).
int __stdcall SEvtRegisterHandler(uint32_t dwEventId, uintptr_t dwSubId, uint32_t dwKey, int dwReserved, pfnSEvtHandler pfnHandler);
// Removes one registered handler from an event type.
// @oracle SEvtUnregisterHandler
// @oracle-source Storm export name list, and the PEF traceback-named body .SEvtUnregisterHandler @10017460 in Mac PPC 1.10b Storm
// @rename-basis Behaviour plus argument count, both confirmed against the PPC. Four arguments here, and .SEvtUnregisterHandler reads exactly r3..r6. It finds the (eventId, subId) event, indexes its HANDLER table by arg3 and unlinks the handler nodes whose node[0] equals arg3 and whose node[2] - the callback stored by SEvtRegisterHandler - equals arg4, decrementing the per-event handler count at pEvent[3]+8. The event record itself survives. SEvtUnregisterType 00426810 takes only two arguments (and .SEvtUnregisterType reads only r3, r4), frees every handler table and deletes the event record.
// @former-name SEVT_RemoveEventCallback (invented)
// @note Ghidra types node[0]/node[2]/node[3] through a bogus FILE* (_ptr/_base/_flag); the record is {key, priority, pfnHandler, next}.
BOOL __stdcall SEvtUnregisterHandler(uint32_t nEventId, uintptr_t nSubId, uint32_t dwKey, pfnSEvtHandler pfnHandler);
// Removes an entire event type and all of its handlers.
// @oracle SEvtUnregisterType
// @oracle-source Storm export name list, and the PEF traceback-named body .SEvtUnregisterType @10017290 in Mac PPC 1.10b Storm
// @rename-basis Behaviour plus argument count, both confirmed against the PPC. Two arguments here, and .SEvtUnregisterType reads only r3 and r4 and then computes "xor r28, r26, r27" - the same eventId ^ subId bucket hash this function uses. With two arguments it cannot name a handler. It walks the event's whole stack of handler tables freeing each with SEVT_FreeEventHandlerTable, then unlinks and frees the event record from its hash bucket and decrements gnSevtRegisteredEventCount. Removing the (eventId, subId) entry itself is what "type" means here.
// @former-name SEVT_UnregisterEvent (invented)
BOOL __stdcall SEvtUnregisterType(uint32_t nEventId, uintptr_t nSubId);
// Pops the handler table most recently pushed for an event type. Finds the (eventId, subId) event, frees its current handler table and reinstates the predecessor stored at table[3]; when there is no predecessor it calls SEvtUnregisterType to remove the event entirely.
// @oracle SEvtPopState
// @oracle-source PEF traceback-table function name .SEvtPopState @10017bd0 in Mac PPC 1.10b Storm. Internal (not in the 337-name export table), but a first-party compiler-emitted symbol.
// @rename-basis Behaviour. The exact inverse of SEvtPushState 00426370: it consumes the [3] predecessor link that only PushState writes. Two arguments (eventId, subId), so it names no handler. Not SEvtUnregisterType - it delegates to it in the no-predecessor case, so it cannot be it.
// @former-name SEVT_UndoLastRegistration
BOOL __stdcall SEvtPopState(uint32_t nEventId, uintptr_t nSubId);
// Gets the value stored at a specific index within a linked list. Returns the value field at offset+4 from the node pointer. Handles NULL input by defaulting to the list head at this+8.
intptr_t __thiscall LINKEDLIST_GetValueAtIndex(struct StormLinkedListStrc * pListHead, struct StormLinkStrc * nNode);
// Requests that the handler chain currently being dispatched for a given pData be abandoned. Under SEvt's critical section it allocates a 0xc-byte node tagged __AUBREAKCMD__, links it into the break-command list and stores the caller's pData at node[2].
// @oracle SEvtBreakHandlerChain
// @oracle-source PEF traceback-table function name .SEvtBreakHandlerChain @10018360 in Mac PPC 1.10b Storm. Internal (not in the 337-name export table), but a first-party compiler-emitted symbol.
// @rename-basis Behaviour, and the two halves are in this binary. This is the only producer of the break-command queue that SEvtDispatch 00426f90 consumes: SEvtDispatch scans that same list for an entry whose node[2] equals its own pData argument and, on a hit, unlinks it and stops walking the handler chain. Both sides take the same lock, lpCriticalSection_0077930c, which is SEvt's - not the input or window system's.
// @former-name INPUT_AllocAndEnqueueCommand (invented, and in the wrong module - it has nothing to do with input)
// @namespace-fix moved Global -> Storm::Source::SEVT
// @todo the list head it writes is still labelled gnUnnamedMessageBoxType; it is the SEvt break-command list head at 007088e8.
int __stdcall SEvtBreakHandlerChain(void * pUnderMouse);
// Unlinks a node from the list, frees its memory, and returns the masked count value. Combines unlinking logic with memory cleanup and count extraction. Always deallocates via SMemFree after unlinking.
struct BREAKCMD * __thiscall LINKEDLIST_UnlinkFreeAndGetCount(struct StormLinkedListStrc * pListHead, struct StormLinkStrc * pNode);
// Dispatches an event: looks the (eventId, subId) pair up in the hash table and invokes every handler whose key matches arg3, walking the chain in descending registration-counter (priority) order. Locks SEvt's critical section and drains the break-command queue that SEvtBreakHandlerChain 00426e80 feeds.
// @oracle SEvtDispatch
// @oracle-source Storm export name list, and the PEF traceback-named body .SEvtDispatch @10017d50 in Mac PPC 1.10b Storm
// @rename-basis Behaviour. The only function in SEVT that invokes registered handler callbacks: SEVT_LookupEvent(arg1, arg2), then walks the event's handler table selecting nodes whose node[0] equals arg3 with a strictly decreasing node[1] priority, calling node[2] with arg4 as its single argument, and returning whether any handler ran. Nothing in the body is Windows-message specific - the old name's uMsg is the handler key that SEvtRegisterHandler stores at node[0], and the callback receives only arg4.
// @former-name SEVT_DispatchWindowMessage (invented. Its caller WND_DispatchWindowMessage 00420b00 is the Windows-message layer; this is not.)
BOOL __stdcall SEvtDispatch(uint32_t dwEventId, uintptr_t dwSubId, uint32_t dwKey, void * pData);
void StaticInit_gSevtBreakCmdList();
void StaticInit_CriticalSection_0077930c();
void StaticFini_CriticalSection_0077930c();
// Runs at exit: removes every element from the SEvt break command list, then unlinks the list head itself.
void StaticFini_gSevtBreakCmdList();
#endif // D2_MODULE_Storm
// 2 internal functions (defined in .cpp)

} // namespace Storm::Source::SEVT