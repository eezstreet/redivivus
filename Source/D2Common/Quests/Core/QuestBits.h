#pragma once
// The vanilla quest bits as a view of the registry. Vanilla code (and the hand-written Act 1 mechanics) ask "does this
// player have bit B of quest Q": the answer is what the quest's current state declares (QUESTDEF_LegacyBits) plus the
// bits the code set itself, which live in the top half of the quest record's flags.
// A quest is named by its vanilla number (eD2Quests), a bit by 1 << eD2QuestState.

#include "Source/D2Common/Quests/Core/QuestTypes.h"

namespace D2Common::QuestBits {

// The registry quest that stands in for a vanilla quest, or null.
const D2QuestDefStrc* QUESTBITS_FindDef(int32_t nVanillaQuest);

// Run once on a log that was just loaded: a quest whose reward still waits was finished in a game before this one.
void QUESTBITS_OnLoad(D2QuestRecordLogStrc* pLog);

int32_t QUESTBITS_Get(const D2QuestRecordLogStrc* pLog, int32_t nVanillaQuest, int32_t nBit);
// Both return 0 when the log has no room for the record or no registry quest stands in for nVanillaQuest.
int32_t QUESTBITS_Set(D2QuestRecordLogStrc* pLog, int32_t nVanillaQuest, int32_t nBit);
int32_t QUESTBITS_Unset(D2QuestRecordLogStrc* pLog, int32_t nVanillaQuest, int32_t nBit);

}  // namespace D2Common::QuestBits
