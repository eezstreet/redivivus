#include "Source/D2Game/Quests/Engine/QuestAdapter.h"
#include "Source/D2Game/Quests/Engine/QuestHost.h"
#include "Source/D2Game/Quests/QUESTS.h"
#include "Source/D2Game/D2Game.globals.h"
#include "Source/D2Common/Quests/Core/QuestDef.h"
#include "Source/D2Common/Quests/Core/QuestTypes.h"
#include "Source/D2Headers/d2_platform.h"
#include "Source/D2Game/Quests/QUESTS.inline.h"
#include "Source/D2Headers/d2_pool.h"

namespace D2Game::Quests::Adapter {

// The adapter belonging to a quest data; the quest ids are small, so a table indexed by them is enough.
static const D2QuestAdapterStrc* gapAdapters[64];

static const D2QuestAdapterStateStrc* FindState(const D2QuestAdapterStrc* pCfg, const D2QuestDefStrc* pDef, uint32_t dwState) {
    for (int32_t i = 0; i < D2QUESTADAPTER_MAX_STATES && pCfg->aStates[i].szState; i++) {
        if (D2Common::QuestDef::Hash(pCfg->aStates[i].szState) == dwState) {
            return &pCfg->aStates[i];
        }
    }
    return nullptr;
}

// What the NPC says when talked to: the line of the quest's current state.
static void __fastcall Callback_NpcActivate(D2QuestDataStrc* pQuestData, D2QuestArgStrc* pQuestArgs) {
    const D2QuestAdapterStrc* pCfg = gapAdapters[(int32_t)pQuestData->nQuestIdReal];
    const int32_t nTarget = !pQuestArgs->pTarget ? -1 : (int32_t)pQuestArgs->pTarget->nClassId;
    if (!pCfg || nTarget < 0 || (nTarget != pCfg->nNpc && nTarget != pCfg->nNpc2)) {
        return;
    }

    uint32_t dwState;
    const int32_t nStatus = Host::QUESTHOST_GetState(pQuestArgs->pGame, pQuestArgs->pPlayer, pCfg->szQuest, &dwState);
    int32_t nLine = -1;
    if (nStatus == QSTATUS_FINISHED) {
        nLine = nTarget == pCfg->nNpc ? pCfg->nDoneLine : -1;
    } else if (nStatus == QSTATUS_ACTIVE) {
        const D2QuestAdapterStateStrc* pState = FindState(pCfg, nullptr, dwState);
        nLine = pState && (nTarget == pCfg->nNpc || pState->bNpc2) ? pState->nLine : -1;
    } else {
        // not started: the first state's line, the offer, once the quests it follows are done
        nLine = nTarget == pCfg->nNpc && Host::QUESTHOST_CanStart(pQuestArgs->pGame, pQuestArgs->pPlayer, pCfg->szQuest) ? pCfg->aStates[0].nLine : -1;
    }
    if (nLine >= 0) {
        QUESTS::AddGossipMessageOnMonster(pQuestData, pQuestArgs->sQuestArgs.sNpcActivate.pTextControl, nTarget, nLine);
    }
}

void QUESTADAPTER_NpcActivate(D2QuestDataStrc* pQuestData, D2QuestArgStrc* pQuestArgs) {
    Callback_NpcActivate(pQuestData, pQuestArgs);
}

// The player picked a line of this NPC's dialog: whatever it did to the registry quest is already done (QUESTHOST_OnGossip),
// so show the NPC's dialog again in the new state.
static void __fastcall Callback_Gossip(D2QuestDataStrc* pQuestData, D2QuestArgStrc* pQuestArgs) {
    const D2QuestAdapterStrc* pCfg = gapAdapters[(int32_t)pQuestData->nQuestIdReal];
    if (pCfg && (pQuestArgs->sQuestArgs.sNpcMessage.nNPCNo == pCfg->nNpc || pQuestArgs->sQuestArgs.sNpcMessage.nNPCNo == pCfg->nNpc2) && pQuestArgs->pTarget) {
        QUESTS::QUEST_SendNpcGossipPacket(pQuestArgs->pGame, pQuestArgs->pPlayer, pQuestArgs->pTarget);
    }
}

// Whether the NPC shows the exclamation mark over its head for this player: it has something to say about the quest.
static bool __fastcall ActiveFilter(D2QuestDataStrc* pQuestData, int32_t nTargetClassId, D2UnitStrc* pUnit, D2BitBufferStrc*, D2UnitStrc*) {
    const D2QuestAdapterStrc* pCfg = gapAdapters[(int32_t)pQuestData->nQuestIdReal];
    if (!pCfg || nTargetClassId < 0 || (nTargetClassId != pCfg->nNpc && nTargetClassId != pCfg->nNpc2)) {
        return false;
    }

    uint32_t dwState;
    const int32_t nStatus = Host::QUESTHOST_GetState(pQuestData->pGame, pUnit, pCfg->szQuest, &dwState);
    if (nStatus == QSTATUS_FINISHED) {
        return false;
    }
    if (nStatus == QSTATUS_NOT_STARTED && !Host::QUESTHOST_CanStart(pQuestData->pGame, pUnit, pCfg->szQuest)) {
        return false;
    }
    const D2QuestAdapterStateStrc* pState = nStatus == QSTATUS_NOT_STARTED ? &pCfg->aStates[0] : FindState(pCfg, nullptr, dwState);
    return pState && pState->bIcon && (nTargetClassId == pCfg->nNpc || pState->bNpc2);
}

// The vanilla code chains quests (finishing one makes the next available); the registry quests do not wait for each other.
static bool __fastcall SequenceFilter(D2QuestDataStrc*) {
    return true;
}

void QUESTADAPTER_Init(D2QuestDataStrc* pQuestData, const D2QuestAdapterStrc* pCfg) {
    memset(&pQuestData->sStateFunctions, 0, sizeof(pQuestData->sStateFunctions));
    gapAdapters[pCfg->nQuestId] = pCfg;
    pQuestData->sStateFunctions.fpQuestStateHandler[0] = Callback_NpcActivate;
    pQuestData->sStateFunctions.fpQuestStateHandler[0xb] = Callback_Gossip;
    pQuestData->fpSequenceFilter = SequenceFilter;
    pQuestData->fpStatusFilter = 0;
    pQuestData->fpActiveFilter = ActiveFilter;
    pQuestData->pNpcMessages = pCfg->pMessages;
    pQuestData->nQuestIdReal = (eD2Quests)pCfg->nQuestId;
    pQuestData->bIsActive = '\x01';
    pQuestData->nInitNo = (uint8_t)pCfg->nInitNo;
    pQuestData->nStateFlag = 0;
}

} // namespace D2Game::Quests::Adapter
