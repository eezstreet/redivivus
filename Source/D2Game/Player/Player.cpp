#include "Source/D2Game/Player/Player.h"
#include "Source/D2Client/D2ClientStrc.h"
#include "Source/D2Client/Game/Game/SGAMEDATA.h"
#include "Source/D2Common/D2Common.h"
#include "Source/D2Common/D2CharStatsTxt.h"
#include "Source/D2Common/D2UnitStrc.h"
#include "Source/D2Common/Unit.h"
#include "Source/D2Game/Game/Arena.h"
#include "Source/D2Game/Game/Clients.h"
#include "Source/D2Game/Game/Event.h"
#include "Source/D2Game/Game/SCmd.h"
#include "Source/D2Game/Game/Server.h"
#include "Source/D2Game/Items/ItemMode.h"
#include "Source/D2Game/Items/Items/Drop.h"
#include "Source/D2Game/Monster/MonsterAI.h"
#include "Source/D2Game/Objects/ObjectsMode.h"
#include "Source/D2Game/Player/PlayerIntro.h"
#include "Source/D2Game/Player/PlayerModes.h"
#include "Source/D2Game/Player/PlayerPets.h"
#include "Source/D2Game/Player/PlayerTrade.h"
#include "Source/D2Game/Unit/Party.h"
#include "Source/D2Game/Unit/PlayerList.h"
#include "Source/D2Game/Unit/SUNITNPC.h"
#include "Source/D2Game/Unit/SUnit.h"
#include "Source/D2Game/Unit/SUnitDmg.h"
#include "Source/D2Game/Unit/SUnitMsg.h"
#include "Source/D2Game/Unit/sunitproxy.h"
#include "Source/D2Headers/d2_platform.h"
#include "Source/D2Common/Dungeon/Dungeon.h"
#include "Source/D2Common/Units/Units.inline.h"
#include "Source/D2Common/Units/Units.twin.inline.h"
#include "Source/D2Game/Ai/AiGeneral.h"
#include "Source/D2Headers/d2_pool.h"

#ifndef RECON_FPTD_fpStatListExChangeCb
#define RECON_FPTD_fpStatListExChangeCb
typedef void (__fastcall *fpStatListExChangeCb)(::SGAMEDATA * pGame, D2UnitStrc * pUnit, D2UnitStrc * pItemOwner, eD2Skills eSkill, int32_t nOldValue, int32_t nNewValue);
#endif
#ifndef RECON_FPTD_fpSUnitIterateCallback
#define RECON_FPTD_fpSUnitIterateCallback
typedef void (__fastcall *fpSUnitIterateCallback)(::SGAMEDATA * pGame, D2UnitStrc * pUnit, void * pArgs);
#endif

// also labelled: nCOMMAND_playersX
static int32_t PlayerCountOverride = 0; D2_STATIC_GUARD(PlayerCountOverride, "PlayerCountOverride");

// Redivivus: single-player cheats driven by the /stamina and /speed chat commands.
#define D2_CHEAT_MAX_SPEED_PLAYERS 8
#define D2_CHEAT_MAX_SPEED_BONUS 300
static int32_t gnCheatSetTimeOfDay = -1; D2_STATIC_GUARD(gnCheatSetTimeOfDay, "gnCheatSetTimeOfDay");
static BOOL gbCheatUnlimitedStamina = FALSE; D2_STATIC_GUARD(gbCheatUnlimitedStamina, "gbCheatUnlimitedStamina");
static BOOL gbCheatUnlimitedLife = FALSE; D2_STATIC_GUARD(gbCheatUnlimitedLife, "gbCheatUnlimitedLife");
static BOOL gbCheatUnlimitedMana = FALSE; D2_STATIC_GUARD(gbCheatUnlimitedMana, "gbCheatUnlimitedMana");
// The one-shot cheats the menu asks for, done at the end of the next server frame (PLAYER_ProcessCheatRequests): none is 0, or -1 for the item.
static BOOL gbCheatRespec = FALSE; D2_STATIC_GUARD(gbCheatRespec, "gbCheatRespec");
static int32_t gnCheatSetLevel = 0; D2_STATIC_GUARD(gnCheatSetLevel, "gnCheatSetLevel");
static int32_t gnCheatTeleportLevel = 0; D2_STATIC_GUARD(gnCheatTeleportLevel, "gnCheatTeleportLevel");
static int32_t gnCheatDropClassId = -1; D2_STATIC_GUARD(gnCheatDropClassId, "gnCheatDropClassId");
static int32_t gnCheatDropQuality = 0; D2_STATIC_GUARD(gnCheatDropQuality, "gnCheatDropQuality");
static int32_t gnCheatDropFileIndex = -1; D2_STATIC_GUARD(gnCheatDropFileIndex, "gnCheatDropFileIndex");
static int32_t gnCheatDropItemLevel = 1; D2_STATIC_GUARD(gnCheatDropItemLevel, "gnCheatDropItemLevel");
static int32_t gnCheatRunSpeedBonus = 0; D2_STATIC_GUARD(gnCheatRunSpeedBonus, "gnCheatRunSpeedBonus");
static uint8_t gabCheatSpeedUsed[D2_CHEAT_MAX_SPEED_PLAYERS] = {}; D2_STATIC_GUARD(gabCheatSpeedUsed, "gabCheatSpeedUsed");
static uint32_t gaCheatSpeedUnitGUID[D2_CHEAT_MAX_SPEED_PLAYERS] = {}; D2_STATIC_GUARD(gaCheatSpeedUnitGUID, "gaCheatSpeedUnitGUID");
static int32_t gaCheatSpeedApplied[D2_CHEAT_MAX_SPEED_PLAYERS] = {}; D2_STATIC_GUARD(gaCheatSpeedApplied, "gaCheatSpeedApplied");

namespace D2Game::PLAYER::Player {

// 1.14d mac: 001f6df0
void __fastcall PLAYER_AllocPlayerInteractedArray(::SGAMEDATA * pGame, D2UnitStrc * pUnit) {
    D2UnitDataPlayerStrc* pPlayerData = D2Common::Units::GetPlayerData(pUnit);
    if (!pPlayerData) {
      return;
    }

    D2UnitDataPlayerInteractedNPCStrc** ppNPCSlot = pPlayerData->pInteractedNPCs;
    int nCount = 3;
    do {
      D2UnitDataPlayerInteractedNPCStrc* pNPCEntry;
      pNPCEntry = PlayerIntro::STRUCT_AllocPlayerInteractedNPC(pGame);
      *ppNPCSlot = pNPCEntry;
      ppNPCSlot++;
      nCount--;
    } while (nCount);

    pPlayerData->nInteractedNPCsRelated = 0;
}

// @sourcefile .\PLAYER\Player.cpp
static void FreePartyData(::SGAMEDATA * pGame, D2UnitDataPlayerStrc * pPlayerData) {
    D2PartyDataStrc* pMemoryToFree = pPlayerData->pPartyData;
    while (pMemoryToFree) {
      D2PartyDataStrc* pPrevPartyData;
      pPrevPartyData = pMemoryToFree->pPrev;
      D2_FREE_POOL_AT(pGame->pMemoryPool, pMemoryToFree, ".\\PLAYER\\Player.cpp", 0x2b);
      pMemoryToFree = pPrevPartyData;
    }

    pPlayerData->pPartyData = 0;
}

// 1.14d mac: 001f6e30
void __fastcall PLAYERDATA_FreeInteractions(::SGAMEDATA * pGame, D2UnitStrc * pUnit) {
    D2UnitDataPlayerStrc* pPlayerDataStrc = D2Common::Units::GetPlayerData(pUnit);
    if (!pPlayerDataStrc) {
      return;
    }

    FreePartyData(pGame, pPlayerDataStrc);
    D2UnitDataPlayerInteractedNPCStrc** ppNPCSlot = pPlayerDataStrc->pInteractedNPCs;
    int nCount = 3;
    do {
      PlayerIntro::PLAYERDATA_FreeInteractedNPCs(pGame, *ppNPCSlot);
      *ppNPCSlot = 0;
      ppNPCSlot++;
      nCount--;
    } while (nCount);
}

// 1.14d mac: 001f6ec7
void __fastcall STRUCT_FillPlayerUnit(::SGAMEDATA * pGame, D2UnitStrc * pUnit, int32_t dwUnitGUID) {
    D2SkillListStrc* pSkillsList;
    if (!pUnit) {
      Fog::Src::ErrorManager::ERROR_UnrecoverableInternalError_Halt("", Fog::Src::ErrorManager::GetInstructionPointer(), 0x47);
      exit(-1);
    }

    pUnit->eUnitFlags |= eD2UnitFlags::UNITFLAG_ISVALIDTARGET | eD2UnitFlags::UNITFLAG_CANBEATTACKED | eD2UnitFlags::UNITFLAG_TARGETABLE;
    pUnit->nUnitGUID = dwUnitGUID;
    D2Common::INVENTORY::Inventory::STRUCT_CreatePlayerInventory(nullptr, pUnit);
    pSkillsList = D2Common::Skills::STRUCT_CreateSkillsList(pGame->pMemoryPool);
    pUnit->pSkillsList = pSkillsList;
    D2Common::Skills::STRUCT_FillSkillsList(pUnit);
    D2Common::Stats::StatsEx::AllocStatListEx(pUnit, 0, (fpStatListExChangeCb)ITEMS::ItemMode::STATSLISTEX_FunctionCallback, pGame);
    D2Common::Units::AllocPlayerData(pUnit);
    PLAYER_AllocPlayerInteractedArray(pGame, pUnit);
    UNIT::SUnit::SetClient(pUnit, nullptr);
    GAME::Event::EVENT_ClearTimerList(pGame, pUnit);
    GAME::Arena::AllocPlayerArena(pGame, pUnit);
    PlayerPets::AllocPets(pGame, pUnit);
    UNIT::SUnit::SetAlignment(pUnit, '\x02', 1);
}

using ::D2Common::Units::GetGUIDInline;

static void PLAYER_FreeAllCorpseUnits(D2UnitStrc * pPlayer, ::SGAMEDATA * pGame) {
    D2CorpseStrc* pRoomCorpse;
    D2UnitStrc* pUnit;
    D2RoomStrc* pRoom;
    for (pRoomCorpse = D2Common::INVENTORY::Inventory::INVENTORY_GetCorpse(pPlayer->pInventory); pRoomCorpse; pRoomCorpse = D2Common::INVENTORY::Inventory::INVENTORY_GetNextCorpse(pRoomCorpse)) {
      uint32_t dwFindGUID;
      dwFindGUID = D2Common::INVENTORY::Inventory::ROOMCORPSE_GetGUID(pRoomCorpse);
      pUnit = UNIT::SUnit::FindUnitFromTable(pGame, eD2UnitType::UNIT_PLAYER, dwFindGUID);
      if (pUnit) {
        pRoom = D2Common::Units::UNITS_GetRoom(pUnit);
        if (pRoom) {
          D2Common::DUNGEON::Dungeon::AllocDrlgDelete(pRoom, pUnit->eUnitType, GetGUIDInline(pUnit));
        }

        UNIT::SUnit::FreeServerUnit(pGame, pUnit);
      }
    }
}

// Tears down all server-side state for a departing player unit: frees pets, removes from party, frees combat/player-list data, destroys all corpse units in the player's inventory, frees inventory items and inventory struct, releases arena slot, frees interaction state, player data, hover-text, and all event timers.
// 1.14d mac: 001f6fbd
void __fastcall PLAYER_FreeAllResources(::SGAMEDATA * pGame, D2UnitStrc * pUnit) {
    PlayerPets::FreePets(pGame, pUnit);
    UNIT::Party::PARTY_RemoveUnitFromParty(pGame, pUnit);
    UNIT::PlayerList::PLAYERDATA_FreePlayerList(pGame, pUnit);
    UNIT::SUnitDmg::FreeCombat(pGame, pUnit);
    PLAYER_FreeAllCorpseUnits(pUnit, pGame);
    UNIT::SUnit::UNITS_FreeInventoryItems(pGame, pUnit);
    D2Common::INVENTORY::Inventory::STRUCT_FreeInventory(pUnit->pInventory);
    GAME::Arena::FreePlayerArena(pGame, pUnit);
    PLAYERDATA_FreeInteractions(pGame, pUnit);
    D2Common::Units::FreePlayerData(pGame->pMemoryPool, pUnit);
    if (pUnit->pHoverText) {
      D2Common::Chat::Free(pGame->pMemoryPool, pUnit->pHoverText);
    }

    GAME::Event::EVENT_FreeAllTimersForUnit(pGame, pUnit);
}

void __fastcall FreePlayers(::SGAMEDATA * pGame) {
    D2UnitStrc** ppBucket = pGame->pUnitList[0];
    for (int nBucketCount = 0; nBucketCount < 0x80; nBucketCount++) {
      D2UnitStrc* pUnit;
      pUnit = *ppBucket;
      while (pUnit) {
        D2UnitStrc* pFreeUnit = pUnit;
        pUnit = UNIT::SUnit::GetNextUnit(pUnit);
        UNIT::SUnit::FreeServerUnit(pGame, pFreeUnit);
      }

      ppBucket++;
    }
}

void __fastcall PLAYER_ClearTargetIfMatch(::SGAMEDATA * pGame, D2UnitStrc * pUnit, D2UnitStrc * pTargetUnit) {
    D2UnitStrc* pCurrentTarget = UNIT::SUnit::GetTargetEx(pGame, pUnit);
    if (pTargetUnit != pCurrentTarget) {
      return;
    }

    D2Common::Units::SetTargetUnitForDynamicUnit(pUnit, nullptr);
}

// 1.14d mac: 001f711d
void __fastcall PLAYER_MoveToLocationWithTimeout(::SGAMEDATA * pGame, D2UnitStrc * pUnit, int32_t nTargetX, int32_t nTargetY) {
    PlayerModes::PLRMODES_MoveToLocation(pGame, pUnit, nullptr, 1, nTargetX, nTargetY, 1);
    GAME::Event::SetEvent(pGame, pUnit, 3, pGame->dwGameFrame + 1, 0, 0);
    GAME::Event::SetEvent(pGame, pUnit, 0xb, pGame->dwGameFrame + 0xfa, 0, 0);
}

// @sourcefile .\PLAYER\Player.cpp
// 1.14d mac: 001f763d
static uint32_t __stdcall PLAYER_PlaceItemInInventory(::SGAMEDATA * pGame, int32_t nParam, D2UnitStrc * pUnit, D2UnitStrc * pUnit2) {
    int32_t nErrorLine;
    if (!pUnit2) {
      Fog::Src::ErrorManager::ERROR_UnrecoverableInternalError_Halt("", Fog::Src::ErrorManager::GetInstructionPointer(), 0xb4);
      exit(-1);
    } else {
      int bItemPlaced;
      if (!pUnit) {
        Fog::Src::ErrorManager::ERROR_UnrecoverableInternalError_Halt("", Fog::Src::ErrorManager::GetInstructionPointer(), 0xb5);
        exit(-1);
      }

      D2Common::ITEMS::Items::ITEM_SetItemData_ePage(pUnit2, eInventoryPage::INVPAGE_INVENTORY);
      nErrorLine = pUnit2->nUnitGUID;
      bItemPlaced = ITEMS::ItemMode::SERVER_ItemToInventory(".\\PLAYER\\Player.cpp", 0xba, pGame, pUnit, nErrorLine, D2Common::Units::GetXPosFromDynamicPathUnit(pUnit2), D2Common::Units::GetYPosFromDynamicPathUnit(pUnit2), nParam, 1, 0);
      return (uint32_t)(bItemPlaced != 0);
    }
}

static BOOL __stdcall PLAYER_EquipItemToBodyLoc(::SGAMEDATA * pGame, D2UnitStrc * pUnit, D2UnitStrc * pUnit2) {
    BOOL bEquipResult;
    uint32_t dwEquipResultOut;
    uint32_t* pResultOut;
    if (!pUnit2) {
      Fog::Src::ErrorManager::ERROR_UnrecoverableInternalError_Halt("", Fog::Src::ErrorManager::GetInstructionPointer(), 0xc6);
      exit(-1);
    } else {
      DWORD nItemGUID_00;
      if (!pUnit) {
        Fog::Src::ErrorManager::ERROR_UnrecoverableInternalError_Halt("", Fog::Src::ErrorManager::GetInstructionPointer(), 199);
        exit(-1);
      }

      nItemGUID_00 = pUnit2->nUnitGUID;
      pResultOut = &dwEquipResultOut;
      bEquipResult = ITEMS::ItemMode::SERVER_EquipItemToBodyLoc(pGame, pUnit, nItemGUID_00, D2Common::ITEMS::Items::GetBodyLocation(pUnit2), 1, (BOOL*)pResultOut);
      return (uint32_t)(bEquipResult != 0);
    }
}

static uint32_t __stdcall PLAYER_PlaceItemInBelt(::SGAMEDATA * pGame, int32_t bAutoPlace, D2UnitStrc * pUnit, D2UnitStrc * pUnit2) {
    BOOL bBeltPlaced;
    int32_t dwGUID;
    int32_t* pnBeltSlot;
    if (!pUnit2) {
      Fog::Src::ErrorManager::ERROR_UnrecoverableInternalError_Halt("", Fog::Src::ErrorManager::GetInstructionPointer(), 0xd8);
      exit(-1);
    } else {
      DWORD nItemGUID;
      if (!pUnit) {
        Fog::Src::ErrorManager::ERROR_UnrecoverableInternalError_Halt("", Fog::Src::ErrorManager::GetInstructionPointer(), 0xd9);
        exit(-1);
      }

      nItemGUID = pUnit2->nUnitGUID;
      pnBeltSlot = &bAutoPlace;
      dwGUID = bAutoPlace;
      bBeltPlaced = ITEMS::ItemMode::ITEM_TryPlaceInBelt(pGame, pUnit, nItemGUID, D2Common::Units::GetXPosFromDynamicPathUnit(pUnit2), dwGUID, pnBeltSlot);
      return (uint32_t)(bBeltPlaced != 0);
    }
}

static D2UnitStrc * __stdcall PLAYER_CreateStartItemUnit(::SGAMEDATA * pGame, int32_t nItemIndex, int32_t nItemClassId, D2CharStatsTxt * pTemplateTxt, D2UnitStrc * pUnit) {
    BOOL bIsStackable;
    int nValue;
    if (!pUnit) {
      return nullptr;
    }

    int32_t nItemLevel = ITEMS::Items::Drop::GetLevel(pUnit, eD2LevelId::LEVEL_None);
    D2UnitStrc* pCreatedItem = ITEMS::Items::Drop::ITEM_CreateFromTemplate(pUnit, nItemClassId, pGame, 4, eD2ItemQuality::QUALITY_NORMAL, 1, 1, nItemLevel, 0, 0, 0);
    if (pCreatedItem) {
      D2StatListExStrc* pStatList;
      pStatList = D2Common::Stats::StatsEx::GetStatList(pCreatedItem, eD2States::STATE_none, 0x40);
      if (pStatList) {
        D2Common::Stats::StatsEx::STATLIST_RemoveAndRecalc(pCreatedItem, pStatList);
        D2Common::Stats::StatsEx::FreeStatList(&pStatList->sStatList);
      }
      if (!nItemIndex && pTemplateTxt->StartSkill >= 0 && (int)pTemplateTxt->StartSkill < D2Common::ITEMS::Items::sgptDataTable->nTxtSkillsCount) {
        pStatList = D2Common::Stats::StatsEx::GetStatList(pCreatedItem, eD2States::STATE_none, 0x40);
        if (!pStatList) {
          pStatList = (D2StatListExStrc*)D2Common::Stats::StatsEx::AllocStatList(pCreatedItem->pMemory, 0x40, 0, eD2UnitType::UNIT_ITEM, pCreatedItem->nUnitGUID);
          D2Common::Stats::StatsEx::STATLIST_AttachStatListToUnit(pCreatedItem, pStatList, 1);
        }

        D2Common::Stats::StatsEx::D2AddStatToStatsListEx(pStatList, eD2UnitStat::UNITSTAT_item_singleskill, 1, (uint32_t)(uint16_t)pTemplateTxt->StartSkill);
      }

      bIsStackable = D2Common::ITEMS::Items::IsStackable(pCreatedItem);
      if (bIsStackable) {
        nValue = D2Common::ITEMS::Items::ITEM_GetMaxStack(pCreatedItem);
        D2Common::Stats::StatsEx::STATLIST_SetUnitStat(pCreatedItem, eD2UnitStat::UNITSTAT_quantity, nValue, 0);
      }
    }

    return pCreatedItem;
}

// Server-side: grants a class's starting equipment loop from a starter-item template entry (pnParam: item code, body-loc, count byte at +5). For each of count copies it creates the item (PLAYER_CreateRewardItemFromTemplate), flags it ITEMFLAG_BEGINNER and sets its body-loc. Beltable items go to the belt (ITEM_TryPlaceInBelt, fallback to inventory). Non-beltable: if a body-loc is set it equips (PLAYER_EquipItemToBodyLoc, fallback inventory) else places in inventory; then seeds durability (or quantity 250 / charges 100 for bow-quiver ammo). Used during new-character creation. No return value.
// 1.14d mac: 001f71c6
void __fastcall PLAYER_CreateStarterItems(::SGAMEDATA * pGame, D2UnitStrc * pUnit, D2CharStatsTxt * pCharStatsTxt, int32_t nItemIndex, D2CharItemStrc * pCharItem) {
    int32_t nItemTxtLine;
    if (!D2Common::DATATBLS::ItemTbls::ConvertItemCodeToClassIdAndGetItemsTxtLine(pCharItem->dwItemCode, &nItemTxtLine)) {
      return;
    }

    for (int i = 0; i < pCharItem->nItemCount; ++i) {
      D2UnitStrc* pItem = PLAYER_CreateStartItemUnit(pGame, nItemIndex, nItemTxtLine, pCharStatsTxt, pUnit);
      D2Common::ITEMS::Items::ITEM_EditItemData_eItemFlag(pItem, eD2ItemFlag::ITEMFLAG_BEGINNER, 1);
      D2Common::ITEMS::Items::SetBodyLoc(pItem, static_cast<eD2BodyLoc>(pCharItem->nBodyLoc));
      if (D2Common::ITEMS::Items::ITEM_GetTxtItemTypes_beltable(pItem)) {
        if (!pItem) {
          Fog::Src::ErrorManager::ERROR_UnrecoverableInternalError_Halt("", Fog::Src::ErrorManager::GetInstructionPointer(), 0xd8);
          exit(-1);
        }
        if (!pUnit) {
          Fog::Src::ErrorManager::ERROR_UnrecoverableInternalError_Halt("", Fog::Src::ErrorManager::GetInstructionPointer(), 0xd9);
          exit(-1);
        }

        BOOL bBadParams;
        if (!ITEMS::ItemMode::ITEM_TryPlaceInBelt(pGame, pUnit, pItem->nUnitGUID, D2Common::Units::GetXPosFromDynamicPathUnitInline(pItem), 1, &bBadParams)) {
          PLAYER_PlaceItemInInventory(pGame, 1, pUnit, pItem);
        }
      } else if (pCharItem->nBodyLoc) {
        if (!PLAYER_EquipItemToBodyLoc(pGame, pUnit, pItem)) {
          PLAYER_PlaceItemInInventory(pGame, 1, pUnit, pItem);
        }

        if (D2Common::ITEMS::Items::ITEMS_IsA(pItem, eD2ItemTypes::ITEMTYPE_BowQuiver)) {
          D2Common::Stats::StatsEx::STATLIST_SetUnitStat(pItem, eD2UnitStat::UNITSTAT_quantity, 250, 0);
        } else {
          D2Common::Stats::StatsEx::STATLIST_SetUnitStat(pItem, eD2UnitStat::UNITSTAT_durability, D2Common::Stats::StatsEx::STATLIST_GetMaxDurabilityFromUnit(pItem), 0);
        }
      } else {
        PLAYER_PlaceItemInInventory(pGame, 1, pUnit, pItem);
        if (D2Common::ITEMS::Items::ITEMS_IsA(pItem, eD2ItemTypes::ITEMTYPE_BowQuiver)) {
          D2Common::Stats::StatsEx::STATLIST_SetUnitStat(pItem, eD2UnitStat::UNITSTAT_quantity, 250, 0);
        } else {
          D2Common::Stats::StatsEx::STATLIST_SetUnitStat(pItem, eD2UnitStat::UNITSTAT_durability, D2Common::Stats::StatsEx::STATLIST_GetMaxDurabilityFromUnit(pItem), 0);
        }

        if (D2Common::ITEMS::Items::ITEMS_IsA(pItem, eD2ItemTypes::ITEMTYPE_BowQuiver)) {
          D2Common::Stats::StatsEx::STATLIST_SetUnitStat(pItem, eD2UnitStat::UNITSTAT_quantity, 100, 0);
        }
      }
    }
}

// 1.14d mac: 001f7760
void __fastcall PLAYER_CreateAllStarterItems(D2UnitStrc * pUnit, ::SGAMEDATA * pGame, uint8_t byAct) {
    int i;
    D2CharStatsTxt* pCharStatsTxt = pUnit && (i = pUnit->nClassId) >= 0 && i < D2Common::ITEMS::Items::sgptDataTable->nTxtCharStatsSize ? D2Common::ITEMS::Items::sgptDataTable->pTxtCharStats + i : nullptr;
    if (!pCharStatsTxt) {
      return;
    }

    i = 0;
    D2CharItemStrc* pCharItem = pCharStatsTxt->sItem;
    do {
      PLAYER_CreateStarterItems(pGame, pUnit, pCharStatsTxt, i, pCharItem);
      i++;
      pCharItem++;
    } while (i < 10);
}

// 1.14d mac: 001f77db
void __fastcall PLAYER_SendAllItemsToClient(D2UnitStrc * pUnit, D2ClientStrc * pClient) {
    D2UnitStrc* pItem;
    D2UnitStrc* pCarriedItem;
    D2UnitStrc* pOwnerUnit;
    int32_t nLine;
    if (!pUnit->pInventory) {
      Fog::Src::ErrorManager::ERROR_UnrecoverableInternalError_Halt("", Fog::Src::ErrorManager::GetInstructionPointer(), 0x187);
      exit(-1);
    }

    for (pItem = D2Common::INVENTORY::Inventory::INVENTORY_GetFirstItem(pUnit->pInventory); pItem; pItem = D2Common::INVENTORY::Inventory::INVENTORY_GetNextItem(pItem)) {
      pCarriedItem = D2Common::INVENTORY::Inventory::GetCarriedItem(pItem);
      nLine = D2Common::INVENTORY::Inventory::ITEM_GetItemData_eD2InventoryGridType(pItem);
      if (nLine == 3) {
        GAME::SCmd::Send0x9DItemEquip(pClient, pUnit, pCarriedItem, ~(eD2ItemFlag::ITEMFLAG_TAGGED | eD2ItemFlag::ITEMFLAG_DROW | eD2ItemFlag::ITEMFLAG_CURSED | eD2ItemFlag::ITEMFLAG_STAFFMODS | eD2ItemFlag::ITEMFLAG_MAGICAL | eD2ItemFlag::ITEMFLAG_RUNEWORD | eD2ItemFlag::ITEMFLAG_CRUDE | eD2ItemFlag::ITEMFLAG_PLAYERNAME | eD2ItemFlag::ITEMFLAG_SAVED | eD2ItemFlag::ITEMFLAG_ETHEREAL | eD2ItemFlag::ITEMFLAG_COMPACT | eD2ItemFlag::ITEMFLAG_100000 | eD2ItemFlag::ITEMFLAG_SERVER | eD2ItemFlag::ITEMFLAG_RESTRICT | eD2ItemFlag::ITEMFLAG_BEGINNER | eD2ItemFlag::ITEMFLAG_BODYPART | eD2ItemFlag::ITEMFLAG_HARDCORE | eD2ItemFlag::ITEMFLAG_DISABLED | eD2ItemFlag::ITEMFLAG_NEW | eD2ItemFlag::ITEMFLAG_MONSTER | eD2ItemFlag::ITEMFLAG_SOCKETED | eD2ItemFlag::ITEMFLAG_SORTED | eD2ItemFlag::ITEMFLAG_RESTORED | eD2ItemFlag::ITEMFLAG_BROKEN | eD2ItemFlag::ITEMFLAG_TAKEN | eD2ItemFlag::ITEMFLAG_ADDED | eD2ItemFlag::ITEMFLAG_REMOVED | eD2ItemFlag::ITEMFLAG_IDENTIFIED | eD2ItemFlag::ITEMFLAG_IGNORE | eD2ItemFlag::ITEMFLAG_CURSOR | eD2ItemFlag::ITEMFLAG_BOUGHT | eD2ItemFlag::ITEMFLAG_RELOAD));
      } else {
        pOwnerUnit = GAME::Clients::CLIENTS_GetControlUnit(pClient, 0);
        if (pUnit == pOwnerUnit && (nLine = D2Common::INVENTORY::Inventory::ITEM_GetItemData_eD2InventoryGridType(pItem) , nLine == 1)) {
          GAME::SCmd::Send0x9CItemPutInContainer(pClient, pUnit, pCarriedItem, ~(eD2ItemFlag::ITEMFLAG_TAGGED | eD2ItemFlag::ITEMFLAG_DROW | eD2ItemFlag::ITEMFLAG_CURSED | eD2ItemFlag::ITEMFLAG_STAFFMODS | eD2ItemFlag::ITEMFLAG_MAGICAL | eD2ItemFlag::ITEMFLAG_RUNEWORD | eD2ItemFlag::ITEMFLAG_CRUDE | eD2ItemFlag::ITEMFLAG_PLAYERNAME | eD2ItemFlag::ITEMFLAG_SAVED | eD2ItemFlag::ITEMFLAG_ETHEREAL | eD2ItemFlag::ITEMFLAG_COMPACT | eD2ItemFlag::ITEMFLAG_100000 | eD2ItemFlag::ITEMFLAG_SERVER | eD2ItemFlag::ITEMFLAG_RESTRICT | eD2ItemFlag::ITEMFLAG_BEGINNER | eD2ItemFlag::ITEMFLAG_BODYPART | eD2ItemFlag::ITEMFLAG_HARDCORE | eD2ItemFlag::ITEMFLAG_DISABLED | eD2ItemFlag::ITEMFLAG_NEW | eD2ItemFlag::ITEMFLAG_MONSTER | eD2ItemFlag::ITEMFLAG_SOCKETED | eD2ItemFlag::ITEMFLAG_SORTED | eD2ItemFlag::ITEMFLAG_RESTORED | eD2ItemFlag::ITEMFLAG_BROKEN | eD2ItemFlag::ITEMFLAG_TAKEN | eD2ItemFlag::ITEMFLAG_ADDED | eD2ItemFlag::ITEMFLAG_REMOVED | eD2ItemFlag::ITEMFLAG_IDENTIFIED | eD2ItemFlag::ITEMFLAG_IGNORE | eD2ItemFlag::ITEMFLAG_CURSOR | eD2ItemFlag::ITEMFLAG_BOUGHT | eD2ItemFlag::ITEMFLAG_RELOAD));
        } else {
          pOwnerUnit = GAME::Clients::CLIENTS_GetControlUnit(pClient, 0);
          if (pUnit == pOwnerUnit) {
            nLine = D2Common::INVENTORY::Inventory::ITEM_GetItemData_eD2InventoryGridType(pItem);
            if (nLine == 2) {
              GAME::SCmd::Send0x9CItemPutInBelt(pClient, pUnit, pCarriedItem, ~(eD2ItemFlag::ITEMFLAG_TAGGED | eD2ItemFlag::ITEMFLAG_DROW | eD2ItemFlag::ITEMFLAG_CURSED | eD2ItemFlag::ITEMFLAG_STAFFMODS | eD2ItemFlag::ITEMFLAG_MAGICAL | eD2ItemFlag::ITEMFLAG_RUNEWORD | eD2ItemFlag::ITEMFLAG_CRUDE | eD2ItemFlag::ITEMFLAG_PLAYERNAME | eD2ItemFlag::ITEMFLAG_SAVED | eD2ItemFlag::ITEMFLAG_ETHEREAL | eD2ItemFlag::ITEMFLAG_COMPACT | eD2ItemFlag::ITEMFLAG_100000 | eD2ItemFlag::ITEMFLAG_SERVER | eD2ItemFlag::ITEMFLAG_RESTRICT | eD2ItemFlag::ITEMFLAG_BEGINNER | eD2ItemFlag::ITEMFLAG_BODYPART | eD2ItemFlag::ITEMFLAG_HARDCORE | eD2ItemFlag::ITEMFLAG_DISABLED | eD2ItemFlag::ITEMFLAG_NEW | eD2ItemFlag::ITEMFLAG_MONSTER | eD2ItemFlag::ITEMFLAG_SOCKETED | eD2ItemFlag::ITEMFLAG_SORTED | eD2ItemFlag::ITEMFLAG_RESTORED | eD2ItemFlag::ITEMFLAG_BROKEN | eD2ItemFlag::ITEMFLAG_TAKEN | eD2ItemFlag::ITEMFLAG_ADDED | eD2ItemFlag::ITEMFLAG_REMOVED | eD2ItemFlag::ITEMFLAG_IDENTIFIED | eD2ItemFlag::ITEMFLAG_IGNORE | eD2ItemFlag::ITEMFLAG_CURSOR | eD2ItemFlag::ITEMFLAG_BOUGHT | eD2ItemFlag::ITEMFLAG_RELOAD));
            }
          }
        }
      }
    }
}

// 1.14d mac: 001f78fb
int32_t __fastcall GetPlayerTradeTickOrBusy(D2UnitStrc * pPlayer) {
    D2UnitStrc* pCursorItem_lcl;
    D2UnitDataPlayerStrc* pPlayerData;
    eD2UnitType eInteractUnitType;
    uint32_t nInteractUnitId;
    if (pPlayer && pPlayer->eUnitType == eD2UnitType::UNIT_PLAYER) {
      BOOL bHasInteraction;
      bHasInteraction = UNIT::SUnit::GetInteractInfo(pPlayer, &eInteractUnitType, &nInteractUnitId);
      if (bHasInteraction) {
        return 1;
      }

      struct D2InventoryStrc* t2_c1 = pPlayer->pInventory;
      pCursorItem_lcl = D2Common::INVENTORY::Inventory::INVENTORY_GetHandItem(t2_c1);
      if (pCursorItem_lcl) {
        return 1;
      }

      pPlayerData = D2Common::Units::GetPlayerData(pPlayer);
      return pPlayerData->bCutscenePending;
    }

    return 0;
}

// 1.14d mac: 001f7953
void __fastcall PLAYER_ClearCutsceneFlag(D2UnitStrc * pUnit) {
    D2UnitDataPlayerStrc* pPlayerData = D2Common::Units::GetPlayerData(pUnit);
    if (!pPlayerData->bCutscenePending) {
      Fog::Src::ErrorManager::ERROR_UnrecoverableInternalError_Halt("", Fog::Src::ErrorManager::GetInstructionPointer(), 0x1c7);
      exit(-1);
    }

    pPlayerData->bCutscenePending = 0;
}

// 1.14d mac: 001f79a1
void __fastcall PLAYER_EndInteraction(::SGAMEDATA * pGame, D2UnitStrc * pUnit) {
    D2ItemsTxt* pItemTxt;
    uint32_t nInteractUnitId;
    eD2UnitType eInteractUnitType;
    BOOL bHasInteraction = UNIT::SUnit::GetInteractInfo(pUnit, &eInteractUnitType, &nInteractUnitId);
    if (bHasInteraction) {
      D2UnitStrc* pInteractUnit;
      pInteractUnit = UNIT::SUnit::FindUnitFromTable(pGame, eInteractUnitType, nInteractUnitId);
      if (pInteractUnit) {
        switch (eInteractUnitType) {
          case eD2UnitType::UNIT_MONSTER:
            UNIT::SUNITNPC::SUNITNPC_CloseNpcInteraction(pGame, pUnit, pInteractUnit);
          return;
          case eD2UnitType::UNIT_OBJECT:
            Objects::ObjectsMode::OBJMODE_HandleObjectDeactivation(pGame, pUnit, pInteractUnit);
          return;
          case eD2UnitType::UNIT_PLAYER:
            PlayerTrade::thunk_PLRTRADE_AbortTrade(pGame, pUnit);
          return;
          case eD2UnitType::UNIT_ITEM:
            pItemTxt = D2Common::DATATBLS::ItemTbls::TXT_Items_GetLine(pInteractUnit->nClassId);
          /* Box == cube */ if (pItemTxt->dwCode == 0x20786f62) {
            PlayerTrade::CUBE_OnCubeInteractionEnd(pGame, pUnit);
          }
        }
      }
    }

}

// Ends the player's active interaction with any unit type (player trade, NPC, object, or Horadric Cube item). Dispatches to the appropriate close handler per unit type, then sends packet 0x62 (MakeUnitTargetable) to notify the client the interaction has ended.
// @sourcefile .\PLAYER\Player.cpp
// 1.14d mac: 001f7a7c
void __fastcall PLAYER_CancelInteraction(::SGAMEDATA * pGame, D2UnitStrc * pUnit) {
    eD2UnitType eInteractUnitType;
    uint32_t nInteractUnitId;
    if (UNIT::SUnit::GetInteractInfo(pUnit, &eInteractUnitType, &nInteractUnitId)) {
      D2UnitStrc* pInteractUnit = UNIT::SUnit::FindUnitFromTable(pGame, eInteractUnitType, nInteractUnitId);
      if (pInteractUnit) {
        switch (eInteractUnitType) {
          case eD2UnitType::UNIT_MONSTER:
            UNIT::SUNITNPC::SUNITNPC_CloseNpcInteraction(pGame, pUnit, pInteractUnit);
            GAME::SCmd::NET_D2GS_SERVER_Send_0x62_INTERACTION_STOP(UNIT::SUnit::SUNIT_GetClient(pUnit, ".\\PLAYER\\Player.cpp", 0x202), 'b', static_cast<char>(eD2UnitType::UNIT_MONSTER), GetGUIDInline(pInteractUnit), 0);
            return;
          case eD2UnitType::UNIT_OBJECT:
            Objects::ObjectsMode::OBJMODE_HandleObjectDeactivation(pGame, pUnit, pInteractUnit);
            GAME::SCmd::NET_D2GS_SERVER_Send_0x62_INTERACTION_STOP(UNIT::SUnit::SUNIT_GetClient(pUnit, ".\\PLAYER\\Player.cpp", 0x206), 'b', static_cast<char>(eD2UnitType::UNIT_OBJECT), GetGUIDInline(pInteractUnit), 0);
            return;
          case eD2UnitType::UNIT_PLAYER:
            PlayerTrade::ClickButton(pGame, pUnit, 6, 0);
            return;
          case eD2UnitType::UNIT_ITEM:
            if (D2Common::DATATBLS::ItemTbls::TXT_Items_GetLine(pInteractUnit->nClassId)->dwCode != 0x20786f62) {
              return;
            }

            PlayerTrade::CUBE_OnCubeInteractionEnd(pGame, pUnit);
            GAME::SCmd::NET_D2GS_SERVER_Send_0x62_INTERACTION_STOP(UNIT::SUnit::SUNIT_GetClient(pUnit, ".\\PLAYER\\Player.cpp", 0x211), 'b', static_cast<char>(eD2UnitType::UNIT_ITEM), GetGUIDInline(pInteractUnit), 0);
            return;
        }
      }
    }

    GAME::SCmd::NET_D2GS_SERVER_Send_0x62_INTERACTION_STOP(UNIT::SUnit::SUNIT_GetClient(pUnit, ".\\PLAYER\\Player.cpp", 0x217), 'b', static_cast<char>(eD2UnitType::UNIT_COUNT), 0, 0);
}

// 1.14d mac: 001f7c58
void __fastcall PLAYER_PlaceCorpse(::SGAMEDATA * pGame, D2RoomStrc * pRoom, DWORD dwPlayerId, POINT * pPoint) {
    int32_t nLine;
    if (!pRoom) {
      Fog::Src::ErrorManager::ERROR_UnrecoverableInternalError_Halt("", Fog::Src::ErrorManager::GetInstructionPointer(), 0x21f);
      exit(-1);
    }

    D2Common::Collision::GetFreeCoordinates_WithIncrementValue(pRoom, pPoint, 2, 0x9c19, 4);
    D2UnitStrc* pUnit = UNIT::SUnit::FindUnitFromTable(pGame, eD2UnitType::UNIT_PLAYER, dwPlayerId);
    if (!pUnit) {
      return;
    }

    D2Common::PATH::Path::PATH_GetCollisionTypeAt(pUnit->pPath.pDynamicPath, pUnit, pRoom, pPoint->x, pPoint->y);
    pUnit->eUnitFlags |= eD2UnitFlags::UNITFLAG_TARGETABLE;
    D2Common::Units::ChangeAnimMode(pUnit, 0x11);
    pUnit->eUnitFlags &= ~eD2UnitFlags::UNITFLAG_ISVALIDTARGET;
    D2Common::DATATBLS::ItemStats::SetState(pUnit, eD2States::STATE_playerbody, 1);
    pUnit->eUnitFlags |= eD2UnitFlags::UNITFLAG_INITSEEDSET;
    GAME::Event::EVENT_RemoveUnitTimersByType(pGame, pUnit, UNITEVENTCALLBACK_STATREGEN, 0);
    GAME::Event::EVENT_RemoveUnitTimersByType(pGame, pUnit, UNITEVENTCALLBACK_TRAP, 0);
    GAME::Event::EVENT_RemoveUnitTimersByType(pGame, pUnit, UNITEVENTCALLBACK_FREEHOVER, 0);
    nLine = D2Common::INVENTORY::Inventory::INVENTORY_GetOwnerGUID(pUnit->pInventory);
    if (nLine == -1) {
      return;
    }

    GAME::SCmd::NET_D2GS_SERVER_Send_0x8E_CorpseAssign_Sender(pGame, nLine, dwPlayerId, true);
}

// 1.14d mac: 001f7dc1
void __fastcall PLAYER_SetUniqueId(D2UnitStrc * pUnit, uint32_t dwUniqueId) {
    if (!pUnit) {
      Fog::Src::ErrorManager::ERROR_UnrecoverableInternalError_Halt("", Fog::Src::ErrorManager::GetInstructionPointer(), 0x240);
      exit(-1);
    } else {
      D2UnitDataPlayerStrc* pPlayerData;
      pPlayerData = D2Common::Units::GetPlayerData(pUnit);
      if (!pPlayerData) {
        Fog::Src::ErrorManager::ERROR_UnrecoverableInternalError_Halt("", Fog::Src::ErrorManager::GetInstructionPointer(), 0x243);
        exit(-1);
      }

      pPlayerData->dwUniqueId = dwUniqueId;
      return;
    }
}

// 1.14d mac: 001f7e31
uint32_t __fastcall GetPlayerUniqueId(D2UnitStrc * pUnit) {
    if (!pUnit) {
      Fog::Src::ErrorManager::ERROR_UnrecoverableInternalError_Halt("", Fog::Src::ErrorManager::GetInstructionPointer(), 0x24d);
      exit(-1);
    } else {
      D2UnitDataPlayerStrc* pPlayerData;
      pPlayerData = D2Common::Units::GetPlayerData(pUnit);
      if (!pPlayerData) {
        Fog::Src::ErrorManager::ERROR_UnrecoverableInternalError_Halt("", Fog::Src::ErrorManager::GetInstructionPointer(), 0x250);
        exit(-1);
      }

      return pPlayerData->dwUniqueId;
    }
}

// Destroys the town-portal object (classId 0x3b) owned by the player and its paired destination portal. Fires the A5Q5 Arreat Summit leave callback for each portal, removes them from the dungeon via AllocDrlgDelete and FreeServerUnit, and clears the HasPortal room flag on both sides.
// 1.14d mac: 001f7e9c
void __fastcall PLAYER_DestroyPortalPair(::SGAMEDATA * pGame, D2UnitStrc * pUnit) {
    D2UnitStrc* pPortal;
    D2UnitStrc* pPairedPortal;
    D2RoomStrc* pRoom;
    if (!pUnit) {
      Fog::Src::ErrorManager::ERROR_UnrecoverableInternalError_Halt("", Fog::Src::ErrorManager::GetInstructionPointer(), 0x25a);
      exit(-1);
    } else {
      D2UnitDataPlayerStrc* pPlayerData;
      pPlayerData = D2Common::Units::GetPlayerData(pUnit);
      if (!pPlayerData) {
        Fog::Src::ErrorManager::ERROR_UnrecoverableInternalError_Halt("", Fog::Src::ErrorManager::GetInstructionPointer(), 0x25d);
        exit(-1);
      }

      pPortal = UNIT::SUnit::FindUnitFromTable(pGame, eD2UnitType::UNIT_OBJECT, pPlayerData->dwUniqueId);
      if (!(pPortal && pPortal->nClassId == OBJKEY(TOWN_PORTAL))) {
        return;
      }

      pPairedPortal = UNIT::SUnit::UNITS_FindPortalOwnerUnit(pGame, pPortal);
      pRoom = D2Common::Units::UNITS_GetRoom(pPortal);
      if (pRoom) {
        D2Common::DUNGEON::Dungeon::AllocDrlgDelete(pRoom, eD2UnitType::UNIT_OBJECT, GetGUIDInline(pPortal));
      }

      UNIT::SUnit::FreeServerUnit(pGame, pPortal);
      D2Common::DUNGEON::Dungeon::ToggleHasPortalFlagRoom(pRoom, 1);
      if (!pPairedPortal) {
        return;
      }

      pRoom = D2Common::Units::UNITS_GetRoom(pPairedPortal);
      if (pRoom) {
        D2Common::DUNGEON::Dungeon::AllocDrlgDelete(pRoom, eD2UnitType::UNIT_OBJECT, GetGUIDInline(pPairedPortal));
      }

      UNIT::SUnit::FreeServerUnit(pGame, pPairedPortal);
      D2Common::DUNGEON::Dungeon::ToggleHasPortalFlagRoom(pRoom, 1);
      return;
    }
}

// Validates and executes a gold-drop request: confirms the requester matches the acting player, checks the requested amount against current gold and inventory gold limit, spawns gold pile units via DROP_SpawnGoldPiles, marks them owned by the player, and deducts each pile's value from the player's UNITSTAT_gold.
// 1.14d mac: 001f7fe5
BOOL __fastcall GOLD_DropGoldFromInventory(::SGAMEDATA * pGame, D2UnitStrc * pUnit, DWORD dwRequesterId, int32_t nGoldAmount) {
    if (UNIT::SUnit::FindUnitFromTable(pGame, eD2UnitType::UNIT_PLAYER, dwRequesterId) != pUnit) {
      return 0;
    }

    if (nGoldAmount > D2Common::Stats::StatsEx::STATSEX_GetCurrentStat(pUnit, eD2UnitStat::UNITSTAT_gold, 0)) {
      return 0;
    }

    if (nGoldAmount < 0) {
      return 0;
    }

    if (nGoldAmount > D2Common::Units::GetInventoryGoldLimit(pUnit)) {
      return 0;
    }

    // The original holds the amount unsigned (the test at 00535565 is JBE), keeps the clamped
    // drop value apart from it (0053557b-0053557f), and tests the pile count before the loop.
    const uint32_t nAmount = nGoldAmount;
    if (nAmount > 0) {
      POINT ptCoords;
      D2Common::Units::GetCoords(pUnit, &ptCoords);
      uint32_t nGoldValue = nAmount;
      if (nAmount > 2000000000) {
        nGoldValue = 2000000000;
      }

      D2UnitStrc* pGoldPiles[32];
      int nCount = 0;
      ITEMS::Items::Drop::DROP_SpawnGoldPiles(pGame, pUnit, nGoldValue, pGoldPiles, &nCount, 0x20);
      if (nCount) {
        for (int i = 0; i < nCount; ++i) {
          D2UnitStrc* pGoldPile = pGoldPiles[i];
          if (pUnit && D2Common::Units::GetType(pUnit) == eD2UnitType::UNIT_PLAYER) {
            D2Common::Units::StoreOwner(pGoldPile, pUnit);
          }

          const int nPileGold = D2Common::Stats::StatsEx::STATSEX_GetCurrentStat(pGoldPile, eD2UnitStat::UNITSTAT_gold, 0);
          GAME::Server::SetStat(pUnit, eD2UnitStat::UNITSTAT_gold, D2Common::Stats::StatsEx::STATSEX_GetCurrentStat(pUnit, eD2UnitStat::UNITSTAT_gold, 0) - nPileGold);
        }
      }
    }

    return 1;
}

uint32_t __fastcall CheckItemMovePermission(::SGAMEDATA * pGame, D2UnitStrc * pUnit, D2UnitStrc * pItem) {
    uint32_t nInteractUnitId;
    eD2UnitType eInteractUnitType;
    if (UNIT::SUnit::GetInteractInfo(pUnit, &eInteractUnitType, &nInteractUnitId)) {
      D2UnitStrc* pInteractUnit = UNIT::SUnit::FindUnitFromTable(pGame, eInteractUnitType, nInteractUnitId);
      if (!pInteractUnit) {
        UNIT::SUnit::ClearInteractInfo(pUnit);
        return 0;
      }

      switch (eInteractUnitType) {
        case eD2UnitType::UNIT_PLAYER:
          return PlayerTrade::PLRTRADE_ValidateAndInitiateTrade(pGame, pUnit, pItem);
        case eD2UnitType::UNIT_MONSTER:
          return Monster::MonsterAI::NpcStateIsntZero(pInteractUnit, pUnit);
      }
    } else if (D2Common::Units::GetPlayerData(pUnit)->bCutscenePending) {
      return 0;
    }

    return PlayerTrade::PLRTRADE_ValidateAndInitiateTrade(pGame, pUnit, pItem);
}

// NOTE: Register params: pGame (ECX): SGAMEDATA *, pUnit (EDX): D2UnitStrc *
// @sourcefile .\PLAYER\Player.cpp
// 1.14d mac: 001f8253 D2Game::PLAYER::Player::SetHotkey
int32_t __fastcall SetHotkey(::SGAMEDATA * pGame, D2UnitStrc * pUnit, int32_t nHotkey, uint16_t wSkillId, int32_t byHand, int32_t nItemGUID) {
    D2ClientStrc* pClient = UNIT::SUnit::SUNIT_GetClient(pUnit, ".\\PLAYER\\Player.cpp", 0x2f3);
    if (!pClient) {
      return 0;
    }

    GAME::Clients::SetGotkeyInfo(pClient, nHotkey, wSkillId, byHand, nItemGUID);
    return 1;
}

// 1.14d mac: 001f8327
void __fastcall PLAYER_CountLivingPlayersCallback(::SGAMEDATA * pGame, D2UnitStrc * pUnit, DWORD * pnAlivePlayerCount) {
    BOOL _hasModeZero;
    bool hasModeZero;
    DWORD PlayerCountRelated;
    _hasModeZero = UNIT::SUnit::CheckForModeZeroDeath(pUnit);
    if (_hasModeZero) {
      return;
    }

    (*pnAlivePlayerCount)++;
}

void __fastcall COMMAND_playersX(DWORD count) {
    if (count > 8) {
      return;
    }

    PlayerCountOverride = count;
}

// Redivivus: /stamina. Flips unlimited stamina on or off and returns the new state.
BOOL __fastcall COMMAND_toggleUnlimitedStamina() {
    gbCheatUnlimitedStamina = !gbCheatUnlimitedStamina;
    return gbCheatUnlimitedStamina;
}

// Redivivus: /night. Asks for the act the player is in to be set to night (time of day period 2) at the next game frame.
void __fastcall COMMAND_setNight() {
    gnCheatSetTimeOfDay = 2;
}

// Redivivus: the cheat menu. Asks for the act the player is in to be set to the start of a period of the day (0 day, 1 dusk, 2 night, 3 dawn) at the next game frame.
void __fastcall COMMAND_setTimeOfDay(int32_t nPeriod) {
    gnCheatSetTimeOfDay = nPeriod;
}

// Redivivus: whether /stamina is on.
BOOL __fastcall PLAYER_HasUnlimitedStamina() {
    return gbCheatUnlimitedStamina;
}

// Redivivus: the cheat menu's Unlimited: Life (nothing hurts the player). Flips it and returns the new state.
BOOL __fastcall COMMAND_toggleUnlimitedLife() {
    gbCheatUnlimitedLife = !gbCheatUnlimitedLife;
    return gbCheatUnlimitedLife;
}

BOOL __fastcall PLAYER_HasUnlimitedLife() {
    return gbCheatUnlimitedLife;
}

// Redivivus: the cheat menu's Unlimited: Mana. Flips it and returns the new state.
BOOL __fastcall COMMAND_toggleUnlimitedMana() {
    gbCheatUnlimitedMana = !gbCheatUnlimitedMana;
    return gbCheatUnlimitedMana;
}

BOOL __fastcall PLAYER_HasUnlimitedMana() {
    return gbCheatUnlimitedMana;
}

// Redivivus: the cheat menu's Respec Character, Set Level, Teleport to Level and Drop Item. Each asks for the thing to be done once, at the end of the next server frame.
void __fastcall COMMAND_respec() {
    gbCheatRespec = TRUE;
}

void __fastcall COMMAND_setLevel(int32_t nLevel) {
    gnCheatSetLevel = nLevel > 0 ? nLevel : 1;
}

void __fastcall COMMAND_teleportToLevel(int32_t nLevel) {
    gnCheatTeleportLevel = nLevel;
}

// nQuality is an eD2ItemQuality; nFileIndex the row of uniqueitems.txt or setitems.txt for those two qualities, else -1.
void __fastcall COMMAND_dropItem(int32_t nClassId, int32_t nQuality, int32_t nFileIndex, int32_t nItemLevel) {
    gnCheatDropQuality = nQuality;
    gnCheatDropFileIndex = nFileIndex;
    gnCheatDropItemLevel = nItemLevel;
    gnCheatDropClassId = nClassId;
}

// Redivivus: does the one-shot cheats of the menu for the player of each client. Called once per server frame, outside any unit's update, because they change the level and the unit lists.
void __fastcall PLAYER_ProcessCheatRequests(::SGAMEDATA * pGame) {
    if (!gbCheatRespec && !gnCheatSetLevel && !gnCheatTeleportLevel && gnCheatDropClassId < 0) {
      return;
    }

    const BOOL bRespec = gbCheatRespec;
    const int32_t nSetLevel = gnCheatSetLevel;
    const int32_t nTeleportLevel = gnCheatTeleportLevel;
    const int32_t nDropClassId = gnCheatDropClassId;
    gbCheatRespec = FALSE;
    gnCheatSetLevel = 0;
    gnCheatTeleportLevel = 0;
    gnCheatDropClassId = -1;
    for (D2ClientStrc* pClient = pGame->pClient; pClient; pClient = pClient->pNext) {
      D2UnitStrc* pUnit = GAME::Clients::CLIENTS_GetControlUnit(pClient, 0);
      if (!pUnit) {
        continue;
      }

      if (nSetLevel) {
        UNIT::SUnitMsg::PLAYER_CheatSetLevel(pGame, pUnit, nSetLevel);
      } else if (bRespec) {
        UNIT::SUnitMsg::PLAYER_CheatRespec(pGame, pUnit);
      }
      if (nTeleportLevel) {
        Objects::ObjectsMode::OBJMODE_CheatTeleportToLevel(pGame, pUnit, nTeleportLevel);
      }
      if (nDropClassId >= 0) {
        ITEMS::Items::Drop::ITEM_CheatDropItem(pGame, pUnit, nDropClassId, static_cast<eD2ItemQuality>(gnCheatDropQuality), gnCheatDropFileIndex, gnCheatDropItemLevel);
      }
    }
}

// Redivivus: /speed. Sets the extra run speed in percent (0 = off, at most D2_CHEAT_MAX_SPEED_BONUS) and returns the value kept.
int32_t __fastcall COMMAND_setRunSpeedBonus(int32_t nPercent) {
    if (nPercent < 0) {
      nPercent = 0;
    }
    if (nPercent > D2_CHEAT_MAX_SPEED_BONUS) {
      nPercent = D2_CHEAT_MAX_SPEED_BONUS;
    }

    gnCheatRunSpeedBonus = nPercent;
    return gnCheatRunSpeedBonus;
}

// Redivivus: the extra run speed in percent that /speed has set.
int32_t __fastcall COMMAND_getRunSpeedBonus() {
    return gnCheatRunSpeedBonus;
}

// Redivivus: applied to every player unit once per game frame. Keeps the stamina full while /stamina is on, and brings the unit's velocity percent stat in line with the /speed bonus (the change is sent to the client with the other changed stats). The bonus last applied to each unit is remembered, so turning it off takes back exactly what was added.
void __fastcall PLAYER_ApplyCheats(D2UnitStrc * pUnit) {
    if (!pUnit) {
      return;
    }

    if (gnCheatSetTimeOfDay >= 0) {
      const int32_t nPeriod = gnCheatSetTimeOfDay;
      gnCheatSetTimeOfDay = -1;
      D2DrlgActStrc* pDrlgAct = pUnit->pDrlgAct;
      D2RoomStrc* pRoom = D2Common::Units::UNITS_GetRoom(pUnit);
      if (pDrlgAct && pRoom) {
        D2Common::Environment::DRLGENV_SetTimeOfDay(pDrlgAct, pRoom, nPeriod);
      }
    }

    if (gbCheatUnlimitedLife && D2Common::Stats::StatsEx::STATSEX_GetCurrentStat(pUnit, eD2UnitStat::UNITSTAT_hitpoints, 0) > 0) {
      const int32_t nMaxLife = D2Common::Stats::StatsEx::STATLIST_GetMaxLifeFromUnit(pUnit);
      if (D2Common::Stats::StatsEx::STATSEX_GetCurrentStat(pUnit, eD2UnitStat::UNITSTAT_hitpoints, 0) < nMaxLife) {
        D2Common::Stats::StatsEx::STATLIST_SetUnitStat(pUnit, eD2UnitStat::UNITSTAT_hitpoints, nMaxLife, 0);
      }
    }

    if (gbCheatUnlimitedMana) {
      const int32_t nMaxMana = D2Common::Stats::StatsEx::STATLIST_GetMaxManaFromUnit(pUnit);
      if (D2Common::Stats::StatsEx::STATSEX_GetCurrentStat(pUnit, eD2UnitStat::UNITSTAT_mana, 0) < nMaxMana) {
        D2Common::Stats::StatsEx::STATLIST_SetUnitStat(pUnit, eD2UnitStat::UNITSTAT_mana, nMaxMana, 0);
      }
    }

    if (gbCheatUnlimitedStamina) {
      const int32_t nMaxStamina = D2Common::Stats::StatsEx::STATLIST_GetMaxStaminaFromUnit(pUnit);
      if (D2Common::Stats::StatsEx::STATSEX_GetCurrentStat(pUnit, eD2UnitStat::UNITSTAT_stamina, 0) < nMaxStamina) {
        D2Common::Stats::StatsEx::STATLIST_SetUnitStat(pUnit, eD2UnitStat::UNITSTAT_stamina, nMaxStamina, 0);
      }
    }

    int32_t nSlot = -1;
    int32_t nFreeSlot = -1;
    for (int32_t i = 0; i < D2_CHEAT_MAX_SPEED_PLAYERS; ++i) {
      if (gabCheatSpeedUsed[i]) {
        if (gaCheatSpeedUnitGUID[i] == pUnit->nUnitGUID) {
          nSlot = i;
          break;
        }
      } else if (nFreeSlot < 0) {
        nFreeSlot = i;
      }
    }

    if (nSlot < 0) {
      if (!gnCheatRunSpeedBonus || nFreeSlot < 0) {
        return;
      }

      nSlot = nFreeSlot;
      gabCheatSpeedUsed[nSlot] = 1;
      gaCheatSpeedUnitGUID[nSlot] = pUnit->nUnitGUID;
      gaCheatSpeedApplied[nSlot] = 0;
    }

    if (gaCheatSpeedApplied[nSlot] != gnCheatRunSpeedBonus) {
      D2Common::Stats::StatsEx::STATLIST_AddUnitStat(pUnit, eD2UnitStat::UNITSTAT_velocitypercent, gnCheatRunSpeedBonus - gaCheatSpeedApplied[nSlot], 0);
      gaCheatSpeedApplied[nSlot] = gnCheatRunSpeedBonus;
    }
}

// 1.14d mac: 001f82d1
int32_t __fastcall SERVER_GAME_CountPlayers(::SGAMEDATA * pGame) {
    int ModeZeroCount = 0;
    UNIT::SUnit::IterateAllUnits(pGame, (fpSUnitIterateCallback)PLAYER_CountLivingPlayersCallback, &ModeZeroCount);
    switch (pGame->nGameType) {
      case eD2HostGameType::SGAMETYPE_OBNET_HOST:
      case eD2HostGameType::SGAMETYPE_LAN_HOST:
      case eD2HostGameType::SGAMETYPE_SINGLEPLAYER:
        if (PlayerCountOverride > ModeZeroCount) {
          return PlayerCountOverride;
        }
        break;
    }

    return ModeZeroCount;
}

// Applies the on-death gold penalty to the dying player pUnit2 (killer = pUnit). Penalty = min(level,20)% of (inventory gold + stash/bank gold). In single-player it is further capped so the player keeps at least level*500. If killed by another player (or a player-owned monster), the lost gold is moved into the bank (clamped to stash limit); otherwise it is dropped on the ground via GOLD_DropGoldFromInventory and inventory gold zeroed. Records the amount in UNITSTAT_goldlost. Note: uses a custom calling convention (pUnit2 in ESI, pGame/pUnit on stack).
static void __stdcall PLAYER_ApplyGoldPenaltyOnDeath(::SGAMEDATA * pGame, D2UnitStrc * pUnit, D2UnitStrc * pUnit2) {
    int nLevel = D2Common::Stats::StatsEx::STATSEX_GetCurrentStat(pUnit2, eD2UnitStat::UNITSTAT_level, 0);
    int nGold = D2Common::Stats::StatsEx::STATSEX_GetCurrentStat(pUnit2, eD2UnitStat::UNITSTAT_gold, 0);
    int nBankGold = D2Common::Stats::StatsEx::STATSEX_GetCurrentStat(pUnit2, eD2UnitStat::UNITSTAT_goldbank, 0);
    int nTotalGold = nBankGold + nGold;
    const int nLevelCap = nLevel < 20 ? nLevel : 20;

    int nMinGold = nLevel * 500;
    int nGoldLost = nLevelCap * nTotalGold / 100;
    int nGoldLeft = nTotalGold - nGoldLost;
    BOOL bKilledByPlayer = FALSE;
    if (pUnit && pUnit != pUnit2) {
      if (pUnit->eUnitType == eD2UnitType::UNIT_PLAYER) {
        bKilledByPlayer = TRUE;
      } else if (pUnit->eUnitType == eD2UnitType::UNIT_MONSTER) {
        D2UnitStrc* pOwner = Ai::AiGeneral::GetOwnerUnit(pUnit);
        if (pOwner && pOwner->eUnitType == eD2UnitType::UNIT_PLAYER) {
          bKilledByPlayer = TRUE;
        }
      }
    }

    if (pGame->nGameType == eD2HostGameType::SGAMETYPE_SINGLEPLAYER) {
      if (nGoldLeft < nMinGold) {
        nGoldLost = nTotalGold - nMinGold;
        if (nGoldLost < 0) {
          nGoldLost = 0;
        }
      }

      if (nGoldLost > nGold) {
        nGoldLost = nGold;
      }
    }

    if (bKilledByPlayer) {
      if (nGoldLost > nGold) {
        int nNewBankGold = nBankGold - nGoldLost + nGold;
        if (pUnit2) {
          if (nNewBankGold < 0) {
            D2Common::Stats::StatsEx::STATLIST_SetUnitStat(pUnit2, eD2UnitStat::UNITSTAT_goldbank, 0, 0);
          } else if (pUnit2->eUnitType == eD2UnitType::UNIT_PLAYER && nNewBankGold > (int)D2Common::Units::GetStashGoldLimit(pUnit2)) {
            D2Common::Stats::StatsEx::STATLIST_SetUnitStat(pUnit2, eD2UnitStat::UNITSTAT_goldbank, 0, 0);
          } else {
            D2Common::Stats::StatsEx::STATLIST_SetUnitStat(pUnit2, eD2UnitStat::UNITSTAT_goldbank, nNewBankGold, 0);
          }

          if (nGoldLost < 0) {
            D2Common::Stats::StatsEx::STATLIST_SetUnitStat(pUnit2, eD2UnitStat::UNITSTAT_gold, 0, 0);
          } else if (pUnit2->eUnitType == eD2UnitType::UNIT_PLAYER && nGoldLost > (int)D2Common::Units::GetInventoryGoldLimit(pUnit2)) {
            D2Common::Stats::StatsEx::STATLIST_SetUnitStat(pUnit2, eD2UnitStat::UNITSTAT_gold, 0, 0);
          } else {
            D2Common::Stats::StatsEx::STATLIST_SetUnitStat(pUnit2, eD2UnitStat::UNITSTAT_gold, nGoldLost, 0);
          }
        }
      }

      GOLD_DropGoldFromInventory(pGame, pUnit2, D2Common::Units::GetGUIDInline(pUnit2), nGoldLost);
    } else {
      if (nGoldLost <= nGold) {
        const int nDropGold = nGold - nGoldLost; // steer-ok: the asm subtracts before the GUID null test
        GOLD_DropGoldFromInventory(pGame, pUnit2, D2Common::Units::GetGUIDInline(pUnit2), nDropGold);
      } else if (pGame->nGameType != eD2HostGameType::SGAMETYPE_SINGLEPLAYER) {
        int nNewBankGold = nBankGold - nGoldLost + nGold;
        if (!pUnit2) {
          return;
        }

        if (nNewBankGold < 0) {
          D2Common::Stats::StatsEx::STATLIST_SetUnitStat(pUnit2, eD2UnitStat::UNITSTAT_goldbank, 0, 0);
        } else if (pUnit2->eUnitType == eD2UnitType::UNIT_PLAYER && nNewBankGold > (int)D2Common::Units::GetStashGoldLimit(pUnit2)) {
          D2Common::Stats::StatsEx::STATLIST_SetUnitStat(pUnit2, eD2UnitStat::UNITSTAT_goldbank, 0, 0);
        } else {
          D2Common::Stats::StatsEx::STATLIST_SetUnitStat(pUnit2, eD2UnitStat::UNITSTAT_goldbank, nNewBankGold, 0);
        }
      }

      if (!pUnit2) {
        return;
      }

      if (pUnit2->eUnitType == eD2UnitType::UNIT_PLAYER) {
        D2Common::Units::GetInventoryGoldLimit(pUnit2);
      }

      D2Common::Stats::StatsEx::STATLIST_SetUnitStat(pUnit2, eD2UnitStat::UNITSTAT_gold, 0, 0);
    }

    if (pUnit2) {
      if (nGoldLost < 0) {
        D2Common::Stats::StatsEx::STATLIST_SetUnitStat(pUnit2, eD2UnitStat::UNITSTAT_goldlost, 0, 0);
        return;
      }

      D2Common::Stats::StatsEx::STATLIST_SetUnitStat(pUnit2, eD2UnitStat::UNITSTAT_goldlost, nGoldLost, 0);
    }
}

// Computes and applies the experience penalty on player death. Reads the difficulty-scaled penalty percentage, calculates the XP range between the player's current and previous level, subtracts the penalty (clamped so XP cannot drop below level floor +1), and calls SetExperience to broadcast the delta to the client.
// @sourcefile .\PLAYER\Player.cpp
static void __stdcall EXP_ApplyDeathExpPenalty(::SGAMEDATA * pGame, D2UnitStrc * pUnit) {
    int32_t eClassId;
    uint32_t nExpForLevel;
    DWORD* pDiffLevelTxt = (DWORD*)D2Common::DATATBLS::DataTbls::GetDifficultyLevels((uint32_t)pGame->nDifficulty);
    if (!pUnit) {
      eClassId = -1;
    } else {
      eClassId = pUnit->nClassId;
    }

    int nLevel = D2Common::Stats::StatsEx::STATSEX_GetCurrentStat(pUnit, eD2UnitStat::UNITSTAT_level, 0);
    if (nLevel <= 1) {
      return;
    }

    int nExpPrevLevel = D2Common::DATATBLS::DataTbls::TXT_Experience_GetLineLevel(eClassId, nLevel - 1);
    int nExpRange = D2Common::DATATBLS::DataTbls::TXT_Experience_GetLineLevel(eClassId, nLevel) - nExpPrevLevel;
    int nNewExp = D2Common::Stats::StatsEx::STATSEX_GetCurrentStat(pUnit, eD2UnitStat::UNITSTAT_experience, 0);
    int nExpPenalty = pDiffLevelTxt[1] * nExpRange / 100;
    if (!nExpPenalty) {
      return;
    }

    nNewExp -= nExpPenalty;
    if ((uint32_t)nNewExp <= (uint32_t)nExpPrevLevel) {
      nExpPenalty += nNewExp - nExpPrevLevel;
      if (nExpPenalty < 0) {
        nExpPenalty = 0;
      }

      nNewExp = nExpPrevLevel + 1;
    }

    D2ClientStrc* pClient = UNIT::SUnit::SUNIT_GetClient(pUnit, ".\\PLAYER\\Player.cpp", 0x3c4);
    GAME::Clients::SetExperienceLoss(pClient, nExpPenalty);
    D2Common::Stats::StatsEx::STATLIST_SetUnitStat(pUnit, eD2UnitStat::UNITSTAT_experience, nNewExp, 0);
}

// 1.14d mac: 001f8346
void __fastcall PLAYER_HandleDeathPenalties(::SGAMEDATA * pGame, D2UnitStrc * pUnit, D2UnitStrc * pKillerUnit) {
    PLAYER_ApplyGoldPenaltyOnDeath(pGame, pKillerUnit, pUnit);
    if (pKillerUnit) {
      D2UnitStrc* pOwnerUnit;
      if (pKillerUnit->eUnitType == eD2UnitType::UNIT_PLAYER) {
        return;
      }

      pOwnerUnit = Ai::AiGeneral::GetOwnerUnit(pKillerUnit);
      if (pOwnerUnit && pOwnerUnit->eUnitType == eD2UnitType::UNIT_PLAYER) {
        return;
      }
    }

    EXP_ApplyDeathExpPenalty(pGame, pUnit);
}

// 1.14d mac: 001f87f2
void __fastcall PLAYER_CheckIsHostileToPlayer(::SGAMEDATA * pGame, D2UnitStrc * pUnit, D2PlayerHostileCheckArgStrc * pbHostile) {
    uint32_t dwHostileFlags = UNIT::PlayerList::PLAYERLIST_GetFlagsMasked(pbHostile->pPlayer, pUnit, 8);
    if (!dwHostileFlags) {
      return;
    }

    pbHostile->bHostile = 1;
}

// 1.14d mac: 001f878a
BOOL __fastcall PLAYER_HasHostilePlayer(::SGAMEDATA * pGame, D2UnitStrc * pPlayer) {
    if (pGame && pPlayer && pPlayer->eUnitType == eD2UnitType::UNIT_PLAYER) {
      D2PlayerHostileCheckArgStrc sHostileArgs;
      memset(&sHostileArgs, 0, sizeof(sHostileArgs));
      sHostileArgs.bHostile = 0;
      sHostileArgs.pPlayer = pPlayer;
      UNIT::SUnit::IterateAllUnits(pGame, (fpSUnitIterateCallback)PLAYER_CheckIsHostileToPlayer, &sHostileArgs);
      return sHostileArgs.bHostile;
    }

    return 0;
}

// Returns the weapon unit the player should use when casting the current skill, respecting dual-wield and weapon-switch rules. For non-dual-wield classes returns the equipped primary weapon. For dual-wield capable classes dispatches on SkillsTxt.weapsel: 2=off-hand preference with main-hand fallback if no valid off-hand, 3=switch-state dependent (reads nSeqFrame weapon-switch bit), 4=no weapon (returns null), default/1=primary then off-hand fallback. Returns the equipped default if the resolved weapon is broken or disabled.
// 1.14d mac: 001f8826
D2UnitStrc * __fastcall PLAYER_GetActiveWeaponForSkill(D2UnitStrc * pUnit) {
    D2UnitStrc* pEquippedWeapon;
    int32_t nWeaponSwitch;
    BOOL bIsDualWieldActive;
    if (!pUnit) {
      return nullptr;
    }

    D2InventoryStrc* pInventory = pUnit->pInventory;
    if (!pInventory) {
      return nullptr;
    }

    D2Common::INVENTORY::Inventory::INVENTORY_GetEquippedWeaponInfo(pInventory, &pEquippedWeapon, &nWeaponSwitch, &bIsDualWieldActive);
    if (D2Common::Units::CanDualWield(pUnit)) {
    D2SkillStrc* pSkill = D2Common::Units::GetCurrentSkill(pUnit);
    if (!pSkill) {
      return pEquippedWeapon;
    }

    D2SkillsTxt* pSkillsTxt = D2Common::Skills::GetSkillsTxt(pSkill);
    if (!pSkillsTxt) {
      return pEquippedWeapon;
    }

    D2UnitStrc* pWeaponResult = nullptr;
    switch (pSkillsTxt->weapsel) {
      case 2: {
        uint32_t dwLeftHandFlag = D2Common::Skills::SKILL_GetFlags(pSkill) & 0x2000;
        pWeaponResult = D2Common::INVENTORY::Inventory::INVENTORY_FindWornItemByType(pInventory, 5);
        D2UnitStrc* pWeaponLeft = D2Common::INVENTORY::Inventory::INVENTORY_FindWornItemByType(pInventory, 6);
        if (!pWeaponResult || !D2Common::ITEMS::Items::ITEMS_IsA(pWeaponResult, eD2ItemTypes::ITEMTYPE_Weapon) || pWeaponLeft && D2Common::ITEMS::Items::ITEMS_IsA(pWeaponLeft, eD2ItemTypes::ITEMTYPE_Weapon) && dwLeftHandFlag) {
          pWeaponResult = pWeaponLeft;
        }
        break;
      }
      case 3:
        if ((pUnit->nSeqFrame >> 8) % 2) {
          pWeaponResult = D2Common::INVENTORY::Inventory::INVENTORY_FindWornItemByType(pInventory, 6);
        } else {
          pWeaponResult = D2Common::INVENTORY::Inventory::INVENTORY_FindWornItemByType(pInventory, 5);
        }
        break;
      case 4:
        pEquippedWeapon = nullptr;
        break;
      default:
        pWeaponResult = D2Common::INVENTORY::Inventory::INVENTORY_FindWornItemByType(pInventory, 5);
        if (pWeaponResult && D2Common::ITEMS::Items::ITEMS_IsA(pWeaponResult, eD2ItemTypes::ITEMTYPE_Weapon)) {
          break;
        }
      case 1:
        pWeaponResult = D2Common::INVENTORY::Inventory::INVENTORY_FindWornItemByType(pInventory, 6);
    }

    if (D2Common::ITEMS::Items::ITEMS_IsA(pWeaponResult, eD2ItemTypes::ITEMTYPE_Weapon) && D2Common::ITEMS::Items::ITEM_CheckIfItemIsNotBrokenAndNotDisabled(pWeaponResult)) {
      return pWeaponResult;
    }
    return pEquippedWeapon;
    }

    return pEquippedWeapon;
}

// Recalculates active stat-list flags for dual-wield weapon slots on pUnit. If nParam is non-zero, deactivates stat lists for currently equipped and primary weapons (cleanup pass). Then, if the unit can dual-wield, activates the correct weapon's stat list based on the active-weapon-for-skill selection: primary-only, swap-only, or the dual-wield split. Uses STATLIST_SetItemStatActive(1=active, 0=inactive).
// 1.14d mac: 001f89d4
void __fastcall EQUIPMENT_RecalcDualWieldWeaponStats(D2UnitStrc * pUnit, int32_t bResetWeaponStats) {
    D2UnitStrc* pEquippedWeapon;
    D2UnitStrc* pPrimaryWeapon;
    D2UnitStrc* pOwner;
    if (bResetWeaponStats) {
      pEquippedWeapon = D2Common::INVENTORY::Inventory::GetEquipedWeapon(pUnit->pInventory);
      if (pEquippedWeapon) {
        pPrimaryWeapon = D2Common::Stats::StatsEx::SEVER_ITEM_GetOwner(pEquippedWeapon, nullptr);
        if (pPrimaryWeapon) {
          D2Common::Stats::StatsEx::STATLIST_SetItemStatActive(pUnit, pEquippedWeapon, 0);
        }
      }

      pPrimaryWeapon = D2Common::INVENTORY::Inventory::GetPrimaryWeapon(pUnit->pInventory);
      if (pPrimaryWeapon && pPrimaryWeapon != pEquippedWeapon) {
        pEquippedWeapon = D2Common::Stats::StatsEx::SEVER_ITEM_GetOwner(pPrimaryWeapon, nullptr);
        if (pEquippedWeapon) {
          D2Common::Stats::StatsEx::STATLIST_SetItemStatActive(pUnit, pPrimaryWeapon, 0);
        }
      }
    }

    BOOL bCanDualWield = D2Common::Units::CanDualWield(pUnit);
    if (!bCanDualWield) {
      return;
    }

    pEquippedWeapon = PLAYER_GetActiveWeaponForSkill(pUnit);
    pPrimaryWeapon = D2Common::INVENTORY::Inventory::GetEquipedWeapon(pUnit->pInventory);
    if (!pEquippedWeapon) {
      if (pPrimaryWeapon) {
        pEquippedWeapon = D2Common::Stats::StatsEx::SEVER_ITEM_GetOwner(pPrimaryWeapon, nullptr);
        if (pEquippedWeapon) {
          D2Common::Stats::StatsEx::STATLIST_SetItemStatActive(pUnit, pPrimaryWeapon, 1);
          return;
        }
      }
    } else if (pEquippedWeapon == pPrimaryWeapon) {
      pEquippedWeapon = D2Common::INVENTORY::Inventory::GetPrimaryWeapon(pUnit->pInventory);
      pOwner = D2Common::Stats::StatsEx::SEVER_ITEM_GetOwner(pPrimaryWeapon, nullptr);
      if (pOwner) {
        D2Common::Stats::StatsEx::STATLIST_SetItemStatActive(pUnit, pPrimaryWeapon, 1);
      }
      if (pEquippedWeapon) {
        pPrimaryWeapon = D2Common::Stats::StatsEx::SEVER_ITEM_GetOwner(pEquippedWeapon, nullptr);
        if (pPrimaryWeapon) {
          D2Common::Stats::StatsEx::STATLIST_SetItemStatActive(pUnit, pEquippedWeapon, 0);
          return;
        }
      }
    } else {
      pOwner = D2Common::Stats::StatsEx::SEVER_ITEM_GetOwner(pEquippedWeapon, nullptr);
      if (pOwner) {
        D2Common::Stats::StatsEx::STATLIST_SetItemStatActive(pUnit, pEquippedWeapon, 1);
      }
      if (pPrimaryWeapon) {
        pEquippedWeapon = D2Common::Stats::StatsEx::SEVER_ITEM_GetOwner(pPrimaryWeapon, nullptr);
        if (pEquippedWeapon) {
          D2Common::Stats::StatsEx::STATLIST_SetItemStatActive(pUnit, pPrimaryWeapon, 0);
        }
      }
    }
}

// 1.14d mac: 001f8b1d
void __fastcall WEAPON_ApplyEquippedWeaponStats(D2UnitStrc * pUnit, int32_t bResetWeaponStats) {
    if (!bResetWeaponStats) {
      return;
    }

    D2UnitStrc* pWeapon1 = D2Common::INVENTORY::Inventory::GetEquipedWeapon(pUnit->pInventory);
    if (pWeapon1) {
      D2UnitStrc* pOwner;
      pOwner = D2Common::Stats::StatsEx::SEVER_ITEM_GetOwner(pWeapon1, nullptr);
      if (pOwner) {
        D2Common::Stats::StatsEx::STATLIST_SetItemStatActive(pUnit, pWeapon1, 1);
      }
    }

    D2UnitStrc* pSwitch = D2Common::INVENTORY::Inventory::GetPrimaryWeapon(pUnit->pInventory);
    if (!(pSwitch && pSwitch != pWeapon1)) {
      return;
    }

    D2UnitStrc* pOwnerSwitch = D2Common::Stats::StatsEx::SEVER_ITEM_GetOwner(pSwitch, nullptr);
    if (!pOwnerSwitch) {
      return;
    }

    D2Common::Stats::StatsEx::STATLIST_SetItemStatActive(pUnit, pSwitch, 0);
}

static void * keep_00534c10 = (0 ? (PLAYER_PlaceItemInBelt(*(::SGAMEDATA * *)0, *(int32_t *)0, *(D2UnitStrc * *)0, *(D2UnitStrc * *)0), (void *)0) : (void *)0);

#if !defined(_WIN32) && D2_OS_MAC
// Smallest player count the server starts a game with (0..8).
uint32_t gnMinimumPlayerCount = 0;

// 1.14d mac: 001f82b8
void __stdcall SERVER_GAME_SetMinimumPlayerCount(uint32_t nPlayerCount) {
    if (nPlayerCount < 9) {
      gnMinimumPlayerCount = nPlayerCount;
    }
}
#endif

} // namespace D2Game::PLAYER::Player
