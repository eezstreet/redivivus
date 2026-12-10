#include "Source/D2Client/UI/UiLayout.h"
#include "Source/D2Client/UI/UiLayout.h"
#include "Source/D2Client/UI/Path.h"
#include "Source/D2CMP/D2CMP.h"
#include "Source/D2Client/Game/Game.h"
#include "Source/D2Client/Game/UnlockFps.h"
#include "Source/D2Client/Game/View.h"
#include "Source/D2Client/Unit/CUnit.h"
#include "Source/D2Client/Unit/Player.h"
#include "Source/D2Common/D2Common.h"
#include "Source/D2Common/D2UnitStrc.h"
#include "Source/D2gfx/D2gfx.public.h"
#include "Source/D2Client/D2Client.globals.h"
#include "Source/D2Headers/d2_platform.h"
#include "Source/D2Common/Units/Units.twin.inline.h"

namespace D2Client::UI::Path {
uint32_t MouseYOffset = 0; D2_GLOBAL_GUARD(MouseYOffset, "D2Client::UI::Path::MouseYOffset");
uint32_t MouseXOffset = 0; D2_GLOBAL_GUARD(MouseXOffset, "D2Client::UI::Path::MouseXOffset");
} // namespace D2Client::UI::Path
static uint32_t gnBorderType = 0; D2_STATIC_GUARD(gnBorderType, "gnBorderType");
static uint32_t MouseYRelatedB = 0; D2_STATIC_GUARD(MouseYRelatedB, "MouseYRelatedB");

namespace D2Client::UI::Path {

// 1.14d mac: 0007abae
uint32_t __stdcall DRAW_GetTypeOfBorder() {
    return gnBorderType;
}

// Redivivus: the border type as the world sees it. With both panels open on a wide screen the world is still visible
// between them, so it is told no panel is open (and the panels are not clipped out of it there).
uint32_t __stdcall DRAW_GetWorldTypeOfBorder() {
    if (gnBorderType == 3 && ::D2Client::UI::Layout::WideWorld()) {
      return 0;
    }

    return gnBorderType;
}

uint32_t __stdcall DRAW_GetRealTypeOfBorder() {
    return gnBorderType;
}

void __fastcall RefreshViewRectForScreenSize() {
    static int gnLastWidth = 0;
    static int gnLastHeight = 0;
    const int nWidth = ::D2Client::UI::Layout::WorldW();
    const int nHeight = ::D2Client::UI::Layout::WorldH();
    if (nWidth == gnLastWidth && nHeight == gnLastHeight) {
      return;
    }

    gnLastWidth = nWidth;
    gnLastHeight = nHeight;
    if (gnBorderType != 3) {
      TypeOfUiOverlayOverWorld(gnBorderType);
    }
}

void __fastcall TypeOfUiOverlayOverWorld(uint32_t eBorderType) {
    switch (eBorderType) {
      case 0:
      case 3:
        MouseYRelatedB = 0;
        break;
      case 1:
        MouseYRelatedB = -(::D2Client::UI::Layout::PanelShift());
        break;
      case 2:
        MouseYRelatedB = ::D2Client::UI::Layout::PanelShift();
        break;
    }

    gnBorderType = eBorderType;
    D2gfx::D2GFX::D2GFX_SetOverlayMode(MouseYRelatedB);
    int nViewOffsetX = ::D2Client::UI::Layout::PanelShift();
    switch (eBorderType) {
      case 0:
        GAME::View::SetViewRectangleSize(GAME::Game::D2GameView, 0, 0, ::D2Client::UI::Layout::WorldW(), ::D2Client::UI::Layout::WorldBottom(0x28));
      break;
      case 1:
        GAME::View::SetViewRectangleSize(GAME::Game::D2GameView, -nViewOffsetX, 0, ::D2Client::UI::Layout::WorldW() - nViewOffsetX, ::D2Client::UI::Layout::WorldBottom(0x28));
      return;
      case 2:
        GAME::View::SetViewRectangleSize(GAME::Game::D2GameView, nViewOffsetX, 0, ::D2Client::UI::Layout::WorldW() + nViewOffsetX, ::D2Client::UI::Layout::WorldBottom(0x28));
      return;
      case 3:
        GAME::View::SetViewRectangleSize(GAME::Game::D2GameView, 0, 0, ::D2Client::UI::Layout::WorldW(), ::D2Client::UI::Layout::WorldBottom(0x28));
      GAME::Game::GAMEDATA_ClearQueuedClicks();
      return;
    }
}

// 1.14d mac: 0007ada4
int __stdcall GetMouseXOffset() {
    return MouseXOffset;
}

// 1.14d mac: 0007adb5
int __stdcall GetMouseYOffset() {
    return MouseYOffset;
}

// 1.14d mac: 0007adc6
int32_t __stdcall DRAW_GetWorldOffsetX() {
    return MouseXOffset - MouseYRelatedB;
}

// 1.14d mac: 0007addd
int32_t __stdcall DRAW_GetWorldOffsetY() {
    return MouseYOffset - 8;
}

// 1.14d mac: 0007adf2
void __fastcall ConvertCoordToPerspectiveView(int * pX, int * pY) {
    int nX = *pX;
    int nY = *pY;
    uint32_t bPerspective = D2gfx::D2GFX::D2GFX_IsPerspectiveActive();
    if (bPerspective) {
      int nDiv;
      nY += nY / -40;
      nX += (0x28 - nY / 4) * (nX - ::D2Client::UI::Layout::WorldW() / 2) / (::D2Client::UI::Layout::WorldW() / 2);
    }

    nY += MouseYOffset;
    nX += MouseXOffset - MouseYRelatedB;
    D2Common::Drlg::Transform::DRLG_ScreenToWorldShift5(&nX, &nY);
    *pX = nX;
    *pY = nY;
}

// 1.14d mac: 0007aeb1
void __stdcall DRAW_UpdateMouseWorldOffsets() {
    // Static local variables (originally global data)
    static int gnMouseWorldXBorder; D2_STATIC_GUARD_BSS(gnMouseWorldXBorder, "D2Client::UI::Path::DRAW_UpdateMouseWorldOffsets::gnMouseWorldXBorder");

    int nShakeY;
    int nShakeX;
    gnMouseWorldXBorder = -0xa0;
    if (gnBorderType == 2) {
      gnMouseWorldXBorder = ui::ScreenSizeX / 2 - 0xa0;
    } else if (gnBorderType == 3) {
      gnMouseWorldXBorder = 0;
    }

    D2UnitStrc* pUnit = UNIT::Player::GetPlayerUnit_UI();
    int32_t nTargetX = D2Common::Units::GetScreenX(pUnit);
    int32_t nTargetY = D2Common::Units::GetScreenY(pUnit);
    MouseXOffset = nTargetX - ::D2Client::UI::Layout::WorldW() / 2;
    MouseYOffset = nTargetY - ::D2Client::UI::Layout::WorldH() / 2 + 0x10;
    if (!D2gfx::D2GFX::D2GFX_IsPerspectiveActive()) {
      // Redivivus: the same between-tick offset as the camera, so shadows, overlays, culling and the
      // mouse pick agree with it. Before the shake return below, or it would never apply.
      int32_t nInterpX;
      int32_t nInterpY;
      if (GAME::UnlockFps::GetPlayerRenderOffset(&nInterpX, &nInterpY)) {
        MouseXOffset += nInterpX;
        MouseYOffset += nInterpY;
      }
    }

    BOOL bHasShake = GAME::View::SHAKE_GetShake(&nShakeX, &nShakeY);
    if (!bHasShake) {
      return;
    }

    MouseXOffset += nShakeX;
    MouseYOffset += nShakeY;
}

} // namespace D2Client::UI::Path