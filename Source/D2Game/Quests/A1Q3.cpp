#include "Source/D2Game/Quests/A1Q3.h"
#include "Source/D2Game/Quests/Engine/QuestAdapter.h"
#include "Source/D2Game/Quests/Engine/QuestHost.h"
#include "Source/D2Game/Quests/Defs/QuestDefs.h"
#include "Source/D2Game/Items/Items/Drop.h"
#include "Source/D2Game/Unit/SUnit.h"
#include "Source/D2Game/D2Game.globals.h"
#include "Source/D2Headers/d2_platform.h"
#include "Source/D2Game/Quests/QUESTS.inline.h"
#include "Source/D2Headers/d2_pool.h"

namespace D2Game::Quests::QUESTS::A1Q3 {

// A1Q3 Tools of the Trade: the quest is the registry quest a1.tools_of_the_trade (Defs/QuestDefs.cpp). What is left is
// the Horadric Malus the player picks up in the Barracks, and the dialog lines of Charsi.

// Called when Charsi has imbued the item: the reward is used up and the quest is finished.
// 1.14d mac: 00218fbe
void __fastcall DeactivateToolsOfTrade(::SGAMEDATA * pGame, D2UnitStrc * pUnit) {
    Host::QUESTHOST_OnCustom(pGame, pUnit, QCUSTOM_TOOLS_IMBUED, 0);
}

// The Malus on the Barracks' floor. It drops the quest item for a player who is level 8 or more and does not have the Malus
// already, and has not finished the quest.
// 1.14d mac: 00219094
BOOL __fastcall OBJOP_A1Q3_UseMalus(D2ObjectOperateFnArg * pOperation) {
    D2UnitStrc* pPlayer = pOperation->pAttacker;
    if (!pPlayer || pPlayer->eUnitType != eD2UnitType::UNIT_PLAYER || !pOperation->sArg.pVictim) {
      return 0;
    }

    ::SGAMEDATA* pGame = pOperation->sArg.pGame;
    D2BitBufferStrc* pBitBuffer = D2Common::Units::GetPlayerData(pPlayer)->pQuestRecord[pGame->nDifficulty];
    if (D2Common::QuestRecord::GetQuestState(pBitBuffer, eD2Quests::QUEST_ToolsOfTheTrade, eD2QuestState::QUESTSTATE_Completed)
        || D2Common::QuestRecord::GetQuestState(pBitBuffer, eD2Quests::QUEST_ToolsOfTheTrade, eD2QuestState::QUESTSTATE_RewardAwaits)
        || ITEMS::Items::Drop::HasQuestItem(pGame, pPlayer, 0x206d6468)) {
      return 0;
    }

    if (D2Common::Stats::StatsEx::SERVER_GetUnitStat(pPlayer, eD2UnitStat::UNITSTAT_level, 0) < 8) {
      UNIT::SUnit::SetupUpdateEvent_AttachEventSound(pPlayer, 0x13, pPlayer);
      return 0;
    }

    int32_t aDummy[4] = {};
    pOperation->sArg.pVictim->dwDropItemCode = 0x206d6468;
    if (ITEMS::Items::Drop::ITEM_RewardItemToDrop(pGame, pOperation->sArg.pVictim, eD2ItemQuality::QUALITY_NORMAL, aDummy, nullptr, -1, 0)) {
      D2Common::Units::ChangeAnimMode(pOperation->sArg.pVictim, 2);
    }

    return 0;
}

static D2QuestAdapterStrc gsAdapter = {
    "a1.tools_of_the_trade", 3 /* QUEST_ToolsOfTheTrade */, 5, 0x9a /* Charsi */, -1, nullptr, -1,
    {
        { "start", 0, 0, 1 },
        { "hunting", 1 },
        { "carrying", 3, 0, 1 },
        { nullptr, -1 }
    }
};

// 1.14d mac: 00219690
void __fastcall Q03_InitData(D2QuestDataStrc * pQuestData) {
    D2QuestAdapterStrc* pCfg = (D2QuestAdapterStrc*)&gsAdapter;
    pCfg->pMessages = A1Q3::aNpcGossipData;
    Adapter::QUESTADAPTER_Init(pQuestData, pCfg);
}

} // namespace D2Game::Quests::QUESTS::A1Q3
