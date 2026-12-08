#pragma once
#if defined(D2_MODULE_LIBRARIES) && defined(D2_MODULE_STRICT) && !defined(D2_GATE_FROM_ROOT) && !defined(D2_SEES_D2Win)
#error "D2Win header included by a module that may not use D2Win (original DLL import graph; see module-gates.tsv)"
#endif
#if defined(D2_MODULE_LIBRARIES) && defined(D2_MODULE_STRICT) && !defined(D2_GATE_FROM_ROOT) && !defined(D2_MODULE_D2Win) && !defined(D2_LOADS_D2Win)
#error "internal D2Win header included from another module; include D2Win's public header (see module-gates.tsv)"
#endif

#include <cstdint>
#include <cstddef>
#include <cstdio>
#include <cstdarg>
#include "Source/D2Headers/d2_platform.h"

#ifndef RECON_FPTD_pfnSEvtHandler
#define RECON_FPTD_pfnSEvtHandler
typedef void (__stdcall *pfnSEvtHandler)(void * pData);
#endif

// Forward declarations
struct D2ControlMsg;
struct D2UIMouseMsgStrc;
struct D2WinList;
struct D2WinProgressBar;
#ifndef RECON_FPTD_D2WinWndHandlerFn
#define RECON_FPTD_D2WinWndHandlerFn
typedef void (__stdcall *D2WinWndHandlerFn)(struct D2UIMouseMsgStrc * pMsg);
#endif
#ifndef RECON_FPTD_fpListEntryCallback
#define RECON_FPTD_fpListEntryCallback
typedef BOOL (__stdcall *fpListEntryCallback)(struct D2ControlMsg * pControlMsg);
#endif

// Data types
#include "Source/D2Win/D2Win.h"
namespace D2Win::Forms {

// Function declarations
// Module-private: no other module references these
#if !defined(D2_MODULE_LIBRARIES) || defined(D2_MODULE_D2Win)
// Registers window message/command/key handler based on type. Type 0 = message handler (rejects 0x111/0x101/0x100), type 1 = command, type 2 = key up, type 3 = key down. Forwards to appropriate WND_Register* function.
void __fastcall D2WIN_RegisterWindowHandler(HWND hHandle, int32_t nHandlerType, int32_t nMessage, pfnSEvtHandler pCallback);
// Unregisters window message/command/key handler. Type 0 = message (rejects 0x111/0x101/0x100), type 1 = command, type 2 = key up, type 3 = key down. Forwards to appropriate WND_Unregister* function.
void __fastcall D2WIN_UnregisterWindowHandler(HWND hHandle, int32_t nHandlerType, uint32_t nMessage, pfnSEvtHandler pCallback);
// Registers multiple window handlers from array. Each array entry contains {type, message, callback} triplet. Iterates array and calls RegisterWindowHandler for each entry.
void __fastcall D2WIN_RegisterWindowHandlerArray(HWND hHandle, struct D2WinWndHandlerStrc * pHandlerArray, int32_t nHandlerCount);
// Unregisters multiple window handlers from array. Iterates array and calls UnregisterWindowHandler for each {type, message, callback} triplet.
void __fastcall D2WIN_UnregisterWindowHandlerArray(HWND hHandle, struct D2WinWndHandlerStrc * pHandlerArray, int32_t nHandlerCount);
#endif // D2_MODULE_D2Win

} // namespace D2Win::Forms