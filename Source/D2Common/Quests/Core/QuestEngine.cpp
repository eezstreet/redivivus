#include "Source/D2Common/Quests/Core/QuestEngine.h"

#include <string.h>
#include <stdlib.h>

#include "Source/D2Common/Quests/Core/QuestDef.h"
#include "Source/D2Common/Quests/Core/QuestStore.h"

using namespace D2Common::QuestDef;
using namespace D2Common::QuestStore;

namespace D2Common::QuestEngine {

#define D2QUEST_MAX_DEPTH 16   // a quest that sends itself round in a loop stops here

static int32_t gnQuestEngineDepth = 0;

static void BuildCtx(D2QuestCtxStrc* pCtx, const D2QuestHostStrc* pHost, uint32_t dwPlayer, const D2QuestDefStrc* pDef, D2QuestRecordStrc* pRec, const D2QuestEventStrc* pEvent) {
    pCtx->pHost = pHost;
    pCtx->dwPlayer = dwPlayer;
    memset(&pCtx->sInfo, 0, sizeof(pCtx->sInfo));
    pHost->fpInfo(pHost->pUser, dwPlayer, &pCtx->sInfo);
    pCtx->pDef = pDef;
    pCtx->pRec = pRec;
    pCtx->pEvent = pEvent;
}

static D2QuestRecordLogStrc* GetLog(const D2QuestHostStrc* pHost, uint32_t dwPlayer, int32_t nDifficulty) {
    D2QuestStoreStrc* pStore = pHost->fpStore(pHost->pUser, dwPlayer);
    if (!pStore) {
        return 0;
    }
    return &pStore->aLogs[nDifficulty < 0 || nDifficulty >= D2QUEST_DIFFICULTIES ? 0 : nDifficulty];
}

static int32_t PredPasses(const D2QuestPredStrc* pPred, const D2QuestCtxStrc* pCtx) {
    return !pPred->fpFunc || pPred->fpFunc(pCtx, pPred->nArg, pPred->szArg);
}

static void RunActions(const D2QuestActionStrc* aActions, int32_t nNum, D2QuestCtxStrc* pCtx) {
    for (int32_t i = 0; i < nNum; i++) {
        if (aActions[i].fpFunc) {
            aActions[i].fpFunc(pCtx, aActions[i].nArg, aActions[i].szArg);
        }
    }
}

static void Notify(D2QuestCtxStrc* pCtx, int32_t eKind, uint32_t dwFrom, uint32_t dwTo, int32_t nOutcome) {
    D2QuestChangeStrc sChange;
    sChange.eKind = eKind;
    sChange.dwQuest = pCtx->pDef->dwId;
    sChange.dwFrom = dwFrom;
    sChange.dwTo = dwTo;
    sChange.nOutcome = nOutcome;
    pCtx->pHost->fpOnChanged(pCtx->pHost->pUser, pCtx->dwPlayer, &sChange);
}

static void CheckObjectivesDone(D2QuestCtxStrc* pCtx, D2QuestRecordStrc* pRec, const D2QuestStateStrc* pState);

// Puts the record into pState: counters reset, finish bookkeeping, OnEnter actions, the host told.
static void EnterState(D2QuestCtxStrc* pCtx, D2QuestRecordStrc* pRec, const D2QuestStateStrc* pState) {
    if (gnQuestEngineDepth >= D2QUEST_MAX_DEPTH) {
        return;
    }
    gnQuestEngineDepth++;
    const D2QuestDefStrc* pDef = pCtx->pDef;
    const uint32_t dwFrom = pRec->dwState;
    const int32_t bWasNotStarted = dwFrom == pDef->aStates[0].dwId;
    pCtx->pRec = pRec;
    pRec->dwState = pState->dwId;
    pRec->nNumCounters = (uint8_t)pState->nNumObjectives;
    memset(pRec->aCounters, 0, sizeof(pRec->aCounters));
    pRec->bAcknowledged = 0;
    int32_t eKind = bWasNotStarted ? QCHANGE_STARTED : QCHANGE_ADVANCED;
    if (bWasNotStarted) {
        pRec->dwStarted = pCtx->pHost->fpNow(pCtx->pHost->pUser);
    }
    if (pState->bFinished) {
        pRec->nOutcome = (uint8_t)pState->nOutcome;
        pRec->dwFinished = pCtx->pHost->fpNow(pCtx->pHost->pUser);
        eKind = QCHANGE_FINISHED;
    }
    RunActions(pState->aOnEnter, pState->nNumOnEnter, pCtx);
    Notify(pCtx, eKind, dwFrom, pState->dwId, pState->nOutcome);
    CheckObjectivesDone(pCtx, pRec, pState);
    gnQuestEngineDepth--;
}

// When every non-side objective of the state is complete, follow its OnObjectivesDone.
static void CheckObjectivesDone(D2QuestCtxStrc* pCtx, D2QuestRecordStrc* pRec, const D2QuestStateStrc* pState) {
    if (!pState->szDoneTo || pRec->dwState != pState->dwId) {
        return;
    }
    for (int32_t i = 0; i < pState->nNumObjectives; i++) {
        if (!pState->aObjectives[i].bSide && pRec->aCounters[i] < pState->aObjectives[i].nTarget) {
            return;
        }
    }
    const D2QuestStateStrc* pNext = QUESTDEF_FindState(pCtx->pDef, pState->dwDoneTo);
    if (pNext) {
        RunActions(pState->aDoneActions, pState->nNumDoneActions, pCtx);
        EnterState(pCtx, pRec, pNext);
    }
}

int32_t QUESTENGINE_RequirementsMet(const D2QuestHostStrc* pHost, uint32_t dwPlayer, const D2QuestDefStrc* pDef) {
    D2QuestCtxStrc sCtx;
    BuildCtx(&sCtx, pHost, dwPlayer, pDef, 0, 0);
    if (!(pDef->nDifficultyMask & (1 << sCtx.sInfo.nDifficulty))) {
        return 0;
    }
    for (int32_t i = 0; i < pDef->nNumRequirements; i++) {
        if (!PredPasses(&pDef->aRequirements[i], &sCtx)) {
            return 0;
        }
    }
    return 1;
}

int32_t QUESTENGINE_GetStatus(const D2QuestHostStrc* pHost, uint32_t dwPlayer, const D2QuestDefStrc* pDef) {
    D2QuestPlayerInfoStrc sInfo;
    memset(&sInfo, 0, sizeof(sInfo));
    pHost->fpInfo(pHost->pUser, dwPlayer, &sInfo);
    D2QuestRecordLogStrc* pLog = GetLog(pHost, dwPlayer, sInfo.nDifficulty);
    D2QuestRecordStrc* pRec = pLog ? QUESTSTORE_Find(pLog, pDef->dwId) : 0;
    if (!pRec || pRec->dwState == pDef->aStates[0].dwId) {
        return QSTATUS_NOT_STARTED;
    }
    const D2QuestStateStrc* pState = QUESTDEF_FindState(pDef, pRec->dwState);
    if (!pState) {
        return QSTATUS_NOT_STARTED;
    }
    return pState->bFinished ? QSTATUS_FINISHED : QSTATUS_ACTIVE;
}

const D2QuestStateStrc* QUESTENGINE_DialogState(const D2QuestHostStrc* pHost, uint32_t dwPlayer, const D2QuestDefStrc* pDef) {
    D2QuestPlayerInfoStrc sInfo;
    memset(&sInfo, 0, sizeof(sInfo));
    pHost->fpInfo(pHost->pUser, dwPlayer, &sInfo);
    if (!(pDef->nDifficultyMask & (1 << sInfo.nDifficulty))) {
        return 0;
    }
    D2QuestRecordLogStrc* pLog = GetLog(pHost, dwPlayer, sInfo.nDifficulty);
    D2QuestRecordStrc* pRec = pLog ? QUESTSTORE_Find(pLog, pDef->dwId) : 0;
    if (!pRec || pRec->dwState == pDef->aStates[0].dwId) {
        return QUESTENGINE_RequirementsMet(pHost, dwPlayer, pDef) ? &pDef->aStates[0] : 0;
    }
    return QUESTDEF_FindState(pDef, pRec->dwState);
}

static int32_t EventMatches(int32_t nWantType, int32_t nWantA, int32_t nWantB, const D2QuestEventStrc* pEvent) {
    return nWantType == pEvent->nType
        && (nWantA == D2QUEST_ANY || nWantA == pEvent->nA)
        && (nWantB == D2QUEST_ANY || nWantB == pEvent->nB);
}

// One quest, one player, one event.
static void Process(const D2QuestHostStrc* pHost, uint32_t dwPlayer, const D2QuestDefStrc* pDef, const D2QuestEventStrc* pEvent) {
    D2QuestCtxStrc sCtx;
    BuildCtx(&sCtx, pHost, dwPlayer, pDef, 0, pEvent);
    if (!(pDef->nDifficultyMask & (1 << sCtx.sInfo.nDifficulty))) {
        return;
    }
    D2QuestRecordLogStrc* pLog = GetLog(pHost, dwPlayer, sCtx.sInfo.nDifficulty);
    if (!pLog) {
        return;
    }
    D2QuestRecordStrc* pRec = QUESTSTORE_Find(pLog, pDef->dwId);
    const uint32_t dwFirst = pDef->aStates[0].dwId;
    const uint32_t dwCurrent = pRec ? pRec->dwState : dwFirst;
    const D2QuestStateStrc* pState = QUESTDEF_FindState(pDef, dwCurrent);
    if (!pState || pState->bFinished) {
        return;
    }
    sCtx.pRec = pRec;

    const int32_t bStarted = dwCurrent != dwFirst;
    if (!bStarted) {
        for (int32_t i = 0; i < pDef->nNumRequirements; i++) {
            if (!PredPasses(&pDef->aRequirements[i], &sCtx)) {
                return;
            }
        }
    } else {
        // Objectives count first, so a transition on the same event sees the new counts.
        for (int32_t i = 0; i < pState->nNumObjectives; i++) {
            const D2QuestObjectiveStrc* pObj = &pState->aObjectives[i];
            if (pObj->nEvent != pEvent->nType || (pObj->nA != D2QUEST_ANY && pObj->nA != pEvent->nA) || !PredPasses(&pObj->sFilter, &sCtx)) {
                continue;
            }
            if (pObj->bValue) {
                if (pRec->aCounters[i] == pEvent->nB + 1) {
                    continue;
                }
                pRec->aCounters[i] = pEvent->nB + 1;
                Notify(&sCtx, pEvent->nB >= 1 && pEvent->nB <= pObj->nTarget ? QCHANGE_OBJECTIVE : QCHANGE_QUIET, dwCurrent, dwCurrent, 0);
                pRec->bAcknowledged = 0;
            } else if (pRec->aCounters[i] < pObj->nTarget) {
                pRec->aCounters[i]++;
                Notify(&sCtx, QCHANGE_OBJECTIVE, dwCurrent, dwCurrent, 0);
                pRec->bAcknowledged = 0;
            }
        }
    }

    for (int32_t i = 0; i < pState->nNumTransitions; i++) {
        const D2QuestTransitionStrc* pTr = &pState->aTransitions[i];
        if (!EventMatches(pTr->nEvent, pTr->nA, pTr->nB, pEvent) || !PredPasses(&pTr->sGuard, &sCtx)) {
            continue;
        }
        const D2QuestStateStrc* pNext = QUESTDEF_FindState(pDef, pTr->dwTo);
        if (!pNext) {
            continue;
        }
        if (!pRec) {
            pRec = QUESTSTORE_Ensure(pLog, pDef->dwId);
            if (!pRec) {
                return;  // the log is full
            }
            pRec->dwState = dwFirst;
            sCtx.pRec = pRec;
        }
        RunActions(pTr->aActions, pTr->nNumActions, &sCtx);
        EnterState(&sCtx, pRec, pNext);
        return;
    }

    if (bStarted) {
        CheckObjectivesDone(&sCtx, pRec, pState);
    }
}

void QUESTENGINE_Dispatch(const D2QuestHostStrc* pHost, uint32_t dwActor, const D2QuestEventStrc* pEvent) {
    uint32_t aParty[D2QUEST_MAX_PARTY];
    int32_t nParty = -1;  // worked out the first time a party quest needs it
    for (int32_t q = 0; q < QUESTDEF_GetCount(); q++) {
        const D2QuestDefStrc* pDef = QUESTDEF_GetByIndex(q);
        // Talking to someone is personal: a party member does not hear the conversation, so it never reaches the party.
        if (pDef->nCredit != QCREDIT_PARTY || pEvent->nType == QEVENT_NPC_TALK || pEvent->nType == QEVENT_GOSSIP) {
            Process(pHost, dwActor, pDef, pEvent);
            continue;
        }
        if (nParty < 0) {
            nParty = pHost->fpPartyMembers(pHost->pUser, dwActor, aParty, D2QUEST_MAX_PARTY);
            if (nParty < 1) {
                aParty[0] = dwActor;
                nParty = 1;
            }
        }
        for (int32_t i = 0; i < nParty; i++) {
            Process(pHost, aParty[i], pDef, pEvent);
        }
    }
}

int32_t QUESTENGINE_Start(const D2QuestHostStrc* pHost, uint32_t dwPlayer, const D2QuestDefStrc* pDef) {
    if (pDef->nNumStates < 2 || QUESTENGINE_GetStatus(pHost, dwPlayer, pDef) != QSTATUS_NOT_STARTED || !QUESTENGINE_RequirementsMet(pHost, dwPlayer, pDef)) {
        return 0;
    }
    D2QuestCtxStrc sCtx;
    BuildCtx(&sCtx, pHost, dwPlayer, pDef, 0, 0);
    D2QuestRecordLogStrc* pLog = GetLog(pHost, dwPlayer, sCtx.sInfo.nDifficulty);
    D2QuestRecordStrc* pRec = pLog ? QUESTSTORE_Ensure(pLog, pDef->dwId) : 0;
    if (!pRec) {
        return 0;
    }
    pRec->dwState = pDef->aStates[0].dwId;
    EnterState(&sCtx, pRec, &pDef->aStates[1]);
    return 1;
}

void QUESTENGINE_GoTo(const D2QuestHostStrc* pHost, uint32_t dwPlayer, const D2QuestDefStrc* pDef, uint32_t dwState) {
    D2QuestCtxStrc sCtx;
    BuildCtx(&sCtx, pHost, dwPlayer, pDef, 0, 0);
    D2QuestRecordLogStrc* pLog = GetLog(pHost, dwPlayer, sCtx.sInfo.nDifficulty);
    D2QuestRecordStrc* pRec = pLog ? QUESTSTORE_Find(pLog, pDef->dwId) : 0;
    const D2QuestStateStrc* pState = QUESTDEF_FindState(pDef, dwState);
    if (pRec && pState && pRec->dwState != pDef->aStates[0].dwId) {
        EnterState(&sCtx, pRec, pState);
    }
}

void QUESTENGINE_Finish(const D2QuestHostStrc* pHost, uint32_t dwPlayer, const D2QuestDefStrc* pDef, int32_t nOutcome) {
    if (QUESTENGINE_GetStatus(pHost, dwPlayer, pDef) != QSTATUS_ACTIVE) {
        return;
    }
    for (int32_t i = 0; i < pDef->nNumStates; i++) {
        if (pDef->aStates[i].bFinished && pDef->aStates[i].nOutcome == nOutcome) {
            QUESTENGINE_GoTo(pHost, dwPlayer, pDef, pDef->aStates[i].dwId);
            return;
        }
    }
}

// ---- Requirements ----------------------------------------------------------------------------

int32_t QUESTREQ_MinLevel(const D2QuestCtxStrc* pCtx, int32_t nArg, const char*) { return pCtx->sInfo.nLevel >= nArg; }
int32_t QUESTREQ_MaxLevel(const D2QuestCtxStrc* pCtx, int32_t nArg, const char*) { return pCtx->sInfo.nLevel <= nArg; }
int32_t QUESTREQ_Class(const D2QuestCtxStrc* pCtx, int32_t nArg, const char*) { return pCtx->sInfo.nClass == nArg; }
int32_t QUESTREQ_EventClass(const D2QuestCtxStrc* pCtx, int32_t, const char*) { return pCtx->pEvent && pCtx->pEvent->nB == pCtx->sInfo.nClass; }
int32_t QUESTREQ_Difficulty(const D2QuestCtxStrc* pCtx, int32_t nArg, const char*) { return pCtx->sInfo.nDifficulty == nArg; }
int32_t QUESTREQ_KnowsSkill(const D2QuestCtxStrc* pCtx, int32_t nArg, const char*) {
    return pCtx->pHost->fpKnowsSkill(pCtx->pHost->pUser, pCtx->dwPlayer, nArg);
}

// The state another quest of this player is in, or null if it has not started.
static const D2QuestStateStrc* OtherQuestState(const D2QuestCtxStrc* pCtx, const char* szKey, const D2QuestDefStrc** ppDef) {
    const D2QuestDefStrc* pDef = QUESTDEF_FindByKey(szKey);
    D2QuestRecordLogStrc* pLog = GetLog(pCtx->pHost, pCtx->dwPlayer, pCtx->sInfo.nDifficulty);
    D2QuestRecordStrc* pRec = pDef && pLog ? QUESTSTORE_Find(pLog, pDef->dwId) : 0;
    if (!pRec) {
        return 0;
    }
    *ppDef = pDef;
    return QUESTDEF_FindState(pDef, pRec->dwState);
}

int32_t QUESTREQ_QuestFinished(const D2QuestCtxStrc* pCtx, int32_t, const char* szArg) {
    const D2QuestDefStrc* pDef = 0;
    const D2QuestStateStrc* pState = OtherQuestState(pCtx, szArg, &pDef);
    return pState && pState->bFinished;
}

int32_t QUESTREQ_QuestSucceeded(const D2QuestCtxStrc* pCtx, int32_t, const char* szArg) {
    const D2QuestDefStrc* pDef = 0;
    const D2QuestStateStrc* pState = OtherQuestState(pCtx, szArg, &pDef);
    return pState && pState->bFinished && pState->nOutcome == QOUTCOME_SUCCESS;
}

int32_t QUESTREQ_QuestActive(const D2QuestCtxStrc* pCtx, int32_t, const char* szArg) {
    const D2QuestDefStrc* pDef = 0;
    const D2QuestStateStrc* pState = OtherQuestState(pCtx, szArg, &pDef);
    return pState && !pState->bFinished && pState->dwId != pDef->aStates[0].dwId;
}

int32_t QUESTREQ_HasItem(const D2QuestCtxStrc* pCtx, int32_t nArg, const char*) { return pCtx->pHost->fpHasItem && pCtx->pHost->fpHasItem(pCtx->pHost->pUser, pCtx->dwPlayer, nArg); }

// A count written as a decimal string; 1 when absent, never less than 1.
static int32_t ParseCount(const char* szArg) {
    int32_t nCount = 0;
    for (; szArg && *szArg >= '0' && *szArg <= '9' && nCount < 100000; szArg++) {
        nCount = nCount * 10 + (*szArg - '0');
    }
    return nCount < 1 ? 1 : nCount;
}

int32_t QUESTREQ_HasItems(const D2QuestCtxStrc* pCtx, int32_t nArg, const char* szArg) {
    return pCtx->pHost->fpCountItems && pCtx->pHost->fpCountItems(pCtx->pHost->pUser, pCtx->dwPlayer, nArg) >= ParseCount(szArg);
}

int32_t QUESTREQ_HasFlag(const D2QuestCtxStrc* pCtx, int32_t nArg, const char*) {
    return pCtx->pRec && (pCtx->pRec->dwFlags & (uint32_t)nArg) == (uint32_t)nArg;
}

// ---- Actions ---------------------------------------------------------------------------------

void QUESTACT_GiveExp(D2QuestCtxStrc* pCtx, int32_t nArg, const char*) { pCtx->pHost->fpGiveExp(pCtx->pHost->pUser, pCtx->dwPlayer, nArg); }
void QUESTACT_GiveGold(D2QuestCtxStrc* pCtx, int32_t nArg, const char*) { pCtx->pHost->fpGiveGold(pCtx->pHost->pUser, pCtx->dwPlayer, nArg); }
void QUESTACT_GiveItem(D2QuestCtxStrc* pCtx, int32_t nArg, const char*) { pCtx->pHost->fpGiveItem(pCtx->pHost->pUser, pCtx->dwPlayer, nArg); }
void QUESTACT_UnlockWaypoint(D2QuestCtxStrc* pCtx, int32_t nArg, const char*) { pCtx->pHost->fpUnlockWaypoint(pCtx->pHost->pUser, pCtx->dwPlayer, nArg); }
void QUESTACT_GiveSkillPoints(D2QuestCtxStrc* pCtx, int32_t nArg, const char*) { if (pCtx->pHost->fpGivePoints) pCtx->pHost->fpGivePoints(pCtx->pHost->pUser, pCtx->dwPlayer, 0, nArg); }
void QUESTACT_GiveStatPoints(D2QuestCtxStrc* pCtx, int32_t nArg, const char*) { if (pCtx->pHost->fpGivePoints) pCtx->pHost->fpGivePoints(pCtx->pHost->pUser, pCtx->dwPlayer, 1, nArg); }
void QUESTACT_Reward(D2QuestCtxStrc* pCtx, int32_t nArg, const char* szArg) { if (pCtx->pHost->fpReward) pCtx->pHost->fpReward(pCtx->pHost->pUser, pCtx->dwPlayer, szArg ? atoi(szArg) : 0, nArg); }
void QUESTACT_RemoveItem(D2QuestCtxStrc* pCtx, int32_t nArg, const char*) { if (pCtx->pHost->fpRemoveItem) pCtx->pHost->fpRemoveItem(pCtx->pHost->pUser, pCtx->dwPlayer, nArg); }
void QUESTACT_TakeItems(D2QuestCtxStrc* pCtx, int32_t nArg, const char* szArg) {
    if (pCtx->pHost->fpTakeItems) {
        pCtx->pHost->fpTakeItems(pCtx->pHost->pUser, pCtx->dwPlayer, nArg, ParseCount(szArg));
    }
}
void QUESTACT_Message(D2QuestCtxStrc* pCtx, int32_t, const char* szArg) { pCtx->pHost->fpMessage(pCtx->pHost->pUser, pCtx->dwPlayer, szArg); }
void QUESTACT_Sound(D2QuestCtxStrc* pCtx, int32_t nArg, const char*) { pCtx->pHost->fpSound(pCtx->pHost->pUser, pCtx->dwPlayer, nArg); }

void QUESTACT_SetFlag(D2QuestCtxStrc* pCtx, int32_t nArg, const char*) {
    if (pCtx->pRec) {
        pCtx->pRec->dwFlags |= (uint32_t)nArg;
    }
}

void QUESTACT_ClearFlag(D2QuestCtxStrc* pCtx, int32_t nArg, const char*) {
    if (pCtx->pRec) {
        pCtx->pRec->dwFlags &= ~(uint32_t)nArg;
    }
}

void QUESTACT_StartQuest(D2QuestCtxStrc* pCtx, int32_t, const char* szArg) {
    const D2QuestDefStrc* pDef = QUESTDEF_FindByKey(szArg);
    if (pDef) {
        QUESTENGINE_Start(pCtx->pHost, pCtx->dwPlayer, pDef);
    }
}

void QUESTACT_FailQuest(D2QuestCtxStrc* pCtx, int32_t, const char* szArg) {
    const D2QuestDefStrc* pDef = QUESTDEF_FindByKey(szArg);
    if (pDef) {
        QUESTENGINE_Finish(pCtx->pHost, pCtx->dwPlayer, pDef, QOUTCOME_FAILED);
    }
}

}  // namespace D2Common::QuestEngine
