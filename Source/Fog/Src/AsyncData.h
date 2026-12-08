#pragma once
#if defined(D2_MODULE_LIBRARIES) && defined(D2_MODULE_STRICT) && !defined(D2_GATE_FROM_ROOT) && !defined(D2_SEES_Fog)
#error "Fog header included by a module that may not use Fog (original DLL import graph; see module-gates.tsv)"
#endif
#if defined(D2_MODULE_LIBRARIES) && defined(D2_MODULE_STRICT) && !defined(D2_GATE_FROM_ROOT) && !defined(D2_MODULE_Fog) && !defined(D2_LOADS_Fog)
#error "internal Fog header included from another module; include Fog's public header (see module-gates.tsv)"
#endif

#include <cstdint>
#include <cstddef>
#include <cstdio>
#include <cstdarg>
#include "Source/D2Headers/d2_platform.h"

// Forward declarations
struct D2MPQFileStrc;
struct D2PoolManagerStrc;
struct D2AsyncDataCallbackStrc;
#ifndef RECON_FPTD_pfnAsyncDataComplete
#define RECON_FPTD_pfnAsyncDataComplete
typedef uint32_t (__stdcall *pfnAsyncDataComplete)(void * pReadBuffer, uint32_t nReadSize, struct D2AsyncDataCallbackStrc * pCallback);
#endif

struct D2AsyncData_Line0x128;

// Data types
#include "Source/Fog/Fog.h"
#include "Source/Fog/Fog.h"
#include "Source/Fog/Fog.h"
namespace Fog::Src::AsyncData {

// Function declarations
// Registers: nEnable in ECX; nReserved (EDX) is 0 at the only call site and not read.
void __fastcall STRUCT_AllocAsyncData(int32_t nEnable, int32_t nReserved);
void __stdcall STRUCT_FreeAsyncData();
struct D2AsyncData_Line0x128 * __fastcall STRUCT_AllocAsyncData_Line0x128(struct D2PoolManagerStrc * pMemory, char * szText1, int32_t bAsync, uint32_t nFileOffset, uint32_t nReadSize, void * pReadBuffer, struct D2AsyncDataCallbackStrc * pCallback, int nPriority, char * szText2, int32_t nLine);
uint32_t __fastcall ASYNCDATA_IsComplete(struct D2AsyncData_Line0x128 * pAsyncData);
void * __fastcall ASYNCDATA_GetResult(struct D2AsyncData_Line0x128 * pAsyncData);
// Returns pAsyncData->nReadSize (+0x40; set by STRUCT_AllocAsyncData_Line0x128 and by the completion copy); halts on a bad tag.
// The SOUNDHDR callers add the result to their loaded-byte counters.
uint32_t __fastcall ASYNCDATA_GetReadSize(struct D2AsyncData_Line0x128 * pAsyncData);
void __fastcall ASYNCDATA_Free(struct D2AsyncData_Line0x128 * pAsyncData);
// Module-private: no other module references these
#if !defined(D2_MODULE_LIBRARIES) || defined(D2_MODULE_Fog)
void __fastcall ASYNCDATA_CancelAndCleanup(struct D2AsyncData_Line0x128 * pAsyncData);
struct D2AsyncDataSlotStrc * __stdcall ASYNCDATA_AllocSlot();
// Sets pAsyncData->nPriority (+0x44). Halts (AsyncData.cpp lines 0x1da/0x1db/0x1dc) on NULL, a bad 0x41737960 tag in nFlags, or nPriority > 0.
// While gnAsyncDataPriorityDeferDepth > 0 the change is queued: the first time it saves the old value in nPriorityBeforeDefer, sets nFlags |= 8 and pushes the entry on
// gpAsyncDataDeferredList (later calls only raise nPriority). Otherwise, if the value changes, it calls SFILE_SetRequestPriorityByBuffer(pReadBuffer, nPriority).
// Entry proven by asm: aligned start after ASYNCDATA_IsComplete's RET, ECX/EDX validated before use; no static callers.
void __fastcall ASYNCDATA_SetPriority(struct D2AsyncData_Line0x128 * pAsyncData, int nPriority);
// bDefer != 0: increments gnAsyncDataPriorityDeferDepth. bDefer == 0: halts if the depth is not > 0 (AsyncData.cpp line 0x211), decrements it, and at 0 walks
// gpAsyncDataDeferredList: re-applies nPriority through SFILE_SetRequestPriorityByBuffer when it differs from nPriorityBeforeDefer, clears nFlags bit 8,
// nPriorityBeforeDefer and pNextDeferred, then empties the list.
// Entry proven by asm: starts right after ASYNCDATA_SetPriority's RET, own prologue PUSH EBX; no static callers.
void __fastcall ASYNCDATA_DeferPriorityUpdates(BOOL bDefer);
void __fastcall ASYNCDATA_WaitForCompletion(struct D2AsyncData_Line0x128 * pAsyncData);
#endif // D2_MODULE_Fog

} // namespace Fog::Src::AsyncData