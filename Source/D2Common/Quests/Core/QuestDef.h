#pragma once
// The quest registry and the builder quests are declared with. See QuestTypes.h for the data.
//
// A quest is written as a run of calls, in one function per quest (one source file per act):
//
//   static void QUESTS_DenOfEvil() {
//       D2QuestBuilderStrc q;
//       QUESTDEF_Begin(&q, "a1.den_of_evil", 0, "QuestDenTitle");
//       QUESTDEF_Credit(&q, QCREDIT_PARTY);
//       QUESTDEF_Require(&q, QUESTREQ_MinLevel, 1, 0);
//       QUESTDEF_State(&q, "start");                                  // the first state is "not started yet"
//       QUESTDEF_On(&q, QEVENT_NPC_TALK, NPC_AKARA, D2QUEST_ANY);     // starts a transition
//       QUESTDEF_To(&q, "hunting");
//       QUESTDEF_State(&q, "hunting");
//       QUESTDEF_Status(&q, "QuestDenHunting", "QuestDenHuntingLong");
//       QUESTDEF_Objective(&q, "kill", "QuestDenKill", QEVENT_KILL, D2QUEST_ANY, 8);
//       QUESTDEF_Objective(&q, "cave", "QuestDenCave", QEVENT_ENTER_LEVEL, LEVEL_DEN, 1);
//       QUESTDEF_Side(&q);                                            // marks the objective just declared
//       QUESTDEF_OnObjectivesDone(&q, "report");
//       QUESTDEF_State(&q, "report");
//       QUESTDEF_On(&q, QEVENT_NPC_TALK, NPC_AKARA, D2QUEST_ANY);
//       QUESTDEF_Do(&q, QUESTACT_GiveExp, 1000, 0);
//       QUESTDEF_To(&q, "done");
//       QUESTDEF_State(&q, "done");
//       QUESTDEF_Finished(&q, QOUTCOME_SUCCESS);
//       QUESTDEF_Register(&q);
//   }
//
// Several transitions out of one state are tried in order and the first that matches wins: that is how a quest branches
// (killing monster A goes to one state, picking up item B to another).

#include "Source/D2Common/Quests/Core/QuestTypes.h"

namespace D2Common::QuestDef {

struct D2QuestBuilderStrc {
    D2QuestDefStrc sDef;
    int32_t nState;        // the state being declared
    int32_t bDoneLast;     // the last call was OnObjectivesDone, so Do() adds to its actions
    int32_t nErrors;       // calls that did not fit (too many states, transitions, ...)
};

// FNV-1a. Stable forever: these values are in save files and on the wire.
uint32_t Hash(const char* szKey);

void QUESTDEF_Begin(D2QuestBuilderStrc* pB, const char* szKey, int32_t nAct, const char* szTitleKey);
void QUESTDEF_Credit(D2QuestBuilderStrc* pB, int32_t eCredit);
void QUESTDEF_Hidden(D2QuestBuilderStrc* pB);
// nVanillaQuest is an eD2Quests value.
void QUESTDEF_Legacy(D2QuestBuilderStrc* pB, int32_t nVanillaQuest);
// For the state being declared: bits of the vanilla quest record (1 << eD2QuestState: 0 completed, 1 reward awaits) to set
// when a player enters it. Only for a quest with QUESTDEF_Legacy. Lets the vanilla readers of those bits (portals,
// waypoints, NPC menus, item rules, ...) keep working when the vanilla code that set them is gone.
void QUESTDEF_LegacyBits(D2QuestBuilderStrc* pB, int32_t nMask);
void QUESTDEF_Difficulties(D2QuestBuilderStrc* pB, int32_t nMask);
void QUESTDEF_Require(D2QuestBuilderStrc* pB, fpQuestPredicate fpFunc, int32_t nArg, const char* szArg);

void QUESTDEF_State(D2QuestBuilderStrc* pB, const char* szKey);
// What an NPC says, or offers, while the quest is in the state being declared (see D2QuestDialogStrc). For a quest
// that is not started, put them in the first state: they show once its requirements are met.
void QUESTDEF_Say(D2QuestBuilderStrc* pB, int32_t nNpc, int32_t nString, int32_t nKind);
// The NPC shows the exclamation mark over its head in the state being declared.
void QUESTDEF_Icon(D2QuestBuilderStrc* pB, int32_t nNpc);
void QUESTDEF_Status(D2QuestBuilderStrc* pB, const char* szStatusKey, const char* szTextKey);
void QUESTDEF_Finished(D2QuestBuilderStrc* pB, int32_t nOutcome);
void QUESTDEF_Objective(D2QuestBuilderStrc* pB, const char* szKey, const char* szTextKey, int32_t nEvent, int32_t nA, int32_t nTarget);
// A "N remaining" objective: each matching event sets the value to its nB. The log shows it only while 1 <= N <= nShowAtMost.
void QUESTDEF_ObjectiveValue(D2QuestBuilderStrc* pB, const char* szKey, const char* szTextKey, int32_t nEvent, int32_t nA, int32_t nShowAtMost);
void QUESTDEF_ObjectiveFilter(D2QuestBuilderStrc* pB, fpQuestPredicate fpFunc, int32_t nArg, const char* szArg);
void QUESTDEF_Side(D2QuestBuilderStrc* pB);
void QUESTDEF_OnObjectivesDone(D2QuestBuilderStrc* pB, const char* szState);
void QUESTDEF_OnEnter(D2QuestBuilderStrc* pB, fpQuestAction fpFunc, int32_t nArg, const char* szArg);
void QUESTDEF_On(D2QuestBuilderStrc* pB, int32_t nEvent, int32_t nA, int32_t nB);
void QUESTDEF_If(D2QuestBuilderStrc* pB, fpQuestPredicate fpFunc, int32_t nArg, const char* szArg);
void QUESTDEF_Do(D2QuestBuilderStrc* pB, fpQuestAction fpFunc, int32_t nArg, const char* szArg);
void QUESTDEF_To(D2QuestBuilderStrc* pB, const char* szState);

// Resolves the target ids and adds the quest to the registry. False if it is malformed or the key is taken.
int32_t QUESTDEF_Register(D2QuestBuilderStrc* pB);

// ---- Registry ----
void QUESTDEF_ClearRegistry();
int32_t QUESTDEF_GetCount();
const D2QuestDefStrc* QUESTDEF_GetByIndex(int32_t nIndex);
const D2QuestDefStrc* QUESTDEF_FindById(uint32_t dwId);
const D2QuestDefStrc* QUESTDEF_FindByKey(const char* szKey);
const D2QuestStateStrc* QUESTDEF_FindState(const D2QuestDefStrc* pDef, uint32_t dwStateId);
// Checks every quest: unique state keys, transition targets that exist. Writes the problems found into szOut;
// returns how many.
int32_t QUESTDEF_Validate(char* szOut, int32_t nSize);

// Whether any state of any quest has a line for the NPC class to say (a QUESTDEF_Say): such an NPC has something to talk about.
int32_t QUESTDEF_NpcHasDialog(int32_t nNpc);

}  // namespace D2Common::QuestDef
