#pragma once
// The quest engine: feeds game events to the registered quests and moves players' quests between states.
// The game provides a D2QuestHostStrc (see D2Game/Quests) and calls QUESTENGINE_Dispatch from its event sites.

#include "Source/D2Common/Quests/Core/QuestTypes.h"

namespace D2Common::QuestEngine {

// An event happened because of dwActor. Moves every quest that cares, for every player who gets the credit.
void QUESTENGINE_Dispatch(const D2QuestHostStrc* pHost, uint32_t dwActor, const D2QuestEventStrc* pEvent);

// Starts a quest directly: it enters the second declared state. The requirements are still checked.
int32_t QUESTENGINE_Start(const D2QuestHostStrc* pHost, uint32_t dwPlayer, const D2QuestDefStrc* pDef);
// Forces a started quest into a finished state with that outcome. Nothing happens to a quest that is not started
// or already finished.
void QUESTENGINE_Finish(const D2QuestHostStrc* pHost, uint32_t dwPlayer, const D2QuestDefStrc* pDef, int32_t nOutcome);
// Moves a started quest to a named state, running its OnEnter actions. For hooks that choose the branch themselves.
void QUESTENGINE_GoTo(const D2QuestHostStrc* pHost, uint32_t dwPlayer, const D2QuestDefStrc* pDef, uint32_t dwState);

int32_t QUESTENGINE_GetStatus(const D2QuestHostStrc* pHost, uint32_t dwPlayer, const D2QuestDefStrc* pDef);  // eD2QuestStatus
// The state whose NPC dialog (and quest marks) apply to the player now: the current state of a started or finished
// quest, the first state of one not started yet once its requirements are met, else null.
const D2QuestStateStrc* QUESTENGINE_DialogState(const D2QuestHostStrc* pHost, uint32_t dwPlayer, const D2QuestDefStrc* pDef);
int32_t QUESTENGINE_RequirementsMet(const D2QuestHostStrc* pHost, uint32_t dwPlayer, const D2QuestDefStrc* pDef);

// ---- Requirements (for QUESTDEF_Require, QUESTDEF_If and QUESTDEF_ObjectiveFilter) ----
int32_t QUESTREQ_MinLevel(const D2QuestCtxStrc* pCtx, int32_t nArg, const char* szArg);
int32_t QUESTREQ_MaxLevel(const D2QuestCtxStrc* pCtx, int32_t nArg, const char* szArg);
int32_t QUESTREQ_Class(const D2QuestCtxStrc* pCtx, int32_t nArg, const char* szArg);
int32_t QUESTREQ_EventClass(const D2QuestCtxStrc* pCtx, int32_t nArg, const char* szArg);   // the event's nB is the player's class
int32_t QUESTREQ_Difficulty(const D2QuestCtxStrc* pCtx, int32_t nArg, const char* szArg);
int32_t QUESTREQ_KnowsSkill(const D2QuestCtxStrc* pCtx, int32_t nArg, const char* szArg);
int32_t QUESTREQ_QuestFinished(const D2QuestCtxStrc* pCtx, int32_t nArg, const char* szArg);   // szArg = quest key
int32_t QUESTREQ_QuestSucceeded(const D2QuestCtxStrc* pCtx, int32_t nArg, const char* szArg);
int32_t QUESTREQ_QuestActive(const D2QuestCtxStrc* pCtx, int32_t nArg, const char* szArg);
int32_t QUESTREQ_HasItem(const D2QuestCtxStrc* pCtx, int32_t nArg, const char* szArg);        // nArg = item code
int32_t QUESTREQ_HasItems(const D2QuestCtxStrc* pCtx, int32_t nArg, const char* szArg);       // nArg = item code, szArg = the count wanted as a decimal string
int32_t QUESTREQ_HasFlag(const D2QuestCtxStrc* pCtx, int32_t nArg, const char* szArg);         // nArg = flag bits, this quest

// ---- Actions (for QUESTDEF_Do and QUESTDEF_OnEnter) ----
void QUESTACT_GiveExp(D2QuestCtxStrc* pCtx, int32_t nArg, const char* szArg);
void QUESTACT_GiveGold(D2QuestCtxStrc* pCtx, int32_t nArg, const char* szArg);
void QUESTACT_GiveItem(D2QuestCtxStrc* pCtx, int32_t nArg, const char* szArg);
void QUESTACT_UnlockWaypoint(D2QuestCtxStrc* pCtx, int32_t nArg, const char* szArg);
void QUESTACT_GiveSkillPoints(D2QuestCtxStrc* pCtx, int32_t nArg, const char* szArg);
void QUESTACT_GiveStatPoints(D2QuestCtxStrc* pCtx, int32_t nArg, const char* szArg);
void QUESTACT_Reward(D2QuestCtxStrc* pCtx, int32_t nArg, const char* szArg);   // szArg = decimal QREWARD_ kind, nArg its argument
void QUESTACT_RemoveItem(D2QuestCtxStrc* pCtx, int32_t nArg, const char* szArg);   // nArg = item code
void QUESTACT_TakeItems(D2QuestCtxStrc* pCtx, int32_t nArg, const char* szArg);   // nArg = item code, szArg = the count as a decimal string; all or nothing
void QUESTACT_Message(D2QuestCtxStrc* pCtx, int32_t nArg, const char* szArg);    // szArg = text key
void QUESTACT_Sound(D2QuestCtxStrc* pCtx, int32_t nArg, const char* szArg);
void QUESTACT_SetFlag(D2QuestCtxStrc* pCtx, int32_t nArg, const char* szArg);    // nArg = flag bits, this quest
void QUESTACT_ClearFlag(D2QuestCtxStrc* pCtx, int32_t nArg, const char* szArg);
void QUESTACT_StartQuest(D2QuestCtxStrc* pCtx, int32_t nArg, const char* szArg); // szArg = quest key
void QUESTACT_FailQuest(D2QuestCtxStrc* pCtx, int32_t nArg, const char* szArg);

}  // namespace D2Common::QuestEngine
