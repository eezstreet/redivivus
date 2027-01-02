#include "Source/D2Common/Quests/Core/QuestDef.h"
#include "Source/D2Common/Quests/Core/QuestEngine.h"

#include <stdio.h>
#include <string.h>

namespace D2Common::QuestDef {

static D2QuestDefStrc gaQuestDefs[D2QUEST_MAX_QUESTS];
static int32_t gnNumQuestDefs = 0;

uint32_t Hash(const char* szKey) {
    uint32_t dwHash = 2166136261u;
    while (*szKey) {
        dwHash ^= (uint8_t)*szKey++;
        dwHash *= 16777619u;
    }
    return dwHash;
}

static D2QuestStateStrc* CurrentState(D2QuestBuilderStrc* pB) {
    if (pB->nState < 0 || pB->nState >= pB->sDef.nNumStates) {
        pB->nErrors++;
        return 0;
    }
    return &pB->sDef.aStates[pB->nState];
}

void QUESTDEF_Begin(D2QuestBuilderStrc* pB, const char* szKey, int32_t nAct, const char* szTitleKey) {
    memset(pB, 0, sizeof(*pB));
    pB->sDef.szKey = szKey;
    pB->sDef.dwId = Hash(szKey);
    pB->sDef.nAct = nAct;
    pB->sDef.szTitleKey = szTitleKey;
    pB->sDef.nDifficultyMask = 7;
    pB->nState = -1;
}

void QUESTDEF_Credit(D2QuestBuilderStrc* pB, int32_t eCredit) { pB->sDef.nCredit = eCredit; }
void QUESTDEF_Difficulties(D2QuestBuilderStrc* pB, int32_t nMask) { pB->sDef.nDifficultyMask = nMask; }
void QUESTDEF_LegacyBits(D2QuestBuilderStrc* pB, int32_t nMask) {
    D2QuestStateStrc* pState = CurrentState(pB);
    if (pState) {
        pState->nLegacyBits = nMask;
    }
}

void QUESTDEF_Say(D2QuestBuilderStrc* pB, int32_t nNpc, int32_t nString, int32_t nKind) {
    D2QuestStateStrc* pState = CurrentState(pB);
    if (!pState || pState->nNumDialog >= D2QUEST_MAX_DIALOG) {
        pB->nErrors++;
        return;
    }
    D2QuestDialogStrc* pLine = &pState->aDialog[pState->nNumDialog++];
    pLine->nNpc = nNpc;
    pLine->nString = nString;
    pLine->nKind = nKind;
}

void QUESTDEF_Icon(D2QuestBuilderStrc* pB, int32_t nNpc) {
    D2QuestStateStrc* pState = CurrentState(pB);
    if (!pState || pState->nNumIcons >= D2QUEST_MAX_ICONS) {
        pB->nErrors++;
        return;
    }
    pState->aIconNpc[pState->nNumIcons++] = nNpc;
}

void QUESTDEF_Hidden(D2QuestBuilderStrc* pB) { pB->sDef.bHidden = 1; }
void QUESTDEF_Legacy(D2QuestBuilderStrc* pB, int32_t nVanillaQuest) { pB->sDef.nLegacyQuest = nVanillaQuest + 1; }

void QUESTDEF_Require(D2QuestBuilderStrc* pB, fpQuestPredicate fpFunc, int32_t nArg, const char* szArg) {
    if (pB->sDef.nNumRequirements >= D2QUEST_MAX_REQUIREMENTS) {
        pB->nErrors++;
        return;
    }
    D2QuestPredStrc* pPred = &pB->sDef.aRequirements[pB->sDef.nNumRequirements++];
    pPred->fpFunc = fpFunc;
    pPred->nArg = nArg;
    pPred->szArg = szArg;
}

void QUESTDEF_State(D2QuestBuilderStrc* pB, const char* szKey) {
    if (pB->sDef.nNumStates >= D2QUEST_MAX_STATES) {
        pB->nErrors++;
        pB->nState = -1;
        return;
    }
    pB->nState = pB->sDef.nNumStates++;
    D2QuestStateStrc* pState = &pB->sDef.aStates[pB->nState];
    pState->szKey = szKey;
    pState->dwId = Hash(szKey);
    pB->bDoneLast = 0;
}

void QUESTDEF_Status(D2QuestBuilderStrc* pB, const char* szStatusKey, const char* szTextKey) {
    D2QuestStateStrc* pState = CurrentState(pB);
    if (pState) {
        pState->szStatusKey = szStatusKey;
        pState->szTextKey = szTextKey;
    }
}

void QUESTDEF_Finished(D2QuestBuilderStrc* pB, int32_t nOutcome) {
    D2QuestStateStrc* pState = CurrentState(pB);
    if (pState) {
        pState->bFinished = 1;
        pState->nOutcome = nOutcome;
    }
}

void QUESTDEF_Objective(D2QuestBuilderStrc* pB, const char* szKey, const char* szTextKey, int32_t nEvent, int32_t nA, int32_t nTarget) {
    D2QuestStateStrc* pState = CurrentState(pB);
    if (!pState) {
        return;
    }
    if (pState->nNumObjectives >= D2QUEST_MAX_OBJECTIVES) {
        pB->nErrors++;
        return;
    }
    D2QuestObjectiveStrc* pObjective = &pState->aObjectives[pState->nNumObjectives++];
    pObjective->szKey = szKey;
    pObjective->szTextKey = szTextKey;
    pObjective->nEvent = nEvent;
    pObjective->nA = nA;
    pObjective->nTarget = nTarget;
}

void QUESTDEF_ObjectiveValue(D2QuestBuilderStrc* pB, const char* szKey, const char* szTextKey, int32_t nEvent, int32_t nA, int32_t nShowAtMost) {
    QUESTDEF_Objective(pB, szKey, szTextKey, nEvent, nA, nShowAtMost);
    D2QuestStateStrc* pState = CurrentState(pB);
    if (pState && pState->nNumObjectives) {
        pState->aObjectives[pState->nNumObjectives - 1].bValue = 1;
    }
}

void QUESTDEF_ObjectiveFilter(D2QuestBuilderStrc* pB, fpQuestPredicate fpFunc, int32_t nArg, const char* szArg) {
    D2QuestStateStrc* pState = CurrentState(pB);
    if (pState && pState->nNumObjectives) {
        D2QuestPredStrc* pPred = &pState->aObjectives[pState->nNumObjectives - 1].sFilter;
        pPred->fpFunc = fpFunc;
        pPred->nArg = nArg;
        pPred->szArg = szArg;
    }
}

void QUESTDEF_Side(D2QuestBuilderStrc* pB) {
    D2QuestStateStrc* pState = CurrentState(pB);
    if (pState && pState->nNumObjectives) {
        pState->aObjectives[pState->nNumObjectives - 1].bSide = 1;
    }
}

void QUESTDEF_OnObjectivesDone(D2QuestBuilderStrc* pB, const char* szState) {
    D2QuestStateStrc* pState = CurrentState(pB);
    if (pState) {
        pState->szDoneTo = szState;
        pB->bDoneLast = 1;
    }
}

static void AddAction(D2QuestBuilderStrc* pB, D2QuestActionStrc* aActions, int32_t* pnNum, fpQuestAction fpFunc, int32_t nArg, const char* szArg) {
    if (*pnNum >= D2QUEST_MAX_ACTIONS) {
        pB->nErrors++;
        return;
    }
    D2QuestActionStrc* pAction = &aActions[(*pnNum)++];
    pAction->fpFunc = fpFunc;
    pAction->nArg = nArg;
    pAction->szArg = szArg;
}

void QUESTDEF_OnEnter(D2QuestBuilderStrc* pB, fpQuestAction fpFunc, int32_t nArg, const char* szArg) {
    D2QuestStateStrc* pState = CurrentState(pB);
    if (pState) {
        AddAction(pB, pState->aOnEnter, &pState->nNumOnEnter, fpFunc, nArg, szArg);
    }
}

void QUESTDEF_On(D2QuestBuilderStrc* pB, int32_t nEvent, int32_t nA, int32_t nB) {
    D2QuestStateStrc* pState = CurrentState(pB);
    if (!pState) {
        return;
    }
    if (pState->nNumTransitions >= D2QUEST_MAX_TRANSITIONS) {
        pB->nErrors++;
        return;
    }
    D2QuestTransitionStrc* pTransition = &pState->aTransitions[pState->nNumTransitions++];
    pTransition->nEvent = nEvent;
    pTransition->nA = nA;
    pTransition->nB = nB;
    pB->bDoneLast = 0;
}

static D2QuestTransitionStrc* LastTransition(D2QuestBuilderStrc* pB) {
    D2QuestStateStrc* pState = CurrentState(pB);
    if (!pState || !pState->nNumTransitions) {
        pB->nErrors++;
        return 0;
    }
    return &pState->aTransitions[pState->nNumTransitions - 1];
}

void QUESTDEF_If(D2QuestBuilderStrc* pB, fpQuestPredicate fpFunc, int32_t nArg, const char* szArg) {
    D2QuestTransitionStrc* pTransition = LastTransition(pB);
    if (pTransition) {
        pTransition->sGuard.fpFunc = fpFunc;
        pTransition->sGuard.nArg = nArg;
        pTransition->sGuard.szArg = szArg;
    }
}

void QUESTDEF_Do(D2QuestBuilderStrc* pB, fpQuestAction fpFunc, int32_t nArg, const char* szArg) {
    if (pB->bDoneLast) {
        D2QuestStateStrc* pState = CurrentState(pB);
        if (pState) {
            AddAction(pB, pState->aDoneActions, &pState->nNumDoneActions, fpFunc, nArg, szArg);
        }
        return;
    }
    D2QuestTransitionStrc* pTransition = LastTransition(pB);
    if (pTransition) {
        AddAction(pB, pTransition->aActions, &pTransition->nNumActions, fpFunc, nArg, szArg);
    }
}

void QUESTDEF_To(D2QuestBuilderStrc* pB, const char* szState) {
    D2QuestTransitionStrc* pTransition = LastTransition(pB);
    if (pTransition) {
        pTransition->szTo = szState;
    }
}

int32_t QUESTDEF_Register(D2QuestBuilderStrc* pB) {
    if (pB->nErrors || pB->sDef.nNumStates < 2 || gnNumQuestDefs >= D2QUEST_MAX_QUESTS || QUESTDEF_FindById(pB->sDef.dwId)) {
        return 0;
    }
    for (int32_t i = 0; i < pB->sDef.nNumStates; i++) {
        D2QuestStateStrc* pState = &pB->sDef.aStates[i];
        for (int32_t j = 0; j < pState->nNumTransitions; j++) {
            pState->aTransitions[j].dwTo = pState->aTransitions[j].szTo ? Hash(pState->aTransitions[j].szTo) : 0;
        }
        pState->dwDoneTo = pState->szDoneTo ? Hash(pState->szDoneTo) : 0;
    }
    gaQuestDefs[gnNumQuestDefs++] = pB->sDef;
    return 1;
}

void QUESTDEF_ClearRegistry() { gnNumQuestDefs = 0; }
int32_t QUESTDEF_GetCount() { return gnNumQuestDefs; }

const D2QuestDefStrc* QUESTDEF_GetByIndex(int32_t nIndex) {
    return nIndex >= 0 && nIndex < gnNumQuestDefs ? &gaQuestDefs[nIndex] : 0;
}

const D2QuestDefStrc* QUESTDEF_FindById(uint32_t dwId) {
    for (int32_t i = 0; i < gnNumQuestDefs; i++) {
        if (gaQuestDefs[i].dwId == dwId) {
            return &gaQuestDefs[i];
        }
    }
    return 0;
}

const D2QuestDefStrc* QUESTDEF_FindByKey(const char* szKey) { return QUESTDEF_FindById(Hash(szKey)); }

const D2QuestStateStrc* QUESTDEF_FindState(const D2QuestDefStrc* pDef, uint32_t dwStateId) {
    for (int32_t i = 0; i < pDef->nNumStates; i++) {
        if (pDef->aStates[i].dwId == dwStateId) {
            return &pDef->aStates[i];
        }
    }
    return 0;
}

// A quest key a state names (a StartQuest or FailQuest action, a QuestFinished, QuestSucceeded or QuestActive predicate) has to be a quest.
static int32_t CheckKey(char* szOut, int32_t nSize, int32_t* pnLen, const D2QuestDefStrc* pDef, const char* szState, const char* szKey) {
    if (szKey && QUESTDEF_FindByKey(szKey)) {
        return 0;
    }
    *pnLen += snprintf(szOut + *pnLen, nSize > *pnLen ? nSize - *pnLen : 0, "%s: '%s' names the quest '%s', which does not exist\n", pDef->szKey, szState, szKey ? szKey : "(none)");
    return 1;
}

static int32_t CheckActionKeys(char* szOut, int32_t nSize, int32_t* pnLen, const D2QuestDefStrc* pDef, const char* szState, const D2QuestActionStrc* aActions, int32_t nNum) {
    int32_t nProblems = 0;
    for (int32_t i = 0; i < nNum; i++) {
        if (aActions[i].fpFunc == D2Common::QuestEngine::QUESTACT_StartQuest || aActions[i].fpFunc == D2Common::QuestEngine::QUESTACT_FailQuest) {
            nProblems += CheckKey(szOut, nSize, pnLen, pDef, szState, aActions[i].szArg);
        }
    }
    return nProblems;
}

static int32_t CheckPredKey(char* szOut, int32_t nSize, int32_t* pnLen, const D2QuestDefStrc* pDef, const char* szState, const D2QuestPredStrc* pPred) {
    if (pPred->fpFunc == D2Common::QuestEngine::QUESTREQ_QuestFinished || pPred->fpFunc == D2Common::QuestEngine::QUESTREQ_QuestSucceeded || pPred->fpFunc == D2Common::QuestEngine::QUESTREQ_QuestActive) {
        return CheckKey(szOut, nSize, pnLen, pDef, szState, pPred->szArg);
    }
    return 0;
}

int32_t QUESTDEF_NpcHasDialog(int32_t nNpc) {
    for (int32_t q = 0; q < gnNumQuestDefs; q++) {
        for (int32_t s = 0; s < gaQuestDefs[q].nNumStates; s++) {
            for (int32_t l = 0; l < gaQuestDefs[q].aStates[s].nNumDialog; l++) {
                if (gaQuestDefs[q].aStates[s].aDialog[l].nNpc == nNpc) {
                    return 1;
                }
            }
        }
    }
    return 0;
}

int32_t QUESTDEF_Validate(char* szOut, int32_t nSize) {
    int32_t nProblems = 0;
    int32_t nLen = 0;
    if (nSize > 0) {
        szOut[0] = 0;
    }
    for (int32_t q = 0; q < gnNumQuestDefs; q++) {
        const D2QuestDefStrc* pDef = &gaQuestDefs[q];
        for (int32_t i = 0; i < pDef->nNumRequirements; i++) {
            nProblems += CheckPredKey(szOut, nSize, &nLen, pDef, "requirements", &pDef->aRequirements[i]);
        }
        for (int32_t i = 0; i < pDef->nNumStates; i++) {
            const D2QuestStateStrc* pState = &pDef->aStates[i];
            nProblems += CheckActionKeys(szOut, nSize, &nLen, pDef, pState->szKey, pState->aOnEnter, pState->nNumOnEnter);
            nProblems += CheckActionKeys(szOut, nSize, &nLen, pDef, pState->szKey, pState->aDoneActions, pState->nNumDoneActions);
            for (int32_t j = 0; j < pState->nNumTransitions; j++) {
                nProblems += CheckActionKeys(szOut, nSize, &nLen, pDef, pState->szKey, pState->aTransitions[j].aActions, pState->aTransitions[j].nNumActions);
                nProblems += CheckPredKey(szOut, nSize, &nLen, pDef, pState->szKey, &pState->aTransitions[j].sGuard);
            }
            for (int32_t j = 0; j < i; j++) {
                if (pDef->aStates[j].dwId == pState->dwId) {
                    nProblems++;
                    nLen += snprintf(szOut + nLen, nSize > nLen ? nSize - nLen : 0, "%s: state '%s' is declared twice\n", pDef->szKey, pState->szKey);
                }
            }
            for (int32_t j = 0; j < pState->nNumTransitions; j++) {
                if (!QUESTDEF_FindState(pDef, pState->aTransitions[j].dwTo)) {
                    nProblems++;
                    nLen += snprintf(szOut + nLen, nSize > nLen ? nSize - nLen : 0, "%s: '%s' goes to an unknown state '%s'\n", pDef->szKey, pState->szKey, pState->aTransitions[j].szTo ? pState->aTransitions[j].szTo : "(none)");
                }
            }
            if (pState->szDoneTo && !QUESTDEF_FindState(pDef, pState->dwDoneTo)) {
                nProblems++;
                nLen += snprintf(szOut + nLen, nSize > nLen ? nSize - nLen : 0, "%s: '%s' OnObjectivesDone goes to an unknown state '%s'\n", pDef->szKey, pState->szKey, pState->szDoneTo);
            }
        }
    }
    return nProblems;
}

}  // namespace D2Common::QuestDef
