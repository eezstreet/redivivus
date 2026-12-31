#include "Source/D2Game/Quests/Engine/QuestNpc.h"
#include "Source/D2Game/Quests/Engine/QuestHost.h"
#include "Source/D2Game/Quests/Defs/QuestDefs.h"
#include "Source/D2Game/Quests/QUESTS.h"
#include "Source/D2Common/Quests/Core/QuestDef.h"
#include "Source/D2Common/Quests/Core/QuestTypes.h"
#include "Source/D2Common/Text/Text.h"
#include "Source/D2Common/Units/Units.inline.h"
#include "Source/D2Game/D2Game.globals.h"
#include "Source/D2Headers/d2_platform.h"
#include "Source/D2Game/Quests/QUESTS.inline.h"

#include <stdio.h>

namespace D2Game::Quests::Npc {

#define QUESTNPC_WARRIV 0x9b

// Whether the player has not finished the quest yet.
static bool IsOpen(::SGAMEDATA* pGame, D2UnitStrc* pPlayer, const char* szKey) {
    uint32_t dwState = 0;
    return Host::QUESTHOST_GetState(pGame, pPlayer, szKey, &dwState) != QSTATUS_FINISHED;
}

// Whether the quest has a line for the NPC in any of its states.
static bool DefTalksTo(const D2QuestDefStrc* pDef, int32_t nNpc) {
    for (int32_t s = 0; s < pDef->nNumStates; s++) {
        for (int32_t l = 0; l < pDef->aStates[s].nNumDialog; l++) {
            if (pDef->aStates[s].aDialog[l].nNpc == nNpc) {
                return true;
            }
        }
    }
    return false;
}

void QUESTNPC_AddDialog(::SGAMEDATA* pGame, D2UnitStrc* pPlayer, D2UnitStrc* pNpc, D2GSPacketSrv0x27_TextStrc* pText) {
    if (!pNpc || !pPlayer) {
        return;
    }

    const int32_t nClass = (int32_t)pNpc->nClassId;
    if (nClass == QUESTNPC_WARRIV && IsOpen(pGame, pPlayer, "a1.warriv_intro")) {
        // The paladin has a greeting of his own
        const int32_t nLine = pPlayer->nClassId.ePlayerClass == eD2PlayerClassID::CLASS_PALADIN ? 1 : 0;
        D2Common::Text::AddNewGossipText(pText, nLine, 0);
    }

    for (int32_t q = 0; q < D2Common::QuestDef::QUESTDEF_GetCount(); q++) {
        const D2QuestDefStrc* pDef = D2Common::QuestDef::QUESTDEF_GetByIndex(q);
        const D2QuestStateStrc* pState = Host::QUESTHOST_DialogState(pGame, pPlayer, pDef->szKey);
        for (int32_t i = 0; pState && i < pState->nNumDialog; i++) {
            if (pState->aDialog[i].nNpc == nClass) {
                D2Common::Text::AddNewGossipText(pText, pState->aDialog[i].nString, pState->aDialog[i].nKind);
                // TEMP TRACE (remove): which quest lines the server hands the NPC menu.
                FILE* pTrace = fopen("quest_trace.txt", "a");
                if (pTrace) {
                    fprintf(pTrace, "server: npc %d quest %s line %d string %d kind %d\n", nClass, pDef->szKey, i, pState->aDialog[i].nString, pState->aDialog[i].nKind);
                    fclose(pTrace);
                }
            }
        }
    }
}

bool QUESTNPC_WantsInteract(::SGAMEDATA* pGame, D2UnitStrc* pPlayer, int32_t nNpcClass) {
    if (nNpcClass == QUESTNPC_WARRIV && IsOpen(pGame, pPlayer, "a1.warriv_intro")) {
        return true;
    }

    for (int32_t q = 0; q < D2Common::QuestDef::QUESTDEF_GetCount(); q++) {
        const D2QuestDefStrc* pDef = D2Common::QuestDef::QUESTDEF_GetByIndex(q);
        const D2QuestStateStrc* pState = Host::QUESTHOST_DialogState(pGame, pPlayer, pDef->szKey);
        for (int32_t i = 0; pState && i < pState->nNumIcons; i++) {
            if (pState->aIconNpc[i] == nNpcClass) {
                return true;
            }
        }
    }
    return false;
}

void QUESTNPC_OnGossip(::SGAMEDATA* pGame, D2UnitStrc* pPlayer, D2UnitStrc* pNpc, int32_t nGossip) {
    if (!pNpc) {
        return;
    }

    const int32_t nClass = (int32_t)pNpc->nClassId;
    if (nClass == QUESTNPC_WARRIV && (nGossip == 0 || nGossip == 1)) {
        Host::QUESTHOST_OnCustom(pGame, pPlayer, QCUSTOM_WARRIV_GREETED, 0);
    }

    for (int32_t q = 0; q < D2Common::QuestDef::QUESTDEF_GetCount(); q++) {
        if (DefTalksTo(D2Common::QuestDef::QUESTDEF_GetByIndex(q), nClass)) {
            QUESTS::QUEST_SendNpcGossipPacket(pGame, pPlayer, pNpc);
            return;
        }
    }
}

} // namespace D2Game::Quests::Npc
