#pragma once
#if defined(D2_MODULE_LIBRARIES) && defined(D2_MODULE_STRICT) && !defined(D2_GATE_FROM_ROOT) && !defined(D2_SEES_D2Client)
#error "D2Client header included by a module that may not use D2Client (original DLL import graph; see module-gates.tsv)"
#endif
#if defined(D2_MODULE_LIBRARIES) && defined(D2_MODULE_STRICT) && !defined(D2_GATE_FROM_ROOT) && !defined(D2_MODULE_D2Client) && !defined(D2_LOADS_D2Client)
#error "internal D2Client header included from another module; include D2Client's public header (see module-gates.tsv)"
#endif

#include <cstdint>
#include <cstddef>
#include <cstdio>
#include <cstdarg>
#include "Source/D2Headers/d2_platform.h"
#include "Source/D2Launch/Src/MainMenus.h"

// Forward declarations
struct DC6;
typedef uint32_t DRAWMODE;
struct D2UIMouseMsgStrc;

// Data types
#ifndef D2_DEFINED_D2EscMenuUIFlagStrc
#define D2_DEFINED_D2EscMenuUIFlagStrc
struct D2EscMenuUIFlagStrc {
    /* 0x00 */ int nEnabled;
    /* 0x04 */ int nHideable;
    /* 0x08 */ int nSavedState;
};

#endif // D2_DEFINED_D2EscMenuUIFlagStrc
D2_PACKED_BEGIN struct __attribute__((packed)) D2UIMouseMsgStrc {
    /* 0x00 */ HWND hWnd; // HWND the message was delivered to. Built by Storm::WindowHandle::WND_DispatchWindowMessage @00420b00 as its local hMsgWnd at Stack[-0x24], which it passes to SEvtDispatch as the opaque pData.
    /* 0x04 */ uint32_t uMsg; // Windows message id. WND_DispatchWindowMessage local uMsgL at Stack[-0x20].
    /* 0x08 */ WPARAM nWParam; // WPARAM. WND_DispatchWindowMessage local nMsgWParam at Stack[-0x1c]. Read as a byte virtual-key code by INPUT_FormKeyHandler/INPUT_FormKeyUpHandler.
    /* 0x0C */ D2UIMsgLParamUnion uLParam; // LPARAM. Built by Storm::WindowHandle::WND_DispatchWindowMessage @00420b00 as its local dwMsgLParam at Stack[-0x18]. For mouse messages the low half is the cursor x and the high half the cursor y (76 handlers read it as a ushort pair); for key messages the whole dword is the keyboard flag word, and 14 handlers test bit 30 (0x40000000, auto-repeat). Modelled as the raw LPARAM because that is the only reading true at every site.
    /* 0x10 */ uint32_t nCmdCode; // WM_COMMAND notification code, HIWORD(wParam), else 0. WND_DispatchWindowMessage local nCmdCode at Stack[-0x14].
    /* 0x14 */ uint8_t field_0x14;
    /* 0x15 */ uint8_t field_0x15;
    /* 0x16 */ uint8_t field_0x16;
    /* 0x17 */ uint8_t field_0x17;
    /* 0x18 */ uint32_t bHandled; // Handler sets 1 to mark the message consumed. Returned to the caller through WND_DispatchWindowMessage's pdwResult1.
    /* 0x1C */ LRESULT dwResult; // Handler result, returned through WND_DispatchWindowMessage's pdwResult2.
}; D2_PACKED_END

namespace D2Client::UI::EscMenu {

#if !defined(D2_MODULE_LIBRARIES) || defined(D2_MODULE_D2Client)
// Input handlers, registered while the menu is open (ui.cpp, UI_ESCMENU).
void __stdcall INPUT_EscMenuMouseDown(struct D2UIMouseMsgStrc * pMsg);
void __stdcall INPUT_EscMenuMouseUp(struct D2UIMouseMsgStrc * pMsg);
void __stdcall INPUT_EscMenuNavigateNext(struct D2UIMouseMsgStrc * pMsg);
void __stdcall INPUT_EscMenuNavigatePrev(struct D2UIMouseMsgStrc * pMsg);
void __stdcall INPUT_EscMenuOptionDecrease(struct D2UIMouseMsgStrc * pMsg);
void __stdcall INPUT_EscMenuOptionIncrease(struct D2UIMouseMsgStrc * pMsg);
void __stdcall INPUT_EscMenuExecuteSelection(struct D2UIMouseMsgStrc * pMsg);
// Digits, backspace and escape, for the rows that take a typed number.
void __stdcall INPUT_EscMenuEditKey(struct D2UIMouseMsgStrc * pMsg);
void __stdcall ESCMENU_Initialize();
void __stdcall ESCMENU_Shutdown();
// Opens the menu on a page: 0 main menu, 1 options, then the sub-pages in the order of the Page enum in EscMenu.cpp.
void __fastcall ESCMENU_ShowMenu(int32_t bHideUI, int32_t nMenuIndex);
void __fastcall ESCMENU_RestoreUIState(int32_t bRestoreFlags);
void __stdcall DRAW_EscMenu();
#if !defined(_WIN32) && D2_OS_MAC
void __stdcall ESCMENU_ShowConfirmMenuSave();
BOOL __stdcall ESCMENU_IsQuitRequested();
void __stdcall ESCMENU_ShowConfirmMenuQuit();
#endif
#endif // D2_MODULE_D2Client

} // namespace D2Client::UI::EscMenu
