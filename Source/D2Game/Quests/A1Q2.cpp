#include "Source/D2Game/Quests/A1Q2.h"
#include "Source/D2Game/Quests/Engine/QuestAdapter.h"
#include "Source/D2Game/D2Game.globals.h"
#include "Source/D2Headers/d2_platform.h"
#include "Source/D2Game/Quests/QUESTS.inline.h"

namespace D2Game::Quests::QUESTS::A1Q2 {

// A1Q2 Sisters' Burial Grounds: all of the quest is the registry quest a1.sisters_burial_grounds (Defs/QuestDefs.cpp).
// What is left is what the NPC dialog code needs from a quest: Kashya's lines per state, and when she shows the icon.

// Returns whether the quest is at or past the "boss dead" stage. Only the Den of Evil data is passed in, by QUESTS.cpp.
// 1.14d mac: 00218472
bool __fastcall QuestDataBool(D2QuestDataStrc * pQuestData) {
    if (pQuestData->bIsNotIntroduction != '\0' && pQuestData->nStateFlag >= 4) {
      return true;
    }

    return false;
}

static D2QuestAdapterStrc gsAdapter = {
    "a1.sisters_burial_grounds", 2 /* QUEST_SistersBurialGrounds */, 4, 0x96 /* Kashya */, -1, nullptr, 4,
    {
        { "start", 0, 0, 1 },
        { "hunting", 1 },
        { "slaying", 2 },
        { "report", 3, 0, 1 },
        { nullptr, -1 }
    }
};

// 1.14d mac: 002185cb
void __fastcall Q02_InitData(D2QuestDataStrc * pQuestData) {
    D2QuestAdapterStrc* pCfg = (D2QuestAdapterStrc*)&gsAdapter;
    pCfg->pMessages = A1Q2::aNpcGossipData;
    Adapter::QUESTADAPTER_Init(pQuestData, pCfg);
}

} // namespace D2Game::Quests::QUESTS::A1Q2
