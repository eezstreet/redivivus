// Public interface of D2Launch: what other modules of the tree use from it - the functions
// and globals they reference and the types they reach. Ours, not original: the original
// public headers are not in the evidence.

#pragma once
#if defined(D2_MODULE_LIBRARIES) && defined(D2_MODULE_STRICT) && !defined(D2_GATE_FROM_ROOT) && !defined(D2_SEES_D2Launch)
#error "D2Launch header included by a module that may not use D2Launch (original DLL import graph; see module-gates.tsv)"
#endif

#include <cstdint>
#include <cstddef>
#include "Source/D2Headers/d2_platform.h"

// Forward declarations
struct D2CharSelCompStrc;
struct D2CompCofListNodeStrc;
struct D2ControlStrc;
struct D2IniConfigStrc;
union D2UIMsgLParamUnion;
struct D2UIMsgMousePosStrc;
struct D2WinAnimImage;
struct DC6;

#ifndef RECON_FPTD_fnAppModeRun
#define RECON_FPTD_fnAppModeRun
typedef int32_t (__fastcall *fnAppModeRun)(struct D2IniConfigStrc * pD2IniConfig);
#endif
#ifndef RECON_FPTD_fpRequiredUserAction
#define RECON_FPTD_fpRequiredUserAction
typedef BOOL (*fpRequiredUserAction)();
#endif

// Data types
#ifndef D2_DEFINED_D2BNetRealmEntryStrc
#define D2_DEFINED_D2BNetRealmEntryStrc
struct D2BNetRealmEntryStrc {
    /* 0x00 */ char * szName; // realm name, AllocClientMemory copy (MAINMENU_QueryAndBuildRealmList 0x119f); qsort key of MAINMENU_CompareRealmNames
    /* 0x04 */ char * szDescription; // realm description (0x11a4)
};
#endif // D2_DEFINED_D2BNetRealmEntryStrc
#include "Source/D2Launch/Src/CharSel.h"
#include "Source/D2Launch/Src/CharSel.h"
#ifndef D2_DEFINED_D2UIMsgMousePosStrc
#define D2_DEFINED_D2UIMsgMousePosStrc
struct D2UIMsgMousePosStrc {
    operator uint32_t() const { return *reinterpret_cast<const uint32_t*>(this); }

    /* 0x00 */ uint16_t nMouseX; // LOWORD(lParam): cursor x
    /* 0x02 */ uint16_t nMouseY; // HIWORD(lParam): cursor y
};
#endif // D2_DEFINED_D2UIMsgMousePosStrc
#ifndef D2_DEFINED_D2UIMsgLParamUnion
#define D2_DEFINED_D2UIMsgLParamUnion
union D2UIMsgLParamUnion {
    /* 0x00 */ LPARAM nLParam; // raw LPARAM; key messages test bit 30 (auto-repeat)
    /* 0x00 */ int32_t bState; // D2ControlMsg notifies: the control's 32-bit state word
    /* 0x00 */ D2UIMsgMousePosStrc sMousePos; // mouse messages: x in the low word, y in the high word
};
#endif // D2_DEFINED_D2UIMsgLParamUnion
#ifndef D2_DEFINED_D2ControlMsg
#define D2_DEFINED_D2ControlMsg
D2_PACKED_BEGIN struct __attribute__((packed)) D2ControlMsg {
    /* 0x00 */ struct D2ControlStrc * pControl;
    /* 0x04 */ int uMsg;
    /* 0x08 */ WPARAM wParam;
    /* 0x0C */ D2UIMsgLParamUnion uLParam; // LPARAM; same slot as D2UIMouseMsgStrc.uLParam
    /* 0x10 */ uint32_t nCmdCode; // WM_COMMAND notification code; same slot as D2UIMouseMsgStrc.nCmdCode
    /* 0x14 */ uint32_t dwReserved; // Zeroed by the stack builders (D2WINBUTTON_HandleMouseWheel); no forms handler reads it
    /* 0x18 */ uint32_t bHandled; // Handler sets 1 to mark the message consumed
    /* 0x1C */ uint32_t dwResult; // Handler result
}; D2_PACKED_END
#endif // D2_DEFINED_D2ControlMsg
#include "Source/D2Launch/Src/CharSel.h"
#ifndef D2_DEFINED_D2WinAnimImageNotifyStrc
#define D2_DEFINED_D2WinAnimImageNotifyStrc
// The head of a D2ControlMsg (pControl, uMsg, wParam, uLParam): ClickOnClassCreate passes its
// D2ControlMsg to the same handlers, so the slots follow that packed layout on every ABI.
D2_PACKED_BEGIN struct __attribute__((packed)) D2WinAnimImageNotifyStrc {
    /* 0x00 */ struct D2WinAnimImage * pAnimImage; // Written from ESI at 005004e7 (MOV [EBP-0x24],ESI) - the animation being notified
    /* 0x04 */ uint32_t unk_04; // Not written by the only producer D2WINANIMIMAGE_UpdateFrame @00500480
    /* 0x08 */ WPARAM unk_08; // Not written by the only producer D2WINANIMIMAGE_UpdateFrame @00500480
    /* 0x0C */ BOOL bStateIsOne; // Written from ECX at 005004ea (SETZ CL on EAX==1) - the new animation state equals 1
}; D2_PACKED_END
#endif // D2_DEFINED_D2WinAnimImageNotifyStrc

// Functions
namespace D2Launch {
// App mode launcher init: stash module handle and return pointer to fAPPMODE_launcher_ReturnAppMode_Caller.
fnAppModeRun * (__fastcall AppModeLauncherInit)(HMODULE hModule);
// Launcher app mode shutdown (no-op).
void __stdcall AppModeLauncherShutdown();
} // namespace D2Launch
namespace D2Launch::MainMenus {
BOOL fpRequiredUserAction();
BOOL fpInsertPlayCd();
BOOL fpInsertExpansionCd();
} // namespace D2Launch::MainMenus

// Globals
#if !defined(_WIN32) && D2_OS_MAC
extern uint8_t fpInsertPlayCd;
#else
extern uint32_t fpInsertPlayCd;
#endif
