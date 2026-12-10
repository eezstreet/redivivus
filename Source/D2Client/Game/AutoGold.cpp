#include "Source/D2Client/UI/UiLayout.h"
#include "Source/D2Client/Game/AutoGold.h"
#include <cstdio>
#include "Source/D2Client/D2Client.globals.h"
#include "Source/D2Client/D2IniConfigStrc.h"
#include "Source/D2Client/Game/UnlockFps.h"
#include "Source/D2Client/Sound/Sound.h"
#include "Source/D2Client/UI/Path.h"
#include "Source/D2Client/UI/ui.h"
#include "Source/D2Client/Unit/Player.h"
#include "Source/D2Client/Unit/UnitMode.h"
#include "Source/D2Common/D2Common.h"
#include "Source/D2Common/D2RoomStrc.h"
#include "Source/D2Common/D2UnitStrc.h"
#include "Source/D2Common/Collision.h"
#include "Source/D2Common/Dungeon/Dungeon.h"
#include "Source/D2Common/Items/Items.h"
#include "Source/D2Common/Stats/StatsEx.h"
#include "Source/D2Common/Units/Units.h"
#include "Source/D2Headers/d2_platform.h"
#include "Source/D2Win/Src/D2WinFont.h"
#include "Source/D2gfx/D2gfx.public.h"
#include "Source/D2gfx/Src/D2GFX.h"
#include "Source/globals/globals.h"

namespace D2Client::GAME::AutoGold {

static const uint32_t AUTOGOLD_SCAN_MS = 200;        // how often to look for piles
static const uint32_t AUTOGOLD_REFIRE_MS = 1000;     // leave a pile alone this long after asking for it
static const int32_t AUTOGOLD_REACH = 5;             // the server picks up at a distance of 4 or less
static const uint32_t POPUP_LIFE_MS = 1400;
static const int32_t POPUP_RISE_PX = 40;
static const int32_t POPUP_LIFT_PX = 16;             // from the pile's spot to where the text starts
static const int32_t POPUP_SLOTS = 16;
static const int32_t POPUP_FONT = 1;
static const int32_t POPUP_COLOR_GOLD = 4;

// A pile only counts as picked up if it was this close to the player when it vanished, and the player's
// gold went up within this long of it (in either order). Everything else that makes a pile vanish (another
// player picking it up, the level unloading) or gold change (loading the character) is not a pickup.
static const int32_t PICKUP_MAX_DISTANCE = 6;
static const uint32_t PICKUP_WINDOW_MS = 1000;

// Where a ground pile was, so a popup can start from the same spot on the screen.
struct D2GoldPileStrc {
    uint32_t dwGuid;          // 0 = free slot
    uint32_t dwScanSeen;      // gdwAutoGoldScanId of the last scan that saw it
    int32_t nAmount;
    int32_t nDistance;        // from the player, at the last scan
    int32_t nScreenX;         // world screen units (top down view)
    int32_t nScreenY;
    int32_t nPrecisionX;      // 16.16 position (perspective view)
    int32_t nPrecisionY;
};

struct D2GoldPopupStrc {
    int32_t nAmount;
    uint32_t dwStart;         // 0 = free slot
    int32_t nScreenX;
    int32_t nScreenY;
    int32_t nPrecisionX;
    int32_t nPrecisionY;
};

static const int32_t PILE_SLOTS = 48;
static uint32_t gdwAutoGoldLastScan = 0;
static uint32_t gadwAutoGoldRingGuid[16] = {};
static uint32_t gadwAutoGoldRingTick[16] = {};
static int32_t gnAutoGoldRingNext = 0;
static D2GoldPileStrc gaGoldPiles[PILE_SLOTS] = {};
static uint32_t gdwAutoGoldScanId = 1;
static D2GoldPileStrc gaGoldVanished[PILE_SLOTS] = {};   // gone, waiting for the gold to go up
static uint32_t gadwGoldVanishedAt[PILE_SLOTS] = {};
static uint32_t gdwAutoGoldLastRise = 0;
static D2GoldPopupStrc gaGoldPopups[POPUP_SLOTS] = {};

// Whether a window that moves gold around (shop, stash, trade) is open. Gold that goes up then is not a pickup.
static BOOL AUTOGOLD_GoldWindowOpen() {
    const D2UIFlagStrc& tFlags = UI::Draw::GFX_bShowUIFlag;
    return tFlags.NpcShop || tFlags.NpcMenu || tFlags.StashMenu || tFlags.Cash || tFlags.TradePrompt
        || tFlags.CubeMenu || tFlags.GuildVault || tFlags.MercMenu;
}

static BOOL AUTOGOLD_PlayerCanPick(D2UnitStrc* pPlayer) {
    switch (pPlayer->eAnimMode.ePlayerMode) {
      case eD2PlayerAnimMode::Neutral:
      case eD2PlayerAnimMode::TownNeutral:
      case eD2PlayerAnimMode::Walk:
      case eD2PlayerAnimMode::TownWalk:
      case eD2PlayerAnimMode::Run:
        return 1;
      default:
        return 0;
    }
}

// One pickup: the coin sound and a popup that starts where the pile was.
static void AUTOGOLD_EmitPickup(const D2GoldPileStrc* pPile) {
    const D2IniConfigStrc* pIni = ClientModeInGame::D2IniData_client;
    if (!pIni) {
      return;
    }

    if (pIni->bGOLDSOUND) {
      D2Client::Sound::SOUND_PlaySound(eD2Sounds::SOUND_ITEM_GOLD, nullptr, 0, 0, 0);
    }
    if (!pIni->bGOLDPOPUP) {
      return;
    }

    const uint32_t dwNow = GetTickCount();
    for (int i = 0; i < POPUP_SLOTS; ++i) {
      D2GoldPopupStrc* pPopup = &gaGoldPopups[i];
      if (!pPopup->dwStart || dwNow - pPopup->dwStart >= POPUP_LIFE_MS) {
        pPopup->nAmount = pPile->nAmount;
        pPopup->nScreenX = pPile->nScreenX;
        pPopup->nScreenY = pPile->nScreenY;
        pPopup->nPrecisionX = pPile->nPrecisionX;
        pPopup->nPrecisionY = pPile->nPrecisionY;
        pPopup->dwStart = dwNow ? dwNow : 1;
        return;
      }
    }
}

// Watches the gold piles around the player. A pile that was within reach and is gone, together with the
// player's gold going up, is one pickup. The gold packet alone says nothing about where the gold came from
// (and it also arrives when the character is loaded), which is why the piles are followed.
static void AUTOGOLD_TrackPiles(D2UnitStrc* pPlayer, uint32_t dwNow) {
    D2RoomStrc* pPlayerRoom = D2Common::Units::UNITS_GetRoom(pPlayer);
    if (!pPlayerRoom) {
      return;
    }

    D2RoomStrc** ppRooms = nullptr;
    int nRoomCount = 0;
    D2Common::DUNGEON::Dungeon::DRLGROOM_GetAdjacentRoomsList(pPlayerRoom, &ppRooms, &nRoomCount);
    if (!ppRooms || !nRoomCount) {
      return;
    }

    const uint32_t dwScanId = ++gdwAutoGoldScanId;
    for (int i = 0; i < nRoomCount; ++i) {
      D2RoomStrc* pRoom = ppRooms[i];
      if (!pRoom) {
        continue;
      }

      for (D2UnitStrc* pItem = pRoom->pUnitList; pItem; pItem = pItem->pRoomNext) {
        if (pItem->eUnitType != eD2UnitType::UNIT_ITEM || pItem->eAnimMode.eItemMode != eD2ItemAnimMode::Ground) {
          continue;
        }
        if (D2Common::ITEMS::Items::ITEM_GetItemData_wType(pItem) != eD2ItemTypes::ITEMTYPE_Gold) {
          continue;
        }

        const uint32_t dwGuid = (uint32_t)pItem->nUnitGUID;
        D2GoldPileStrc* pPile = nullptr;
        D2GoldPileStrc* pFree = nullptr;
        for (int n = 0; n < PILE_SLOTS; ++n) {
          if (gaGoldPiles[n].dwGuid == dwGuid) {
            pPile = &gaGoldPiles[n];
            break;
          }
          if (!gaGoldPiles[n].dwGuid && !pFree) {
            pFree = &gaGoldPiles[n];
          }
        }
        if (!pPile) {
          pPile = pFree;
        }
        if (!pPile) {
          continue;
        }

        pPile->dwGuid = dwGuid;
        pPile->dwScanSeen = dwScanId;
        pPile->nAmount = D2Common::Stats::StatsEx::STATSEX_GetCurrentStat(pItem, eD2UnitStat::UNITSTAT_gold, 0);
        pPile->nDistance = D2Common::Collision::GetDistanceBetweenUnits(pPlayer, pItem);
        pPile->nScreenX = D2Common::Units::GetScreenX(pItem);
        pPile->nScreenY = D2Common::Units::GetScreenY(pItem);
        pPile->nPrecisionX = D2Common::Units::GetPrecisionX(pItem);
        pPile->nPrecisionY = D2Common::Units::GetPrecisionY(pItem);
      }
    }

    for (int n = 0; n < PILE_SLOTS; ++n) {
      D2GoldPileStrc* pPile = &gaGoldPiles[n];
      if (!pPile->dwGuid || pPile->dwScanSeen == dwScanId) {
        continue;
      }

      // Gone. Only one that was in reach can be ours.
      if (pPile->nDistance <= PICKUP_MAX_DISTANCE && pPile->nAmount > 0) {
        if (gdwAutoGoldLastRise && dwNow - gdwAutoGoldLastRise < PICKUP_WINDOW_MS) {
          AUTOGOLD_EmitPickup(pPile);
        } else {
          for (int v = 0; v < PILE_SLOTS; ++v) {
            if (!gaGoldVanished[v].dwGuid) {
              gaGoldVanished[v] = *pPile;
              gadwGoldVanishedAt[v] = dwNow;
              break;
            }
          }
        }
      }
      pPile->dwGuid = 0;
    }

    for (int v = 0; v < PILE_SLOTS; ++v) {
      if (gaGoldVanished[v].dwGuid && dwNow - gadwGoldVanishedAt[v] >= PICKUP_WINDOW_MS) {
        gaGoldVanished[v].dwGuid = 0;
      }
    }
}

void __fastcall Tick() {
    const D2IniConfigStrc* pIni = ClientModeInGame::D2IniData_client;
    if (!pIni) {
      return;
    }

    D2UnitStrc* pPlayer = UNIT::Player::GetPlayerUnit_UI();
    if (!pPlayer) {
      return;
    }

    const uint32_t dwNow = GetTickCount();
    if (pIni->bGOLDPOPUP || pIni->bGOLDSOUND) {
      AUTOGOLD_TrackPiles(pPlayer, dwNow);
    }

    if (!pIni->bAUTOGOLD || !AUTOGOLD_PlayerCanPick(pPlayer) || AUTOGOLD_GoldWindowOpen() || UI::Draw::GFX_bShowUIFlag.EscMenu) {
      return;
    }

    if (gdwAutoGoldLastScan && dwNow - gdwAutoGoldLastScan < AUTOGOLD_SCAN_MS) {
      return;
    }
    gdwAutoGoldLastScan = dwNow;

    // With a full purse the server turns a pile into a new pile at the player's feet. Asking for that one
    // again would go on forever, so leave gold alone until there is room.
    if (D2Common::Stats::StatsEx::STATSEX_GetCurrentStat(pPlayer, eD2UnitStat::UNITSTAT_gold, 0) >= D2Common::Units::GetInventoryGoldLimit(pPlayer)) {
      return;
    }

    D2RoomStrc* pPlayerRoom = D2Common::Units::UNITS_GetRoom(pPlayer);
    if (!pPlayerRoom) {
      return;
    }

    D2RoomStrc** ppRooms = nullptr;
    int nRoomCount = 0;
    D2Common::DUNGEON::Dungeon::DRLGROOM_GetAdjacentRoomsList(pPlayerRoom, &ppRooms, &nRoomCount);
    if (!ppRooms || !nRoomCount) {
      return;
    }

    for (int i = 0; i < nRoomCount; ++i) {
      D2RoomStrc* pRoom = ppRooms[i];
      if (!pRoom) {
        continue;
      }

      for (D2UnitStrc* pItem = pRoom->pUnitList; pItem; pItem = pItem->pRoomNext) {
        if (pItem->eUnitType != eD2UnitType::UNIT_ITEM || pItem->eAnimMode.eItemMode != eD2ItemAnimMode::Ground) {
          continue;
        }
        if (D2Common::ITEMS::Items::ITEM_GetItemData_wType(pItem) != eD2ItemTypes::ITEMTYPE_Gold) {
          continue;
        }
        // The same two tests the server makes before it picks up on the spot instead of walking.
        if (D2Common::Collision::GetDistanceBetweenUnits(pPlayer, pItem) >= AUTOGOLD_REACH) {
          continue;
        }
        if (D2Common::Units::TestCollisionBetweenInteractingUnits(pPlayer, pItem, 0x804)) {
          continue;
        }

        const uint32_t dwGuid = (uint32_t)pItem->nUnitGUID;
        BOOL bRecent = 0;
        for (int n = 0; n < 16; ++n) {
          if (gadwAutoGoldRingGuid[n] == dwGuid && dwNow - gadwAutoGoldRingTick[n] < AUTOGOLD_REFIRE_MS) {
            bRecent = 1;
            break;
          }
        }
        if (bRecent) {
          continue;
        }

        gadwAutoGoldRingGuid[gnAutoGoldRingNext] = dwGuid;
        gadwAutoGoldRingTick[gnAutoGoldRingNext] = dwNow;
        gnAutoGoldRingNext = (gnAutoGoldRingNext + 1) & 15;
        UNIT::UnitMode::INTERACT_AnyObject((uint16_t)eD2UnitType::UNIT_ITEM, dwGuid);
      }
    }
}

void __fastcall NoteGoldChange(int32_t nOldGold, int32_t nNewGold) {
    const D2IniConfigStrc* pIni = ClientModeInGame::D2IniData_client;
    const int32_t nDelta = nNewGold - nOldGold;
    if (!pIni || !(pIni->bGOLDPOPUP || pIni->bGOLDSOUND) || nDelta <= 0 || AUTOGOLD_GoldWindowOpen()) {
      return;
    }

    // The gold went up. Piles that vanished just before it are the pickups; ones that vanish within the
    // next moment (the pile's removal can arrive after the gold) are matched in AUTOGOLD_TrackPiles.
    const uint32_t dwNow = GetTickCount();
    gdwAutoGoldLastRise = dwNow ? dwNow : 1;
    for (int v = 0; v < PILE_SLOTS; ++v) {
      if (gaGoldVanished[v].dwGuid && dwNow - gadwGoldVanishedAt[v] < PICKUP_WINDOW_MS) {
        AUTOGOLD_EmitPickup(&gaGoldVanished[v]);
      }
      gaGoldVanished[v].dwGuid = 0;
    }
}

// Where a spot in the world is on the screen, the way the health bars place a unit. The spot does not move,
// so the camera's glide (FRAMEINTERP) is already in the world offset and the perspective origin.
static BOOL AUTOGOLD_WorldToScreen(int32_t nWorldScreenX, int32_t nWorldScreenY, int32_t nPrecisionX, int32_t nPrecisionY, int32_t* pnX, int32_t* pnY) {
    if (D2gfx::D2GFX::D2GFX_IsPerspectiveActive()) {
      if (!D2gfx::D2GFX::D2GFX_IsInPerspectiveBounds(nPrecisionX, nPrecisionY)) {
        return 0;
      }

      int nScreenX;
      int nScreenY;
      D2gfx::D2GFX::D2GFX_AdjustPerspectivePosition(nPrecisionX, nPrecisionY, 0, &nScreenX, &nScreenY);
      switch (UI::Path::DRAW_GetWorldTypeOfBorder()) {
        case 1:
          nScreenX -= ::D2Client::UI::Layout::PanelShift();
          break;
        case 2:
          nScreenX += ::D2Client::UI::Layout::PanelShift();
          break;
      }
      *pnX = nScreenX;
      *pnY = nScreenY;
      return 1;
    }

    *pnX = nWorldScreenX - UI::Path::DRAW_GetWorldOffsetX();
    *pnY = nWorldScreenY - UI::Path::DRAW_GetWorldOffsetY();
    return 1;
}

void __fastcall DrawPopups() {
    BOOL bHavePos = 0;
    const uint32_t dwNow = GetTickCount();
    int32_t nPrevFont = -1;

    for (int i = 0; i < POPUP_SLOTS; ++i) {
      D2GoldPopupStrc* pPopup = &gaGoldPopups[i];
      if (!pPopup->dwStart) {
        continue;
      }

      const uint32_t dwAge = dwNow - pPopup->dwStart;
      if (dwAge >= POPUP_LIFE_MS) {
        pPopup->dwStart = 0;
        continue;
      }

      int32_t nBaseX;
      int32_t nBaseY;
      if (!AUTOGOLD_WorldToScreen(pPopup->nScreenX, pPopup->nScreenY, pPopup->nPrecisionX, pPopup->nPrecisionY, &nBaseX, &nBaseY)) {
        continue;
      }
      if (!bHavePos) {
        bHavePos = 1;
        nPrevFont = D2Win::Src::D2WinFont::SetAndReturnLastFont(POPUP_FONT);
      }

      char szText[32];
      uint16_t wszText[32];
      snprintf(szText, sizeof(szText), "+%d Gold", pPopup->nAmount);
      int n = 0;
      for (; szText[n] && n < 31; ++n) {
        wszText[n] = (uint16_t)(uint8_t)szText[n];
      }
      wszText[n] = 0;

      const int32_t nWidth = D2Win::Src::D2WinFont::DRAW_text0(wszText);
      const int32_t nRise = (int32_t)(dwAge * POPUP_RISE_PX / POPUP_LIFE_MS);
      D2Win::Src::D2WinFont::DRAW_text(wszText, nBaseX - nWidth / 2, nBaseY - POPUP_LIFT_PX - nRise, POPUP_COLOR_GOLD, 0);
    }

    if (nPrevFont >= 0) {
      D2Win::Src::D2WinFont::SetAndReturnLastFont(nPrevFont);
    }
}

} // namespace D2Client::GAME::AutoGold
