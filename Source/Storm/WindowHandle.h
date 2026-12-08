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
#include "Source/Storm/Source/SEVT.h"

// Forward declarations
struct BigBuffer;
struct BigStack;
struct StormLinkedListStrc;
#ifndef RECON_FPTD_pfnStormMsgIdleCallback
#define RECON_FPTD_pfnStormMsgIdleCallback
typedef int (__stdcall *pfnStormMsgIdleCallback)(int nIdleIteration);
#endif

// Data types
#if !defined(D2_MODULE_LIBRARIES) || defined(D2_MODULE_Storm)
D2_PACKED_BEGIN struct __attribute__((packed)) StormWndRecStrc {
    /* 0x00 */ StormLinkStrc link;
    /* 0x08 */ HWND hWnd;
}; D2_PACKED_END

#endif // D2_MODULE_Storm
namespace Storm::WindowHandle {

// Function declarations
// @blizzard SMsgPopRegisterState (SMSG.CPP)
int __stdcall SMsgPopRegisterState(HWND hWnd);
// @blizzard SMsgPushRegisterState (SMSG.CPP)
uint32_t __stdcall SMsgPushRegisterState(HWND nSubId);
// @blizzard SMsgDispatchMessage (SMSG.CPP)
BOOL __stdcall SMsgDispatchMessage(HWND handle, UINT uMsg, WPARAM nWParam, LPARAM dwLParam, BOOL * pbHandled, LRESULT * plResult);
// @blizzard SMsgRegisterCommand (SMSG.CPP)
void __stdcall SMsgRegisterCommand(HWND hWnd, uint32_t dwContext, pfnSEvtHandler pCallback);
// @blizzard SMsgRegisterKeyDown (SMSG.CPP)
void __stdcall SMsgRegisterKeyDown(HWND hWnd, uint32_t dwContext, pfnSEvtHandler pCallback);
// @blizzard SMsgRegisterKeyUp (SMSG.CPP)
void __stdcall SMsgRegisterKeyUp(HWND hWnd, uint32_t dwContext, pfnSEvtHandler pCallback);
// @blizzard SMsgRegisterMessage (SMSG.CPP)
void __stdcall SMsgRegisterMessage(HWND hWnd, uint32_t dwContext, pfnSEvtHandler pCallback);
// @blizzard SMsgUnregisterCommand (SMSG.CPP)
void __stdcall SMsgUnregisterCommand(HWND hWnd, uint32_t dwKey, pfnSEvtHandler pfnHandler);
// @blizzard SMsgUnregisterKeyDown (SMSG.CPP)
void __stdcall SMsgUnregisterKeyDown(HWND hWnd, uint32_t dwKey, pfnSEvtHandler pfnHandler);
// @blizzard SMsgUnregisterKeyUp (SMSG.CPP)
void __stdcall SMsgUnregisterKeyUp(HWND hWnd, uint32_t dwKey, pfnSEvtHandler pfnHandler);
// @blizzard SMsgUnregisterMessage (SMSG.CPP)
void __stdcall SMsgUnregisterMessage(HWND hWnd, uint32_t dwKey, pfnSEvtHandler pfnHandler);
// Module-private: no other module references these
#if !defined(D2_MODULE_LIBRARIES) || defined(D2_MODULE_Storm)
HWND __stdcall WND_GetActiveWindow();
// @blizzard AddWindow (SMSG.CPP)
void __stdcall SMSG_AddWindow(HWND hWnd);
uintptr_t __thiscall WND_RemoveAndFreeRecord(struct StormLinkedListStrc * pListHead, struct StormWndRecStrc * pRecord);
// @blizzard FindWindow (SMSG.CPP)
struct StormWndRecStrc * __fastcall SMSG_FindWindow(HWND nHandle);
void StaticInit_gWndTrackingList();
// Runs at exit: removes every element from the tracked window list, then unlinks the list head itself.
void StaticFini_gWndTrackingList();
#endif // D2_MODULE_Storm
// 3 internal functions (defined in .cpp)

} // namespace Storm::WindowHandle