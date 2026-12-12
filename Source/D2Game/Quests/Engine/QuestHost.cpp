#include "Source/D2Game/Quests/Engine/QuestHost.h"
#include "Source/D2Game/Items/Items/Drop.h"
#include "Source/D2Game/Monster/Monsters.h"
#include "Source/D2Game/Quests/QUESTS.h"
#include "Source/D2Game/Unit/Party.h"
#include "Source/D2Game/Unit/SUNITNPC.h"
#include "Source/D2Game/Quests/A1Q1.h"
#include "Source/D2Game/Unit/SUnit.h"
#include "Source/D2Game/Unit/SUnitDmg.h"
#include "Source/D2Game/D2Game.globals.h"
#include "Source/D2Common/Quests/Core/QuestEngine.h"
#include "Source/D2Game/Quests/Defs/QuestDefs.h"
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

// Keeps the vanilla quest bits in step with a registry quest that declares them (QUESTDEF_LegacyBits), so everything
// that still reads the bits sees the registry's progress.
static void MirrorLegacyBits(::SGAMEDATA* pGame, uint32_t dwPlayer, const D2QuestChangeStrc* pChange) {
    const D2QuestDefStrc* pDef = D2Common::QuestDef::QUESTDEF_FindById(pChange->dwQuest);
    const D2QuestStateStrc* pState = pDef ? D2Common::QuestDef::QUESTDEF_FindState(pDef, pChange->dwTo) : nullptr;
    D2UnitStrc* pUnit = GetPlayer(pGame, dwPlayer);
    if (!pDef || !pDef->nLegacyQuest || !pState || !pState->nLegacyBits || !pUnit) {
        return;
    }

    D2BitBufferStrc* pBits = D2Common::Units::GetPlayerData(pUnit)->pQuestRecord[pGame->nDifficulty];
    const eD2Quests eQuest = (eD2Quests)(pDef->nLegacyQuest - 1);
    for (int32_t nBit = 0; nBit < 16; nBit++) {
        if (pState->nLegacyBits & (1 << nBit)) {
            D2Common::QuestRecord::SetQuestState(pBits, eQuest, (eD2QuestState)nBit);
        }
    }
    if (pState->nLegacyBits & 1) {  // completed: nothing is awaiting any more
        D2Common::QuestRecord::UnsetQuestState(pBits, eQuest, eD2QuestState::QUESTSTATE_RewardAwaits);
    }
    D2Game::Quests::QUESTS::QUEST_SendQuestInfoToUnit(pGame, pUnit);
}

// A quest changed for a player: send the new record, then the news that makes the log button flash.
static void HostChanged(void* pUser, uint32_t dwPlayer, const D2QuestChangeStrc* pChange) {
    ::SGAMEDATA* pGame = (::SGAMEDATA*)pUser;
    MirrorLegacyBits(pGame, dwPlayer, pChange);
    D2ClientStrc* pClient = GetClient(pGame, dwPlayer);
    D2QuestStoreStrc* pStore = HostStore(pUser, dwPlayer);
    if (!pClient || !pStore) {
        return;
    }

    uint8_t aPacket[D2QUEST_PACKET_MAX];
    D2QuestRecordStrc* pRec = D2Common::QuestStore::QUESTSTORE_Find(&pStore->aLogs[pGame->nDifficulty], pChange->dwQuest);
    int32_t nSize = pRec ? D2Common::QuestWire::QUESTWIRE_BuildRecord(pRec, aPacket, sizeof(aPacket)) : 0;
    if (nSize) {
        GAME::SCmd::NET_D2GS_SERVER_Send_0x2D_QuestSync(pClient, aPacket, nSize);
    }

    if (pChange->eKind == QCHANGE_QUIET) {
        return;
    }

    nSize = D2Common::QuestWire::QUESTWIRE_BuildNotify(pChange->eKind, pChange->dwQuest, aPacket, sizeof(aPacket));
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

static void HostReward(void* pUser, uint32_t dwPlayer, int32_t nKind, int32_t nArg) {
    ::SGAMEDATA* pGame = (::SGAMEDATA*)pUser;
    D2UnitStrc* pUnit = GetPlayer(pGame, dwPlayer);
    if (pUnit && nKind == QREWARD_HIRE_MERC) {
        UNIT::SUNITNPC::HireMercFromNpc(pGame, pUnit, nArg);
    } else if (pUnit && nKind == QREWARD_ACT_CLEARED) {
        GAME::Clients::SetClientStatus(UNIT::SUnit::SUNIT_GetClient(pUnit, ".\\QUESTS\\QUESTS.CPP", 0x1c3), 1, (uint32_t)pGame->nDifficulty);
    } else if (pUnit && nKind == QREWARD_RESPEC) {
        QUESTS::A1Q1::RESPEC_GrantRespecReward(pGame, pUnit);
    }
}

static int32_t HostHasItem(void* pUser, uint32_t dwPlayer, int32_t nItemCode) {
    ::SGAMEDATA* pGame = (::SGAMEDATA*)pUser;
    D2UnitStrc* pUnit = GetPlayer(pGame, dwPlayer);
    return pUnit && ITEMS::Items::Drop::HasQuestItem(pGame, pUnit, (uint32_t)nItemCode) != nullptr;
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

void QUESTHOST_OnMonsterKilled(::SGAMEDATA* pGame, D2UnitStrc* pKiller, D2UnitStrc* pMonster) {
    int32_t nSuperUnique = -1;
    if (Monsters::CheckMonsterType(pMonster, 2)) {
        nSuperUnique = Monsters::GetBossNo(pMonster);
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
    Dispatch(pGame, pPlayer, QEVENT_ITEM_PICKUP, (int32_t)pItem->nClassId, 0);
}

void QUESTHOST_OnItemDrop(::SGAMEDATA* pGame, D2UnitStrc* pPlayer, D2UnitStrc* pItem) {
    Dispatch(pGame, pPlayer, QEVENT_ITEM_DROP, (int32_t)pItem->nClassId, 0);
}

void QUESTHOST_OnNpcTalk(::SGAMEDATA* pGame, D2UnitStrc* pPlayer, D2UnitStrc* pNpc) {
    Dispatch(pGame, pPlayer, QEVENT_NPC_TALK, (int32_t)pNpc->nClassId, 0);
}

void QUESTHOST_OnGossip(::SGAMEDATA* pGame, D2UnitStrc* pPlayer, int32_t nNpcClass, int32_t nGossip) {
    Dispatch(pGame, pPlayer, QEVENT_GOSSIP, nNpcClass, nGossip);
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

int32_t QUESTHOST_CanStart(::SGAMEDATA* pGame, D2UnitStrc* pPlayer, const char* szQuestKey) {
    const D2QuestDefStrc* pDef = D2Common::QuestDef::QUESTDEF_FindByKey(szQuestKey);
    if (!pDef || !pPlayer) {
        return 0;
    }
    return D2Common::QuestEngine::QUESTENGINE_RequirementsMet(QUESTHOST_Get(pGame), pPlayer->nUnitGUID, pDef);
}

void QUESTHOST_OnJoin(::SGAMEDATA* pGame, D2UnitStrc* pPlayer) {
    QUESTHOST_Get(pGame);
    SendFullSync(pGame, pPlayer);
    Dispatch(pGame, pPlayer, QEVENT_JOIN, 0, 0);
}

void QUESTHOST_OnCustom(::SGAMEDATA* pGame, D2UnitStrc* pPlayer, int32_t nCode, int32_t nValue) {
    Dispatch(pGame, pPlayer, QEVENT_CUSTOM, nCode, nValue);
}

} // namespace D2Game::Quests::Host
