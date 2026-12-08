#include "Source/D2Game/D2GameRoot.h"
#include "Source/D2Client/D2ClientStrc.h"
#include "Source/D2Game/Game/Clients.h"
#include "Source/D2Game/Game/Server.h"
#include "Source/D2Game/Game/Task.h"
#include "Source/D2Game/Unit/SUnit.h"
#include "Source/D2Game/D2Game.globals.h"
#include "Source/D2Headers/d2_platform.h"
#include "Source/D2Game/Game/Clients.data.h"
#include "Source/D2Game/Game/Task.data.h"
#include "Source/D2Game/Quests/QUESTS.inline.h"
#include "Source/D2Game/Quests/A2Q3.h"

namespace D2Game {

// 1.14d mac: 001ada89
void __fastcall CLIENT_GetSaveCompleteClient(D2ClientStrc * pClient, D2ClientStrc * * ppClientOut) {
    uint32_t dwSaveComplete = GAME::Clients::CLIENT_GetSaveCompleteFlag(pClient);
    if (!dwSaveComplete) {
      return;
    }

    *ppClientOut = pClient;
}

// Callback for iterating active clients: if *pnParam is 0 (not yet assigned), writes nParam into *pnParam. Used as a visitor to capture the first active client slot index.
// 1.14d mac: 001adaa8
void __fastcall CLIENT_GetFirstActiveClient(int pClient, int * ppActiveClient) {
    if (*ppActiveClient) {
      return;
    }

    *ppActiveClient = pClient;
}

// Sets the global DontNoSafeGameBool flag. When true, suppresses game-save on exit; used to mark games that should not persist (e.g. aborted/error states).
// 1.14d mac: 00206a7c
void __fastcall PLAYERSAVE_EnableSaveFileWriting(BOOL bEnable) {
    PLAYER::PlayerSave::gbSaveFileWritingEnabled = bEnable;
}

// 1.14d mac: 001a6f1d
D2UnitStrc * __stdcall QSERVER_FindUnitInFirstActiveGame(eD2UnitType eUnitType, DWORD dwUnitId) {
    ::SGAMEDATA* pFirstGame = GAME::Server::QSERVER_GetFirstActiveGame();
    if (!pFirstGame) {
      return nullptr;
    }

    D2UnitStrc* pFoundUnit = UNIT::SUnit::FindUnitFromTable(pFirstGame, eUnitType, dwUnitId);
    GAME::Server::LeaveCriticalSectionLastGameServer();
    return pFoundUnit;
}

void __fastcall nullsub(::SGAMEDATA * pGame, D2UnitStrc * pAttacker, D2UnitStrc * pDefender, int32_t nChance, int32_t nRoll) {

}

// @wasnamed nullsub - one name on two different functions.
// @evidence RET 0x10 (c2 10 00) - four dword arguments.
// Registers: pGame (ECX) and pUnit (EDX) are passed by the callers but not read.
// 1.14d mac: 001a6f5b
void __fastcall SUNITDMG_DebugTraceAvoidRoll(::SGAMEDATA * pGame, D2UnitStrc * pUnit, D2UnitStrc * dwParam1, uint32_t dwParam2, uint32_t dwParam3, char * dwParam4) {

}

// @wasnamed nullsub - one name on two different functions.
// @evidence RET 0x1C (c2 1c 00) - seven dword arguments; its one caller also loads ECX (pGame) and EDX (pAttacker).
void __fastcall nullsub_7Arg(::SGAMEDATA * pGame, D2UnitStrc * pAttacker, D2UnitStrc * pUnit, uint32_t dwParam2, uint32_t dwParam3, uint32_t dwParam4, uint32_t dwParam5, char * dwParam6, uint32_t dwParam7) {

}

// One of four empty stubs at 005347b0/c0/d0/e0. 005347b0 and this one are both RET 0xC
// (bytes c2 0c 00). The two 0xC stubs are byte-identical empty hooks with no recoverable semantics -
// 005347b0 is called from D2Common::Unit::SUnitDmg::DAMAGE_RollAttackHit, this one from
// D2Common::Unit::SUnitDmg::DAMAGE_ApplyElementalDamageWithResist, both __fastcall shaped
// (ECX and EDX loaded, three dwords pushed). The _B suffix is a disambiguator, not a claim
// about behaviour.
void __fastcall nullsub_B(::SGAMEDATA * pGame, D2UnitStrc * pAttacker, D2UnitStrc * pUnit, uint32_t dwParam2, char * dwParam3) {

}

// 1.14d mac: 00218f12
void __fastcall Q03_AutoCompleteIfHighLevel(::SGAMEDATA * pGame, D2UnitStrc * pUnit, void * pArg) {
    D2UnitDataPlayerStrc* pPlayerData = D2Common::Units::GetPlayerData(pUnit);
    D2BitBufferStrc* pBitBuffer = pPlayerData->pQuestRecord[pGame->nDifficulty];
    BOOL BVar1 = D2Common::QuestRecord::GetQuestState(pBitBuffer, eD2Quests::QUEST_ToolsOfTheTrade, eD2QuestState::QUESTSTATE_Completed);
    if (BVar1 == 1) {
      return;
    }

    BVar1 = D2Common::QuestRecord::GetQuestState(pBitBuffer, eD2Quests::QUEST_ToolsOfTheTrade, eD2QuestState::QUESTSTATE_RewardAwaits);
    if (BVar1 == 1) {
      return;
    }

    int32_t nLevel = D2Common::Stats::StatsEx::SERVER_GetUnitStat(pUnit, eD2UnitStat::UNITSTAT_level, 0);
    if (nLevel < 8) {
      return;
    }

    D2Common::QuestRecord::SetQuestState(pBitBuffer, eD2Quests::QUEST_ToolsOfTheTrade, eD2QuestState::QUESTSTATE_JustCompleted);
    D2Common::QuestRecord::SetQuestState(pBitBuffer, eD2Quests::QUEST_ToolsOfTheTrade, eD2QuestState::QUESTSTATE_RewardAwaits);
}

// A2Q3 - per-party-member cb (Q11_SetTaintedSunRewardOnPartyMember; invoked by Q11_PropagateRewardToParty).
// For each in-game party member not already Completed/RewardAwaits, mark their record JustCompleted + RewardAwaits
// so partymates near the destroyed altar also get the Tainted-Sun reward credit.
// 1.14d mac: 0022436f
void __fastcall Q11_SetTaintedSunRewardOnPartyMember(::SGAMEDATA * pGame, D2UnitStrc * pUnit, void * pArg) {
    D2UnitDataPlayerStrc* pPlayerData = D2Common::Units::GetPlayerData(pUnit);
    D2BitBufferStrc* pBitBuffer = pPlayerData->pQuestRecord[pGame->nDifficulty];
    BOOL BVar1 = D2Common::QuestRecord::GetQuestState(pBitBuffer, eD2Quests::QUEST_TheTaintedSun, eD2QuestState::QUESTSTATE_Completed);
    if (BVar1 == 1) {
      return;
    }

    /* GetQuestState(buf, A2Q3, 1=RewardAwaits) - skip if reward already pending */ BVar1 = D2Common::QuestRecord::GetQuestState(pBitBuffer, eD2Quests::QUEST_TheTaintedSun, eD2QuestState::QUESTSTATE_RewardAwaits);
    if (BVar1 == 1) {
      return;
    }

    D2RoomStrc* pRoom = D2Common::Units::UNITS_GetRoom(pUnit);
    if (!pRoom) {
      return;
    }

    eD2LevelId eLevel = D2Common::DUNGEON::Dungeon::DRLGROOM_GetLevelIdFromRoom(pRoom);
    if (eLevel == eD2LevelId::LEVEL_None) {
      return;
    }

    eAct eActNo = D2Common::Drlg::GetActNoFromLevelNumber(eLevel);
    if (eActNo != eAct::ACT_II) {
      return;
    }

    /* SetQuestState(buf, A2Q3, 0xd=JustCompleted) - grant party member completion
                          */ D2Common::QuestRecord::SetQuestState(pBitBuffer, eD2Quests::QUEST_TheTaintedSun, eD2QuestState::QUESTSTATE_JustCompleted);
    /* SetQuestState(buf, A2Q3, 1=RewardAwaits) - party member's reward now pending
                          */ D2Common::QuestRecord::SetQuestState(pBitBuffer, eD2Quests::QUEST_TheTaintedSun, eD2QuestState::QUESTSTATE_RewardAwaits);
}

// 1.14d mac: 001e7c44
void __fastcall MONSTER_ScheduleEventOnGetHitOrDeath(::SGAMEDATA * pGame, D2UnitStrc * pUnit, uint32_t dwParam1, int32_t nParam2) {
    if (!(!pUnit || pUnit->eAnimMode.ePlayerMode == eD2PlayerAnimMode::Run || pUnit->eAnimMode.ePlayerMode == eD2MonsterAnimMode::Death)) {
      return;
    }

    GAME::Event::SetEvent(pGame, pUnit, 7, pGame->dwGameFrame + 2, 0, 0);
}

// 1.14d mac: 0026f2a6
void __fastcall SKILLSSOR_StatExpireCallback_ClearStateSetFlag(D2UnitStrc * pUnit, eD2States eState, D2StatListExStrc * pStatList) {
    D2Common::DATATBLS::ItemStats::SetState(pUnit, eState, 0);
    if (!pUnit) {
      return;
    }

    pUnit->eUnitFlags |= eD2UnitFlags::UNITFLAG_SKSRVDOFUNC;
}

void __fastcall SKILLSASS_StatExpireCallback_ClearState2(D2UnitStrc * pUnit, eD2States eState, D2StatListExStrc * pStatList) {
    D2Common::DATATBLS::ItemStats::SetState(pUnit, eState, 0);
}

} // namespace D2Game
