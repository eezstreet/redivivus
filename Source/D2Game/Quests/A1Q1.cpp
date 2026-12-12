#include "Source/D2Game/Quests/A1Q1.h"
#include "Source/D2Game/Quests/Engine/QuestAdapter.h"
#include "Source/D2Game/Quests/Engine/QuestHost.h"
#include "Source/D2Game/Quests/Defs/QuestDefs.h"
#include "Source/D2Game/Monster/MonsterRegion.h"
#include "Source/D2Game/Unit/SUnit.h"
#include "Source/D2Game/D2Game.globals.h"
#include "Source/D2Headers/d2_platform.h"
#include "Source/D2Game/Quests/QUESTS.inline.h"
#include "Source/D2Headers/d2_pool.h"

static_assert(sizeof(void*) != 4 || sizeof(D2QuestDataA1Q1Strc) == 0x8c, "the A1Q1 quest data is 0x8c bytes");

namespace D2Game::Quests::QUESTS::A1Q1 {

// A1Q1 Den of Evil: the quest is the registry quest a1.den_of_evil (Defs/QuestDefs.cpp). What is left here is what only the
// game can see, the monsters of the Den, and the dialog lines of Akara.

// Sub-quest helper: grants the Den-of-Evil free-respec reward record (QUEST_Respec). Sets QUESTSTATE_JustCompleted and QUESTSTATE_RewardAwaits on the player's Respec quest record so Akara will offer the "reset stats/skills" dialog. The Respec quest is the nSubQuestId of Den of Evil (set in Q01_InitData) and rides along with quest completion.
// 1.14d mac: 00217633
void __fastcall RESPEC_GrantRespecReward(::SGAMEDATA * pGame, D2UnitStrc * pUnit) {
    D2UnitDataPlayerStrc* pPlayerData = D2Common::Units::GetPlayerData(pUnit);
    D2BitBufferStrc* pBitBuffer = pPlayerData->pQuestRecord[pGame->nDifficulty];
    /* SetQuestState Respec(0x29), JustCompleted(0xd) -- grant free-respec reward
                         record */ D2Common::QuestRecord::SetQuestState(pBitBuffer, eD2Quests::QUEST_Respec, eD2QuestState::QUESTSTATE_JustCompleted);
    /* SetQuestState Respec(0x29), RewardAwaits(0x1) -- Akara will offer the
                         stat/skill respec */ D2Common::QuestRecord::SetQuestState(pBitBuffer, eD2Quests::QUEST_Respec, eD2QuestState::QUESTSTATE_RewardAwaits);
}

// Sub-quest helper: closes out the Den-of-Evil free-respec (QUEST_Respec) after Akara grants it. Sets QUESTSTATE_Completed and clears QUESTSTATE_RewardAwaits on the player's Respec record. If the respec was not already finished in a previous game, it also marks the in-memory Respec quest record inactive (bIsActive=false) so it stops being offered, and logs "deactivated respec quest".
// @sourcefile d:\diablo2\Diablo2\Source\D2Game/Quests/a1q1.cpp
// 1.14d mac: 00217686
void __fastcall DeactivateRespecQuest(::SGAMEDATA * pGame, D2UnitStrc * pUnit) {
    D2UnitDataPlayerStrc* pPlayerData = D2Common::Units::GetPlayerData(pUnit);
    D2BitBufferStrc* pBitBuffer = pPlayerData->pQuestRecord[pGame->nDifficulty];
    D2Common::QuestRecord::SetQuestState(pBitBuffer, eD2Quests::QUEST_Respec, eD2QuestState::QUESTSTATE_Completed);
    D2Common::QuestRecord::UnsetQuestState(pBitBuffer, eD2Quests::QUEST_Respec, eD2QuestState::QUESTSTATE_RewardAwaits);
    BOOL bFinishedInPrev = D2Common::QuestRecord::GetQuestState(pBitBuffer, eD2Quests::QUEST_Respec, eD2QuestState::QUESTSTATE_FinishedInPreviousGame);
    if (bFinishedInPrev) {
      return;
    }

    D2QuestDataStrc* pRespecQuestData = GetQuestDataByQuestNoInternal(pGame, eD2QuestsInternal::QUESTINT_Respec);
    if (!pRespecQuestData) {
      Fog::Src::ErrorManager::ERROR_UnrecoverableInternalError_Halt("", Fog::Src::ErrorManager::GetInstructionPointer(), 0xe1);
      exit(-1);
    }

    pRespecQuestData->bIsActive = '\0';
    QUEST_DebugPrint(pGame, "deactivated respec quest", "d:\\diablo2\\Diablo2\\Source\\D2Game/Quests/a1q1.cpp", 0xe5);
}

// A1Q1 (Den of Evil) trivial accessor: returns the cached count of Den monsters still alive (pA1Q1->nDenMonstersLeftToKillCount). That counter is recomputed in Q01_Callback_08 as dwMonSpawnCount - dwMonKillCount and drives the "almost cleared" UI hint.
// 1.14d mac: 0021780f
uint32_t __fastcall GetDenMonstersLeftToKillCount(D2QuestDataStrc * pQuestData) {
    return pQuestData->pQuestSpecificData.pA1Q1->nDenMonstersLeftToKillCount;
}

// Counts the Den's monsters on every kill in it and tells the registry quest: how many are left once all of the Den's
// rooms have their monsters, and when the last one is dead.
// 1.14d mac: 00217c0b
void __fastcall Q01_Callback08_MonsterKilled(D2QuestDataStrc * pQuestData, D2QuestArgStrc * pQuestArgs) {
    if (pQuestData->bIsNotIntroduction == '\0') {
      return;
    }

    D2QuestDataA1Q1Strc* pQuestGUID = pQuestData->pQuestSpecificData.pA1Q1;
    D2MonsterRegionStrc* pMonsterRegion = Monster::MonsterRegion::ReturnMonsterRegionEntryForLevel(pQuestArgs->pGame->pMonsterRegion, eD2LevelId::LEVEL_DenOfEvil);
    if (!pMonsterRegion) {
      return;
    }

    pQuestGUID->nDenMonstersLeftToKillCount = pMonsterRegion->dwMonSpawnCount - pMonsterRegion->dwMonKillCount;
    const int32_t nPopulatedRooms = D2Common::DUNGEON::Dungeon::GetNumberOfPopulatedRoomsInLevel(pQuestArgs->pGame->pAct[static_cast<uint32_t>(D2Common::Drlg::GetActNoFromLevelNumber(eD2LevelId::LEVEL_DenOfEvil))], eD2LevelId::LEVEL_DenOfEvil);
    const int32_t nRooms = pMonsterRegion->nRoomsCount;
    // The count is only true once every room of the Den has its monsters; before that the monsters not yet spawned are not in
    // it, and it would read "5 left" after the first kills.
    if (nPopulatedRooms >= nRooms) {
      Host::QUESTHOST_OnCustom(pQuestArgs->pGame, pQuestArgs->pPlayer, QCUSTOM_DEN_REMAINING, (int32_t)pQuestGUID->nDenMonstersLeftToKillCount);
    }

    if (nPopulatedRooms <= nRooms && pMonsterRegion->dwMonKillCount == pMonsterRegion->dwMonSpawnCount) {
      pQuestGUID->bQuestCompleted = true;
      pQuestData->nStateFlag = 4;  // QUESTS.cpp tells a joining client the Den is clear
      pQuestData->sStateFunctions.fpQuestStateHandler[8] = (QUESTCALLBACKFN)0x0;
      Host::QUESTHOST_OnCustom(pQuestArgs->pGame, pQuestArgs->pPlayer, QCUSTOM_DEN_CLEARED, 0);
      NotifyPlayersAboutEvent(pQuestData->pGame, 0);
    }
}

static D2QuestAdapterStrc gsAdapter = {
    "a1.den_of_evil", 1 /* QUEST_DenOfEvil */, 4, 0x94 /* Akara */, -1, nullptr, 4,
    {
        { "start", 0, 0, 1 },
        { "hunting", 1 },
        { "clearing", 2 },
        { "report", 3, 0, 1 },
        { nullptr, -1 }
    }
};

// 1.14d mac: 002178b1
void __fastcall Q01_InitData(D2QuestDataStrc * pQuestData) {
    D2QuestAdapterStrc* pCfg = (D2QuestAdapterStrc*)&gsAdapter;
    pCfg->pMessages = A1Q1::aNpcGossipData;
    Adapter::QUESTADAPTER_Init(pQuestData, pCfg);
    pQuestData->sStateFunctions.fpQuestStateHandler[8] = Q01_Callback08_MonsterKilled;
    pQuestData->nStateFlag = 1;
    pQuestData->nSubQuestId = eD2Quests::QUEST_Respec;
    D2QuestDataA1Q1Strc* pQuestSpecificData = (D2QuestDataA1Q1Strc*)D2_ALLOC_POOL_AT(pQuestData->pGame->pMemoryPool, sizeof(D2QuestDataA1Q1Strc), "d:\\diablo2\\Diablo2\\Source\\D2Game/Quests/a1q1.cpp", 0x2ee);
    memset(pQuestSpecificData, 0, sizeof(D2QuestDataA1Q1Strc));
    pQuestData->pQuestSpecificData.pA1Q1 = pQuestSpecificData;
    QUESTGUID_SetPlayerCountToZero(&pQuestSpecificData->sQuestGUID);
}

} // namespace D2Game::Quests::QUESTS::A1Q1
