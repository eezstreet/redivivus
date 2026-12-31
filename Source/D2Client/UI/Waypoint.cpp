#include "Source/D2Client/UI/UiLayout.h"
#include "Source/D2Client/UI/Waypoint.h"
#include "Source/D2Client/Core/Archive.h"
#include "Source/D2Client/Engine/Cursor.h"
#include "Source/D2Client/D2GfxDataStrc.h"
#include "Source/D2Client/Game/Game.h"
#include "Source/D2Client/Game/Msg.h"
#include "Source/D2Client/Sound/Sound.h"
#include "Source/D2Client/UI/EscMenu.h"
#include "Source/D2Client/UI/MiniPanel.h"
#include "Source/D2Client/UI/npcmenu.h"
#include "Source/D2Client/UI/ui.h"
#include "Source/D2Client/Unit/Player.h"
#include "Source/D2Common/D2Common.h"
#include "Source/D2Lang/D2Lang.h"
#include "Source/D2Win/D2Win.h"
#include "Source/D2gfx/D2gfx.public.h"
#include "Source/D2Client/D2Client.globals.h"
#include "Source/D2Headers/d2_platform.h"

// Where each waypoint row draws: its icon, its level name, and the hit box the mouse tests.
struct D2WaypointRowLayoutStrc {
    /* 0x00 */ int nIconX;
    /* 0x04 */ int nIconY;
    /* 0x08 */ int nTextX;
    /* 0x0C */ int nTextY;
    /* 0x10 */ int nHitX;
    /* 0x14 */ int nHitY;
};
static_assert(sizeof(D2WaypointRowLayoutStrc) == 0x18, "D2WaypointRowLayoutStrc is 24 bytes");

static D2WaypointRowLayoutStrc gaWaypointRowLayout[9] = {
    {0x11, 0x59, 0x50, 0x54, 0x11, 0x3c},
    {0x11, 0x7d, 0x50, 0x77, 0x11, 0x60},
    {0x11, 0xa1, 0x50, 0x9a, 0x11, 0x84},
    {0x11, 0xc5, 0x50, 0xbd, 0x11, 0xa8},
    {0x11, 0xea, 0x50, 0xe0, 0x11, 0xcd},
    {0x11, 0x10e, 0x50, 0x103, 0x11, 0xf1},
    {0x11, 0x132, 0x50, 0x126, 0x11, 0x115},
    {0x11, 0x156, 0x50, 0x149, 0x11, 0x139},
    {0x11, 0x17a, 0x50, 0x16c, 0x11, 0x15d},
}; D2_STATIC_GUARD(gaWaypointRowLayout, "gaWaypointRowLayout");
static D2WaypointListEntryStrc gaWaypointListEntries[9] = {}; D2_STATIC_GUARD(gaWaypointListEntries, "gaWaypointListEntries");
namespace D2Client::UI::Waypoint {
uint8_t gbWaypointButtonPressed = 0; D2_GLOBAL_GUARD(gbWaypointButtonPressed, "D2Client::UI::Waypoint::gbWaypointButtonPressed");
uint32_t ClickingDownOnWaypointEntry = 0; D2_GLOBAL_GUARD(ClickingDownOnWaypointEntry, "D2Client::UI::Waypoint::ClickingDownOnWaypointEntry");
} // namespace D2Client::UI::Waypoint
static DC6 * WaypointWayGateBackGround = 0; D2_STATIC_GUARD(WaypointWayGateBackGround, "WaypointWayGateBackGround");
static DC6 * WaypointWayGateTabs = 0; D2_STATIC_GUARD(WaypointWayGateTabs, "WaypointWayGateTabs");
static DC6 * WaypointWaygateIcons = 0; D2_STATIC_GUARD(WaypointWaygateIcons, "WaypointWaygateIcons");
namespace D2Client::Waypoint {
int32_t nWaypointSignature = 0; D2_GLOBAL_GUARD(nWaypointSignature, "D2Client::Waypoint::nWaypointSignature");
D2WaypointStrc * pWaypoint = 0; D2_GLOBAL_GUARD(pWaypoint, "D2Client::Waypoint::pWaypoint");
bool bNeedAllocation = 0; D2_GLOBAL_GUARD(bNeedAllocation, "D2Client::Waypoint::bNeedAllocation");
} // namespace D2Client::Waypoint
// Redivivus: the menu shows the waypoints of the act the player is in, one of its five tabs at a time.
static uint32_t WaypointCurrentSelectedAct = 0; D2_STATIC_GUARD(WaypointCurrentSelectedAct, "WaypointCurrentSelectedAct"); // the selected tab
static int32_t gnWaypointMenuAct = 0; // the act of the menu
static int32_t gnWaypointMenuCurrent = -1; // the waypoint that was opened, a row of Waypoints.txt
static int MaximumAmountOfWaypointInSelectedAct = 0; D2_STATIC_GUARD(MaximumAmountOfWaypointInSelectedAct, "MaximumAmountOfWaypointInSelectedAct");
static uint32_t NoOtherWaypointAvailableBool = 0; D2_STATIC_GUARD(NoOtherWaypointAvailableBool, "NoOtherWaypointAvailableBool");

namespace D2Client::UI::Waypoint {

// The point lies on the waypoint panel's close button.
static inline bool WAYPOINT_IsOnCloseButton(int nX, int nY) {
    if (nX >= 0x111 && nX <= 0x134 && nY >= 0x183 && nY <= 0x1a4) {
      return true;
    }

    return false;
}

static int32_t WAYPOINT_GetActIndexFromMouse(int32_t nMouseX, int32_t nMouseY) {
    // Redivivus: the tab under the mouse, 0 to 4, or -1.
    if (nMouseY > 0x1e || nMouseX > 0x140) {
      return -1;
    }
    if (nMouseX < 0x40) {
      return 0;
    }
    if (nMouseX < 0x80) {
      return 1;
    }
    if (nMouseX < 0xc0) {
      return 2;
    }

    return nMouseX >= 0x100 ? 4 : 3;
}

static int32_t WAYPOINT_GetWaypointIndexFromMouse(int32_t nMouseX, int32_t nMouseY) {
    for (int nIndex = 0; nIndex < 9; nIndex++) {
      if (gaWaypointListEntries[nIndex].bActivated && nMouseX > gaWaypointRowLayout[nIndex].nHitX && nMouseX < gaWaypointRowLayout[nIndex].nHitX + 0x118 && nMouseY > gaWaypointRowLayout[nIndex].nHitY && nMouseY < gaWaypointRowLayout[nIndex].nHitY + 0x1e) {
        return nIndex;
      }
    }

    return -1;
}

void __stdcall DRAW_UI_WaypointGFXLoad() {
    char szPath[260];
    if (!WaypointWayGateBackGround) {
      sprintf(szPath, "%s\\ui\\menu\\waygatebackground", "DATA\\GLOBAL");
      WaypointWayGateBackGround = Core::Archive::IMAGE_LoadDC6Ex(szPath, 0);
    }
    if (!WaypointWayGateTabs) {
      BOOL bIsExpansion;
      bIsExpansion = Fog::D2CheckExpansionGame();
      if (!bIsExpansion || (bIsExpansion = GAME::Game::CLIENT_CheckExpansion() , !bIsExpansion)) {
        sprintf(szPath, "%s\\ui\\menu\\waygatetabs", "DATA\\GLOBAL");
      } else {
        sprintf(szPath, "%s\\ui\\menu\\expwaygatetabs", "DATA\\GLOBAL");
      }

      WaypointWayGateTabs = Core::Archive::IMAGE_LoadDC6Ex(szPath, 0);
    }
    if (WaypointWaygateIcons) {
      return;
    }

    sprintf(szPath, "%s\\ui\\menu\\waygateicons", "DATA\\GLOBAL");
    WaypointWaygateIcons = Core::Archive::IMAGE_LoadDC6Ex(szPath, 0);
}

void __stdcall FreeUiImages() {
    if (WaypointWayGateBackGround) {
      Core::Archive::DC6_FreeAndDelete(WaypointWayGateBackGround);
      WaypointWayGateBackGround = 0;
    }
    if (WaypointWayGateTabs) {
      Core::Archive::DC6_FreeAndDelete(WaypointWayGateTabs);
      WaypointWayGateTabs = 0;
    }
    if (!WaypointWaygateIcons) {
      return;
    }

    Core::Archive::DC6_FreeAndDelete(WaypointWaygateIcons);
    WaypointWaygateIcons = 0;
}

// 1.14d mac: 000fb320
void __stdcall InitializeWaypoints() {
    D2Client::Waypoint::pWaypoint = D2Common::Waypoints::Alloc(nullptr);
    D2Client::Waypoint::bNeedAllocation = false;
}

// 1.14d mac: 000fbd68
D2_INLINE void __stdcall WAYPOINT_SendClosePacket() {
    if (D2Client::Waypoint::bNeedAllocation) {
      return;
    }

    D2UnitStrc* pPlayerUnit_lcl = UNIT::Player::GetPlayerUnit_UI();
    if (!pPlayerUnit_lcl) {
      return;
    }

    pPlayerUnit_lcl = UNIT::Player::GetPlayerUnit_UI();
    D2RoomStrc* pRoom = D2Common::Units::UNITS_GetRoom(pPlayerUnit_lcl);
    if (!pRoom) {
      return;
    }

    GAME::Msg::NET_D2GS_CLIENT_Send_INT_INT(0x49, D2Client::Waypoint::nWaypointSignature, 0);
    D2Client::Waypoint::bNeedAllocation = true;
}

// 1.14d mac: 000fb34a
void __stdcall WAYPOINT_Shutdown() {
    WAYPOINT_SendClosePacket();
    if (D2Client::Waypoint::pWaypoint) {
      D2Common::Waypoints::Free(nullptr, D2Client::Waypoint::pWaypoint);
    }

    D2Client::Waypoint::pWaypoint = 0;
    FreeUiImages();
}

// The name of a waypoint in the menu: its Name column, a string table key, or the name of its level.
static uint16_t * WAYPOINT_GetDisplayName(int32_t nWaypointId) {
    D2WaypointsTxt* pWaypointTxt = D2Common::Waypoints::GetWaypointLine(nWaypointId);
    if (!pWaypointTxt) {
      return nullptr;
    }

    if (pWaypointTxt->szName[0]) {
      return (uint16_t*)D2Lang::StrTable::strtable::STRTABLE_GetStringByKey((uint8_t*)pWaypointTxt->szName);
    }

    return (uint16_t*)ui::CLIENT_GetLevelNameByLevelId(static_cast<eD2LevelId>(pWaypointTxt->nLevel));
}

// Redivivus: lists the waypoints of the act of the menu that are on the selected tab, in the order of Waypoints.txt, up to nine.
void __stdcall WAYPOINT_PopulateList() {
    MaximumAmountOfWaypointInSelectedAct = 0;
    NoOtherWaypointAvailableBool = 0;
    for (int i = 0; i < 9; ++i) {
      gaWaypointListEntries[i].nWaypointId = -1;
      gaWaypointListEntries[i].bActivated = 0;
    }

    if (WaypointCurrentSelectedAct >= D2_WAYPOINT_TABS) {
      D2Client::Waypoint::bNeedAllocation = false;
      return;
    }

    const int32_t nCount = D2Common::Waypoints::GetWaypointCount();
    for (int32_t nWaypointId = 0; nWaypointId < nCount && MaximumAmountOfWaypointInSelectedAct < 9; ++nWaypointId) {
      D2WaypointsTxt* pWaypointTxt = D2Common::Waypoints::GetWaypointLine(nWaypointId);
      if (static_cast<int32_t>(D2Common::Waypoints::GetWaypointAct(nWaypointId)) != gnWaypointMenuAct || pWaypointTxt->nTab != static_cast<int32_t>(WaypointCurrentSelectedAct)) {
        continue;
      }

      gaWaypointListEntries[MaximumAmountOfWaypointInSelectedAct].nWaypointId = nWaypointId;
      if (D2Common::Waypoints::CheckWaypoint(D2Client::Waypoint::pWaypoint, static_cast<uint16_t>(nWaypointId)) && nWaypointId != gnWaypointMenuCurrent) {
        ++NoOtherWaypointAvailableBool;
        gaWaypointListEntries[MaximumAmountOfWaypointInSelectedAct].bActivated = 1;
      }

      ++MaximumAmountOfWaypointInSelectedAct;
    }
}

// 1.14d mac: 000fb436
void __stdcall DRAW_UI_Waypoint() {
    DRAW_UI_WaypointGFXLoad();
    if (UNIT::Player::IsPlayerDead()) {
      ui::SetUIFlag(eD2UIvars::UI_WAYPOINT, eD2UIvarsSetType::UI_RESET, 0);
      WAYPOINT_SendClosePacket();
    }

    D2Win::Src::D2WinFont::SetAndReturnLastFont(1);
    D2GfxDataStrc sGfxData;
    memset(&sGfxData, 0, sizeof(sGfxData));
    sGfxData.pDC6 = WaypointWayGateBackGround;
    sGfxData.nDirection = 0;
    sGfxData.nFrameNumber = 0;
    D2gfx::D2GFX::D2GFX_DrawImage(&sGfxData, Inv::gnPanelOffsetX, Inv::gnPanelOffsetY + Inv::ScreenSizeY - 0xe0, -1, DRAW_SOLID, nullptr);
    sGfxData.nFrameNumber = 1;
    D2gfx::D2GFX::D2GFX_DrawImage(&sGfxData, Inv::gnPanelOffsetX + 0x100, Inv::gnPanelOffsetY + Inv::ScreenSizeY - 0xe0, -1, DRAW_SOLID, nullptr);
    sGfxData.nFrameNumber = 2;
    D2gfx::D2GFX::D2GFX_DrawImage(&sGfxData, Inv::gnPanelOffsetX, Inv::gnPanelOffsetY + Inv::ScreenSizeY - 0x30, -1, DRAW_SOLID, nullptr);
    sGfxData.nFrameNumber = 3;
    D2gfx::D2GFX::D2GFX_DrawImage(&sGfxData, Inv::gnPanelOffsetX + 0x100, Inv::gnPanelOffsetY + Inv::ScreenSizeY - 0x30, -1, DRAW_SOLID, nullptr);
    int nMouseX = ::D2Client::UI::Layout::UiMouseX();
    int nMouseY = ::D2Client::UI::Layout::UiMouseY();
    nMouseX -= Inv::gnPanelOffsetX;
    nMouseY += Inv::gnPanelOffsetY;
    sGfxData.pDC6 = WaypointWayGateTabs;
    // Redivivus: the five tabs of the act, the same layout the expansion has.
    const int nTabYOffset = 1;
    const int anTabX[D2_WAYPOINT_TABS] = { 5, 0x43, 0x81, 0xbf, 0xfd };
    for (int nTab = 0; nTab < D2_WAYPOINT_TABS; ++nTab) {
      sGfxData.nFrameNumber = nTab == static_cast<int>(WaypointCurrentSelectedAct) ? nTab * 2 : nTab * 2 + 1;
      D2gfx::D2GFX::D2GFX_DrawImage(&sGfxData, anTabX[nTab] + Inv::gnPanelOffsetX, nTabYOffset - Inv::gnPanelOffsetY + 0x21, -1, DRAW_SOLID, nullptr);
    }

    sGfxData.pDC6 = ui::GetBuySellBtnDC6();
    sGfxData.nFrameNumber = 10 + (gbWaypointButtonPressed != 0);
    D2gfx::D2GFX::D2GFX_DrawImage(&sGfxData, Inv::gnPanelOffsetX + 0x111, 0x1a1 - Inv::gnPanelOffsetY, -1, DRAW_SOLID, nullptr);
    sGfxData.pDC6 = WaypointWaygateIcons;
    for (int nRow = 0; nRow < MaximumAmountOfWaypointInSelectedAct; ++nRow) {
      int nColor;
      if (gaWaypointListEntries[nRow].bActivated) {
        if (gaWaypointListEntries[nRow].nWaypointId == gnWaypointMenuCurrent) {
          sGfxData.nFrameNumber = ClickingDownOnWaypointEntry == nRow;
        } else {
          sGfxData.nFrameNumber = 3 + (ClickingDownOnWaypointEntry == nRow);
        }

        D2gfx::D2GFX::D2GFX_DrawImage(&sGfxData, gaWaypointRowLayout[nRow].nIconX + Inv::gnPanelOffsetX, gaWaypointRowLayout[nRow].nIconY - Inv::gnPanelOffsetY, -1, DRAW_SOLID, nullptr);
        nColor = 0;
      } else {
        nColor = 5;
      }

      if (!gbWaypointButtonPressed && ClickingDownOnWaypointEntry != -1 && nRow == ClickingDownOnWaypointEntry) {
        nColor = 3;
      }

      if (gaWaypointListEntries[nRow].nWaypointId == gnWaypointMenuCurrent) {
        nColor = 3;
        sGfxData.nFrameNumber = 0;
        D2gfx::D2GFX::D2GFX_DrawImage(&sGfxData, gaWaypointRowLayout[nRow].nIconX + Inv::gnPanelOffsetX, gaWaypointRowLayout[nRow].nIconY - Inv::gnPanelOffsetY, -1, DRAW_SOLID, nullptr);
      }

      D2Win::Src::D2WinFont::DRAW_text(WAYPOINT_GetDisplayName(gaWaypointListEntries[nRow].nWaypointId), gaWaypointRowLayout[nRow].nTextX + Inv::gnPanelOffsetX, gaWaypointRowLayout[nRow].nTextY - Inv::gnPanelOffsetY, nColor, 0);
    }

    if (WAYPOINT_IsOnCloseButton(nMouseX, nMouseY)) {
      uint16_t* pwszText = D2Lang::StrTable::strtable::GetLocaleString(0x1022);
      int nWidth = D2Win::Src::D2WinFont::DRAW_text0(pwszText);
      D2gfx::D2GFX::D2GFX_DrawSolidRectEx(Inv::gnPanelOffsetX - nWidth / 2 + 0x11f, 0x172 - Inv::gnPanelOffsetY, nWidth / 2 + Inv::gnPanelOffsetX + 0x126, 0x183 - Inv::gnPanelOffsetY, 0, DRAW_LESSTRANSPARENT);
      D2Win::Src::D2WinFont::DRAW_text(pwszText, Inv::gnPanelOffsetX - nWidth / 2 + 0x124, 0x181 - Inv::gnPanelOffsetY, 0, 0);
    }

    if (!NoOtherWaypointAvailableBool) {
      uint16_t* pwszText = D2Lang::StrTable::strtable::GetLocaleString(0xf97);
      int nWidth = D2Win::Src::D2WinFont::DRAW_text0(pwszText);
      D2Win::Src::D2WinFont::DRAW_text(pwszText, Inv::gnPanelOffsetX - nWidth / 2 + 0xa0, 0x30 - Inv::gnPanelOffsetY, 0, 0);
    } else {
      uint16_t* pwszText = D2Lang::StrTable::strtable::GetLocaleString(0xf96);
      int nWidth = D2Win::Src::D2WinFont::DRAW_text0(pwszText);
      D2Win::Src::D2WinFont::DRAW_text(pwszText, Inv::gnPanelOffsetX - nWidth / 2 + 0xa0, 0x30 - Inv::gnPanelOffsetY, 0, 0);
    }
}

// 1.14d mac: 000fbd00
void __stdcall INPUT_WaypointTravel(D2UIMouseMsgStrc * pMsg) {
    if (!((pMsg->uMsg != 0x102 || pMsg->nWParam != 9) && (pMsg->uMsg != 0x104 || pMsg->nWParam != 0x73))) {
      return;
    }
    WAYPOINT_SendClosePacket();

    ui::SetUIFlag(eD2UIvars::UI_WAYPOINT, eD2UIvarsSetType::UI_RESET, 1);
    pMsg->bHandled = 1;
    pMsg->dwResult = 0;
    Storm::SMsgBreakHandlerChain(pMsg);
}

void __stdcall WAYPOINT_SendOpenPacket() {
    if (D2Client::Waypoint::bNeedAllocation) {
      return;
    }

    D2UnitStrc* pPlayerUnit_lcl = UNIT::Player::GetPlayerUnit_UI();
    if (!pPlayerUnit_lcl) {
      return;
    }

    pPlayerUnit_lcl = UNIT::Player::GetPlayerUnit_UI();
    D2RoomStrc* pRoom = D2Common::Units::UNITS_GetRoom(pPlayerUnit_lcl);
    if (!pRoom) {
      return;
    }

    GAME::Msg::NET_D2GS_CLIENT_Send_INT_INT(0x49, D2Client::Waypoint::nWaypointSignature, 0);
    D2Client::Waypoint::bNeedAllocation = true;
}

// 1.14d mac: 000fbd71
// Redivivus: the packet is [0x63][unit GUID:4][current waypoint + 1:2][signature:2][waypoint bits:32].
void __fastcall WAYPOINT_Init(uint8_t * pPacket) {
    DWORD dwUiResult;
    dwUiResult = ui::SetUIFlag(eD2UIvars::UI_WAYPOINT, eD2UIvarsSetType::UI_SET, 1);
    if (dwUiResult != 1) {
      return;
    }

    GAME::Game::UI_ResetInputState();
    D2Client::Waypoint::nWaypointSignature = *(int32_t*)(pPacket + 1);
    D2Common::Waypoints::CopyWaypointBits(D2Client::Waypoint::pWaypoint, pPacket + 7);
    D2Client::Waypoint::bNeedAllocation = false;
    gnWaypointMenuCurrent = static_cast<int32_t>(*(uint16_t*)(pPacket + 5)) - 1;
    gnWaypointMenuAct = 0;
    WaypointCurrentSelectedAct = 0;
    D2WaypointsTxt* pCurrentTxt = D2Common::Waypoints::GetWaypointLine(gnWaypointMenuCurrent);
    if (pCurrentTxt) {
      gnWaypointMenuAct = static_cast<int32_t>(D2Common::Waypoints::GetWaypointAct(gnWaypointMenuCurrent));
      WaypointCurrentSelectedAct = pCurrentTxt->nTab;
    }

    WAYPOINT_PopulateList();
}

void __stdcall INPUT_WaypointMouseUp(D2UIMouseMsgStrc * pMsg) {
    int nMouseX = ::D2Client::UI::Layout::MsgX(pMsg);
    int nMouseY = ::D2Client::UI::Layout::MsgY(pMsg);
    if (MiniPanel::WAYPOINT_IsMouseInMiniPanel()) {
      return;
    }

    if (nMouseX <= ui::ScreenSizeX && nMouseY <= Inv::ScreenSizeY - 0x31) {
      nMouseX -= Inv::gnPanelOffsetX;
      nMouseY += Inv::gnPanelOffsetY;
      if (gbWaypointButtonPressed) {
        if (WAYPOINT_IsOnCloseButton(nMouseX, nMouseY)) {
          ui::SetUIFlag(eD2UIvars::UI_WAYPOINT, eD2UIvarsSetType::UI_RESET, 0);
          WAYPOINT_SendClosePacket();
        }
      } else if (ClickingDownOnWaypointEntry != -1 && ClickingDownOnWaypointEntry == WAYPOINT_GetWaypointIndexFromMouse(nMouseX, nMouseY)) {
        pMsg->bHandled = 1;
        pMsg->dwResult = 0;
        Storm::SMsgBreakHandlerChain(pMsg);
        GAME::Msg::NET_D2GS_CLIENT_Send_INT_INT(0x49, D2Client::Waypoint::nWaypointSignature, gaWaypointListEntries[ClickingDownOnWaypointEntry].nWaypointId + 1); // redivivus: the destination is the row of Waypoints.txt plus one
        D2Client::Waypoint::bNeedAllocation = true;
        WAYPOINT_SendClosePacket();
        gbWaypointButtonPressed = 0;
        ClickingDownOnWaypointEntry = -1;
        ui::SetUIFlag(eD2UIvars::UI_WAYPOINT, eD2UIvarsSetType::UI_RESET, 0);
        Sound::SOUND_PlaySound(eD2Sounds::SOUND_HEAVY_RUN_DIRT_3, nullptr, 0, 0, 0);
        pMsg->bHandled = 1;
        pMsg->dwResult = 0;
        Storm::SMsgBreakHandlerChain(pMsg);
        return;
      }

      gbWaypointButtonPressed = 0;
      ClickingDownOnWaypointEntry = -1;
      pMsg->bHandled = 1;
      pMsg->dwResult = 0;
      Storm::SMsgBreakHandlerChain(pMsg);
    } else {
      gbWaypointButtonPressed = 0;
      ClickingDownOnWaypointEntry = -1;
    }
}

// 1.14d mac: 000fc1e0
void __stdcall INPUT_WaypointMouseDown(D2UIMouseMsgStrc * pMsg) {
    int32_t nMouseX = ::D2Client::UI::Layout::MsgX(pMsg);
    int32_t nMouseY = ::D2Client::UI::Layout::MsgY(pMsg);
    if (MiniPanel::WAYPOINT_IsMouseInMiniPanel()) {
      return;
    }

    if (nMouseX > ui::ScreenSizeX / 2 || nMouseY > Inv::ScreenSizeY - 0x31) {
      WAYPOINT_SendClosePacket();

      ui::SetUIFlag(eD2UIvars::UI_WAYPOINT, eD2UIvarsSetType::UI_RESET, 1);
      return;
    }

    nMouseX -= Inv::gnPanelOffsetX;
    nMouseY += Inv::gnPanelOffsetY;
    int32_t nAct = WAYPOINT_GetActIndexFromMouse(nMouseX, nMouseY);
    if (nAct != -1) {
      if (nAct != WaypointCurrentSelectedAct) {
        Sound::SOUND_PlaySound(eD2Sounds::SOUND_CURSOR_SWITCH, nullptr, 0, 0, 0);
      }

      WaypointCurrentSelectedAct = nAct;
      WAYPOINT_PopulateList();
      pMsg->bHandled = 1;
      pMsg->dwResult = 0;
      Storm::SMsgBreakHandlerChain(pMsg);
    }

    ClickingDownOnWaypointEntry = -1;
    if (WAYPOINT_IsOnCloseButton(nMouseX, nMouseY)) {
      gbWaypointButtonPressed = 1;
      Sound::SOUND_PlaySound(eD2Sounds::SOUND_CURSOR_BUTTON_CLICK, nullptr, 0, 0, 0);
    } else {
      ClickingDownOnWaypointEntry = WAYPOINT_GetWaypointIndexFromMouse(nMouseX, nMouseY);
      if (ClickingDownOnWaypointEntry != -1) {
        Sound::SOUND_PlaySound(eD2Sounds::SOUND_CURSOR_BUTTON_CLICK, nullptr, 0, 0, 0);
      }
    }

    if (::D2Client::UI::Layout::MsgX(pMsg) <= ui::ScreenSizeX && HIWORD(pMsg->uLParam.nLParam) <= Inv::ScreenSizeY - 0x31) { // steer-ok: windef.h HIWORD
      pMsg->bHandled = 1;
      pMsg->dwResult = 0;
      Storm::SMsgBreakHandlerChain(pMsg);
    }
}

static void * keep_0049c470 = (0 ? (WAYPOINT_IsOnCloseButton(*(int *)0, *(int *)0), (void *)0) : (void *)0);

} // namespace D2Client::UI::Waypoint
