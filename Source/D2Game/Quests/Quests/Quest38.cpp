#include "Source/D2Game/Quests/Quests/Quest38.h"
#include "Source/D2Common/D2UnitStrc.h"
#include "Source/D2Game/D2QuestDataStrc.h"
#include "Source/D2Game/Player/PlayerIntro.h"
#include "Source/D2Game/Quests/QUESTS.h"
#include "Source/D2Game/D2Game.globals.h"
#include "Source/D2Headers/d2_platform.h"

namespace D2Game::Quests::QUESTS::Quest38 {

// Quest 38 (Duriel quest, Act 2) NPC dialogue callback. Checks whether a spoken NPC message index matches a known "first-time spoken" message for each Act 2 NPC (Warriv, Drognan, Fara, Greiz, Elzix, Geglash, Lysander, Meshif). If it does, calls PLAYER_SetSpokenWithNPC to record that the player has heard this NPC's intro, driving quest-info updates and conversation-state tracking.
// 1.14d mac: 00221adf
void __fastcall Q38_Callback11_ScrollMessage(D2QuestDataStrc * pQuestData, D2QuestArgStrc * pQuestArgs) {
    eD2MonsterClassId nMonStatsId = static_cast<eD2MonsterClassId>(pQuestArgs->sQuestArgs.sLevelChange.nOldLevel);
    uint16_t wMessageIndex = pQuestArgs->sQuestArgs.sNpcMessage.nMessageIndex;
    switch (nMonStatsId) {
      case eD2MonsterClassId::MonsterUnitElzix:
        if (wMessageIndex == 0xcc || wMessageIndex == 0xcb) {
          PLAYER::PlayerIntro::PLAYER_SetSpokenWithNPC(pQuestArgs->pPlayer, pQuestArgs->pGame, static_cast<int32_t>(nMonStatsId));
        }
        break;
      case eD2MonsterClassId::MonsterUnitGeglash:
        if (wMessageIndex == 0xe7 || wMessageIndex == 0xe6) {
          PLAYER::PlayerIntro::PLAYER_SetSpokenWithNPC(pQuestArgs->pPlayer, pQuestArgs->pGame, static_cast<int32_t>(nMonStatsId));
        }
        break;
      case eD2MonsterClassId::MonsterUnitMeshif:
        if (wMessageIndex == 0xf2 || wMessageIndex == 0xf1) {
          PLAYER::PlayerIntro::PLAYER_SetSpokenWithNPC(pQuestArgs->pPlayer, pQuestArgs->pGame, static_cast<int32_t>(nMonStatsId));
        }
        break;
      case eD2MonsterClassId::MonsterUnitFara:
        if (wMessageIndex == 0x108 || wMessageIndex == 0x107) {
          PLAYER::PlayerIntro::PLAYER_SetSpokenWithNPC(pQuestArgs->pPlayer, pQuestArgs->pGame, static_cast<int32_t>(nMonStatsId));
        }
        break;
      case eD2MonsterClassId::MonsterUnitDrognan:
        if (wMessageIndex == 0x11e || wMessageIndex == 0x11d) {
          PLAYER::PlayerIntro::PLAYER_SetSpokenWithNPC(pQuestArgs->pPlayer, pQuestArgs->pGame, static_cast<int32_t>(nMonStatsId));
        }
        break;
      case eD2MonsterClassId::MonsterUnitGreiz:
        if (wMessageIndex == 0xbe) {
          PLAYER::PlayerIntro::PLAYER_SetSpokenWithNPC(pQuestArgs->pPlayer, pQuestArgs->pGame, static_cast<int32_t>(nMonStatsId));
        }
        break;
      case eD2MonsterClassId::MonsterUnitWarrivAct2:
        if (wMessageIndex == 0xd7) {
          PLAYER::PlayerIntro::PLAYER_SetSpokenWithNPC(pQuestArgs->pPlayer, pQuestArgs->pGame, static_cast<int32_t>(nMonStatsId));
        }
        break;
      case eD2MonsterClassId::MonsterUnitLysander:
        if (wMessageIndex == 0x112) {
          PLAYER::PlayerIntro::PLAYER_SetSpokenWithNPC(pQuestArgs->pPlayer, pQuestArgs->pGame, static_cast<int32_t>(nMonStatsId));
        }
        break;
    }
}

// A2Q5 "Sisters to the Slaughter" (or equivalent Act II quest) gossip callback (index 0): maps Act II NPC class IDs (Warriv, Greiz, Lysander, Drognan, Fara, Elzix, Geglash, Meshif) to expected player classes. If the player has not yet spoken with the NPC (PLAYER_CheckIfSpokenWithNPC), queues a class-matched (flag=1) or generic (flag=0) gossip message via AddGossipMessageOnMonster. Mirrors the Q37 pattern for Act II NPCs.
// 1.14d mac: 00221c94
void __fastcall Q38_Callback00_NpcActivate(D2QuestDataStrc * pQuestData, D2QuestArgStrc * pQuestArgs) {
    eD2MonsterClassId nMonStatsId;
    int nPlayerClassId;
    if (!pQuestArgs->pTarget) {
      nMonStatsId = static_cast<eD2MonsterClassId>(-1);
    } else {
      nMonStatsId = pQuestArgs->pTarget->nClassId.eMonsterClass;
    }

    D2UnitStrc* pUnit = pQuestArgs->pPlayer;
    if (!pUnit) {
      nPlayerClassId = -1;
    } else {
      nPlayerClassId = pUnit->nClassId;
    }

    int nExpectedPlayerClass = 7;
    switch (nMonStatsId) {
      case eD2MonsterClassId::MonsterUnitWarrivAct2:

      case eD2MonsterClassId::MonsterUnitGreiz:

      case eD2MonsterClassId::MonsterUnitLysander:
        break;
      default:
        return;
      case eD2MonsterClassId::MonsterUnitElzix:
        nExpectedPlayerClass = 2;
      break;
      case eD2MonsterClassId::MonsterUnitGeglash:
        nExpectedPlayerClass = 4;
      break;
      case eD2MonsterClassId::MonsterUnitMeshif:
        nExpectedPlayerClass = 0;
      break;
      case eD2MonsterClassId::MonsterUnitFara:
        nExpectedPlayerClass = 3;
      break;
      case eD2MonsterClassId::MonsterUnitDrognan:
        nExpectedPlayerClass = 1;
      break;
    }

    BOOL bSpoken = PLAYER::PlayerIntro::PLAYER_CheckIfSpokenWithNPC(pUnit, pQuestArgs->pGame, static_cast<int32_t>(nMonStatsId));
    if (bSpoken) {
      return;
    }
    if (nPlayerClassId == nExpectedPlayerClass) {
      AddGossipMessageOnMonster(pQuestData, pQuestArgs->sQuestArgs.sNpcActivate.pTextControl, static_cast<int32_t>(nMonStatsId), 1);
      return;
    }

    AddGossipMessageOnMonster(pQuestData, pQuestArgs->sQuestArgs.sNpcActivate.pTextControl, static_cast<int32_t>(nMonStatsId), 0);
}

// 1.14d mac: 00221da0
bool __fastcall Q38_StatusFilter(D2QuestDataStrc * pQuestData, D2UnitStrc * pUnit, D2BitBufferStrc * pBitBuffer, D2BitBufferStrc * pBitBufferEx, BYTE * pbyStatusCode) {
    *pbyStatusCode = '\0';
    return false;
}

// 1.14d mac: 00221dad
bool __fastcall Q38_ActiveFilter(D2QuestDataStrc * pQuestData, int32_t nTargetClassId, D2UnitStrc * pUnit, D2BitBufferStrc * pBitBuffer, D2UnitStrc * pUnitEx) {
    return false;
}

// InitData for quest slot 38, an act-intro "ActIntroduced" pseudo-quest (nQuestIdReal=QUEST_ActIntroduced). Zeroes the 0x3c state-handler table, installs state-0 handler Q38_Callback_00 (NPC gossip while pending) and state-0xb handler Q38_Callback_11 (dialog complete), points pNpcMessages at aNpcGossipData, marks the slot active, and wires Q38_StatusFilter/Q38_ActiveFilter. Not a journaled player quest.
// 1.14d mac: 00221a58
void __fastcall Q38_InitData(D2QuestDataStrc * pQuestData) {
    memset(&pQuestData->sStateFunctions, 0, sizeof(pQuestData->sStateFunctions));
    pQuestData->sStateFunctions.fpQuestStateHandler[0] = Q38_Callback00_NpcActivate;
    pQuestData->sStateFunctions.fpQuestStateHandler[0xb] = Q38_Callback11_ScrollMessage;
    pQuestData->pNpcMessages = Quest38::aNpcGossipData;
    pQuestData->bIsActive = '\x01';
    pQuestData->nStateFlag = 0;
    pQuestData->nStateFlagPrev = 0;
    pQuestData->pQuestSpecificData.pA1Q1 = 0;
    pQuestData->nQuestIdReal = eD2Quests::QUEST_ActIntroduced;
    pQuestData->fpStatusFilter = Q38_StatusFilter;
    pQuestData->fpActiveFilter = Q38_ActiveFilter;
}

} // namespace D2Game::Quests::QUESTS::Quest38
