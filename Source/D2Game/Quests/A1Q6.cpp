#include "Source/D2Game/Quests/A1Q6.h"
#include "Source/D2Game/Game/Clients.h"
#include "Source/D2Game/Items/Items/Drop.h"
#include "Source/D2Game/Quests/A1Q5.h"
#include "Source/D2Game/Quests/Engine/QuestAdapter.h"
#include "Source/D2Game/Skills/SkillsServer.h"
#include "Source/D2Game/Unit/Party.h"
#include "Source/D2Game/Unit/SUnit.h"
#include "Source/D2Game/D2Game.globals.h"
#include "Source/D2Headers/d2_platform.h"
#include "Source/D2Game/Quests/QUESTS.inline.h"
#include "Source/D2Headers/d2_pool.h"

static_assert(sizeof(void*) != 4 || sizeof(::D2QuestDataA1Q6Strc) == 0x198, "D2_NEW_AT(D2QuestDataA1Q6Strc): the 32-bit layout must be the 0x198 bytes 1.14d allocates");

#ifndef RECON_FPTD_fpExecuteOnUnitFunction
#define RECON_FPTD_fpExecuteOnUnitFunction
typedef BOOL (__fastcall *fpExecuteOnUnitFunction)(::SGAMEDATA * pGame, D2UnitStrc * pUnit, void * pArg);
#endif

namespace D2Game::Quests::QUESTS::A1Q6 {

// A1Q6 Sisters to the Slaughter: the quest is the registry quest a1.sisters_to_the_slaughter (Defs/QuestDefs.cpp). What is
// left is what only the game can do: Andariel's drops and the portal back to the camp, and the Countess's chests.

// A1Q6 object init-fn 47. Registers this object's GUID into the A1Q6 quest-specific GUID list (dedup, max 8 entries), bumps the count, runs A1Q5 Countess death-effect, then fires game event 7 (delayed +10 frames) if the recorded flags warrant it. List/event bookkeeping; no GetQuestState/SetQuestState.
// 1.14d mac: 0021f2ac
void __fastcall Objects_InitFn47_CountessChest(D2ObjectInitFnArg * pInitArg) {
    D2QuestDataStrc* pQuestData = GetQuestDataByQuestNoInternal(pInitArg->pGame, eD2QuestsInternal::QUESTINT_ForgottenTower);
    if (!pQuestData) {
      return;
    }

    D2QuestDataA1Q5Strc* pQuestSpecific = pQuestData->pQuestSpecificData.pA1Q5;
    int nObjectGUID = !pInitArg->pObject ? -1 : pInitArg->pObject->nUnitGUID;
    for (int i = 0; i < pQuestSpecific->nCountessChestCount; ++i) {
      if (pQuestSpecific->nCountessChestGUID_0[i] == nObjectGUID) {
        return;
      }
    }

    if (pQuestSpecific->nCountessChestCount < 8) {
      pQuestSpecific->nCountessChestGUID_0[pQuestSpecific->nCountessChestCount] = nObjectGUID;
      ++pQuestSpecific->nCountessChestCount;
    }

    A1Q5::Q05_SpawnCountessDeathEffect(pQuestData, pQuestSpecific);
    if (pQuestSpecific->bRewardDistributed && !pQuestSpecific->bDeathEffectPlayed) {
      GAME::Event::SetEvent(pQuestData->pGame, pInitArg->pObject, 7, pQuestData->pGame->dwGameFrame + 10, 0, 0);
    }
}

// A1Q6 per-player callback: if player is in Catacombs Level 4, spawns a return Town Portal (SERVER_SpawnPortal -> Rogue Encampment) at their coords. Fired from the death timer at tick 10. No quest-state access.
// 1.14d mac: 00220a7c
BOOL __fastcall Q06_SpawnReturnPortal(::SGAMEDATA * pGame, D2UnitStrc * pUnit, void * pArg) {
    D2RoomStrc* pRoom = D2Common::Units::UNITS_GetRoom(pUnit);
    if (!pRoom) {
      return 0;
    }

    eD2LevelId eLevelId = D2Common::DUNGEON::Dungeon::DRLGROOM_GetLevelIdFromRoom(pRoom);
    if (eLevelId == eD2LevelId::LEVEL_CatacombsLevel4) {
      POINT ptPlayerCoords;
      D2Common::Units::GetCoords(pUnit, &ptPlayerCoords);
      SKILLS::SkillsServer::SERVER_SpawnPortal(pGame, pUnit, pRoom, ptPlayerCoords.x, ptPlayerCoords.y, eD2LevelId::LEVEL_RogueEncampment, nullptr, 0x3b, 0);
      return 1;
    }

    return 0;
}

// The portal waits a few ticks after Andariel dies.
// 1.14d mac: 002208ed
uint8_t __fastcall Q06_TimerSpawnPortalAndNotify(::SGAMEDATA * pGame, D2QuestDataStrc * pQuestData) {
    D2QuestDataA1Q6Strc* pDVar1 = pQuestData->pQuestSpecificData.pA1Q6;
    pDVar1->nDeathEventCounter++;
    if (pDVar1->nDeathEventCounter == 10) {
      UNIT::SUnit::IteratePlayerOrMonsterUnits(pGame, 0, UNIT::SUnit::FindUnitFromTable(pGame, eD2UnitType::UNIT_MONSTER, pDVar1->nAndarielGUID), (::fpExecuteOnUnitFunction)Q06_SpawnReturnPortal);
      return '\0';
    }
    if (pDVar1->nDeathEventCounter == 0xc) {
      return '\x01';
    }

    return '\0';
}

// Andariel dies: she drops the gems of the reward, and the portal back to the camp follows. Who gets credit for the quest is
// the registry's business.
// 1.14d mac: 0021f969
void __fastcall Q06_Callback08_MonsterKilled(D2QuestDataStrc * pQuestData, D2QuestArgStrc * pQuestArgs) {
    static uint32_t gaGemsA[7] = { 0x20766367, 0x20726367, 0x20626367, 0x20796367, 0x20676367, 0x20776367, 0x20636b73 };
    static uint32_t gaGemsB[7] = { 0x20767367, 0x20727367, 0x20627367, 0x20797367, 0x20677367, 0x20777367, 0x20756b73 };
    D2QuestDataA1Q6Strc* pQuestSpecific = pQuestData->pQuestSpecificData.pA1Q6;
    pQuestData->sStateFunctions.fpQuestStateHandler[8] = (QUESTCALLBACKFN)0x0;
    if (pQuestData->bIsNotIntroduction != '\0' && pQuestArgs->pTarget) {
      int32_t nDropped;
      for (int32_t i = 0; i < 3; i++) {
        D2SeedStrc* pQuestSeed = GetQuestControlSeed(pQuestData->pGame);
        const uint32_t dwRoll = D2_SeedRoll(pQuestSeed);
        pQuestArgs->pTarget->dwDropItemCode = i < 2 ? gaGemsA[dwRoll % 7] : gaGemsB[dwRoll % 7];
        ITEMS::Items::Drop::ITEM_RewardItemToDrop(pQuestData->pGame, pQuestArgs->pTarget, eD2ItemQuality::QUALITY_NORMAL, &nDropped, nullptr, -1, 0);
      }
      pQuestArgs->pTarget->dwDropItemCode = 0;
    }

    pQuestSpecific->nAndarielGUID = !pQuestArgs->pTarget ? -1 : pQuestArgs->pTarget->nUnitGUID;
    pQuestSpecific->nDeathEventCounter = 1;
    if (pQuestData->bIsNotIntroduction != '\0') {
      AddQuestTimer(pQuestData, Q06_TimerSpawnPortalAndNotify, 1);
    }
    pQuestSpecific->bAndarielKilled = true;
}

// 1.14d mac: 0021f603
void __fastcall Q06_InitData(D2QuestDataStrc * pQuestData) {
    static D2QuestAdapterStrc sAdapter = {
        "a1.sisters_to_the_slaughter", 6 /* QUEST_SistersToTheSlaughter */, 4, 0x109 /* Cain */, -1, nullptr, -1,
        { { "start", 0, 0, 1 }, { "hunting", 1 }, { "lair", 2 }, { "report", 3, 1, 1 }, { nullptr, -1 } }
    };
    D2QuestAdapterStrc* pCfg = (D2QuestAdapterStrc*)&sAdapter;
    pCfg->pMessages = A1Q6::aNpcGossipData;
    pCfg->nNpc2 = 0x9b;  // Warriv, who takes the player east
    Adapter::QUESTADAPTER_Init(pQuestData, pCfg);
    pQuestData->sStateFunctions.fpQuestStateHandler[8] = Q06_Callback08_MonsterKilled;
    D2QuestDataA1Q6Strc* pQuestSpecificData = D2_NEW_POOL_AT(pQuestData->pGame->pMemoryPool, D2QuestDataA1Q6Strc, "d:\\diablo2\\Diablo2\\Source\\D2Game/Quests/a1q6.cpp", 0x345);
    pQuestData->pQuestSpecificData.pA1Q6 = pQuestSpecificData;
    memset(pQuestSpecificData, 0, sizeof(*pQuestSpecificData));
    QUESTGUID_SetPlayerCountToZero(&pQuestSpecificData->sQuestGUIDCain);
    QUESTGUID_SetPlayerCountToZero(&pQuestSpecificData->sQuestGUIDAkara);
    QUESTGUID_SetPlayerCountToZero(&pQuestSpecificData->sQuestGUIDKashya);
}

} // namespace D2Game::Quests::QUESTS::A1Q6
