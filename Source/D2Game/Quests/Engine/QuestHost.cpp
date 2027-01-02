#include "Source/D2Game/Quests/Engine/QuestHost.h"
#include "Source/D2Common/DataTbls/MonsterTbls.h"
#include "Source/D2Common/DataTbls/ObjectTbls.h"
#include "Source/D2Game/Quests/Defs/QuestIds.h"
#include "Source/D2Game/Items/Items/Drop.h"
#include "Source/D2Game/Monster/Monsters.h"
#include "Source/D2Game/Quests/QUESTS.h"
#include "Source/D2Game/Unit/Party.h"
#include "Source/D2Game/Unit/SUNITNPC.h"
#include "Source/D2Game/Unit/SUnit.h"
#include "Source/D2Game/Unit/SUnitDmg.h"
#include "Source/D2Game/D2Game.globals.h"
#include "Source/D2Common/Quests/Core/QuestEngine.h"
#include "Source/D2Game/Quests/Defs/QuestDefs.h"
#include "Source/D2Common/Vendor/Vendors.h"
#include "Source/D2Common/Items/Items.h"
#include "Source/Fog/Src/ErrorManager.h"
#include "Source/D2Common/Quests/Core/QuestBits.h"
#include "Source/D2Common/Quests/Core/QuestStore.h"
#include "Source/D2Common/Quests/Core/QuestWire.h"
#include "Source/D2Game/Game/SCmd.h"
#include "Source/D2Common/Quests/Core/QuestDef.h"
#include "Source/D2Headers/d2_platform.h"
#include "Source/D2Game/Quests/QUESTS.inline.h"
#include "Source/D2Headers/d2_pool.h"

namespace D2Game::Quests::Host {

// The one host table. A game server runs one game at a time per thread of control, and the table only holds the
// game pointer, so it is refilled whenever it is asked for.
static D2QuestHostStrc gsHost;

static D2UnitStrc* GetPlayer(::SGAMEDATA* pGame, uint32_t dwPlayer) {
    return UNIT::SUnit::FindUnitFromTable(pGame, eD2UnitType::UNIT_PLAYER, dwPlayer);
}

static void HostInfo(void* pUser, uint32_t dwPlayer, D2QuestPlayerInfoStrc* pInfo) {
    ::SGAMEDATA* pGame = (::SGAMEDATA*)pUser;
    D2UnitStrc* pUnit = GetPlayer(pGame, dwPlayer);
    pInfo->nClass = pUnit ? (int32_t)pUnit->nClassId : -1;
    pInfo->nLevel = pUnit ? D2Common::Stats::StatsEx::SERVER_GetUnitStat(pUnit, eD2UnitStat::UNITSTAT_level, 0) : 0;
    pInfo->nDifficulty = (int32_t)pGame->nDifficulty;
}

static int32_t HostKnowsSkill(void* pUser, uint32_t dwPlayer, int32_t nSkill) {
    D2UnitStrc* pUnit = GetPlayer((::SGAMEDATA*)pUser, dwPlayer);
    return pUnit && D2Common::Skills::GetSkillByIdAndOwner(pUnit, (eD2Skills)nSkill, -1) != nullptr;
}

static D2QuestStoreStrc* HostStore(void* pUser, uint32_t dwPlayer) {
    D2UnitStrc* pUnit = GetPlayer((::SGAMEDATA*)pUser, dwPlayer);
    D2UnitDataPlayerStrc* pPlayerData = pUnit ? D2Common::Units::GetPlayerData(pUnit) : nullptr;
    return pPlayerData ? pPlayerData->pQuestStore : nullptr;
}

// ExecuteFunctionForEveryPartyMember callback: appends the member's GUID to a D2QuestPartyListStrc.
struct D2QuestPartyListStrc {
    uint32_t* aOut;
    int32_t nMax;
    int32_t nCount;
};

static BOOL __fastcall CollectPartyMember(::SGAMEDATA* pGame, D2UnitStrc* pUnit, void* pArg) {
    D2QuestPartyListStrc* pList = (D2QuestPartyListStrc*)pArg;
    if (pList->nCount < pList->nMax) {
        pList->aOut[pList->nCount++] = pUnit->nUnitGUID;
    }
    return 0;
}

static int32_t HostPartyMembers(void* pUser, uint32_t dwActor, uint32_t* aOut, int32_t nMax) {
    ::SGAMEDATA* pGame = (::SGAMEDATA*)pUser;
    D2QuestPartyListStrc sList = { aOut, nMax, 0 };
    D2UnitStrc* pActor = GetPlayer(pGame, dwActor);
    if (!pActor || nMax < 1) {
        return 0;
    }

    aOut[sList.nCount++] = dwActor;
    const uint16_t nPartyId = UNIT::SUnit::GetPartyId(pActor);
    if (nPartyId != 0xffff) {
        // The callback also sees the actor; it is skipped below.
        uint32_t aAll[D2QUEST_MAX_PARTY];
        D2QuestPartyListStrc sAll = { aAll, D2QUEST_MAX_PARTY, 0 };
        UNIT::Party::ExecuteFunctionForEveryPartyMember(pGame, nPartyId, (::fpExecuteOnUnitFunction)CollectPartyMember, &sAll);
        for (int32_t i = 0; i < sAll.nCount && sList.nCount < nMax; i++) {
            if (aAll[i] != dwActor) {
                aOut[sList.nCount++] = aAll[i];
            }
        }
    }

    return sList.nCount;
}

static uint32_t HostNow(void* pUser) {
    return (uint32_t)((::SGAMEDATA*)pUser)->dwGameFrame;
}

static D2ClientStrc* GetClient(::SGAMEDATA* pGame, uint32_t dwPlayer) {
    D2UnitStrc* pUnit = GetPlayer(pGame, dwPlayer);
    D2UnitDataPlayerStrc* pPlayerData = pUnit ? D2Common::Units::GetPlayerData(pUnit) : nullptr;
    return pPlayerData ? pPlayerData->pClient : nullptr;
}

// Tells a player's client where they are in one quest.
static void SendRecord(::SGAMEDATA* pGame, uint32_t dwPlayer, uint32_t dwQuest) {
    D2ClientStrc* pClient = GetClient(pGame, dwPlayer);
    D2QuestStoreStrc* pStore = HostStore(pGame, dwPlayer);
    if (!pClient || !pStore) {
        return;
    }

    uint8_t aPacket[D2QUEST_PACKET_MAX];
    D2QuestRecordStrc* pRec = D2Common::QuestStore::QUESTSTORE_Find(&pStore->aLogs[pGame->nDifficulty], dwQuest);
    const int32_t nSize = pRec ? D2Common::QuestWire::QUESTWIRE_BuildRecord(pRec, aPacket, sizeof(aPacket)) : 0;
    if (nSize) {
        GAME::SCmd::NET_D2GS_SERVER_Send_0x2D_QuestSync(pClient, aPacket, nSize);
    }
}

// A quest changed for a player: send the new record, then the news that makes the log button flash.
static void HostChanged(void* pUser, uint32_t dwPlayer, const D2QuestChangeStrc* pChange) {
    ::SGAMEDATA* pGame = (::SGAMEDATA*)pUser;
    SendRecord(pGame, dwPlayer, pChange->dwQuest);
    D2ClientStrc* pClient = GetClient(pGame, dwPlayer);
    if (!pClient || pChange->eKind == QCHANGE_QUIET) {
        return;
    }

    uint8_t aPacket[D2QUEST_PACKET_MAX];
    const int32_t nSize = D2Common::QuestWire::QUESTWIRE_BuildNotify(pChange->eKind, pChange->dwQuest, aPacket, sizeof(aPacket));
    if (nSize) {
        GAME::SCmd::NET_D2GS_SERVER_Send_0x2D_QuestSync(pClient, aPacket, nSize);
    }
}

// Tells a client everything: forget what it has, then one record per quest in the current difficulty's log.
static void SendFullSync(::SGAMEDATA* pGame, D2UnitStrc* pPlayer) {
    D2ClientStrc* pClient = GetClient(pGame, pPlayer->nUnitGUID);
    D2QuestStoreStrc* pStore = HostStore(pGame, pPlayer->nUnitGUID);
    if (!pClient || !pStore) {
        return;
    }

    uint8_t aPacket[D2QUEST_PACKET_MAX];
    int32_t nSize = D2Common::QuestWire::QUESTWIRE_BuildClear(aPacket, sizeof(aPacket));
    GAME::SCmd::NET_D2GS_SERVER_Send_0x2D_QuestSync(pClient, aPacket, nSize);
    const D2QuestRecordLogStrc* pLog = &pStore->aLogs[pGame->nDifficulty];
    for (int32_t i = 0; i < pLog->nNumRecords; i++) {
        // A record this build has no definition for is kept in the save but there is nothing to show.
        if (!D2Common::QuestDef::QUESTDEF_FindById(pLog->aRecords[i].dwId)) {
            continue;
        }
        nSize = D2Common::QuestWire::QUESTWIRE_BuildRecord(&pLog->aRecords[i], aPacket, sizeof(aPacket));
        if (nSize) {
            GAME::SCmd::NET_D2GS_SERVER_Send_0x2D_QuestSync(pClient, aPacket, nSize);
        }
    }
}

static void HostGiveExp(void* pUser, uint32_t dwPlayer, int32_t nAmount) {
    ::SGAMEDATA* pGame = (::SGAMEDATA*)pUser;
    D2UnitStrc* pUnit = GetPlayer(pGame, dwPlayer);
    if (pUnit && nAmount > 0) {
        UNIT::SUnitDmg::DAMAGE_AwardKillExperience(pGame, pUnit, nAmount);
    }
}

static void HostGivePoints(void* pUser, uint32_t dwPlayer, int32_t nKind, int32_t nAmount) {
    ::SGAMEDATA* pGame = (::SGAMEDATA*)pUser;
    D2UnitStrc* pUnit = GetPlayer(pGame, dwPlayer);
    if (pUnit && nAmount > 0) {
        D2Common::Stats::StatsEx::STATLIST_AddUnitStat(pUnit, nKind ? eD2UnitStat::UNITSTAT_statpts : eD2UnitStat::UNITSTAT_newskills, nAmount, 0);
    }
}

// Akara's free respec: the registry holds it as bits of the vanilla Respec quest, which is how the NPC code asks about it.
void QUESTHOST_GrantRespec(::SGAMEDATA* pGame, D2UnitStrc* pUnit) {
    QUESTHOST_SetBit(pGame, pUnit, eD2Quests::QUEST_Respec, eD2QuestState::QUESTSTATE_JustCompleted);
    QUESTHOST_SetBit(pGame, pUnit, eD2Quests::QUEST_Respec, eD2QuestState::QUESTSTATE_RewardAwaits);
}

void QUESTHOST_FinishRespec(::SGAMEDATA* pGame, D2UnitStrc* pUnit) {
    QUESTHOST_SetBit(pGame, pUnit, eD2Quests::QUEST_Respec, eD2QuestState::QUESTSTATE_Completed);
    QUESTHOST_UnsetBit(pGame, pUnit, eD2Quests::QUEST_Respec, eD2QuestState::QUESTSTATE_RewardAwaits);
}

// The object whose use the quest engine is handling (-1 outside of one). A QREWARD_CLASS_TC reward drops the treasure class of that object's
// Objects.txt row (the TreasureClass columns: the difficulty, else Normal), so every corpse of What Remains carries its own.
static int32_t gnEventObjectClass = -1;

// Drops the treasure class of the used object where the player stands.
static void RollClassTreasure(::SGAMEDATA* pGame, D2UnitStrc* pUnit) {
    const int32_t nObjectClass = gnEventObjectClass;
    if (nObjectClass < 0 || nObjectClass >= D2Common::DATATBLS::ObjectTbls::OBJECTTBLS_GetObjectCount()) {
        return;
    }

    D2ObjectsTxt* pTxtObjects = D2Common::DATATBLS::ObjectTbls::TXT_Objects_GetLine(nObjectClass);
    const int32_t nTcDifficulty = pGame->nDifficulty <= 0 ? 0 : (pGame->nDifficulty > 2 ? 2 : pGame->nDifficulty);
    D2ParsedTreasureClassStrc* pTreasure = D2Common::DATATBLS::MonsterTbls::TC_GetParsedTreasureClassByIndex(pTxtObjects->TreasureClass[nTcDifficulty]);
    if (!pTreasure) {
        pTreasure = D2Common::DATATBLS::MonsterTbls::TC_GetParsedTreasureClassByIndex(pTxtObjects->TreasureClass[0]);
    }
    if (!pTreasure) {
        return;
    }

    D2UnitStrc* aResults[6];
    int32_t nResults = 0;
    memset(aResults, 0, sizeof(aResults));
    ITEMS::Items::Drop::SERVER_ITEM_RollItemToDrop(pGame, pUnit, pUnit, pTreasure, eD2ItemQuality::QUALITY_INVALID, ITEMS::Items::Drop::GetLevel(pUnit, eD2LevelId::LEVEL_None), 0, aResults, &nResults, 6);
}

// The crafted reward of A Sordid Introduction, by player class: the base item and the fixed prefix (MagicPrefix.txt, by name).
// The items are packed four character codes, as the game packs them: vbl, lgl, ne1, pa1, ba1, dr1, ktr.
#define QUESTHOST_CRAFTED_ITEM_LEVEL 2
#define QUESTHOST_ITEM_CODE(a, b, c) ((int32_t)((a) | ((b) << 8) | ((c) << 16) | (' ' << 24)))
static const int32_t gaCraftedItemCodes[OBJ_CORPSE_COUNT] = {
    QUESTHOST_ITEM_CODE('v', 'b', 'l'), QUESTHOST_ITEM_CODE('l', 'g', 'l'), QUESTHOST_ITEM_CODE('n', 'e', '1'), QUESTHOST_ITEM_CODE('p', 'a', '1'),
    QUESTHOST_ITEM_CODE('b', 'a', '1'), QUESTHOST_ITEM_CODE('d', 'r', '1'), QUESTHOST_ITEM_CODE('k', 't', 'r'),
};
static const char* const gaCraftedPrefixNames[OBJ_CORPSE_COUNT] = {
    "Amazon Beginner's", "Sorceress Beginner's", "Necromancer Beginner's", "Paladin Beginner's", "Barbarian Beginner's", "Druid Beginner's", "Assassin Beginner's",
};

// The one-based row of a MagicPrefix.txt prefix, or 0 when there is none of that name.
static int32_t FindPrefixByName(const char* szName) {
    D2MagicAffixTableStrc* pTable = D2Common::DATATBLS::ItemTbls::TXT_MagicAffixes_GetTableInfo();
    if (!pTable || !pTable->pPrefixStart || !pTable->pAutoMagicStart) {
        return 0;
    }
    for (D2MagicAffixTxt* pRow = pTable->pPrefixStart; pRow < pTable->pAutoMagicStart; ++pRow) {
        if (!_stricmp(pRow->name, szName)) {
            return (int32_t)(pRow - pTable->pPrefixStart) + 1;
        }
    }
    return 0;
}

static void RollClassCrafted(::SGAMEDATA* pGame, D2UnitStrc* pUnit) {
    const int32_t nClass = (int32_t)pUnit->nClassId;
    if (nClass < 0 || nClass >= OBJ_CORPSE_COUNT) {
        return;
    }
    const int32_t nPrefix = FindPrefixByName(gaCraftedPrefixNames[nClass]);
    QUESTS::ITEM_RewardItemInInventoryEx(pGame, pUnit, gaCraftedItemCodes[nClass], QUESTHOST_CRAFTED_ITEM_LEVEL, eD2ItemQuality::QUALITY_CRAFTED, 1, nPrefix, 1);
}

static void HostReward(void* pUser, uint32_t dwPlayer, int32_t nKind, int32_t nArg) {
    ::SGAMEDATA* pGame = (::SGAMEDATA*)pUser;
    D2UnitStrc* pUnit = GetPlayer(pGame, dwPlayer);
    if (pUnit && nKind == QREWARD_HIRE_MERC) {
        UNIT::SUNITNPC::HireMercFromNpc(pGame, pUnit, nArg);
    } else if (pUnit && nKind == QREWARD_ACT_CLEARED) {
        GAME::Clients::SetClientStatus(UNIT::SUnit::SUNIT_GetClient(pUnit, ".\\QUESTS\\QUESTS.CPP", 0x1c3), 1, (uint32_t)pGame->nDifficulty);
    } else if (pUnit && nKind == QREWARD_RESPEC) {
        QUESTHOST_GrantRespec(pGame, pUnit);
    } else if (pUnit && nKind == QREWARD_CLASS_TC) {
        RollClassTreasure(pGame, pUnit);
    } else if (pUnit && nKind == QREWARD_CLASS_CRAFTED) {
        RollClassCrafted(pGame, pUnit);
    } else if (pUnit && nKind == QREWARD_DROP_GOLD && nArg > 0) {
        D2UnitStrc* aPiles[6];
        int32_t nPiles = 0;
        memset(aPiles, 0, sizeof(aPiles));
        ITEMS::Items::Drop::DROP_SpawnGoldPiles(pGame, pUnit, (uint32_t)nArg, aPiles, &nPiles, 6);
    }
}

static int32_t HostHasItem(void* pUser, uint32_t dwPlayer, int32_t nItemCode) {
    ::SGAMEDATA* pGame = (::SGAMEDATA*)pUser;
    D2UnitStrc* pUnit = GetPlayer(pGame, dwPlayer);
    return pUnit && ITEMS::Items::Drop::HasQuestItem(pGame, pUnit, (uint32_t)nItemCode) != nullptr;
}

static int32_t HostCountItems(void* pUser, uint32_t dwPlayer, int32_t nItemCode) {
    ::SGAMEDATA* pGame = (::SGAMEDATA*)pUser;
    D2UnitStrc* pUnit = GetPlayer(pGame, dwPlayer);
    return pUnit ? QUESTS::QUEST_CountItems(pGame, pUnit, (uint32_t)nItemCode) : 0;
}

static int32_t HostTakeItems(void* pUser, uint32_t dwPlayer, int32_t nItemCode, int32_t nCount) {
    ::SGAMEDATA* pGame = (::SGAMEDATA*)pUser;
    D2UnitStrc* pUnit = GetPlayer(pGame, dwPlayer);
    return pUnit && QUESTS::QUEST_TakeItems(pGame, pUnit, (uint32_t)nItemCode, nCount);
}

static void HostRemoveItem(void* pUser, uint32_t dwPlayer, int32_t nItemCode) {
    ::SGAMEDATA* pGame = (::SGAMEDATA*)pUser;
    D2UnitStrc* pUnit = GetPlayer(pGame, dwPlayer);
    if (pUnit) {
        QUESTS::QUEST_RemoveQuestItemFromPlayer(pGame, pUnit, (uint32_t)nItemCode);
    }
}

static void HostGiveGold(void* pUser, uint32_t dwPlayer, int32_t nAmount) {
    ::SGAMEDATA* pGame = (::SGAMEDATA*)pUser;
    D2UnitStrc* pUnit = GetPlayer(pGame, dwPlayer);
    if (pUnit && nAmount > 0) {
        ITEMS::Items::Drop::ITEM_GiveGoldOrDrop(pGame, pUnit, nAmount);
    }
}

// nItemCode is a four character item code packed the way the game does ('rin ' and so on).
static void HostGiveItem(void* pUser, uint32_t dwPlayer, int32_t nItemCode) {
    ::SGAMEDATA* pGame = (::SGAMEDATA*)pUser;
    D2UnitStrc* pUnit = GetPlayer(pGame, dwPlayer);
    if (pUnit) {
        QUESTS::ITEM_RewardItemInInventory(pGame, pUnit, nItemCode, 0, eD2ItemQuality::QUALITY_NORMAL, 1);
    }
}

static void HostUnlockWaypoint(void* pUser, uint32_t dwPlayer, int32_t nLevel) {
    ::SGAMEDATA* pGame = (::SGAMEDATA*)pUser;
    D2UnitStrc* pUnit = GetPlayer(pGame, dwPlayer);
    int16_t nWaypointId;
    if (pUnit && D2Common::Waypoints::FindWaypointIdByLevelId((eD2LevelId)nLevel, &nWaypointId)) {
        D2Common::Waypoints::EnableWaypoint(D2Common::Units::GetPlayerData(pUnit)->pWaypoint[pGame->nDifficulty], nWaypointId);
    }
}

// Text and sound reach the client with the packet and the log.
static void HostMessage(void* pUser, uint32_t dwPlayer, const char* szTextKey) {
}

static void HostSound(void* pUser, uint32_t dwPlayer, int32_t nSound) {
}

const D2QuestHostStrc* QUESTHOST_Get(::SGAMEDATA* pGame) {
    static int32_t bRegistered = 0;
    if (!bRegistered) {
        bRegistered = 1;
        Defs::QUESTDEFS_RegisterAll();
    }
    gsHost.pUser = pGame;
    gsHost.fpInfo = HostInfo;
    gsHost.fpKnowsSkill = HostKnowsSkill;
    gsHost.fpStore = HostStore;
    gsHost.fpPartyMembers = HostPartyMembers;
    gsHost.fpNow = HostNow;
    gsHost.fpOnChanged = HostChanged;
    gsHost.fpGiveExp = HostGiveExp;
    gsHost.fpGiveGold = HostGiveGold;
    gsHost.fpGivePoints = HostGivePoints;
    gsHost.fpReward = HostReward;
    gsHost.fpHasItem = HostHasItem;
    gsHost.fpRemoveItem = HostRemoveItem;
    gsHost.fpCountItems = HostCountItems;
    gsHost.fpTakeItems = HostTakeItems;
    gsHost.fpGiveItem = HostGiveItem;
    gsHost.fpUnlockWaypoint = HostUnlockWaypoint;
    gsHost.fpMessage = HostMessage;
    gsHost.fpSound = HostSound;
    return &gsHost;
}

static void Dispatch(::SGAMEDATA* pGame, D2UnitStrc* pPlayer, int32_t nType, int32_t nA, int32_t nB) {
    if (!pGame || !pPlayer || pPlayer->eUnitType != eD2UnitType::UNIT_PLAYER) {
        return;
    }

    D2QuestEventStrc sEvent = { nType, nA, nB, 0 };
    D2Common::QuestEngine::QUESTENGINE_Dispatch(QUESTHOST_Get(pGame), pPlayer->nUnitGUID, &sEvent);
}

// The super uniques the quests name, by their Superunique column of superuniques.txt.
struct D2QuestSuperUniqueStrc {
    const char* szName;
    int32_t nId;
};

static const D2QuestSuperUniqueStrc gaQuestSuperUniques[] = {
    { "The Countess", SUPERUNIQUE_COUNTESS },
};

void QUESTHOST_OnMonsterKilled(::SGAMEDATA* pGame, D2UnitStrc* pKiller, D2UnitStrc* pMonster) {
    int32_t nSuperUnique = -1;
    if (Monsters::CheckMonsterType(pMonster, 2)) {
        nSuperUnique = Monsters::GetBossNo(pMonster);
        for (int32_t i = 0; i < (int32_t)(sizeof(gaQuestSuperUniques) / sizeof(gaQuestSuperUniques[0])); i++) {
            if (nSuperUnique >= 0 && nSuperUnique == D2Common::DATATBLS::MonsterTbls::MONSTERTBLS_FindSuperUniqueByName((char*)gaQuestSuperUniques[i].szName)) {
                nSuperUnique = gaQuestSuperUniques[i].nId;
                break;
            }
        }
    }
    Dispatch(pGame, pKiller, QEVENT_KILL, (int32_t)pMonster->nClassId, nSuperUnique);
}

void QUESTHOST_SendFullSync(::SGAMEDATA* pGame, D2UnitStrc* pPlayer) {
    QUESTHOST_Get(pGame);
    SendFullSync(pGame, pPlayer);
}

void QUESTHOST_OnEnterLevel(::SGAMEDATA* pGame, D2UnitStrc* pPlayer, int32_t nOldLevel, int32_t nNewLevel) {
    // The client is surely listening by the time it arrives in an area; the join packets may have come too early.
    if (pPlayer && pPlayer->eUnitType == eD2UnitType::UNIT_PLAYER) {
        SendFullSync(pGame, pPlayer);
    }
    Dispatch(pGame, pPlayer, QEVENT_ENTER_LEVEL, nNewLevel, nOldLevel);
}

void QUESTHOST_OnItemPickup(::SGAMEDATA* pGame, D2UnitStrc* pPlayer, D2UnitStrc* pItem) {
    Dispatch(pGame, pPlayer, QEVENT_ITEM_PICKUP, (int32_t)D2Common::ITEMS::Items::ITEM_GetItemsTxt_szCode(pItem), 0);
}

void QUESTHOST_OnItemDrop(::SGAMEDATA* pGame, D2UnitStrc* pPlayer, D2UnitStrc* pItem) {
    Dispatch(pGame, pPlayer, QEVENT_ITEM_DROP, (int32_t)D2Common::ITEMS::Items::ITEM_GetItemsTxt_szCode(pItem), 0);
}

void QUESTHOST_OnNpcTalk(::SGAMEDATA* pGame, D2UnitStrc* pPlayer, D2UnitStrc* pNpc) {
    Dispatch(pGame, pPlayer, QEVENT_NPC_TALK, (int32_t)pNpc->nClassId, 0);
}

void QUESTHOST_OnGossip(::SGAMEDATA* pGame, D2UnitStrc* pPlayer, int32_t nNpcClass, int32_t nGossip) {
    Dispatch(pGame, pPlayer, QEVENT_GOSSIP, nNpcClass, nGossip);
}

void QUESTHOST_OnObjectUse(::SGAMEDATA* pGame, D2UnitStrc* pPlayer, int32_t nObjectClass) {
    // One corpse row per player class, in class order: the owner is the class whose row it is.
    static const int32_t aCorpseClasses[OBJ_CORPSE_COUNT] = OBJ_CORPSE_CLASSES;
    int32_t nOwner = -1;
    for (int32_t i = 0; i < OBJ_CORPSE_COUNT; i++) {
        if (aCorpseClasses[i] == nObjectClass) {
            nOwner = i;
        }
    }
    gnEventObjectClass = nObjectClass;
    Dispatch(pGame, pPlayer, QEVENT_OBJECT_USE, nObjectClass, nOwner);
    gnEventObjectClass = -1;
}

int32_t QUESTHOST_GetState(::SGAMEDATA* pGame, D2UnitStrc* pPlayer, const char* szQuestKey, uint32_t* pdwState) {
    *pdwState = 0;
    const D2QuestDefStrc* pDef = D2Common::QuestDef::QUESTDEF_FindByKey(szQuestKey);
    if (!pDef || !pPlayer) {
        return QSTATUS_NOT_STARTED;
    }
    const D2QuestHostStrc* pHost = QUESTHOST_Get(pGame);
    D2QuestStoreStrc* pStore = HostStore(pGame, pPlayer->nUnitGUID);
    D2QuestRecordStrc* pRec = pStore ? D2Common::QuestStore::QUESTSTORE_Find(&pStore->aLogs[pGame->nDifficulty], pDef->dwId) : nullptr;
    if (pRec) {
        *pdwState = pRec->dwState;
    }
    return D2Common::QuestEngine::QUESTENGINE_GetStatus(pHost, pPlayer->nUnitGUID, pDef);
}

const D2QuestStateStrc* QUESTHOST_DialogState(::SGAMEDATA* pGame, D2UnitStrc* pPlayer, const char* szQuestKey) {
    const D2QuestDefStrc* pDef = D2Common::QuestDef::QUESTDEF_FindByKey(szQuestKey);
    if (!pDef || !pPlayer) {
        return nullptr;
    }
    return D2Common::QuestEngine::QUESTENGINE_DialogState(QUESTHOST_Get(pGame), pPlayer->nUnitGUID, pDef);
}

int32_t QUESTHOST_CanStart(::SGAMEDATA* pGame, D2UnitStrc* pPlayer, const char* szQuestKey) {
    const D2QuestDefStrc* pDef = D2Common::QuestDef::QUESTDEF_FindByKey(szQuestKey);
    if (!pDef || !pPlayer) {
        return 0;
    }
    return D2Common::QuestEngine::QUESTENGINE_RequirementsMet(QUESTHOST_Get(pGame), pPlayer->nUnitGUID, pDef);
}

void QUESTHOST_OnJoin(::SGAMEDATA* pGame, D2UnitStrc* pPlayer) {
    QUESTHOST_Get(pGame);
    D2QuestStoreStrc* pStore = pPlayer ? HostStore(pGame, pPlayer->nUnitGUID) : nullptr;
    for (int32_t nDifficulty = 0; pStore && nDifficulty < D2QUEST_DIFFICULTIES; nDifficulty++) {
        D2Common::QuestBits::QUESTBITS_OnLoad(&pStore->aLogs[nDifficulty]);
    }
    SendFullSync(pGame, pPlayer);
    Dispatch(pGame, pPlayer, QEVENT_JOIN, 0, 0);
}

// Whether the quest gate of an Npc.txt column is open for the player (see D2Common::QuestBits::QUESTBITS_GateOpen).
int32_t QUESTHOST_GateOpen(::SGAMEDATA* pGame, D2UnitStrc* pPlayer, const D2QuestGateStrc* pGate) {
    if (!pGate->dwQuestId && pGate->nMode != QGATE_INVALID) {
        return 1;
    }
    D2QuestStoreStrc* pStore = pPlayer ? HostStore(pGame, pPlayer->nUnitGUID) : nullptr;
    return pStore && D2Common::QuestBits::QUESTBITS_GateOpen(&pStore->aLogs[pGame->nDifficulty], pGate);
}

void QUESTHOST_ValidateTxtGates() {
    // The definitions are in this executable but a game registers them when it starts: fill the registry for the check.
    if (!D2Common::QuestDef::QUESTDEF_GetCount()) {
        D2Game::Quests::Defs::QUESTDEFS_RegisterAll();
    }
    static char szProblems[4096];
    // The quest definitions first (states, targets, the quests they name), then the gates of the txt files.
    int32_t nProblems = D2Common::QuestDef::QUESTDEF_Validate(szProblems, sizeof(szProblems));
    const int32_t nLen = (int32_t)strlen(szProblems);
    nProblems += D2Common::Vendors::ValidateQuestGates(szProblems + nLen, (int32_t)sizeof(szProblems) - nLen);
    if (nProblems) {
        Fog::Src::ErrorManager::FOG_ErrorHandler(eFOG_ErrorType::ERROR_Halt, (char*)".\\Quests\\Engine\\QuestHost.cpp", __LINE__, (char*)"%d problem(s) in the quest data:\n%s", nProblems, szProblems);
    }
}

int32_t QUESTHOST_HasBit(::SGAMEDATA* pGame, D2UnitStrc* pPlayer, eD2Quests eQuest, eD2QuestState eState) {
    D2QuestStoreStrc* pStore = pPlayer ? HostStore(pGame, pPlayer->nUnitGUID) : nullptr;
    return pStore && D2Common::QuestBits::QUESTBITS_Get(&pStore->aLogs[pGame->nDifficulty], (int32_t)eQuest, (int32_t)eState);
}

void QUESTHOST_SetBit(::SGAMEDATA* pGame, D2UnitStrc* pPlayer, eD2Quests eQuest, eD2QuestState eState) {
    D2QuestStoreStrc* pStore = pPlayer ? HostStore(pGame, pPlayer->nUnitGUID) : nullptr;
    const D2QuestDefStrc* pDef = D2Common::QuestBits::QUESTBITS_FindDef((int32_t)eQuest);
    if (pStore && pDef && D2Common::QuestBits::QUESTBITS_Set(&pStore->aLogs[pGame->nDifficulty], (int32_t)eQuest, (int32_t)eState)) {
        SendRecord(pGame, pPlayer->nUnitGUID, pDef->dwId);
    }
}

void QUESTHOST_UnsetBit(::SGAMEDATA* pGame, D2UnitStrc* pPlayer, eD2Quests eQuest, eD2QuestState eState) {
    D2QuestStoreStrc* pStore = pPlayer ? HostStore(pGame, pPlayer->nUnitGUID) : nullptr;
    const D2QuestDefStrc* pDef = D2Common::QuestBits::QUESTBITS_FindDef((int32_t)eQuest);
    if (pStore && pDef && D2Common::QuestBits::QUESTBITS_Unset(&pStore->aLogs[pGame->nDifficulty], (int32_t)eQuest, (int32_t)eState)) {
        SendRecord(pGame, pPlayer->nUnitGUID, pDef->dwId);
    }
}

void QUESTHOST_OnCustom(::SGAMEDATA* pGame, D2UnitStrc* pPlayer, int32_t nCode, int32_t nValue) {
    Dispatch(pGame, pPlayer, QEVENT_CUSTOM, nCode, nValue);
}

} // namespace D2Game::Quests::Host
