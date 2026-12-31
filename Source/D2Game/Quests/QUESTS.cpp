#include "Source/D2Game/Quests/QUESTS.h"
#include "Source/D2Game/Quests/Engine/QuestHost.h"
#include "Source/D2Game/Quests/Engine/QuestNpc.h"
#include "Source/D2Game/Monster/Monsters.h"
#include "Source/D2Client/D2GSPacketSrv0x27.h"
#include "Source/D2Client/D2GSPacketSrv0x91.h"
#include "Source/D2Client/Game/SCmd.h"
#include "Source/D2Game/Ai/AiGeneral.h"
#include "Source/D2Game/Game/Clients.h"
#include "Source/D2Game/Game/SCmd.h"
#include "Source/D2Game/Game/Server.h"
#include "Source/D2Game/Items/ItemMode.h"
#include "Source/D2Game/Items/Items/Drop.h"
#include "Source/D2Game/Monster/Ai/AI.h"
#include "Source/D2Game/Monster/Create.h"
#include "Source/D2Game/Monster/MonsterAI.h"
#include "Source/D2Game/Monsters/Spawn.h"
#include "Source/D2Game/Player/PlayerIntro.h"
#include "Source/D2Game/Player/PlayerMsg.h"
#include "Source/D2Game/Unit/SUnit.h"
#include "Source/globals/globals.h"
#include "Source/D2Game/D2Game.globals.h"
#include "Source/D2Headers/d2_platform.h"
#include "Source/D2Game/Quests/QUESTS.inline.h"
#include "Source/D2Game/Quests/QUESTS.twin.inline.h"
#include "Source/D2Common/DataTbls/MonsterTbls.inline.h"
#include "Source/D2Common/Units/Units.inline.h"
#include "Source/D2Common/Units/Units.twin.inline.h"
#include "Source/D2Headers/d2_pool.h"

using ::D2Common::Units::GetTypeInline;

using ::D2Common::Units::GetClassIdInline;

using ::D2Common::Units::GetAnimModeInline;



static int NPCINTRO_ListAct1[6] = { 0x94, 0x9a, 0x96, 0x93, 0x9b, 0x109 }; D2_STATIC_GUARD(NPCINTRO_ListAct1, "NPCINTRO_ListAct1");
static int NPCINTRO_ListAct2[11] = {
    0xaf,
    0xb0,
    0xb1,
    0xb2,
    0xca,
    0xc8,
    0xd2,
    0xc9,
    0xc6,
    0xc7,
    0xf4
}; D2_STATIC_GUARD(NPCINTRO_ListAct2, "NPCINTRO_ListAct2");
static int NPCINTRO_ListAct3[7] = { 0xf5, 0xfc, 0xfd, 0xfe, 0xff, 0x108, 0x129 }; D2_STATIC_GUARD(NPCINTRO_ListAct3, "NPCINTRO_ListAct3");
static int NPCINTRO_ListAct5[7] = { 0x208, 0x209, 0x1ff, 0x200, 0x201, 0x202, 0x203 }; D2_STATIC_GUARD(NPCINTRO_ListAct5, "NPCINTRO_ListAct5");

namespace D2Game::Quests::QUESTS {

using ::D2Common::DATATBLS::MonsterTbls::TXT_MonStats_GetLineInline;

// Called server-side when any monster dies. Resolves the effective killer (falls back to the first client in SP if killer is null, or traces a minion back to its owner). Checks if the dead monster is a super-unique with a quest-relevant hcIdx or a special class ID (Diablo seal infectors 0xF2/0xF3, Baal 0x220, super-unique 0x187), then dispatches a QUEST_EVENT=8 (monster killed) to the resolved player unit via QUEST_DispatchToUnit.
// 1.14d mac: 00213930
void __fastcall QUEST_OnMonsterKilled(::SGAMEDATA * pGame, D2UnitStrc * pUnit, D2UnitStrc * pKiller) {
    if (pGame->nGameType == eD2HostGameType::SGAMETYPE_SINGLEPLAYER && !pKiller) {
      D2ClientStrc* pFirstClient = GAME::Clients::GetFirstClientOfGame(pGame);
      if (pFirstClient) {
        pKiller = GAME::Clients::CLIENTS_GetControlUnit(pFirstClient, 0);
      }
    }

    D2UnitStrc* pPlayer = nullptr;
    if (pKiller && pKiller->eUnitType == eD2UnitType::UNIT_PLAYER) {
      pPlayer = pKiller;
    } else if (pKiller && pKiller->eUnitType == eD2UnitType::UNIT_MONSTER) {
      int32_t nOwnerType;
      uint32_t nOwnerGUID;
      Ai::AiGeneral::AIGENERAL_GetOwnerData(pKiller, &nOwnerGUID, &nOwnerType);
      if (nOwnerType == 0) {
        pPlayer = UNIT::SUnit::FindUnitFromTable(pGame, eD2UnitType::UNIT_PLAYER, nOwnerGUID);
      }
    }

    Host::QUESTHOST_OnMonsterKilled(pGame, pPlayer, pUnit);
}

// 1.14d mac: 00213b01
void __fastcall QUEST_OnPlayerEnteredArea(::SGAMEDATA * pGame, int32_t ePreviousLevelId, int32_t eEnteredLevelId, D2UnitStrc * pUnit) {
    Host::QUESTHOST_OnEnterLevel(pGame, pUnit, ePreviousLevelId, eEnteredLevelId);
}

// NOTE: Register param types inferred (medium confidence): pClient (ECX): D2ClientStrc *, pUnitStrc (EDX): D2UnitStrc *
// 1.14d mac: 00213ced
void __fastcall QUEST_OnNpcInteraction(D2ClientStrc * pClient, D2UnitStrc * pUnitStrc, D2UnitStrc * pUnit, D2GSPacketSrv0x27_TextStrc * pGSPacketSrv0x27_Text) {
    ::SGAMEDATA* pGame = GAME::Clients::CLIENT_GetGame(pClient);
    Npc::QUESTNPC_AddDialog(pGame, pUnitStrc, pUnit, pGSPacketSrv0x27_Text);
    Host::QUESTHOST_OnNpcTalk(pGame, pUnitStrc, pUnit);
}

// 1.14d mac: 00213d5d
void __fastcall QUEST_OnItemPickedUp(::SGAMEDATA * pGame, D2UnitStrc * pPlayer, D2UnitStrc * pUnit) {
    Host::QUESTHOST_OnItemPickup(pGame, pPlayer, pUnit);
}

// 1.14d mac: 00213d8b
void __fastcall QUEST_OnItemDropped(::SGAMEDATA * pGame, D2UnitStrc * pPlayer, D2UnitStrc * pUnit) {
    Host::QUESTHOST_OnItemDrop(pGame, pPlayer, pUnit);
}

// @sourcefile .\QUESTS\QUESTS.CPP
static void __stdcall QUEST_RemoveItemFromInventory(D2InventoryStrc * pInventory, D2UnitStrc * pUnit, ::SGAMEDATA * pGame, D2UnitStrc * pItem) {
    eD2ItemAnimMode eItemMode;
    int32_t dwXPos;
    D2ClientStrc* pClient = UNIT::SUnit::SUNIT_GetClient(pUnit, ".\\QUESTS\\QUESTS.CPP", 0x534);
    eD2ItemFlag eItemFlags = ~(eD2ItemFlag::ITEMFLAG_TAGGED | eD2ItemFlag::ITEMFLAG_DROW | eD2ItemFlag::ITEMFLAG_CURSED | eD2ItemFlag::ITEMFLAG_STAFFMODS | eD2ItemFlag::ITEMFLAG_MAGICAL | eD2ItemFlag::ITEMFLAG_RUNEWORD | eD2ItemFlag::ITEMFLAG_CRUDE | eD2ItemFlag::ITEMFLAG_PLAYERNAME | eD2ItemFlag::ITEMFLAG_SAVED | eD2ItemFlag::ITEMFLAG_ETHEREAL | eD2ItemFlag::ITEMFLAG_COMPACT | eD2ItemFlag::ITEMFLAG_100000 | eD2ItemFlag::ITEMFLAG_SERVER | eD2ItemFlag::ITEMFLAG_RESTRICT | eD2ItemFlag::ITEMFLAG_BEGINNER | eD2ItemFlag::ITEMFLAG_BODYPART | eD2ItemFlag::ITEMFLAG_HARDCORE | eD2ItemFlag::ITEMFLAG_DISABLED | eD2ItemFlag::ITEMFLAG_NEW | eD2ItemFlag::ITEMFLAG_MONSTER | eD2ItemFlag::ITEMFLAG_SOCKETED | eD2ItemFlag::ITEMFLAG_SORTED | eD2ItemFlag::ITEMFLAG_RESTORED | eD2ItemFlag::ITEMFLAG_BROKEN | eD2ItemFlag::ITEMFLAG_TAKEN | eD2ItemFlag::ITEMFLAG_ADDED | eD2ItemFlag::ITEMFLAG_REMOVED | eD2ItemFlag::ITEMFLAG_IDENTIFIED | eD2ItemFlag::ITEMFLAG_IGNORE | eD2ItemFlag::ITEMFLAG_CURSOR | eD2ItemFlag::ITEMFLAG_BOUGHT | eD2ItemFlag::ITEMFLAG_RELOAD);
    D2Common::ITEMS::Items::ITEM_SetServerSideFlag((uint32_t*)&eItemFlags, 0x20, 1);
    if (!pItem) {
      eItemMode = eD2ItemAnimMode::Container;
    } else {
      eItemMode = static_cast<eD2ItemAnimMode>(pItem->eAnimMode.ePlayerMode);
    }

    switch (eItemMode) {
      case eD2ItemAnimMode::Belt:
      case eD2ItemAnimMode::Container:
        {
          D2Common::ITEMS::Items::ITEM_SetItemData_ePreviousPage(pItem, static_cast<uint8_t>(D2Common::ITEMS::Items::ITEM_GetContainingInventoryPage(pItem)));
          GAME::SCmd::Send0x9DRemoveItemFromContainer(pClient, pUnit, pItem, eItemFlags);
          ITEMS::ItemMode::ITEMMODE_DeleteItemFromInventory(pGame, pUnit, pItem, 0);
          break;
        }
      case eD2ItemAnimMode::Equipment:
        {
          dwXPos = D2Common::INVENTORY::Inventory::INVENTORY_GetItemXPosition(pInventory, pItem);
          ITEMS::ItemMode::ITEMMODE_TakeItemFromBodyLoc(pGame, pUnit, (eD2BodyLoc)dwXPos, 1, (uint32_t*)&pInventory);
          return;
        }
      case eD2ItemAnimMode::Cursor:
        {
          ITEMS::ItemMode::ITEMMODE_RemoveItemIfOnCursor(pGame, pUnit, pItem);
          D2Common::INVENTORY::Inventory::INVENTORY_SetCursorItem(pInventory, nullptr);
          return;
        }
    }
}

// 1.14d mac: 00214410
void __fastcall QUEST_RemoveQuestItemFromPlayer(::SGAMEDATA * pGame, D2UnitStrc * pUnit, uint32_t dwItemCode) {
    D2UnitStrc* pItem = ITEMS::Items::Drop::HasQuestItem(pGame, pUnit, dwItemCode);
    if (!pItem) {
      return;
    }

    QUEST_RemoveItemFromInventory(pUnit->pInventory, pUnit, pGame, pItem);
}

// ---- Handing over several items (QUESTREQ_HasItems / QUESTACT_TakeItems) ----
//
// What counts: items the player carries, by quantity for a stack. Taken from, in this order: the cursor, the backpack and
// belt, the stash, the cube. Never counted: worn items, items offered in a trade window, items in the mercenary's
// inventory, anything with something socketed in it (it would be destroyed with its gems), and quest items that
// belong to a lower difficulty (as HasQuestItem).

#define D2QUEST_MAX_TURNIN_SLOTS 256

struct D2QuestTurnInSlotStrc {
    D2UnitStrc* pItem;
    int32_t nQuantity;
    int32_t nPriority;   // lower is taken first
};

static int32_t QUEST_GetTurnInPriority(::SGAMEDATA * pGame, D2UnitStrc * pItem, uint32_t dwItemCode) {
    if (!pItem || pItem->eUnitType != eD2UnitType::UNIT_ITEM || D2Common::ITEMS::Items::ITEM_GetItemsTxt_szCode(pItem) != dwItemCode) {
      return -1;
    }

    D2ItemsTxt* pItemTxt = D2Common::DATATBLS::ItemTbls::TXT_Items_GetLine(pItem->nClassId);
    if (pItemTxt && pItemTxt->bQuest && pItemTxt->bQuestDiffCheck
        && (int)pGame->nDifficulty > D2Common::Stats::StatsEx::STATSEX_GetCurrentStat(pItem, eD2UnitStat::UNITSTAT_questitemdifficulty, 0)) {
      return -1;
    }

    if (pItem->pInventory && D2Common::INVENTORY::Inventory::INVENTORY_GetFirstItem(pItem->pInventory)) {
      return -1;
    }

    switch (static_cast<eD2ItemAnimMode>(pItem->eAnimMode.ePlayerMode)) {
      case eD2ItemAnimMode::Cursor:
        return 0;
      case eD2ItemAnimMode::Belt:
        return 1;
      case eD2ItemAnimMode::Container:
        switch (D2Common::ITEMS::Items::ITEM_GetContainingInventoryPage(pItem)) {
          case eInventoryPage::INVPAGE_INVENTORY:
            return 1;
          case eInventoryPage::INVPAGE_STASH:
            return 2;
          case eInventoryPage::INVPAGE_CUBE:
            return 3;
          default:
            return -1;
        }
      default:
        return -1;
    }
}

// Fills the slots with the player's items of that code, best to take first. Returns how many slots, and the total
// quantity through pnTotal.
static int32_t QUEST_CollectTurnInItems(::SGAMEDATA * pGame, D2UnitStrc * pUnit, uint32_t dwItemCode, D2QuestTurnInSlotStrc * aSlots, int32_t * pnTotal) {
    int32_t nSlots = 0;
    *pnTotal = 0;
    D2InventoryStrc* pInventory = pUnit ? pUnit->pInventory : nullptr;
    if (!pInventory) {
      return 0;
    }

    D2UnitStrc* pCursor = D2Common::INVENTORY::Inventory::INVENTORY_GetHandItem(pInventory);
    D2UnitStrc* pNode = D2Common::INVENTORY::Inventory::INVENTORY_GetFirstItem(pInventory);
    for (int32_t nStep = -1; nSlots < D2QUEST_MAX_TURNIN_SLOTS; nStep++) {
      D2UnitStrc* pItem;
      if (nStep < 0) {
        pItem = pCursor;
      } else if (pNode) {
        pItem = D2Common::INVENTORY::Inventory::GetCarriedItem(pNode);
        pNode = D2Common::INVENTORY::Inventory::INVENTORY_GetNextItem(pNode);
        if (pItem == pCursor) {
          continue;
        }
      } else {
        break;
      }

      const int32_t nPriority = QUEST_GetTurnInPriority(pGame, pItem, dwItemCode);
      if (nPriority < 0) {
        continue;
      }

      int32_t nQuantity = 1;
      if (D2Common::ITEMS::Items::ITEM_GetMaxStack(pItem) > 0) {
        nQuantity = D2Common::Stats::StatsEx::STATSEX_GetCurrentStat(pItem, eD2UnitStat::UNITSTAT_quantity, 0);
        if (nQuantity < 1) {
          nQuantity = 1;
        }
      }

      // Insertion sort by priority, keeping the order found among equals.
      int32_t nAt = nSlots++;
      while (nAt > 0 && aSlots[nAt - 1].nPriority > nPriority) {
        aSlots[nAt] = aSlots[nAt - 1];
        nAt--;
      }
      aSlots[nAt].pItem = pItem;
      aSlots[nAt].nQuantity = nQuantity;
      aSlots[nAt].nPriority = nPriority;
      *pnTotal += nQuantity;
    }

    return nSlots;
}

int32_t __fastcall QUEST_CountItems(::SGAMEDATA * pGame, D2UnitStrc * pUnit, uint32_t dwItemCode) {
    D2QuestTurnInSlotStrc aSlots[D2QUEST_MAX_TURNIN_SLOTS];
    int32_t nTotal;
    QUEST_CollectTurnInItems(pGame, pUnit, dwItemCode, aSlots, &nTotal);
    return nTotal;
}

BOOL __fastcall QUEST_TakeItems(::SGAMEDATA * pGame, D2UnitStrc * pUnit, uint32_t dwItemCode, int32_t nCount) {
    D2QuestTurnInSlotStrc aSlots[D2QUEST_MAX_TURNIN_SLOTS];
    int32_t nTotal;
    const int32_t nSlots = QUEST_CollectTurnInItems(pGame, pUnit, dwItemCode, aSlots, &nTotal);
    if (nCount < 1 || nTotal < nCount) {
      return 0;
    }

    for (int32_t i = 0; i < nSlots && nCount > 0; i++) {
      D2UnitStrc* pItem = aSlots[i].pItem;
      if (aSlots[i].nQuantity <= nCount) {
        nCount -= aSlots[i].nQuantity;
        QUEST_RemoveItemFromInventory(pUnit->pInventory, pUnit, pGame, pItem);
      } else {
        // Part of a stack: the rest stays where it is, and the client is told its new quantity.
        const int32_t nLeft = aSlots[i].nQuantity - nCount;
        nCount = 0;
        D2Common::Stats::StatsEx::STATLIST_SetUnitStat(pItem, eD2UnitStat::UNITSTAT_quantity, nLeft, 0);
        GAME::SCmd::NET_D2GS_SERVER_Send_0x3E_UpdateItemStats(UNIT::SUnit::SUNIT_GetClient(pUnit, ".\\QUESTS\\QUESTS.CPP", 0x640), pItem, '\x01', 0x46, nLeft, 0);
      }
    }

    return 1;
}

// 1.14d mac: 002147c6
void __fastcall QUEST_OnNpcGossip(::SGAMEDATA * pGame, D2UnitStrc * pPlayer, uint32_t nNpcGUID, uint16_t nGossipIndex) {
    D2UnitStrc* pTarget = nNpcGUID == (uint32_t)-1 ? nullptr : UNIT::SUnit::FindUnitFromTable(pGame, eD2UnitType::UNIT_MONSTER, nNpcGUID);
    if (!pTarget) {
      return;
    }

    // The registry quests first, so the dialog the handlers send back already shows their new state.
    Host::QUESTHOST_OnGossip(pGame, pPlayer, (int32_t)pTarget->nClassId, (int32_t)nGossipIndex);
    Npc::QUESTNPC_OnGossip(pGame, pPlayer, pTarget, (int32_t)nGossipIndex);
}

// Server-side handler that determines whether an NPC wants to initiate a quest interaction with a player unit. Validates that pUnit is a player and that the target NPC's MonStats.interact flag is set. Iterates the game's quest list for the player's current act; for each quest calls fpActiveFilter to check eligibility against the player's quest record. On first match, sends packet 0x8A (NpcWantsInteract) to the client and returns 1. Triggers fatal error if called with bad state (null quest-set, bad function pointer, null player data, null quest record).
// @sourcefile .\QUESTS\QUESTS.CPP
// 1.14d mac: 00214e8a
uint32_t __fastcall QUEST_NpcWantsInteract(::SGAMEDATA * pGame, D2UnitStrc * pUnit, D2UnitStrc * pNpcUnit) {
    const bool bIsPlayer = pUnit && pUnit->eUnitType == eD2UnitType::UNIT_PLAYER;
    if (!bIsPlayer) {
      Fog::Src::ErrorManager::ERROR_UnrecoverableInternalError_Halt("", Fog::Src::ErrorManager::GetInstructionPointer(), 0x7ec);
      exit(-1);
    }

    if (D2Common::Units::GetTypeInline(pNpcUnit) != eD2UnitType::UNIT_MONSTER) {
      Fog::Src::ErrorManager::ERROR_UnrecoverableInternalError_Halt("", Fog::Src::ErrorManager::GetInstructionPointer(), 0x7ed);
      exit(-1);
    }

    const int32_t nNpcClassId = pNpcUnit->nClassId;
    if (!D2Common::DATATBLS::MonsterTbls::MONSTATS_TestFlagInline(D2Common::DATATBLS::MonsterTbls::TXT_MonStats_GetLineInline(nNpcClassId), interact)) {
      return 0;
    }

    if (Npc::QUESTNPC_WantsInteract(pGame, pUnit, nNpcClassId)) {
      D2GSPacketSrv0x8A sPacket;
      sPacket.nPacketId = 0x8a;
      sPacket.nUnitType = static_cast<uint8_t>(eD2UnitType::UNIT_MONSTER);
      sPacket.nUnitGUID = pNpcUnit->nUnitGUID;
      GAME::SCmd::NET_D2GS_SERVER_Send_0x8A_NpcWantsInteract(UNIT::SUnit::SUNIT_GetClient(pUnit, ".\\QUESTS\\QUESTS.CPP", 0x80d), &sPacket);
      return 1;
    }

    return 0;
}

// 1.14d mac: 00215350
void __fastcall Objects_InitFn15_Malus(D2ObjectInitFnArg * pInitArg) {
    D2UnitStrc* pUnit = pInitArg->pObject;
    if (!(!pUnit || pUnit->eAnimMode.ePlayerMode != eD2MonsterAnimMode::Walk)) {
      return;
    }

    D2Common::Units::ChangeAnimMode(pUnit, 2);
}

// 1.14d mac: 002153a6
void __fastcall Objects_InitFn07_CainGibbet(D2ObjectInitFnArg * pInitArg) {
    D2UnitStrc* pUnit = pInitArg->pObject;
    if (!(!pUnit || pUnit->eAnimMode.ePlayerMode != eD2MonsterAnimMode::Walk)) {
      return;
    }

    D2Common::Units::ChangeAnimMode(pUnit, 2);
}

// Quest dispatcher keyed on a unit's monster/object class id. Given pGame and the triggering pUnit, looks up the unit's nClassId and routes to the matching act-quest timer/callback (e.g. Khalim's Will compelling orb 0x16f, Cain/Tower 0xbd by level, Countess 0x173, Hell's Forge 0x178, Anya/Nihlathak act-5 0x1cb-0x1cd, Ancients 0x1da-0x1dc). Walks pGame->pQuestControl->pQuestData list to find the relevant quest record before invoking its handler. No return; pure side-effecting quest progression.
void __fastcall QUESTS_DispatchObjectEvent(::SGAMEDATA * pGame, D2UnitStrc * pObject) {
    int nObjectClassId = !pObject ? -1 : pObject->nClassId;
    D2RoomStrc* pRoom = D2Common::Units::UNITS_GetRoom(pObject);
    if (nObjectClassId == 0x83 && pRoom) {
      if (pObject && pObject->eAnimMode.ePlayerMode == eD2PlayerAnimMode::Neutral) {
        D2Common::Units::ChangeAnimMode(pObject, 2);
      }

      if (D2Common::DUNGEON::Dungeon::DRLGROOM_GetLevelIdFromRoom(pRoom) == eD2LevelId::LEVEL_SpiderForest) {
        Monster::Create::SpawnMonsterAtUnit(pGame, pObject, 0x12d, eD2MonsterAnimMode::Neutral, -1, 0);
      }
    }
}

// 1.14d mac: 00215f2c
static BOOL __stdcall INTRONPC_FillInPacketWithIntroNpcIds(D2UnitDataPlayerInteractedNPCStrc * pInteractedNPCs, int * aNpcList, int32_t nListSize, D2GSPacketSrv0x91 * pD2GSPacketSrv0x91) {
    BOOL bNeedSend = 0;
    memset(pD2GSPacketSrv0x91->nNpcID, 0xff, sizeof(pD2GSPacketSrv0x91->nNpcID));
    int nIndex = 0;
    if (nListSize > 0) {
      uint16_t* pNpcIdSlot = pD2GSPacketSrv0x91->nNpcID;
      do {
        if (PLAYER::PlayerIntro::INTRONPC_CheckIfSpokenWithNPC_Intro2(pInteractedNPCs, aNpcList[nIndex])) {
          *pNpcIdSlot = aNpcList[nIndex];
          pNpcIdSlot++;
          bNeedSend = 1;
        }

        nIndex++;
      } while (nIndex < nListSize);
    }

    return bNeedSend;
}

// Builds and sends packet 0x91 (NpcGossip) to the player's client for a given act, listing which intro NPCs the player has already spoken with. Selects the act-specific NPC list (Acts I/II/III/V), calls INTRONPC_FillInPacketWithIntroNpcIds to populate the packet, and sends it only if at least one NPC entry needs to be communicated.
// @sourcefile .\QUESTS\QUESTS.CPP
// @returns void: EAX at the epilogue is leftover from the last call, and all four call sites in IterateNpcIntroUnits (void) discard it. Found by KierTaylor on the Mac twin (Redivivus proposal #1215).
// 1.14d mac: 00215e54
void __fastcall INTRONPC_FillInPacketWithIntroNpcIdsInAct(::SGAMEDATA * pGame, D2UnitStrc * pUnit, eAct nActNo) {
    D2GSPacketSrv0x91 pD2GSPacketSrv0x91;
    BOOL bNeedToBeSent;
    D2UnitDataPlayerInteractedNPCStrc* pInteractedNPCs = D2Common::Units::GetPlayerData(pUnit)->pInteractedNPCs[pGame->nDifficulty];
    switch (nActNo) {
      case eAct::ACT_I:
        bNeedToBeSent = INTRONPC_FillInPacketWithIntroNpcIds(pInteractedNPCs, NPCINTRO_ListAct1, 6, &pD2GSPacketSrv0x91);
        break;
      case eAct::ACT_II:
        bNeedToBeSent = INTRONPC_FillInPacketWithIntroNpcIds(pInteractedNPCs, NPCINTRO_ListAct2, 11, &pD2GSPacketSrv0x91);
        break;
      case eAct::ACT_III:
        bNeedToBeSent = INTRONPC_FillInPacketWithIntroNpcIds(pInteractedNPCs, NPCINTRO_ListAct3, 7, &pD2GSPacketSrv0x91);
        break;
      case eAct::ACT_V:
        bNeedToBeSent = INTRONPC_FillInPacketWithIntroNpcIds(pInteractedNPCs, NPCINTRO_ListAct5, 7, &pD2GSPacketSrv0x91);
        break;
      default:
        return;
    }

    if (bNeedToBeSent) {
      pD2GSPacketSrv0x91.nPacketId = 0x91;
      pD2GSPacketSrv0x91.nAct = static_cast<uint8_t>(nActNo);
      GAME::SCmd::NET_D2GS_SERVER_Send_0x91_WELCOME_BACK(UNIT::SUnit::SUNIT_GetClient(pUnit, ".\\QUESTS\\QUESTS.CPP", 0xab7), &pD2GSPacketSrv0x91);
    }
}

// @sourcefile .\QUESTS\QUESTS.CPP
// 1.14d mac: 002169df
void __fastcall QUEST_SendNpcGossipPacket(::SGAMEDATA * pGame, D2UnitStrc * pUnit, D2UnitStrc * pTarget) {
    D2GSPacketSrv0x27 sPacket0x27Buf;
    D2GSPacketSrv0x27_TextStrc* pTxtMsg = D2Common::Text::STRUCT_AllocTxtMessageForPacket0x27(pGame->pMemoryPool);
    D2ClientStrc* pClient = UNIT::SUnit::SUNIT_GetClient(pUnit, ".\\QUESTS\\QUESTS.CPP", 0xd22);
    Npc::QUESTNPC_AddDialog(pGame, pUnit, pTarget, pTxtMsg);
    sPacket0x27Buf.nId = 0x27;
    sPacket0x27Buf.nUnitGUID = D2Common::Units::GetGUIDInline(pTarget);
    sPacket0x27Buf.eUnitType = (uint8_t)D2Common::Units::GetTypeInline(pTarget);
    D2Common::Text::BuildPacket0x27Messages(pTxtMsg, &sPacket0x27Buf.nMessageCount);
    GAME::SCmd::NET_D2GS_SERVER_Send_0x27_NpcInfo(pClient, &sPacket0x27Buf);
    D2Common::Text::STRUCT_FreeTxtMessageForPacket0x27(pTxtMsg);
}

BOOL __fastcall IsPortalFromDuriel(::SGAMEDATA * pGame, POINT * pPoint, eD2LevelId eLevelId, D2RoomStrc * * ppRoom) {
    if (eLevelId == eD2LevelId::LEVEL_DurielsLair) {
      BOOL nResult;
      (void)pPoint;
      (void)ppRoom;
      return 0;
    }

    return 0;
}

void __fastcall QUEST_OnUniqueMonsterSpawned(::SGAMEDATA * pGame, D2UnitStrc * pUnit) {
    D2RoomStrc* pRoom = D2Common::Units::UNITS_GetRoom(pUnit);
    eD2LevelId eLevelId = D2Common::DUNGEON::Dungeon::DRLGROOM_GetLevelIdFromRoom(pRoom);
    (void)pRoom;
    (void)eLevelId;
}

// 1.14d mac: 00216fd5
uint32_t __fastcall QUEST_CheckSpecialLevelCondition(::SGAMEDATA * pGame, D2UnitStrc * pUnit, eD2LevelId eSourceLevelId, eD2LevelId eDestLevelId) {
    (void)pGame;
    (void)pUnit;
    (void)eSourceLevelId;
    (void)eDestLevelId;
    return 0;
}

// 1.14d mac: 00217143
void __fastcall QUEST_DispatchPresetObjectLoad(::SGAMEDATA * pGame, D2UnitStrc * pUnit, D2MapAIStrc * pMapAI) {
    (void)pGame;
    (void)pUnit;
    (void)pMapAI;
}

// The one place the server asks a player's vanilla quest state (the bits the registry quests mirror). Every reader goes through here,
// so the mirror can later be swapped for a registry lookup in one place.
BOOL __fastcall QUEST_HasState(::SGAMEDATA * pGame, D2UnitStrc * pUnit, eD2Quests eQuest, eD2QuestState eState) {
    return Host::QUESTHOST_HasBit(pGame, pUnit, eQuest, eState) == 1;
}

// Server-side quest initialization run when a player joins/enters the game. On first call (bPickedSet==0) it picks the quest set: for fresh games (nExperienceFrame==0) handles reconnect carry-over of completed quests (gbQuestReconnectMode), fires each quest's join-init handler (state-fn index 0xD), then runs the act-quest sequence filters (Den of Evil, Radament, Golden Bird, Fallen Angel, Siege/Haggorath) via fpSequenceFilter. On subsequent calls fires handler index 0xE. Always sends the client its quest UI state: 0x5E (quest availability per extended quest's bIsNotIntroduction), 0x28 (PlayerQuestInfo from the difficulty's quest record), 0x29 (quest-log prep), and 0x89 (unique events) if Den-of-Evil QuestDataBool is set. Halts via ERROR_UnrecoverableInternalError on bad handler pointers.
// @sourcefile .\QUESTS\QUESTS.CPP
// 1.14d mac: 00214836
void __fastcall QUEST_OnPlayerJoinGame(::SGAMEDATA * pGame, D2UnitStrc * pUnit, int32_t nExperienceFrame) {
    (void)nExperienceFrame;
    Host::QUESTHOST_OnJoin(pGame, pUnit);
}

using ::D2Common::Units::GetGUIDInline;

// Searches outward from a candidate POINT in expanding rings (up to nSearchIterations passes, stride 2) for a map tile that passes a collision-vector check (eCollisionFlags) within nScanRadius. Steps across nearby rooms via DRLGROOM_FindBetterNearbyRoom when the search position leaves the current room. On success writes the adjusted tile coordinates back into pPoint and the containing room into *pRoomsNear; on failure sets *pRoomsNear to NULL.
// 1.14d mac: 00215b48
void __fastcall FindSpawnableLocation(D2RoomStrc * pRoom, POINT * pPoint, uint32_t nScanRadius, int32_t neCollisionFlags, D2RoomStrc * * pRoomsNear, int32_t nMaxTries, int32_t nSearchIterations) {
    POINT sCenter;
    sCenter.x = pPoint->x - (nScanRadius >> 1);
    sCenter.y = pPoint->y - (nScanRadius >> 1);

    POINT sPos;
    sPos.x = sCenter.x;

    D2DrlgRoomCoordsStrc sRoomCoords;
    D2Common::DUNGEON::Dungeon::DRLGROOM_GetRoomCoordinates(pRoom, &sRoomCoords);

    for (int nRadius = 1; nRadius < nSearchIterations; ++nRadius) {
      int nNegRadius = -nRadius;
      for (int nYStep = nRadius; nYStep > nNegRadius; nYStep -= 2) {
        sPos.y = nYStep + sCenter.y;

        D2RoomStrc* pRowRoom = pRoom;
        if (sPos.y < sRoomCoords.dwYStart || sPos.y >= sRoomCoords.dwYStart + sRoomCoords.dwYSize) {
          pRowRoom = D2Common::Collision::DRLGROOM_FindBetterNearbyRoom(pRoom, sPos.x, sPos.y);
        }

        if (pRowRoom) {
          for (int nXStep = nNegRadius; nXStep < nRadius; nXStep += 2) {
            D2RoomStrc* pCandidateRoom = pRowRoom;
            D2Common::DUNGEON::Dungeon::DRLGROOM_GetRoomCoordinates(pCandidateRoom, &sRoomCoords);

            sPos.x = nXStep + sCenter.x;

            if (sPos.x < sRoomCoords.dwXStart || sPos.y >= sRoomCoords.dwXStart + sRoomCoords.dwXSize) {
              pCandidateRoom = D2Common::Collision::DRLGROOM_FindBetterNearbyRoom(pRowRoom, sPos.x, sPos.y);
            }

            if (pCandidateRoom && !D2Common::Collision::CheckCollision_Vector(pCandidateRoom, sPos.x, sPos.y, 2 * nScanRadius + 1, 2 * nScanRadius + 1, neCollisionFlags)
                && (uint32_t)sPos.x >= (uint32_t)sRoomCoords.dwXStart && (uint32_t)sPos.x < (uint32_t)(sRoomCoords.dwXStart + sRoomCoords.dwXSize)
                && (uint32_t)sPos.y >= (uint32_t)sRoomCoords.dwYStart && (uint32_t)sPos.y < (uint32_t)(sRoomCoords.dwYStart + sRoomCoords.dwYSize)) {
              pPoint->x = (nScanRadius >> 1) + sPos.x;
              pPoint->y = (nScanRadius >> 1) + sPos.y;
              *pRoomsNear = D2Common::Collision::DRLGROOM_FindBetterNearbyRoom(pRoom, pPoint->x, pPoint->y);
              return;
            }
          }
        }
      }
    }

    *pRoomsNear = nullptr;
}


// Quest reward delivery: creates an item from a 4-char item code at the given level and quality, sets full durability, and attempts to place it directly into the player's inventory. If inventory is full and bMustDrop is set, finds a nearby spawnable floor tile and drops it there instead; otherwise deletes the item. Returns the created item unit, or null on failure.
// @sourcefile .\QUESTS\QUESTS.CPP
// 1.14d mac: 0021593f
D2UnitStrc * __fastcall ITEM_RewardItemInInventory(::SGAMEDATA * pGame, D2UnitStrc * pUnit, int32_t szRewardCode, int32_t nRewardLevel, eD2ItemQuality eQuality, BOOL bMustDrop) {
    return ITEM_RewardItemInInventoryEx(pGame, pUnit, szRewardCode, nRewardLevel, eQuality, bMustDrop, 0, 0);
}

// ITEM_RewardItemInInventory with a forced magic prefix (a one-based MagicPrefix.txt row, 0 for none), and with bOnGround the
// item is dropped near the player where it can be seen instead of going into the inventory.
D2UnitStrc * __fastcall ITEM_RewardItemInInventoryEx(::SGAMEDATA * pGame, D2UnitStrc * pUnit, int32_t szRewardCode, int32_t nRewardLevel, eD2ItemQuality eQuality, BOOL bMustDrop, int32_t nForcePrefix, BOOL bOnGround) {
    int _bInventoryPlaced;
    bool bInventoryPlaced;
    int32_t nSearchIterations;
    POINT sDropCoords;
    int32_t nFindRadius;
    D2RoomStrc** pRoomsNear;
    D2RoomStrc* pRoomNear;
    D2ItemsTxt* pItemsTxt = D2Common::DATATBLS::ItemTbls::ConvertItemCodeToClassIdAndGetItemsTxtLine(szRewardCode, &szRewardCode);
    if (pItemsTxt) {
      int nItemLvl = ITEMS::Items::Drop::GetLevel(pUnit, eD2LevelId::LEVEL_None);
      if (nRewardLevel) {
        nItemLvl = nRewardLevel;
      }

      D2UnitStrc* pRewardItem = ITEMS::Items::Drop::ITEM_CreateFromTemplateEx(pUnit, szRewardCode, pGame, 4, eQuality, 0, 1, nItemLvl, 0, 0, 0, nForcePrefix);
      if (!pRewardItem) {
        return nullptr;
      }

      int32_t nMaxDurability = D2Common::Stats::StatsEx::STATLIST_GetMaxDurabilityFromUnit(pRewardItem);
      if (nMaxDurability > 0) {
        D2Common::Stats::StatsEx::STATLIST_SetUnitStat(pRewardItem, eD2UnitStat::UNITSTAT_durability, nMaxDurability, 0);
      }

      D2Common::ITEMS::Items::ITEM_SetItemData_ePage(pRewardItem, eInventoryPage::INVPAGE_INVENTORY);
      _bInventoryPlaced = bOnGround ? 0 : ITEMS::ItemMode::SERVER_ItemToInventory(".\\QUESTS\\QUESTS.CPP", 0x9cf, pGame, pUnit, GetGUIDInline(pRewardItem), 0, 0, 1, 1, nullptr);
      if (_bInventoryPlaced) {
        BOOL bIsIdentified;
        bIsIdentified = D2Common::ITEMS::Items::CheckItemFlag(pRewardItem, eD2ItemFlag::ITEMFLAG_IDENTIFIED, 0x9d2, ".\\QUESTS\\QUESTS.CPP");
        if (!bIsIdentified) {
          ITEMS::ItemMode::ITEMMODE_IdentifyItem(pGame, pUnit, pRewardItem);
        }

        return pRewardItem;
      }
      if (bMustDrop) {
        D2Common::Units::GetCoords(pUnit, &sDropCoords);
        nSearchIterations = 100;
        nFindRadius = 5;
        pRoomsNear = &pRoomNear;
        FindSpawnableLocation(D2Common::Units::UNITS_GetRoom(pUnit), &sDropCoords, 1, 0x3e01, pRoomsNear, nFindRadius, nSearchIterations);
        ITEMS::Items::Drop::DropItem(pGame, nullptr, pRewardItem, pRoomNear, sDropCoords.x, sDropCoords.y);
        return pRewardItem;
      }

      ITEMS::Items::Drop::ITEM_DeleteItemAndFreeUnit(pGame, pRewardItem);
    }

    return nullptr;
}


} // namespace D2Game::Quests::QUESTS

// =============================================================================
// Co-located global data definitions
// =============================================================================

namespace D2Game::Quests::QUESTS {

// Initialized data


} // namespace D2Game::Quests::QUESTS
