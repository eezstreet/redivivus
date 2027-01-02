#include <stdio.h>
#include <string.h>
#include "Source/D2Common/Quests/Core/QuestBits.h"
#include "Source/D2Common/Quests/Core/QuestDef.h"
#include "Source/D2Common/Quests/Core/QuestStore.h"

#define QBITS_JUST_COMPLETED (1u << 13)
#define QBITS_CANNOT_COMPLETE (1u << 14)
#define QBITS_FINISHED_BEFORE (1u << 15)

namespace D2Common::QuestBits {

const D2QuestDefStrc* QUESTBITS_FindDef(int32_t nVanillaQuest) {
    for (int32_t i = 0; i < D2Common::QuestDef::QUESTDEF_GetCount(); i++) {
        const D2QuestDefStrc* pDef = D2Common::QuestDef::QUESTDEF_GetByIndex(i);
        if (pDef->nLegacyQuest == nVanillaQuest + 1) {
            return pDef;
        }
    }
    return 0;
}

int32_t QUESTBITS_Get(const D2QuestRecordLogStrc* pLog, int32_t nVanillaQuest, int32_t nBit) {
    const D2QuestDefStrc* pDef = QUESTBITS_FindDef(nVanillaQuest);
    if (!pDef || nBit < 0 || nBit > 15) {
        return 0;
    }
    const D2QuestRecordStrc* pRec = D2Common::QuestStore::QUESTSTORE_Find((D2QuestRecordLogStrc*)pLog, pDef->dwId);
    if (!pRec) {
        return 0;
    }
    // The vanilla bits only ever accumulated: the steps of a quest stay set while it goes on, and finishing it ends the
    // wait for the reward. States are listed in the order a player reaches them.
    const uint32_t dwOwn = pRec->dwFlags >> 16;
    uint32_t dwMask = 0;
    int32_t nCurrent = -1;
    for (int32_t i = 0; i < pDef->nNumStates; i++) {
        if (pDef->aStates[i].dwId == pRec->dwState) {
            nCurrent = i;
        }
    }
    for (int32_t i = 0; i <= nCurrent; i++) {
        dwMask |= (uint32_t)pDef->aStates[i].nLegacyBits;
    }
    if (dwMask & 1) {
        dwMask &= ~2u;
    }
    if (dwOwn & QBITS_FINISHED_BEFORE) {
        dwMask &= ~(QBITS_JUST_COMPLETED | QBITS_CANNOT_COMPLETE);  // what this game did is not this game's any more
    }
    return ((dwMask | dwOwn) >> nBit) & 1;
}

void QUESTBITS_ParseGate(const char* szGate, D2QuestGateStrc* pGate) {
    pGate->dwQuestId = 0;
    pGate->nMode = QGATE_FINISHED;
    if (!szGate || !*szGate) {
        return;
    }
    char szKey[64];
    int32_t nLen = 0;
    while (szGate[nLen] && szGate[nLen] != ':' && nLen < 63) {
        szKey[nLen] = szGate[nLen];
        nLen++;
    }
    szKey[nLen] = '\0';
    if (nLen == 0) {
        pGate->nMode = QGATE_INVALID;
        return;
    }
    if (szGate[nLen] == ':') {
        const char* szMode = szGate + nLen + 1;
        if (strcmp(szMode, "started") == 0) {
            pGate->nMode = QGATE_STARTED;
        } else if (strcmp(szMode, "active") == 0) {
            pGate->nMode = QGATE_ACTIVE;
        } else {
            pGate->nMode = QGATE_INVALID;
            return;
        }
    } else if (szGate[nLen]) {
        pGate->nMode = QGATE_INVALID;  // longer than a key can be
        return;
    }
    pGate->dwQuestId = D2Common::QuestDef::Hash(szKey);
}

int32_t QUESTBITS_GateOpen(const D2QuestRecordLogStrc* pLog, const D2QuestGateStrc* pGate) {
    if (pGate->nMode == QGATE_INVALID) {
        return 0;
    }
    if (!pGate->dwQuestId) {
        return 1;
    }
    const D2QuestDefStrc* pDef = D2Common::QuestDef::QUESTDEF_FindById(pGate->dwQuestId);
    if (!pDef) {
        return 0;
    }
    const D2QuestRecordStrc* pRec = D2Common::QuestStore::QUESTSTORE_Find((D2QuestRecordLogStrc*)pLog, pDef->dwId);
    if (!pRec || pDef->nNumStates < 1 || pRec->dwState == pDef->aStates[0].dwId) {
        return 0;
    }
    const D2QuestStateStrc* pState = D2Common::QuestDef::QUESTDEF_FindState(pDef, pRec->dwState);
    if (!pState) {
        return 0;
    }
    if (pGate->nMode == QGATE_STARTED) {
        return 1;
    }
    if (pGate->nMode == QGATE_ACTIVE) {
        return pState->bFinished ? 0 : 1;
    }
    return pState->bFinished ? 1 : 0;
}

int32_t QUESTBITS_GateIsValid(const D2QuestGateStrc* pGate, const char* szGate, char* szWhy, int32_t nWhySize) {
    if (pGate->nMode == QGATE_INVALID) {
        if (szWhy && nWhySize > 0) {
            snprintf(szWhy, nWhySize, "\"%s\" is not a quest key, optionally followed by :started or :active", szGate);
        }
        return 0;
    }
    if (pGate->dwQuestId && !D2Common::QuestDef::QUESTDEF_FindById(pGate->dwQuestId)) {
        if (szWhy && nWhySize > 0) {
            snprintf(szWhy, nWhySize, "no quest has the key \"%s\"", szGate);
        }
        return 0;
    }
    return 1;
}

void QUESTBITS_OnLoad(D2QuestRecordLogStrc* pLog) {
    for (int32_t i = 0; i < pLog->nNumRecords; i++) {
        D2QuestRecordStrc* pRec = &pLog->aRecords[i];
        const D2QuestDefStrc* pDef = D2Common::QuestDef::QUESTDEF_FindById(pRec->dwId);
        if (!pDef || !pDef->nLegacyQuest || !QUESTBITS_Get(pLog, pDef->nLegacyQuest - 1, 1)) {
            continue;
        }
        // The reward of a quest done in an earlier game is still waiting: the game it was done in is over.
        pRec->dwFlags &= ~((QBITS_JUST_COMPLETED | QBITS_CANNOT_COMPLETE) << 16);
        pRec->dwFlags |= QBITS_FINISHED_BEFORE << 16;
    }
}

int32_t QUESTBITS_Set(D2QuestRecordLogStrc* pLog, int32_t nVanillaQuest, int32_t nBit) {
    const D2QuestDefStrc* pDef = QUESTBITS_FindDef(nVanillaQuest);
    if (!pDef || nBit < 0 || nBit > 15) {
        return 0;
    }
    D2QuestRecordStrc* pRec = D2Common::QuestStore::QUESTSTORE_Ensure(pLog, pDef->dwId);
    if (!pRec) {
        return 0;
    }
    pRec->dwFlags |= 1u << (16 + nBit);
    return 1;
}

int32_t QUESTBITS_Unset(D2QuestRecordLogStrc* pLog, int32_t nVanillaQuest, int32_t nBit) {
    const D2QuestDefStrc* pDef = QUESTBITS_FindDef(nVanillaQuest);
    if (!pDef || nBit < 0 || nBit > 15) {
        return 0;
    }
    D2QuestRecordStrc* pRec = D2Common::QuestStore::QUESTSTORE_Find(pLog, pDef->dwId);
    if (!pRec) {
        return 0;
    }
    pRec->dwFlags &= ~(1u << (16 + nBit));
    return 1;
}

}  // namespace D2Common::QuestBits
