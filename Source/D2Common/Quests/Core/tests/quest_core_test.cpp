// Standalone checks for Source/D2Common/Quests/Core. No game, no libraries:
//   cmake --build <dir> --target quest_core_test   then run it; exit status 0 = all passed.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "Source/D2Common/Quests/Core/QuestBits.h"
#include "Source/D2Common/Quests/Core/QuestDef.h"
#include "Source/D2Common/Quests/Core/QuestEngine.h"
#include "Source/D2Common/Quests/Core/QuestStore.h"
#include "Source/D2Common/Quests/Core/QuestWire.h"
#include "Source/D2Game/Quests/Defs/QuestDefs.h"
#include "Source/D2Game/Quests/Defs/QuestIds.h"

using namespace D2Common::QuestDef;
using namespace D2Common::QuestEngine;
using namespace D2Common::QuestStore;

static int gnFailures = 0;
#define CHECK(cond)                                                      \
    do {                                                                 \
        if (!(cond)) {                                                   \
            printf("FAIL %s:%d  %s\n", __FILE__, __LINE__, #cond);       \
            gnFailures++;                                                \
        }                                                                \
    } while (0)

#define NPC_AKARA 148
#define MON_FALLEN 10
#define MON_BOSS 20
#define ITEM_AMULET 77

// ---- A mock host: four players, stores in a table, counters for what the actions did ----

#define MAX_PLAYERS 4
static D2QuestStoreStrc gaStores[MAX_PLAYERS];
static D2QuestPlayerInfoStrc gaInfo[MAX_PLAYERS];
static int32_t gnPartyOf[MAX_PLAYERS];      // party id per player
static int32_t gnExp[MAX_PLAYERS];
static int32_t gnItems[MAX_PLAYERS];
static int32_t gnChanges[MAX_PLAYERS];
static int32_t gnFinishedNotes[MAX_PLAYERS];
static uint32_t gdwNow = 100;
static int32_t gnHeld[MAX_PLAYERS];          // the amulets each player holds, for the turn-in checks

static void HostInfo(void*, uint32_t dwPlayer, D2QuestPlayerInfoStrc* pInfo) { *pInfo = gaInfo[dwPlayer]; }
static int32_t HostKnowsSkill(void*, uint32_t, int32_t nSkill) { return nSkill == 36; }
static D2QuestStoreStrc* HostStore(void*, uint32_t dwPlayer) { return &gaStores[dwPlayer]; }
static int32_t HostParty(void*, uint32_t dwActor, uint32_t* aOut, int32_t nMax) {
    int32_t nCount = 0;
    for (int32_t i = 0; i < MAX_PLAYERS && nCount < nMax; i++) {
        if (gnPartyOf[i] == gnPartyOf[dwActor]) aOut[nCount++] = (uint32_t)i;
    }
    return nCount;
}
static uint32_t HostNow(void*) { return gdwNow; }
static void HostChanged(void*, uint32_t dwPlayer, const D2QuestChangeStrc* pChange) {
    gnChanges[dwPlayer]++;
    if (pChange->eKind == QCHANGE_FINISHED) gnFinishedNotes[dwPlayer]++;
}
static void HostExp(void*, uint32_t dwPlayer, int32_t nAmount) { gnExp[dwPlayer] += nAmount; }
static void HostGold(void*, uint32_t, int32_t) {}
static void HostItem(void*, uint32_t dwPlayer, int32_t) { gnItems[dwPlayer]++; }
static void HostWaypoint(void*, uint32_t, int32_t) {}
static void HostMessage(void*, uint32_t, const char*) {}
static void HostSound(void*, uint32_t, int32_t) {}

static int32_t HostCountItems(void*, uint32_t dwPlayer, int32_t nCode) { return nCode == ITEM_AMULET ? gnHeld[dwPlayer] : 0; }
static int32_t HostTakeItems(void*, uint32_t dwPlayer, int32_t nCode, int32_t nCount) {
    if (nCode != ITEM_AMULET || gnHeld[dwPlayer] < nCount) return 0;
    gnHeld[dwPlayer] -= nCount;
    return 1;
}

static D2QuestHostStrc gHost = { 0, HostInfo, HostKnowsSkill, HostStore, HostParty, HostNow, HostChanged, HostExp, HostGold, HostItem, HostWaypoint, HostMessage, HostSound, 0, 0, 0, 0, HostCountItems, HostTakeItems };

static void ResetWorld() {
    memset(gaStores, 0, sizeof(gaStores));
    memset(gnExp, 0, sizeof(gnExp));
    memset(gnItems, 0, sizeof(gnItems));
    memset(gnChanges, 0, sizeof(gnChanges));
    memset(gnFinishedNotes, 0, sizeof(gnFinishedNotes));
    for (int32_t i = 0; i < MAX_PLAYERS; i++) {
        gaInfo[i].nClass = 1;
        gaInfo[i].nLevel = 10;
        gaInfo[i].nDifficulty = 0;
        gnPartyOf[i] = i < 2 ? 1 : 2 + i;  // players 0 and 1 share a party
    }
    gdwNow = 100;
}

static D2QuestEventStrc Ev(int32_t nType, int32_t nA, int32_t nB) {
    D2QuestEventStrc s = { nType, nA, nB, 0 };
    return s;
}

static void Send(uint32_t dwActor, int32_t nType, int32_t nA, int32_t nB) {
    D2QuestEventStrc s = Ev(nType, nA, nB);
    QUESTENGINE_Dispatch(&gHost, dwActor, &s);
}

// ---- The quests under test ----

// A party quest with a counter, a side objective, a branch and a reward.
static void DefineHunt() {
    D2QuestBuilderStrc q;
    QUESTDEF_Begin(&q, "t.hunt", 0, "HuntTitle");
    QUESTDEF_Credit(&q, QCREDIT_PARTY);
    QUESTDEF_Require(&q, QUESTREQ_MinLevel, 5, 0);
    QUESTDEF_State(&q, "start");
    QUESTDEF_Say(&q, NPC_AKARA, 0x40, QDLG_SAY);
    QUESTDEF_Icon(&q, NPC_AKARA);
    QUESTDEF_On(&q, QEVENT_NPC_TALK, NPC_AKARA, D2QUEST_ANY);
    QUESTDEF_To(&q, "hunting");
    QUESTDEF_State(&q, "hunting");
    QUESTDEF_Say(&q, NPC_AKARA, 0x41, QDLG_OPTION);
    QUESTDEF_Status(&q, "HuntStatus", "HuntText");
    QUESTDEF_Objective(&q, "kill", "HuntKill", QEVENT_KILL, MON_FALLEN, 3);
    QUESTDEF_Objective(&q, "item", "HuntItem", QEVENT_ITEM_PICKUP, ITEM_AMULET, 1);
    QUESTDEF_Side(&q);
    QUESTDEF_OnObjectivesDone(&q, "report");
    QUESTDEF_Do(&q, QUESTACT_GiveExp, 50, 0);
    QUESTDEF_State(&q, "report");
    QUESTDEF_On(&q, QEVENT_NPC_TALK, NPC_AKARA, D2QUEST_ANY);
    QUESTDEF_Do(&q, QUESTACT_GiveExp, 1000, 0);
    QUESTDEF_Do(&q, QUESTACT_GiveItem, 1, 0);
    QUESTDEF_To(&q, "done");
    QUESTDEF_State(&q, "done");
    QUESTDEF_Finished(&q, QOUTCOME_SUCCESS);
    CHECK(QUESTDEF_Register(&q));
}

// A personal quest that branches on which thing happens first.
static void DefineFork() {
    D2QuestBuilderStrc q;
    QUESTDEF_Begin(&q, "t.fork", 0, "ForkTitle");
    QUESTDEF_Require(&q, QUESTREQ_QuestSucceeded, 0, "t.hunt");
    QUESTDEF_Require(&q, QUESTREQ_KnowsSkill, 36, 0);
    QUESTDEF_State(&q, "start");
    QUESTDEF_On(&q, QEVENT_NPC_TALK, NPC_AKARA, D2QUEST_ANY);
    QUESTDEF_To(&q, "waiting");
    QUESTDEF_State(&q, "waiting");
    QUESTDEF_On(&q, QEVENT_KILL, MON_BOSS, D2QUEST_ANY);
    QUESTDEF_To(&q, "bossdead");
    QUESTDEF_On(&q, QEVENT_ITEM_PICKUP, ITEM_AMULET, D2QUEST_ANY);
    QUESTDEF_To(&q, "found");
    QUESTDEF_State(&q, "bossdead");
    QUESTDEF_Finished(&q, QOUTCOME_SUCCESS);
    QUESTDEF_State(&q, "found");
    QUESTDEF_Finished(&q, QOUTCOME_SKIPPED);
    CHECK(QUESTDEF_Register(&q));
}

// Hand in five of an item: the turn-in only happens when the player has them all, and takes exactly five.
static void DefineTurnIn() {
    D2QuestBuilderStrc q;
    QUESTDEF_Begin(&q, "t.turnin", 0, "TurnInTitle");
    QUESTDEF_State(&q, "start");
    QUESTDEF_On(&q, QEVENT_NPC_TALK, NPC_AKARA, D2QUEST_ANY);
    QUESTDEF_If(&q, QUESTREQ_HasItems, ITEM_AMULET, "5");
    QUESTDEF_Do(&q, QUESTACT_TakeItems, ITEM_AMULET, "5");
    QUESTDEF_To(&q, "done");
    QUESTDEF_State(&q, "done");
    QUESTDEF_Finished(&q, QOUTCOME_SUCCESS);
    CHECK(QUESTDEF_Register(&q));
}

static void DefineClassOnly() {
    D2QuestBuilderStrc q;
    QUESTDEF_Begin(&q, "t.class", 0, "ClassTitle");
    QUESTDEF_Require(&q, QUESTREQ_Class, 3, 0);
    QUESTDEF_State(&q, "start");
    QUESTDEF_On(&q, QEVENT_NPC_TALK, NPC_AKARA, D2QUEST_ANY);
    QUESTDEF_To(&q, "on");
    QUESTDEF_State(&q, "on");
    CHECK(QUESTDEF_Register(&q));
}

static const D2QuestDefStrc* Def(const char* szKey) { return QUESTDEF_FindByKey(szKey); }
static D2QuestRecordStrc* Rec(uint32_t dwPlayer, const char* szKey) { return QUESTSTORE_Find(&gaStores[dwPlayer].aLogs[0], Hash(szKey)); }

int main() {
    DefineHunt();
    DefineFork();
    DefineClassOnly();
    DefineTurnIn();
    char szProblems[512];
    CHECK(QUESTDEF_Validate(szProblems, sizeof(szProblems)) == 0);
    CHECK(QUESTDEF_GetCount() == 4);

    // A duplicate key is refused, a quest with a missing target state fails validation.
    {
        D2QuestBuilderStrc q;
        QUESTDEF_Begin(&q, "t.hunt", 0, "Dup");
        QUESTDEF_State(&q, "a"); QUESTDEF_State(&q, "b");
        CHECK(!QUESTDEF_Register(&q));
        QUESTDEF_Begin(&q, "t.broken", 0, "Broken");
        QUESTDEF_State(&q, "start"); QUESTDEF_On(&q, QEVENT_KILL, 1, D2QUEST_ANY); QUESTDEF_To(&q, "nowhere");
        QUESTDEF_State(&q, "b");
        CHECK(QUESTDEF_Register(&q));
        CHECK(QUESTDEF_Validate(szProblems, sizeof(szProblems)) == 1);
    }

    // Turning in five items: four are not enough and nothing is taken; seven leave two behind.
    ResetWorld();
    memset(gnHeld, 0, sizeof(gnHeld));
    gnHeld[0] = 4;
    Send(0, QEVENT_NPC_TALK, NPC_AKARA, 0);
    CHECK(QUESTENGINE_GetStatus(&gHost, 0, Def("t.turnin")) == QSTATUS_NOT_STARTED && gnHeld[0] == 4);
    gnHeld[0] = 7;
    Send(0, QEVENT_NPC_TALK, NPC_AKARA, 0);
    CHECK(QUESTENGINE_GetStatus(&gHost, 0, Def("t.turnin")) == QSTATUS_FINISHED && gnHeld[0] == 2);
    Send(0, QEVENT_NPC_TALK, NPC_AKARA, 0);  // already done: nothing more is taken
    CHECK(gnHeld[0] == 2);
    memset(gnHeld, 0, sizeof(gnHeld));

    // Requirements: a level 4 player cannot start the level 5 quest; once level 5 they can.
    ResetWorld();
    gaInfo[0].nLevel = 4;
    Send(0, QEVENT_NPC_TALK, NPC_AKARA, 0);
    CHECK(QUESTENGINE_GetStatus(&gHost, 0, Def("t.hunt")) == QSTATUS_NOT_STARTED);
    CHECK(!Rec(0, "t.hunt"));
    CHECK(!QUESTENGINE_DialogState(&gHost, 0, Def("t.hunt")));  // not startable: the NPC offers nothing
    gaInfo[0].nLevel = 5;
    {
        const D2QuestStateStrc* pState = QUESTENGINE_DialogState(&gHost, 0, Def("t.hunt"));  // startable: the offer
        CHECK(pState && pState->nNumDialog == 1 && pState->aDialog[0].nString == 0x40 && pState->aDialog[0].nKind == QDLG_SAY);
        CHECK(pState && pState->nNumIcons == 1 && pState->aIconNpc[0] == NPC_AKARA);
    }
    Send(0, QEVENT_NPC_TALK, NPC_AKARA, 0);
    {
        const D2QuestStateStrc* pState = QUESTENGINE_DialogState(&gHost, 0, Def("t.hunt"));  // started: the current state's line
        CHECK(pState && pState->nNumDialog == 1 && pState->aDialog[0].nString == 0x41 && pState->aDialog[0].nKind == QDLG_OPTION);
        CHECK(pState && pState->nNumIcons == 0);
    }
    CHECK(QUESTENGINE_GetStatus(&gHost, 0, Def("t.hunt")) == QSTATUS_ACTIVE);
    CHECK(Rec(0, "t.hunt")->dwStarted == 100);

    // Talking is personal, so it did not start the quest for player 1; player 1 talks too.
    CHECK(QUESTENGINE_GetStatus(&gHost, 1, Def("t.hunt")) == QSTATUS_NOT_STARTED);
    Send(1, QEVENT_NPC_TALK, NPC_AKARA, 0);

    // Party credit: player 1 (same party, level 10) is active; player 2 (other party) would not have shared the kills below.
    CHECK(QUESTENGINE_GetStatus(&gHost, 1, Def("t.hunt")) == QSTATUS_ACTIVE);
    CHECK(QUESTENGINE_GetStatus(&gHost, 2, Def("t.hunt")) == QSTATUS_NOT_STARTED);

    // Kills count for the party, only the filtered monster, and stop at the target.
    Send(1, QEVENT_KILL, MON_FALLEN, -1);
    Send(0, QEVENT_KILL, 999, -1);
    CHECK(Rec(0, "t.hunt")->aCounters[0] == 1 && Rec(1, "t.hunt")->aCounters[0] == 1);
    Send(0, QEVENT_KILL, MON_FALLEN, -1);
    CHECK(QUESTENGINE_GetStatus(&gHost, 0, Def("t.hunt")) == QSTATUS_ACTIVE);
    // A side objective does not hold up completion: the third kill moves both players to "report".
    Send(0, QEVENT_KILL, MON_FALLEN, -1);
    CHECK(Rec(0, "t.hunt")->dwState == Hash("report") && Rec(1, "t.hunt")->dwState == Hash("report"));
    CHECK(gnExp[0] == 50 && gnExp[1] == 50);

    // The reward on the last transition, for both, and a finish note.
    Send(0, QEVENT_NPC_TALK, NPC_AKARA, 0);
    Send(1, QEVENT_NPC_TALK, NPC_AKARA, 0);
    CHECK(QUESTENGINE_GetStatus(&gHost, 0, Def("t.hunt")) == QSTATUS_FINISHED);
    CHECK(gnExp[0] == 1050 && gnExp[1] == 1050 && gnItems[0] == 1 && gnItems[1] == 1);
    CHECK(gnFinishedNotes[0] == 1 && gnFinishedNotes[1] == 1);
    CHECK(Rec(0, "t.hunt")->nOutcome == QOUTCOME_SUCCESS);
    // Finished quests ignore further events.
    Send(0, QEVENT_NPC_TALK, NPC_AKARA, 0);
    CHECK(gnExp[0] == 1050);

    // Prerequisite quest and known skill gate the fork quest; player 0 qualifies, player 1 would too (skill 36 is known to all).
    Send(0, QEVENT_NPC_TALK, NPC_AKARA, 0);
    Send(1, QEVENT_NPC_TALK, NPC_AKARA, 0);
    CHECK(QUESTENGINE_GetStatus(&gHost, 0, Def("t.fork")) == QSTATUS_ACTIVE);
    CHECK(QUESTENGINE_GetStatus(&gHost, 1, Def("t.fork")) == QSTATUS_ACTIVE);
    CHECK(QUESTENGINE_GetStatus(&gHost, 2, Def("t.fork")) == QSTATUS_NOT_STARTED);  // player 2 never finished the hunt
    // Branching: the first matching transition wins, here the boss.
    Send(0, QEVENT_KILL, MON_BOSS, -1);
    CHECK(Rec(0, "t.fork")->dwState == Hash("bossdead") && Rec(0, "t.fork")->nOutcome == QOUTCOME_SUCCESS);
    // Personal credit: player 1 was not credited by player 0's boss kill.
    CHECK(Rec(1, "t.fork")->dwState == Hash("waiting"));
    Send(1, QEVENT_ITEM_PICKUP, ITEM_AMULET, 0);
    CHECK(Rec(1, "t.fork")->dwState == Hash("found") && Rec(1, "t.fork")->nOutcome == QOUTCOME_SKIPPED);

    // Class requirement.
    Send(3, QEVENT_NPC_TALK, NPC_AKARA, 0);
    CHECK(QUESTENGINE_GetStatus(&gHost, 3, Def("t.class")) == QSTATUS_NOT_STARTED);
    gaInfo[3].nClass = 3;
    Send(3, QEVENT_NPC_TALK, NPC_AKARA, 0);
    CHECK(QUESTENGINE_GetStatus(&gHost, 3, Def("t.class")) == QSTATUS_ACTIVE);

    // FailQuest and Start by hook.
    ResetWorld();
    CHECK(QUESTENGINE_Start(&gHost, 0, Def("t.hunt")));
    CHECK(!QUESTENGINE_Start(&gHost, 0, Def("t.hunt")));  // already started
    D2QuestBuilderStrc q;
    QUESTDEF_Begin(&q, "t.failable", 0, "Failable");
    QUESTDEF_State(&q, "start"); QUESTDEF_State(&q, "on"); QUESTDEF_State(&q, "lost"); QUESTDEF_Finished(&q, QOUTCOME_FAILED);
    CHECK(QUESTDEF_Register(&q));
    CHECK(QUESTENGINE_Start(&gHost, 0, Def("t.failable")));
    QUESTENGINE_Finish(&gHost, 0, Def("t.failable"), QOUTCOME_FAILED);
    CHECK(QUESTENGINE_GetStatus(&gHost, 0, Def("t.failable")) == QSTATUS_FINISHED && Rec(0, "t.failable")->nOutcome == QOUTCOME_FAILED);

    // ---- Save and load ----
    // Build a store with progress on two difficulties, plus a record from a "newer build": an unknown quest id.
    ResetWorld();
    Send(0, QEVENT_NPC_TALK, NPC_AKARA, 0);
    Send(0, QEVENT_KILL, MON_FALLEN, -1);
    gaInfo[0].nDifficulty = 1;
    Send(0, QEVENT_NPC_TALK, NPC_AKARA, 0);
    gaInfo[0].nDifficulty = 0;
    D2QuestRecordStrc* pAlien = QUESTSTORE_Ensure(&gaStores[0].aLogs[2], 0xDEADBEEF);
    pAlien->dwState = 0x1234;
    pAlien->dwFlags = 7;
    pAlien->nOutcome = QOUTCOME_FAILED;

    static uint8_t aBuf[16384];
    const int32_t nSaved = QUESTSTORE_Save(&gaStores[0], aBuf, sizeof(aBuf));
    CHECK(nSaved > 10 && memcmp(aBuf, "QST2", 4) == 0);
    CHECK(QUESTSTORE_Save(&gaStores[0], aBuf, 12) == 0);  // too small: refused, not truncated

    static D2QuestStoreStrc sLoaded;
    CHECK(QUESTSTORE_Load(&sLoaded, aBuf, nSaved) == nSaved);
    D2QuestRecordStrc* pHunt = QUESTSTORE_Find(&sLoaded.aLogs[0], Hash("t.hunt"));
    CHECK(pHunt && pHunt->dwState == Hash("hunting") && pHunt->aCounters[0] == 1 && pHunt->dwStarted == 100);
    CHECK(QUESTSTORE_Find(&sLoaded.aLogs[1], Hash("t.hunt")));
    D2QuestRecordStrc* pAlien2 = QUESTSTORE_Find(&sLoaded.aLogs[2], 0xDEADBEEF);
    CHECK(pAlien2 && pAlien2->dwState == 0x1234 && pAlien2->dwFlags == 7 && pAlien2->nOutcome == QOUTCOME_FAILED);

    // A round trip is byte-identical.
    static uint8_t aBuf2[16384];
    CHECK(QUESTSTORE_Save(&sLoaded, aBuf2, sizeof(aBuf2)) == nSaved && memcmp(aBuf, aBuf2, nSaved) == 0);

    // Forward compatibility: splice an unknown field into a record and an unknown item at the end; both survive a rewrite.
    {
        static uint8_t aFuture[16384];
        int32_t nLen = nSaved;
        memcpy(aFuture, aBuf, nSaved);
        // Unknown top-level item: tag 0x7777, 3 payload bytes.
        const uint8_t aTop[9] = { 0x77, 0x77, 3, 0, 0, 0, 9, 8, 7 };
        memcpy(aFuture + nLen, aTop, 9);
        nLen += 9;
        const uint32_t dwBody = (uint32_t)(nLen - 10);
        aFuture[6] = (uint8_t)dwBody; aFuture[7] = (uint8_t)(dwBody >> 8); aFuture[8] = (uint8_t)(dwBody >> 16); aFuture[9] = (uint8_t)(dwBody >> 24);
        aFuture[4] = 9;  // a newer format version is accepted
        static D2QuestStoreStrc sFuture;
        CHECK(QUESTSTORE_Load(&sFuture, aFuture, nLen) == nLen);
        CHECK(sFuture.nNumTopUnknown == 9);
        static uint8_t aOut[16384];
        const int32_t nOut = QUESTSTORE_Save(&sFuture, aOut, sizeof(aOut));
        CHECK(nOut == nLen);
        CHECK(memcmp(aOut + 10, aFuture + 10, nLen - 10) == 0);  // the body, with the unknown item last, is unchanged
    }

    // Garbage and truncation are refused.
    CHECK(QUESTSTORE_Load(&sLoaded, aBuf, 5) == 0);
    CHECK(QUESTSTORE_Load(&sLoaded, aBuf, nSaved - 3) == 0);
    aBuf2[0] = 'X';
    CHECK(QUESTSTORE_Load(&sLoaded, aBuf2, nSaved) == 0);

    // ---- A "remaining" objective ----
    {
        D2QuestBuilderStrc q;
        QUESTDEF_Begin(&q, "t.value", 0, "V");
        QUESTDEF_State(&q, "start"); QUESTDEF_On(&q, QEVENT_NPC_TALK, NPC_AKARA, D2QUEST_ANY); QUESTDEF_To(&q, "on");
        QUESTDEF_State(&q, "on");
        QUESTDEF_ObjectiveValue(&q, "left", "txt", QEVENT_CUSTOM, 2, 5);
        QUESTDEF_Side(&q);
        QUESTDEF_Objective(&q, "done", "", QEVENT_CUSTOM, 1, 1);
        QUESTDEF_OnObjectivesDone(&q, "end");
        QUESTDEF_State(&q, "end"); QUESTDEF_Finished(&q, QOUTCOME_SUCCESS);
        CHECK(QUESTDEF_Register(&q));
        ResetWorld();
        Send(0, QEVENT_NPC_TALK, NPC_AKARA, 0);
        Send(0, QEVENT_CUSTOM, 2, 7);
        CHECK(Rec(0, "t.value")->aCounters[0] == 8);
        Send(0, QEVENT_CUSTOM, 2, 3);
        CHECK(Rec(0, "t.value")->aCounters[0] == 4);
        Send(0, QEVENT_CUSTOM, 2, 0);
        CHECK(Rec(0, "t.value")->aCounters[0] == 1);
        CHECK(QUESTENGINE_GetStatus(&gHost, 0, Def("t.value")) == QSTATUS_ACTIVE);  // a side value does not finish the quest
        Send(0, QEVENT_CUSTOM, 1, 0);
        CHECK(QUESTENGINE_GetStatus(&gHost, 0, Def("t.value")) == QSTATUS_FINISHED);
    }

    // ---- Sequential states, as the Den of Evil is written ----
    {
        D2QuestBuilderStrc q;
        QUESTDEF_Begin(&q, "t.den", 0, "D");
        QUESTDEF_Credit(&q, QCREDIT_PARTY);
        QUESTDEF_State(&q, "start"); QUESTDEF_On(&q, QEVENT_NPC_TALK, NPC_AKARA, D2QUEST_ANY); QUESTDEF_To(&q, "hunting");
        QUESTDEF_State(&q, "hunting");
        QUESTDEF_Objective(&q, "enter", "a", QEVENT_ENTER_LEVEL, 8, 1);
        QUESTDEF_OnObjectivesDone(&q, "clearing");
        QUESTDEF_State(&q, "clearing");
        QUESTDEF_Objective(&q, "clear", "b", QEVENT_CUSTOM, 1, 1);
        QUESTDEF_ObjectiveValue(&q, "left", "c", QEVENT_CUSTOM, 2, 5);
        QUESTDEF_Side(&q);
        QUESTDEF_OnObjectivesDone(&q, "report");
        QUESTDEF_State(&q, "report"); QUESTDEF_On(&q, QEVENT_NPC_TALK, NPC_AKARA, D2QUEST_ANY); QUESTDEF_To(&q, "done");
        QUESTDEF_State(&q, "done"); QUESTDEF_Finished(&q, QOUTCOME_SUCCESS);
        CHECK(QUESTDEF_Register(&q));
        ResetWorld();
        Send(0, QEVENT_NPC_TALK, NPC_AKARA, 0);
        CHECK(Rec(0, "t.den")->dwState == Hash("hunting") && Rec(0, "t.den")->nNumCounters == 1);
        Send(0, QEVENT_ENTER_LEVEL, 8, 1);
        CHECK(Rec(0, "t.den")->dwState == Hash("clearing") && Rec(0, "t.den")->nNumCounters == 2);
        Send(0, QEVENT_CUSTOM, 2, 4);
        CHECK(Rec(0, "t.den")->aCounters[1] == 5);
        Send(0, QEVENT_CUSTOM, 1, 0);
        CHECK(Rec(0, "t.den")->dwState == Hash("report"));
    }

    // ---- The sync packet ----
    {
        D2QuestRecordStrc sRec;
        memset(&sRec, 0, sizeof(sRec));
        sRec.dwId = 0xCAFEF00D; sRec.dwState = 0x11223344; sRec.nOutcome = QOUTCOME_SUCCESS; sRec.nNumCounters = 2;
        sRec.aCounters[0] = 3; sRec.aCounters[1] = 99999; sRec.dwStarted = 5; sRec.dwFinished = 9;
        uint8_t aPkt[D2QUEST_PACKET_MAX];
        const int32_t nLen = D2Common::QuestWire::QUESTWIRE_BuildRecord(&sRec, aPkt, sizeof(aPkt));
        CHECK(nLen > 0 && aPkt[0] == D2QUEST_PACKET_ID && (aPkt[1] | (aPkt[2] << 8)) == nLen);
        static D2QuestRecordLogStrc sLog;
        sLog.nNumRecords = 0;
        int32_t nKind = 0; uint32_t dwQ = 0;
        CHECK(D2Common::QuestWire::QUESTWIRE_Apply(&sLog, aPkt, nLen, &nKind, &dwQ) == QSUB_RECORD);
        CHECK(sLog.nNumRecords == 1 && sLog.aRecords[0].dwState == 0x11223344 && sLog.aRecords[0].aCounters[0] == 3 && sLog.aRecords[0].aCounters[1] == 0xffff && sLog.aRecords[0].dwFinished == 9);
        sRec.dwState = 7;  // same id again replaces
        const int32_t nLen2 = D2Common::QuestWire::QUESTWIRE_BuildRecord(&sRec, aPkt, sizeof(aPkt));
        CHECK(D2Common::QuestWire::QUESTWIRE_Apply(&sLog, aPkt, nLen2, &nKind, &dwQ) == QSUB_RECORD && sLog.nNumRecords == 1 && sLog.aRecords[0].dwState == 7);
        const int32_t nLenN = D2Common::QuestWire::QUESTWIRE_BuildNotify(QCHANGE_FINISHED, 0xABCD, aPkt, sizeof(aPkt));
        CHECK(D2Common::QuestWire::QUESTWIRE_Apply(&sLog, aPkt, nLenN, &nKind, &dwQ) == QSUB_NOTIFY && nKind == QCHANGE_FINISHED && dwQ == 0xABCD);
        const int32_t nLenC = D2Common::QuestWire::QUESTWIRE_BuildClear(aPkt, sizeof(aPkt));
        CHECK(D2Common::QuestWire::QUESTWIRE_Apply(&sLog, aPkt, nLenC, &nKind, &dwQ) == QSUB_CLEAR && sLog.nNumRecords == 0);
        CHECK(D2Common::QuestWire::QUESTWIRE_Apply(&sLog, aPkt, nLenC - 1, &nKind, &dwQ) == 0);  // size mismatch
    }

    // ---- The game's own quest definitions ----
    {
        D2Game::Quests::Defs::QUESTDEFS_RegisterAll();
        char szProblems[512];
        CHECK(QUESTDEF_Validate(szProblems, sizeof(szProblems)) == 0);
        if (QUESTDEF_Validate(szProblems, sizeof(szProblems))) {
            printf("%s\n", szProblems);
        }
        // Every quest the definitions file declares must have made it into the registry.
        CHECK(QUESTDEF_FindByKey("a1.warriv_intro") && QUESTDEF_FindByKey("a1.sisters_burial_grounds"));
        CHECK(QUESTDEF_FindByKey("a1.search_for_cain") && QUESTDEF_FindByKey("a1.tools_of_the_trade") && QUESTDEF_FindByKey("a1.forgotten_tower"));
        CHECK(QUESTDEF_FindByKey("a1.sisters_to_the_slaughter"));
        CHECK(QUESTDEF_FindByKey("a1.taking_inventory") && QUESTDEF_FindByKey("a1.watchtower"));
        CHECK(QUESTDEF_GetCount() == 11);
        // Quest gates of the txt files are read once and checked against the registry.
        {
            D2QuestGateStrc sGate;
            char szWhy[160];
            D2Common::QuestBits::QUESTBITS_ParseGate("", &sGate);
            CHECK(sGate.dwQuestId == 0 && D2Common::QuestBits::QUESTBITS_GateIsValid(&sGate, "", szWhy, sizeof(szWhy)));
            D2Common::QuestBits::QUESTBITS_ParseGate("a1.search_for_cain:active", &sGate);
            CHECK(sGate.nMode == QGATE_ACTIVE && D2Common::QuestBits::QUESTBITS_GateIsValid(&sGate, "a1.search_for_cain:active", szWhy, sizeof(szWhy)));
            D2Common::QuestBits::QUESTBITS_ParseGate("a1.search_for_cain", &sGate);
            CHECK(sGate.nMode == QGATE_FINISHED && sGate.dwQuestId == QUESTDEF_FindByKey("a1.search_for_cain")->dwId);
            D2Common::QuestBits::QUESTBITS_ParseGate("a1.search_for_cain:finishd", &sGate);
            CHECK(sGate.nMode == QGATE_INVALID && !D2Common::QuestBits::QUESTBITS_GateIsValid(&sGate, "a1.search_for_cain:finishd", szWhy, sizeof(szWhy)));
            D2Common::QuestBits::QUESTBITS_ParseGate("a1.no_such_quest", &sGate);
            CHECK(!D2Common::QuestBits::QUESTBITS_GateIsValid(&sGate, "a1.no_such_quest", szWhy, sizeof(szWhy)));
            D2QuestRecordLogStrc sEmptyLog;
            sEmptyLog.nNumRecords = 0;
            CHECK(!D2Common::QuestBits::QUESTBITS_GateOpen(&sEmptyLog, &sGate));  // an unknown quest is never open
        }
        CHECK(QUESTDEF_FindByKey("a1.what_remains"));

        // The introduction sends the player to Akara and Kashya, who each give a job of their own; the Burial Grounds quest, once
        // claimed, starts the Watchtower and gives its message; a lost message comes back from Kashya.
        {
            ResetWorld();
            const D2QuestDefStrc* pBurial = Def("a1.sisters_burial_grounds");
            const D2QuestDefStrc* pInventory = Def("a1.taking_inventory");
            const D2QuestDefStrc* pTower = Def("a1.watchtower");
            Send(0, QEVENT_ENTER_LEVEL, 17, 3);
            Send(0, QEVENT_KILL, 267, -1);
            CHECK(QUESTENGINE_GetStatus(&gHost, 0, pBurial) == QSTATUS_NOT_STARTED);  // nobody has sent the player yet
            Send(0, QEVENT_CUSTOM, QCUSTOM_WARRIV_GREETED, 0);
            Send(0, QEVENT_NPC_TALK, NPC_GHEED, 0);
            Send(0, QEVENT_NPC_TALK, NPC_AKARA, 0);
            CHECK(QUESTENGINE_GetStatus(&gHost, 0, pInventory) == QSTATUS_ACTIVE);
            CHECK(QUESTENGINE_GetStatus(&gHost, 0, pBurial) == QSTATUS_NOT_STARTED);
            Send(0, QEVENT_NPC_TALK, NPC_KASHYA, 0);
            CHECK(QUESTENGINE_GetStatus(&gHost, 0, pBurial) == QSTATUS_ACTIVE);
            CHECK(QUESTENGINE_GetStatus(&gHost, 0, pTower) == QSTATUS_NOT_STARTED);
            Send(0, QEVENT_ENTER_LEVEL, 17, 3);
            Send(0, QEVENT_KILL, 267, -1);
            Send(0, QEVENT_GOSSIP, NPC_KASHYA, 0x5c);
            CHECK(QUESTENGINE_GetStatus(&gHost, 0, pBurial) == QSTATUS_FINISHED);
            CHECK(QUESTENGINE_GetStatus(&gHost, 0, pTower) == QSTATUS_ACTIVE && gnItems[0] == 1);  // the missive
            Send(0, QEVENT_ITEM_DROP, 0x20317172, 0);  // the player drops it
            Send(0, QEVENT_GOSSIP, NPC_KASHYA, 30131);
            CHECK(QUESTENGINE_GetStatus(&gHost, 0, pTower) == QSTATUS_ACTIVE && gnItems[0] == 2);  // and gets another
            ResetWorld();
        }

        // What Remains: Warriv's greeting starts it; a corpse only counts for the player of the class it belongs to.
        {
            ResetWorld();
            gaInfo[0].nClass = 3;
            const D2QuestDefStrc* pWhat = QUESTDEF_FindByKey("a1.what_remains");
            CHECK(QUESTENGINE_GetStatus(&gHost, 0, pWhat) == QSTATUS_NOT_STARTED);
            Send(0, QEVENT_OBJECT_USE, 577, 3);  // not started: nothing happens
            CHECK(QUESTENGINE_GetStatus(&gHost, 0, pWhat) == QSTATUS_NOT_STARTED);
            Send(0, QEVENT_CUSTOM, QCUSTOM_WARRIV_GREETED, 0);
            CHECK(QUESTENGINE_GetStatus(&gHost, 0, pWhat) == QSTATUS_ACTIVE);
            Send(0, QEVENT_OBJECT_USE, 577, 3);  // the cave is not reached yet: the corpse does nothing
            CHECK(QUESTENGINE_GetStatus(&gHost, 0, pWhat) == QSTATUS_ACTIVE);
            Send(0, QEVENT_ENTER_LEVEL, 12, 3);  // the Yeti Den
            Send(0, QEVENT_OBJECT_USE, 574, 0);  // the Amazon's corpse
            CHECK(QUESTENGINE_GetStatus(&gHost, 0, pWhat) == QSTATUS_ACTIVE);
            Send(0, QEVENT_OBJECT_USE, 100, -1);  // some other object
            CHECK(QUESTENGINE_GetStatus(&gHost, 0, pWhat) == QSTATUS_ACTIVE);
            Send(0, QEVENT_OBJECT_USE, 577, 3);  // the Paladin's corpse
            CHECK(QUESTENGINE_GetStatus(&gHost, 0, pWhat) == QSTATUS_FINISHED);
            ResetWorld();
        }

        // A Sordid Introduction: the five conversations in order; a conversation out of turn does nothing.
        {
            ResetWorld();
            gaInfo[0].nClass = 6;
            const D2QuestDefStrc* pSordid = QUESTDEF_FindByKey("a1.sordid_introduction");
            CHECK(pSordid);
            CHECK(QUESTENGINE_GetStatus(&gHost, 0, pSordid) == QSTATUS_NOT_STARTED);
            Send(0, QEVENT_NPC_TALK, NPC_GHEED, 0);
            CHECK(QUESTENGINE_GetStatus(&gHost, 0, pSordid) == QSTATUS_NOT_STARTED);
            Send(0, QEVENT_CUSTOM, QCUSTOM_WARRIV_GREETED, 0);
            CHECK(QUESTENGINE_GetStatus(&gHost, 0, pSordid) == QSTATUS_ACTIVE);
            Send(0, QEVENT_NPC_TALK, NPC_CHARSI, 0);  // out of turn
            Send(0, QEVENT_NPC_TALK, NPC_KASHYA, 0);
            CHECK(QUESTENGINE_GetStatus(&gHost, 0, pSordid) == QSTATUS_ACTIVE);
            {
                // Gheed has a line in this state (Warriv has none once he has greeted the player): the dialog state is the one the NPC menu reads.
                const D2QuestStateStrc* pDialog = QUESTENGINE_DialogState(&gHost, 0, pSordid);
                int32_t nGheed = 0, nWarriv = 0;
                for (int32_t i = 0; pDialog && i < pDialog->nNumDialog; i++) {
                    nGheed += pDialog->aDialog[i].nNpc == NPC_GHEED && pDialog->aDialog[i].nString == 30106;
                    nWarriv += pDialog->aDialog[i].nNpc == NPC_WARRIV1 && pDialog->aDialog[i].nString == 30105;
                }
                CHECK(nGheed == 1 && nWarriv == 0);
            }
            Send(0, QEVENT_NPC_TALK, NPC_GHEED, 0);
            Send(0, QEVENT_NPC_TALK, NPC_AKARA, 0);
            Send(0, QEVENT_NPC_TALK, NPC_KASHYA, 0);
            CHECK(QUESTENGINE_GetStatus(&gHost, 0, pSordid) == QSTATUS_ACTIVE);
            Send(0, QEVENT_NPC_TALK, NPC_CHARSI, 0);
            CHECK(QUESTENGINE_GetStatus(&gHost, 0, pSordid) == QSTATUS_FINISHED);
            ResetWorld();
        }

        // The vanilla quest bits are a view of the registry: a state answers for the bits it declares, the code adds its own.
        {
            static D2QuestRecordLogStrc sLog;
            memset(&sLog, 0, sizeof(sLog));
            const D2QuestDefStrc* pCain = QUESTDEF_FindByKey("a1.search_for_cain");
            CHECK(pCain && D2Common::QuestBits::QUESTBITS_FindDef(4) == pCain);
            CHECK(!D2Common::QuestBits::QUESTBITS_Get(&sLog, 4, 4));
            const D2QuestStateStrc* pRescue = 0;
            for (int32_t i = 0; pCain && i < pCain->nNumStates; i++) {
                if (pCain->aStates[i].nLegacyBits & (1 << 4)) {
                    pRescue = &pCain->aStates[i];
                }
            }
            CHECK(pRescue);
            D2QuestRecordStrc* pRec = QUESTSTORE_Ensure(&sLog, pCain->dwId);
            CHECK(pRec);
            pRec->dwState = pRescue->dwId;
            CHECK(D2Common::QuestBits::QUESTBITS_Get(&sLog, 4, 4));
            CHECK(!D2Common::QuestBits::QUESTBITS_Get(&sLog, 4, 14));
            CHECK(D2Common::QuestBits::QUESTBITS_Set(&sLog, 4, 14));
            CHECK(D2Common::QuestBits::QUESTBITS_Get(&sLog, 4, 14) && D2Common::QuestBits::QUESTBITS_Get(&sLog, 4, 4));
            CHECK(D2Common::QuestBits::QUESTBITS_Unset(&sLog, 4, 14));
            CHECK(!D2Common::QuestBits::QUESTBITS_Get(&sLog, 4, 14));
            CHECK(!D2Common::QuestBits::QUESTBITS_Get(&sLog, 40, 0));  // no registry quest stands in for it
        }
    }

    if (gnFailures) {
        printf("%d check(s) failed\n", gnFailures);
        return 1;
    }
    printf("quest core: all checks passed\n");
    return 0;
}
