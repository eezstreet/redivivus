// Public interface of D2Multi: what other modules of the tree use from it - the functions
// and globals they reference and the types they reach. Ours, not original: the original
// public headers are not in the evidence.

#pragma once
#if defined(D2_MODULE_LIBRARIES) && defined(D2_MODULE_STRICT) && !defined(D2_GATE_FROM_ROOT) && !defined(D2_SEES_D2Multi)
#error "D2Multi header included by a module that may not use D2Multi (original DLL import graph; see module-gates.tsv)"
#endif

#include <cstdint>
#include <cstddef>
#include "Source/D2Headers/d2_platform.h"

// Forward declarations
struct D2CharSelCompStrc;
struct D2ControlMsg;
struct D2ControlStrc;
struct D2IniConfigStrc;
struct D2WinButton;
struct D2WinSmack;
struct DC6;

#ifndef RECON_FPTD_fnAppModeRun
#define RECON_FPTD_fnAppModeRun
typedef int32_t (__fastcall *fnAppModeRun)(struct D2IniConfigStrc * pD2IniConfig);
#endif

// Data types
#include "Source/D2Multi/Src/ComCallback.h"
#include "Source/D2Multi/Src/ComCallback.h"
#ifndef D2_DEFINED_D2ChatDlgUnknown_0x10
#define D2_DEFINED_D2ChatDlgUnknown_0x10
struct D2ChatDlgUnknown_0x10 {
    /* 0x00 */ char * pszText; // Heap copy of the chat line, allocated at .\Src\ChatDlg.cpp:0xc28 and NULL when the caller passed no string.
    /* 0x04 */ int32_t nColor;
    /* 0x08 */ int32_t nLength;
    /* 0x0C */ struct D2ChatDlgUnknown_0x10 * pNext;
};
#endif // D2_DEFINED_D2ChatDlgUnknown_0x10
#ifndef D2_DEFINED_D2LobbyControlsStrc
#define D2_DEFINED_D2LobbyControlsStrc
struct D2LobbyControlsStrc {
    /* 0x00 */ struct D2ControlStrc * pLobbyForm0;
    /* 0x04 */ struct D2ControlStrc * pLobbyForm1;
    /* 0x08 */ struct D2ControlStrc * pLobbyForm2;
    /* 0x0C */ struct D2ControlStrc * pLobbyForm3;
    /* 0x10 */ struct D2ControlStrc * pLobbyForm4;
    /* 0x14 */ struct D2ControlStrc * pLobbyForm5;
    /* 0x18 */ struct D2WinButton * pCtlLobbyCreateButton; // also gpCtlLobbyJoinGame
    /* 0x1C */ struct D2WinButton * pCtlLobbyChannelButton; // also gpCtlLobbyConfirmJoin
    /* 0x20 */ struct D2WinButton * pCtlLobbyJoinButton; // also gpCtlLobbyCreateGame
    /* 0x24 */ struct D2WinButton * pCtlLobbyLadderButton; // also gpCtlLobbyChannelList
    /* 0x28 */ struct D2ControlStrc * pCtlLobbyGameModePanel;
    /* 0x2C */ struct D2ControlStrc * pCtlLobbyUserListPrevPageButton; // also gpCtlLobbyUserListPanel
    /* 0x30 */ struct D2ControlStrc * pCtlLobbyUserListNextPageButton; // also gpCtlLobbyUserListPanel2
    /* 0x34 */ struct D2ControlStrc * pCtlLobbyUserListPrevLineButton; // also gpCtlLobbyFormD
    /* 0x38 */ struct D2ControlStrc * pCtlLobbyUserListNextLineButton; // also gpCtlLobbyFormE
    /* 0x3C */ struct D2ControlStrc * pCtlLobbyUnknownPanel;
    /* 0x40 */ struct D2WinSmack * pCtlLobbyLadderMode;
};
#endif // D2_DEFINED_D2LobbyControlsStrc
#include "Source/D2Multi/OOGUtilities.h"
#ifndef D2_DEFINED_D2SmackerContextStrc
#define D2_DEFINED_D2SmackerContextStrc
struct D2SmackerContextStrc {
    /* 0x00 */ void * hSmack; // struct Smack* returned by _SmackOpen_12; NULL = not open. Passed straight to _SmackWait_4/_SmackDoFrame_4/_SmackNextFrame_4, whose parameter is void* - it is a pointer, not a handle id. Fields read off it match the published RAD Smack layout: +0x04 Width, +0x08 Height, +0x0C Frames, +0x68 NewPalette, +0x6C Palette, +0x374 FrameNum.
    /* 0x04 */ char eMode; // 's'=smk video, 'p'=pcx/bitmap static
    /* 0x05 */ uint8_t nPad[3]; // alignment padding
    /* 0x08 */ int nX; // screen X / width used by blit functions
    /* 0x0C */ int nY; // screen Y / height used by blit functions
};
#endif // D2_DEFINED_D2SmackerContextStrc
#ifndef D2_DEFINED_FORMS_PredefinedFormStrc
#define D2_DEFINED_FORMS_PredefinedFormStrc
D2_PACKED_BEGIN struct __attribute__((packed)) FORMS_PredefinedFormStrc {
    /* 0x00 */ eD2FormType neD2FormType;
    /* 0x04 */ int aParams[4];
    /* 0x14 */ int32_t nExtraParam; // AnimImage = D2WinAnimImage nStaticFrameDelay (40 ms units; records 0xb2/0xb3 give 1); struct DC6* for ImageEx; Button = hotkey virtual-key code passed as D2WinButton nHotkeyVK (0xd VK_RETURN on OK buttons, 0x1b VK_ESCAPE on Cancel/back buttons, 0x26/0x28 arrow keys, 0 = none); generic int for others
    /* 0x18 */ int nLabelAsLocaleStringId;
    /* 0x1C */ struct DC6 * * pDC6;
    /* 0x20 */ BOOL (__stdcall *fpOnPressCallback)(struct D2ControlMsg *);
    /* 0x24 */ void * pTypeArg1; // Constructor argument whose meaning depends on neD2FormType (FORMS_CreateAnyForm): EditBox = fpD2WinEditBoxSubmit* submit callback (e.g. OOGUTIL_SendChatMessageWide); Image = struct D2WinImageHitArea*; AnimImage = FORMS_AnimFrameStrc[5] state table, D2WinAnimImage pAnimFrames (e.g. gaCharSelectAnimFramesAmazon); TextBox = int[3] scrollbar geometry x,y,height (gaMultiTextBoxScrollbarGeom*); Button = initial image index 0/2/4/6 (D2WinButton nCurrentImageIndex); List = item array. Unused (0) for the other types.
    /* 0x28 */ void * pTypeArg2; // Constructor argument whose meaning depends on neD2FormType (FORMS_CreateAnyForm): EditBox = font id pair (gaMenuFormFontParams*); Image = Key* handler; AnimImage = fpD2WinAnimImageNotify* (e.g. MAINMENU_SetAmazonDescription); TextBox = font params (gaMenuFormFontParams*/gaMultiFormFontParams*); Button = Mouse* hover callback (e.g. MAINMENU_DisableControlIfDataNonZero); List = font id pointer; AccountList = font data. Unused (0) for the other types.
    /* 0x2C */ uint32_t nFlagsOrType; // Button = nButtonFlags (D2WinButton +0x40 bit flags: 0, 1, 2, 4, 6, 8, 0x10, 0x20, 0x40 occur); uint32 flags/count for TextBox/EditBox/AccountList
}; D2_PACKED_END
#endif // D2_DEFINED_FORMS_PredefinedFormStrc

// Functions
namespace D2Multi::ChatDlg {
// App mode multiplayer init: stash module handle and return pointer to fAPPMODE_multiplayer_ReturnAppMode_Caller.
fnAppModeRun * (__fastcall AppModeMultiplayerInit)(HMODULE hModule);
// Multiplayer app mode shutdown (no-op).
void __stdcall AppModeMultiplayerShutdown();
// Battle.net game creation and joining functions - handle both realm and open bnet modes
BOOL __fastcall OOGMENU_JoinGame(int16_t nJoinId, char * szGameName, char * szPassword, char * szServerIp);
} // namespace D2Multi::ChatDlg
