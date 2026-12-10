#include "Source/D2Client/UI/UiLayout.h"
#include "Source/D2Client/Engine/Cursor.h"
#include "Source/D2CMP/D2CMP.h"
#include "Source/D2Client/Core/Archive.h"
#include "Source/D2Client/D2GfxDataStrc.h"
#include "Source/D2Client/Engine/Gfx.h"
#include "Source/D2Client/Engine/GfxUtil.h"
#include "Source/D2Client/Message.h"
#include "Source/D2Client/UI/EscMenu.h"
#include "Source/D2Client/UI/ui.h"
#include "Source/D2Client/Unit/Player.h"
#include "Source/D2Common/D2UnitStrc.h"
#include "Source/D2gfx/D2gfx.public.h"
#include "Source/Fog/Fog.h"
#include "Source/D2Client/D2Client.globals.h"
#include "Source/D2Headers/d2_platform.h"
#include "Source/D2Client/Engine/Cursor.data.h"

static D2UIFlagInitStrc gUIFlagGeneralInit[3] = {
    {
        /* .eEventType = */ 0x0,
        /* .nMessageOrKeyCode = */ 0x200,
        /* .pfHandler = */ &D2Client::Cursor::UI_HandleMousePositionUpdate
    },
    {
        /* .eEventType = */ 0x0,
        /* .nMessageOrKeyCode = */ 0xa0,
        /* .pfHandler = */ &D2Client::Cursor::UI_HandleCursorMouseDown
    },
    {
        /* .eEventType = */ 0x0,
        /* .nMessageOrKeyCode = */ 0x202,
        /* .pfHandler = */ &D2Client::Cursor::UI_HandleCursorMouseUp
    }
}; D2_STATIC_GUARD(gUIFlagGeneralInit, "gUIFlagGeneralInit");
static D2CursorDataStrc CursorData[7] = {
    {
        /* .bAnimated = */ 0x0,
        /* .nFrameOffset = */ 0x0,
        /* .nMaxFrames = */ 0x1,
        /* .nAnimStep = */ 0x0,
        /* .bKeyPressSwitch = */ 0x1,
        /* .pFunction = */ &D2Client::Cursor::MOUSE_DrawCursorSprite,
        /* .szCursorname = */ (char*)"Gaunt"
    },
    {
        /* .bAnimated = */ 0x1,
        /* .nFrameOffset = */ 0x0,
        /* .nMaxFrames = */ 0x8,
        /* .nAnimStep = */ 0x0,
        /* .bKeyPressSwitch = */ 0x1,
        /* .pFunction = */ &D2Client::Cursor::MOUSE_DrawCursorSprite,
        /* .szCursorname = */ (char*)"grasp"
    },
    {
        /* .bAnimated = */ 0x1,
        /* .nFrameOffset = */ 0x0,
        /* .nMaxFrames = */ 0x8,
        /* .nAnimStep = */ 0x40,
        /* .bKeyPressSwitch = */ 0x1,
        /* .pFunction = */ &D2Client::Cursor::MOUSE_DrawCursorSprite,
        /* .szCursorname = */ (char*)"ohand"
    },
    {
        /* .bAnimated = */ 0x1,
        /* .nFrameOffset = */ 0x1,
        /* .nMaxFrames = */ 0x8,
        /* .nAnimStep = */ 0x20,
        /* .bKeyPressSwitch = */ 0x1,
        /* .pFunction = */ &D2Client::Cursor::MOUSE_DrawCursorSprite,
        /* .szCursorname = */ (char*)"orotate"
    },
    {
        /* .bAnimated = */ 0x1,
        /* .nFrameOffset = */ 0x1,
        /* .nMaxFrames = */ 0x8,
        /* .nAnimStep = */ 0x40,
        /* .bKeyPressSwitch = */ 0x1,
        /* .pFunction = */ &D2Client::Cursor::MOUSE_DrawCursorSprite,
        /* .szCursorname = */ (char*)"ppress"
    },
    {
        /* .bAnimated = */ 0x1,
        /* .nFrameOffset = */ 0x1,
        /* .nMaxFrames = */ 0x8,
        /* .nAnimStep = */ 0x40,
        /* .bKeyPressSwitch = */ 0x1,
        /* .pFunction = */ &D2Client::Cursor::MOUSE_DrawCursorSprite,
        /* .szCursorname = */ (char*)"protate"
    },
    {
        /* .bAnimated = */ 0x0,
        /* .nFrameOffset = */ 0x0,
        /* .nMaxFrames = */ 0x1,
        /* .nAnimStep = */ 0x0,
        /* .bKeyPressSwitch = */ 0x0,
        /* .pFunction = */ &D2Client::Cursor::UI_DrawCursorIcon,
        /* .szCursorname = */ s_buysell_006d6b50
    }
}; D2_STATIC_GUARD(CursorData, "CursorData");
static int gnCursorDataCount = 0x7; D2_STATIC_GUARD(gnCursorDataCount, "gnCursorDataCount");
// The cursor table walk steps 7 dwords per D2CursorDataStrc from its szCursorname, which sits at +24; the
// record holds two pointers on x64.
#if D2_ARCH_X86
#define D2_CURSOR_NEXT_NAME(pp) ((pp) += 7)
#define D2_CURSOR_NAME_OFFSET 24
#elif D2_ARCH_X64 || D2_ARCH_ARM64
#define D2_CURSOR_NEXT_NAME(pp) ((pp) = (char**)((char*)(pp) + sizeof(D2CursorDataStrc)))
#define D2_CURSOR_NAME_OFFSET offsetof(D2CursorDataStrc, szCursorname)
#endif

namespace D2Client::Cursor {
int MouseY = 0; D2_GLOBAL_GUARD(MouseY, "D2Client::Cursor::MouseY");
int MouseX = 0; D2_GLOBAL_GUARD(MouseX, "D2Client::Cursor::MouseX");
} // namespace D2Client::Cursor
static int gnCursorType = 0; D2_STATIC_GUARD(gnCursorType, "gnCursorType");
static D2UnitStrc * pCursorItem = 0; D2_STATIC_GUARD(pCursorItem, "pCursorItem");
namespace D2Client::Cursor {
DC6 * pCursorsDC6[7] = {}; D2_GLOBAL_GUARD(pCursorsDC6, "D2Client::Cursor::pCursorsDC6");
int nCursorDataIndex = 0; D2_GLOBAL_GUARD(nCursorDataIndex, "D2Client::Cursor::nCursorDataIndex");
} // namespace D2Client::Cursor
int32_t gCursorAnimationFrame = 0; D2_GLOBAL_GUARD(gCursorAnimationFrame, "gCursorAnimationFrame");
static uint32_t gnCursorAnimStartTick = 0; D2_STATIC_GUARD(gnCursorAnimStartTick, "gnCursorAnimStartTick");
namespace D2Client::Cursor {
int ItemTypeOnHand = 0; D2_GLOBAL_GUARD(ItemTypeOnHand, "D2Client::Cursor::ItemTypeOnHand");
} // namespace D2Client::Cursor

namespace D2Client::Cursor {

// Returns CursorData[nCursor].bAnimated. Halts (Cursor.cpp line 132, assert NUM_CURSORS == nCursorTableSize) unless gnCursorDataCount is 7, and (line 133) when nCursor >= 7.
// Unreferenced in 1.14d (entry: aligned start after padding); was undefined code hidden by a CALL_RETURN override on its halt call. Lines from docs/data/win-assert-oracle.tsv.
static inline BOOL __stdcall CURSOR_IsAnimated(int nCursor) {
    if (gnCursorDataCount != 7) {
      Fog::Src::ErrorManager::ERROR_UnrecoverableInternalError_Halt("", Fog::Src::ErrorManager::GetInstructionPointer(), 0x84);
      exit(-1);
    }
    if (!(nCursor < 7)) {
      Fog::Src::ErrorManager::ERROR_UnrecoverableInternalError_Halt("", Fog::Src::ErrorManager::GetInstructionPointer(), 0x85);
      exit(-1);
    }

    return CursorData[nCursor].bAnimated;
}

static int UI_GetCursorFrameOffset(int32_t nCursorIndex) {
    if (gnCursorDataCount != 7) {
      Fog::Src::ErrorManager::ERROR_UnrecoverableInternalError_Halt("", Fog::Src::ErrorManager::GetInstructionPointer(), 0x8f);
      exit(-1);
    }
    if (!(nCursorIndex < 7)) {
      Fog::Src::ErrorManager::ERROR_UnrecoverableInternalError_Halt("", Fog::Src::ErrorManager::GetInstructionPointer(), 0x90);
      exit(-1);
    }

    return CursorData[nCursorIndex].nFrameOffset;
}

static int32_t UI_GetCursorMaxFrames(int32_t nCursorIndex) {
    if (gnCursorDataCount != 7) {
      Fog::Src::ErrorManager::ERROR_UnrecoverableInternalError_Halt("", Fog::Src::ErrorManager::GetInstructionPointer(), 0x9a);
      exit(-1);
    }
    if (!(nCursorIndex < 7)) {
      Fog::Src::ErrorManager::ERROR_UnrecoverableInternalError_Halt("", Fog::Src::ErrorManager::GetInstructionPointer(), 0x9b);
      exit(-1);
    }

    return CursorData[nCursorIndex].nMaxFrames << 8;
}

// Switches the cursor to another entry of the cursor table, from its first frame.
static void CURSOR_SetCursorDataIndex(int32_t nIndex) {
    nCursorDataIndex = nIndex;
    gCursorAnimationFrame = 0;
}

void __stdcall UI_HandleCursorMouseDown(D2UIMouseMsgStrc * pMsg)
{
    if (pMsg->nWParam == 2) {
      gnCursorInitialized = 0;
      D2gfx::D2GFX::UpdateOSCursorVisibilty(0);
    } else {
      gnCursorInitialized = 0;
    }

    pMsg->bHandled = 0;
    pMsg->dwResult = 0;
}

// 1.14d mac: 000631bb
void __stdcall UI_HandleCursorMouseMove(D2UIMouseMsgStrc * pMsgEvent) {
    POINT sPair;
    sPair.x = (int)pMsgEvent->uLParam.sMousePos.nMouseX;
    sPair.y = (int)pMsgEvent->uLParam.sMousePos.nMouseY;
    MouseX = sPair.x;
    MouseY = sPair.y;
    const DWORD dwTick = GetTickCount();
    const int nButtonMode = 5;
    gnCursorAnimStartTick = dwTick;
    if (ItemTypeOnHand != nButtonMode) {
      if (CursorData[nCursorDataIndex].bKeyPressSwitch) {
        pMsgEvent->bHandled = 0;
        ItemTypeOnHand = nButtonMode;
        nCursorDataIndex = 4;
        gCursorAnimationFrame = 0;
        return;
      }
      pMsgEvent->bHandled = 0;
    } else {
      pMsgEvent->bHandled = 0;
    }
}

// 1.14d mac: 0006322a
void __stdcall UI_HandleCursorMouseUp(D2UIMouseMsgStrc * pMsg) {
    POINT sPair;
    sPair.x = (int)pMsg->uLParam.sMousePos.nMouseX;
    sPair.y = (int)pMsg->uLParam.sMousePos.nMouseY;
    MouseX = sPair.x;
    MouseY = sPair.y;
    gnCursorAnimStartTick = GetTickCount();
    if (ItemTypeOnHand == 5) {
      nCursorDataIndex = 5;
      pMsg->bHandled = 0;
      ItemTypeOnHand = 1;
      gCursorAnimationFrame = 0;
      return;
    }

    pMsg->bHandled = 0;
}

void __fastcall CURSOR_SetCursorItem(D2UnitStrc * pUnit, int32_t nAnimFrame) {
    pCursorItem = pUnit;
    nCursorDataIndex = 6;
    gCursorAnimationFrame = nAnimFrame;
    ItemTypeOnHand = 6;
}

// 1.14d mac: 00063305
void __fastcall UI_SetCursorToSpecialIcon(int32_t nAnimFrame, int32_t bAltIcon) {
    pCursorItem = 0;
    nCursorDataIndex = 6;
    gCursorAnimationFrame = nAnimFrame;
    ItemTypeOnHand = bAltIcon != 0 ? 8 : 7;
}

// 1.14d mac: 0006333f
void __fastcall ITEM_SetItemOnHand(D2UnitStrc * pUnit) {
    pCursorItem = pUnit;
    nCursorDataIndex = 5;
    if (!pUnit) {
      gCursorAnimationFrame = 0;
      ItemTypeOnHand = 1;
      return;
    }

    gCursorAnimationFrame = 0;
    ItemTypeOnHand = 4;
}

// 1.14d mac: 00063395
D2UnitStrc * __stdcall GetCursorItem() {
    return pCursorItem;
}

// 1.14d mac: 000633a6
int __fastcall UI_InitializeCursor(int32_t nCursorType) {
    // Static local variables (originally global data)
    static unsigned short gwCursorAnimUnknownField; D2_STATIC_GUARD_BSS(gwCursorAnimUnknownField, "D2Client::Cursor::UI_InitializeCursor::gwCursorAnimUnknownField");

    char szPath[80];
    int32_t nEventCount = 3;
    gnCursorType = nCursorType;
    _Message::MESSAGE_RegisterEventHandlerBatch(D2gfx::D2GFX::GetHwnd(), gUIFlagGeneralInit, nEventCount);
    DC6** ppCursorDC6 = pCursorsDC6;
    char** ppszCursorName = &CursorData[0].szCursorname;
    do {
      DC6* pCursorDC6;
      /* LPCSTR param_2 for wsprintfA */ /* LPSTR param_1 for wsprintfA */ wsprintfA(szPath, "%s\\UI\\CURSOR\\%s", "DATA\\GLOBAL", *ppszCursorName);
      pCursorDC6 = Core::Archive::IMAGE_LoadDC6Ex(szPath, 0);
      *ppCursorDC6 = pCursorDC6;
      D2_CURSOR_NEXT_NAME(ppszCursorName);
      ppCursorDC6++;
    } while ((intptr_t)ppszCursorName < (intptr_t)((char*)&CursorData + sizeof(CursorData) + D2_CURSOR_NAME_OFFSET));

    gnCursorInitialized = 1;
    ItemTypeOnHand = 1;
    nCursorDataIndex = 5;
    gCursorAnimationFrame = 0;
    gwCursorAnimUnknownField = 0;
    gnCursorAnimStartTick = GetTickCount();
    MouseX = ::D2Client::UI::Layout::WorldW() / 2;
    MouseY = ::D2Client::UI::Layout::WorldH() / 2;
    return 1;
}

// 1.14d mac: 000634d1
void __stdcall UI_FreeCursor() {
    _Message::MESSAGE_UnregisterEventHandlerBatch(D2gfx::D2GFX::GetHwnd(), gUIFlagGeneralInit, 3);
    gnCursorInitialized = 0;
    DC6** ppCursorDC6 = pCursorsDC6;
    do {
      if (*ppCursorDC6) {
        Core::Archive::DC6_FreeAndDelete(*ppCursorDC6);
        *ppCursorDC6 = 0;
      }

      ppCursorDC6++;
    } while ((intptr_t)ppCursorDC6 < (intptr_t)((char*)&pCursorsDC6 + sizeof(pCursorsDC6)));
}

void __stdcall UI_AnimateCursorForward() {
    uint32_t sNewSeed;
    D2UnitStrc* pPlayerUnit_lcl = UNIT::Player::GetPlayerUnit_UI();
    if (!pPlayerUnit_lcl) {
      return;
    }
    int nSavedCursorIndex = nCursorDataIndex;
    if (ItemTypeOnHand == 1) {
      sNewSeed = D2_SeedRoll(&pPlayerUnit_lcl->sSeed);
      const int nRoll = sNewSeed % 64;
      if (nRoll < 16) {
        gCursorAnimationFrame += 0x20;
      }
    } else {
      gCursorAnimationFrame += CursorData[nSavedCursorIndex].nAnimStep;
    }

    int32_t nMaxFrames = UI_GetCursorMaxFrames(nSavedCursorIndex);
    if (gCursorAnimationFrame < nMaxFrames) {
      return;
    }

    int nFrameOffset = UI_GetCursorFrameOffset(nCursorDataIndex);
    if (nFrameOffset) {
      nMaxFrames = UI_GetCursorMaxFrames(nCursorDataIndex);
      gCursorAnimationFrame -= nMaxFrames;
      return;
    }
    if (ItemTypeOnHand == 2) {
      ItemTypeOnHand = 4;
      nCursorDataIndex = 3;
      gCursorAnimationFrame = 0;
      return;
    }
    if (ItemTypeOnHand == 5) {
      ItemTypeOnHand = 1;
      nCursorDataIndex = 5;
      gCursorAnimationFrame = 0;
      return;
    }

    Fog::Src::ErrorManager::ERROR_UnrecoverableInternalError_Halt("", Fog::Src::ErrorManager::GetInstructionPointer(), 0x1e9);
    exit(-1);
}

void __stdcall UI_AnimateCursorBackward() {
    int nFrameOffset;
    gCursorAnimationFrame += -0x40;
    if (gCursorAnimationFrame >= 0) {
      return;
    }

    nFrameOffset = UI_GetCursorFrameOffset(nCursorDataIndex);
    if (nFrameOffset) {
      int32_t nMaxFrames;
      nMaxFrames = UI_GetCursorMaxFrames(nCursorDataIndex);
      gCursorAnimationFrame -= nMaxFrames;
      return;
    }

    ItemTypeOnHand = 1;
    nCursorDataIndex = 5;
    gCursorAnimationFrame = 0;
}

// 1.14d mac: 00063674
void __stdcall UI_UpdateCursorAnimation() {
    // Static local variables (originally global data)
    static uint32_t gdwCursorAnimLastTick; D2_STATIC_GUARD_BSS(gdwCursorAnimLastTick, "D2Client::Cursor::UI_UpdateCursorAnimation::gdwCursorAnimLastTick");

    DWORD dwTickCount = GetTickCount();
    if (CURSOR_IsAnimated(nCursorDataIndex) && dwTickCount > gdwCursorAnimLastTick + 0x10) {
      gdwCursorAnimLastTick = dwTickCount;
      if (ItemTypeOnHand != 3) {
        UI_AnimateCursorForward();
      } else {
        UI_AnimateCursorBackward();
      }
    }
    if (!(ItemTypeOnHand == 1 && gnCursorAnimStartTick + 5000U < dwTickCount)) {
      return;
    }

    ItemTypeOnHand = 2;
    nCursorDataIndex = 2;
    gCursorAnimationFrame = 0;
    return;
}

// 1.14d mac: 00063c51
void __stdcall MOUSE_DrawCursorSprite() {
    D2GfxDataStrc sGfxData;
    int nPositionX = MouseX + (int)gnCursorType;
    int nPositionY = MouseY;
    if (MouseY < 0) {
      nPositionY = 0;
    } else if (MouseY > ::D2Client::UI::Layout::WorldH() - 1) {
      nPositionY = ::D2Client::UI::Layout::WorldH() - 1;
    }
    nPositionX = nPositionX < (int)gnCursorType ? (int)gnCursorType : (nPositionX > ::D2Client::UI::Layout::WorldW() - (int)gnCursorType - 1 ? ::D2Client::UI::Layout::WorldW() - (int)gnCursorType - 1 : nPositionX);
    memset(&sGfxData, 0, sizeof(sGfxData));
    sGfxData.pDC6 = pCursorsDC6[nCursorDataIndex];
    sGfxData.nDirection = 0;
    sGfxData.nFrameNumber = gCursorAnimationFrame >> 8;
    D2gfx::D2GFX::D2GFX_DrawImage(&sGfxData, nPositionX, nPositionY, -1, DRAW_SOLID, nullptr);
    UI_UpdateCursorAnimation();
}

// 1.14d mac: 00063d0c
void __stdcall UI_DrawCursorIcon() {
    D2GfxDataStrc sGfxData;
    memset(&sGfxData, 0, sizeof(sGfxData));
    sGfxData.pDC6 = pCursorsDC6[6];
    sGfxData.nFrameNumber = gCursorAnimationFrame;
    sGfxData.nDirection = 0;
    int t2_c0 = MouseX;
    D2gfx::D2GFX::D2GFX_DrawImage(&sGfxData, gnCursorType + t2_c0, MouseY + 0x21, -1, DRAW_SOLID, nullptr);
}

// 1.14d mac: 00063534
void __stdcall DrawCursor() {
    int nSpriteLoaded;
    D2GfxDataStrc sGfxData;
    int nOutValue;
    D2UnitStrc* pUnit = pCursorItem;
    if (!gnCursorInitialized) {
      return;
    }
    if (!pCursorItem || pCursorItem->eUnitType != eD2UnitType::UNIT_ITEM || ItemTypeOnHand >= 6 || ItemTypeOnHand >= 8) {
      CursorData[nCursorDataIndex].pFunction();
    } else {
      int32_t nResult;
      memset(&sGfxData, 0, sizeof(sGfxData));
      nResult = Engine::GfxUtil::DC6_AssignParams(&sGfxData, pUnit, nullptr, 0, 0, &nOutValue, '\x01', -1);
      if (nResult) {
        nSpriteLoaded = D2CMP::SRC::SpriteCache::SPRITECACHE_GetOrLoadSprite(&sGfxData, 0, 1);
        if (nSpriteLoaded) {
          if (!sGfxData.pDC6Block) {
            Fog::Src::ErrorManager::ERROR_UnrecoverableInternalError_Halt("", Fog::Src::ErrorManager::GetInstructionPointer(), 0x27d);
            exit(-1);
          }

          Engine::Gfx::DrawItemGfx(pCursorItem, gnCursorType - ((uint32_t)D2CMP::SRC::CelCmp::GetDC6Width(sGfxData.pDC6Block) >> 1) + MouseX, MouseY - ((uint32_t)D2CMP::SRC::CelCmp::GetDC6Height(sGfxData.pDC6Block) >> 1));
          return;
        }
      }
    }
}

// 1.14d mac: 000639d6
int __stdcall GetMouseX() {
    return MouseX;
}

// 1.14d mac: 000639f5
int __stdcall GetMouseY() {
    return MouseY;
}

// 1.14d mac: 00063a1d
void __fastcall SetMouseXY(int32_t x, int32_t y) {
    if (x < 0) {
      Fog::Src::ErrorManager::ERROR_UnrecoverableInternalError_Halt("", Fog::Src::ErrorManager::GetInstructionPointer(), 0x30f);
      exit(-1);
    }
    if (y < 0) {
      Fog::Src::ErrorManager::ERROR_UnrecoverableInternalError_Halt("", Fog::Src::ErrorManager::GetInstructionPointer(), 0x310);
      exit(-1);
    }
    // Redivivus: x and y are game coordinates; the position in the window is worked out from the client origin
    // (not the caption and frame metrics, which miss the thin border and DPI scaling) and any scaling of the frame.
    D2gfx::D2GFX::D2GFX_SetCursorPosGame(x, y);

    MouseY = y;
    MouseX = x;
}

// 1.14d mac: 00063acd
int __stdcall GetItemType() {
    return ItemTypeOnHand;
}

void __stdcall UI_HandleMousePositionUpdate(D2UIMouseMsgStrc * pMsg) {
    int nMouseX;
    int nMouseY;
    BOOL bClamped;
    // steer-ok: the original reads both coordinates before its first global store
    nMouseX = (int)pMsg->uLParam.sMousePos.nMouseX;
    nMouseY = (int)pMsg->uLParam.sMousePos.nMouseY;
    gnCursorInitialized = 1;
    MouseX = nMouseX;
    MouseY = nMouseY;
    if (D2gfx::D2GFX::D2GFX_IsWindowActive() && !Fog::Src::ErrorManager::GetErrorState()) {
      bClamped = FALSE;
      if (MouseX > ::D2Client::UI::Layout::WorldW() - 1) {
        MouseX = ::D2Client::UI::Layout::WorldW() - 1;
        bClamped = TRUE;
      }
      if (MouseY > ::D2Client::UI::Layout::WorldH() - 1) {
        MouseY = ::D2Client::UI::Layout::WorldH() - 1;
        bClamped = TRUE;
      }
      if (bClamped) {
        nMouseY = MouseY;
        nMouseX = MouseX;
        // Redivivus: MouseX/MouseY are game coordinates; SetCursorPos wants screen ones.
        D2gfx::D2GFX::D2GFX_SetCursorPosGame(MouseX, MouseY);
        MouseX = nMouseX;
        MouseY = nMouseY;
        return;
      }
    }

    D2gfx::D2GFX::UpdateOSCursorVisibilty(1);
    gnCursorAnimStartTick = GetTickCount();
    if (ItemTypeOnHand == 4 || ItemTypeOnHand == 2) {
      ItemTypeOnHand = 3;
      nCursorDataIndex = 2;
      gCursorAnimationFrame = 0;
      gCursorAnimationFrame = UI_GetCursorMaxFrames(2) - 0x100;
    }

    pMsg->bHandled = 0;
    pMsg->dwResult = 0;
}

static void * keep_00467ee0 = (0 ? (CURSOR_SetCursorDataIndex(*(int32_t *)0), (void *)0) : (void *)0);

} // namespace D2Client::Cursor

#if !defined(_WIN32) && D2_OS_MAC
namespace D2Client::Cursor {

// 004403b4: set whenever the value handed in is zero; GetMouseX and GetMouseY read it.
static int gnCursorOverrideClear = 0;

// 1.14d mac: 0006328d
// The Mac shell's about dialog hands the cursor its initialised flag (004403b0 is
// gnCursorInitialized: UI_FreeCursor clears it, DrawCursor tests it).
void __stdcall CURSOR_SetOverrideValue(int nValue) {
    gnCursorInitialized = nValue;
}

// 1.14d mac: 000632a1
int __stdcall CURSOR_GetOverrideClear() {
    return gnCursorOverrideClear;
}

// 1.14d mac: 000632b2
void __stdcall CURSOR_SetOverrideValueAndClear(int nValue) {
    gnCursorOverrideClear = (nValue == 0);
    gnCursorInitialized = nValue;
}

} // namespace D2Client::Cursor
#endif
